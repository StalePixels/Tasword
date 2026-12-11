#!/usr/bin/env python3
"""The file test: Tasword's text files load into the port, and the port saves
them back byte for byte as the original wrote them.

    test/files.py

Extracts the original's text files whole from side A of the Tasword disk
(dskraw.py, from the disassembly build's disk images), writes a scenario
that puts them on the SD card clone with a headerless file, and runs
files.lua in Pinesy (run.py, kept image). files.lua loads each file
through the main menu, checks every line against the lines worked out here
from the file by the original's load rules (0x7B59), and saves it under
/tasword/out; it also merges one file into another and saves one file
twice. Then this script copies the saved files off the image with
hdfmonkey and compares each with the original's file, PLUS3DOS header
included, and checks the .BAK of the file saved twice. The run folder is
under $TW_RUNS like test/run.sh's; the image is deleted at the end.
"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
# The build type under test: TW_BUILD, debug unless set.
BUILD = os.environ.get('TW_BUILD', 'debug')
sys.path.insert(0, HERE)
from dskraw import files as dsk_files  # noqa: E402

DSK = os.path.join(ROOT, 'build/dsk/disks/tasword/TasWord Plus Three - Side A.dsk')
NAMES = ['TEXT1.TXT', 'TEXT2.TXT', 'TEXT3.TXT', 'TEXT4.TXT', 'TEXT5.TXT',
         'README.TXT', 'TUTOR.TXT', 'MERGE.DAT', 'PRINT.TXT']
PLAIN = b'Line one\r\n\tTabbed\r\nA\tB\tC\r\nlone\nLF\r\nlast'
# pinesy-harness, pinesy-images and bin/hdfmonkey are in the folder that holds
# this repo.
ZX = os.path.dirname(ROOT)
HARNESS = os.path.join(ZX, 'pinesy-harness/run.py')
IMAGES = os.path.join(ZX, 'pinesy-images/tasword')
HDFMONKEY = os.path.join(ZX, 'bin/hdfmonkey')


def load_lines(data, header):
    """The lines the original's loader (0x7A97, 0x7B59) makes of a file."""
    if header:
        h = data[15:23]
        body = data[128:]
        if h[7]:
            body = body[260:]
    else:
        body = data
    lines, cur, col, i = [], bytearray(), 0, 0
    while i < len(body):
        b = body[i]
        i += 1
        if b == 0x1A:
            break
        if b == 0x0D:
            if i >= len(body) or body[i] == 0x1A:
                break
            i += 1
            lines.append(bytes(cur))
            cur, col = bytearray(), 0
            continue
        if b == 0x09:
            n = ((col | 7) + 1) - col
            cur += b' ' * n
            col = (col | 7) + 1
            continue
        cur.append(b)
        col = (col + 1) & 0xFF
    if cur:
        lines.append(bytes(cur))
    return [l[:128] for l in lines]


def lua_str(b):
    return '"' + ''.join(chr(c) if 32 <= c < 127 and chr(c) not in '"\\' else '\\%d' % c
                         for c in b) + '"'


def main():
    runs = os.environ.get('TW_RUNS', os.path.join(ROOT, 'build', 'runs'))
    data_dir = os.path.join(runs, 'files-data')
    shutil.rmtree(data_dir, ignore_errors=True)
    os.makedirs(data_dir)
    raw = dsk_files(DSK)
    for n in NAMES:
        open(os.path.join(data_dir, n), 'wb').write(raw[n])
    open(os.path.join(data_dir, 'PLAIN.TXT'), 'wb').write(PLAIN)

    scn = os.path.join(data_dir, 'files.scn')
    with open(scn, 'w') as f:
        f.write('put %s/build/%s/TASWORD /dot/TASWORD\n' % (ROOT, BUILD))
        for n in NAMES + ['PLAIN.TXT']:
            f.write('put %s/%s /tasword/orig/%s\n' % (data_dir, n, n))
        # The saves go to /tasword/out, which a file put there makes.
        f.write('put %s/PLAIN.TXT /tasword/out/PLAIN.TXT\n' % data_dir)
        f.write('autostart REM end\nkey 9 l\nkey 11 .TASWORD{ENTER}\nno-network\nmame -nothrottle\n'
                'seconds 6000\ntimeout 1800\n')

    expect = os.path.join(data_dir, 'files-expect.lua')
    with open(expect, 'w') as f:
        f.write('return {\n')
        for n in NAMES + ['PLAIN.TXT']:
            d = raw.get(n, PLAIN)
            f.write('  { name = "%s", lines = {\n' % n)
            for l in load_lines(d, n != 'PLAIN.TXT'):
                f.write('    %s,\n' % lua_str(l))
            f.write('  } },\n')
        merged = load_lines(raw['TEXT1.TXT'], True)
        merged = merged[:3] + load_lines(raw['TEXT2.TXT'], True) + merged[3:]
        f.write('  merge = {\n')
        for l in merged:
            f.write('    %s,\n' % lua_str(l))
        f.write('  },\n}\n')

    env = dict(os.environ,
               PINESY_HARNESS_RUNS=runs,
               PINESY_HARNESS_IMAGES=IMAGES,
               PINESY_HARNESS_PROBE=os.path.join(HERE, 'files.lua'),
               TW_TEST=HERE, TW_FILES=expect, TW_NAMES=' '.join(NAMES),
               TW_MAP=os.path.join(ROOT, 'build', BUILD, 'tmp/TASWORD.map'),
               SDL_VIDEODRIVER='dummy')
    subprocess.run([sys.executable, HARNESS, scn, '--keep-image'], env=env)
    run = os.path.join(runs, 'files', 'latest')
    result = open(os.path.join(run, 'result.txt')).read() if os.path.exists(os.path.join(run, 'result.txt')) else 'no result.txt\n'
    print(result, end='')
    ok = result.startswith('PASS')

    image = os.path.realpath(os.path.join(run, 'sd.img'))
    got = os.path.join(run, 'saved')
    os.makedirs(got, exist_ok=True)
    for n in NAMES + ['TEXT1.BAK']:
        dest = os.path.join(got, n)
        r = subprocess.run([HDFMONKEY, 'get', image, '/tasword/out/' + n, dest],
                           capture_output=True, text=True)
        if r.returncode or not os.path.exists(dest):
            print('FAIL %s: not on the card (%s)' % (n, r.stderr.strip()))
            ok = False
            continue
        want = raw['TEXT1.TXT' if n == 'TEXT1.BAK' else n]
        have = open(dest, 'rb').read()
        if have == want:
            print('same %s (%d bytes)' % (n, len(have)))
        else:
            ok = False
            first = next((i for i in range(min(len(have), len(want))) if have[i] != want[i]),
                         min(len(have), len(want)))
            print('FAIL %s: %d bytes, original %d; first difference at %d: %s / %s'
                  % (n, len(have), len(want), first, have[first:first + 8].hex(), want[first:first + 8].hex()))
    if os.path.realpath(image).startswith(os.path.realpath(IMAGES) + '/'):
        shutil.rmtree(os.path.dirname(image), ignore_errors=True)
        if os.path.islink(os.path.join(run, 'sd.img')):
            os.remove(os.path.join(run, 'sd.img'))
    print('PASS' if ok else 'FAIL')
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
