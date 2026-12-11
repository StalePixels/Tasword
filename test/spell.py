#!/usr/bin/env python3
"""The Tas-Spell test: the port against the original, case by case.

    test/spell.py [CASES]

Runs the cases of CASES (default test/spellcases.txt) with the original in
SkoolKit's simulator (spellsim.py, with the disassembly build's venv), then
in Pinesy (spell.lua, run.py with a kept image). The dictionary is in
TASWORD itself (the build appends it). USER.DCT comes whole from the
disassembly build's copy of the Tas-Spell disk, side B, and the text files
from the Tasword disk, side A (dskraw.py); they go on the SD card clone in
/tasword/, the folder TASWORD starts in, where it keeps user dictionaries.
Each user dictionary a case names goes there too. The capture printer
driver (test/twcap, make -C test/twcap) is installed for check text's
printer output.

After the run this script copies each user dictionary off the image with
hdfmonkey and compares it with the file the original left: the data after
the PLUS3DOS header, and the file length in the header. When a case makes
NEW.DCT, C:/SYS/TASWORD.CFG must hold its path, C:/TASWORD/NEW.DCT.
With SPELLSIM_CASES set to a regular expression, only the matching cases
run. The run folder is under $TW_RUNS like test/run.sh's; the image is
deleted at the end.
"""
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
# The build type under test: TW_BUILD, debug unless set.
BUILD = os.environ.get('TW_BUILD', 'debug')
sys.path.insert(0, HERE)
from dskraw import files as dsk_files  # noqa: E402
from sdk import pathname_max  # noqa: E402

# pinesy-harness, pinesy-images and bin/hdfmonkey are in the folder that holds
# this repo.
ZX = os.path.dirname(ROOT)
HARNESS = os.path.join(ZX, 'pinesy-harness/run.py')
IMAGES = os.path.join(ZX, 'pinesy-images/tasword')
HDFMONKEY = os.path.join(ZX, 'bin/hdfmonkey')
DSK = os.path.join(ROOT, 'build/dsk/disks')


def lua_files(path):
    """The user dictionaries of the expected file: name, before, after."""
    src = open(path, encoding='latin-1').read()
    out = []
    for m in re.finditer(r'\{ name = "([^"]*)", before = (nil|"(?:[^"\\]|\\.)*"), '
                         r'after = (nil|"(?:[^"\\]|\\.)*") \}', src):
        def unlua(s):
            if s == 'nil':
                return None
            s = s[1:-1]
            b, i = bytearray(), 0
            while i < len(s):
                if s[i] == '\\':
                    if s[i + 1].isdigit():
                        b.append(int(s[i + 1:i + 4]))
                        i += 4
                    else:
                        b.append(ord(s[i + 1]))
                        i += 2
                else:
                    b.append(ord(s[i]))
                    i += 1
            return bytes(b)
        out.append((m.group(1), unlua(m.group(2)), unlua(m.group(3))))
    return out


def main():
    cases = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'spellcases.txt')
    runs = os.environ.get('TW_RUNS', os.path.join(ROOT, 'build', 'runs'))
    data = os.path.join(runs, 'spell-data')
    shutil.rmtree(data, ignore_errors=True)
    os.makedirs(data)
    expect = os.path.join(data, 'spell-expect.lua')
    r = subprocess.run([os.path.join(ROOT, 'build/dsk/venv/bin/python'), '-I',
                        os.path.join(HERE, 'spellsim.py'), os.path.join(ROOT, 'build/dsk'), cases, expect])
    if r.returncode:
        sys.exit(r.returncode)

    side_b = dsk_files(os.path.join(DSK, 'tasspell/TasSpell Plus 3 - Side B.dsk'))
    side_a = dsk_files(os.path.join(DSK, 'tasword/TasWord Plus Three - Side A.dsk'))
    users = {}
    for name, before, after in lua_files(expect):
        if before is not None:
            users.setdefault(name, (before, after))
        elif name not in users:
            users[name] = (None, after)
        else:
            users[name] = (users[name][0], after)
    put = {'USER.DCT': side_b['USER.DCT'], 'TUTOR.TXT': side_a['TUTOR.TXT']}
    for name, (before, _) in users.items():
        if before is not None:
            put[name] = before
    scn = os.path.join(data, 'spell.scn')
    with open(scn, 'w') as f:
        f.write('put %s/build/%s/TASWORD /dot/TASWORD\n' % (ROOT, BUILD))
        f.write('put %s/build/twcap/TWCAP.DRV /tasword/TWCAP.DRV\n' % ROOT)
        for name, b in put.items():
            open(os.path.join(data, name), 'wb').write(b)
            f.write('put %s/%s /tasword/%s\n' % (data, name, name))
        # Started from /tasword, so the user dictionaries are there.
        f.write('autostart .install /tasword/TWCAP.DRV\nautostart CD "/tasword"\n'
                'autostart REM end\nkey 9 l\nkey 11 .TASWORD{ENTER}\n'
                'no-network\nmame -nothrottle\nseconds 6000\ntimeout 3000\n')

    env = dict(os.environ,
               PINESY_HARNESS_RUNS=runs,
               PINESY_HARNESS_IMAGES=IMAGES,
               PINESY_HARNESS_PROBE=os.path.join(HERE, 'spell.lua'),
               TW_TEST=HERE, TW_SPELL=expect,
               TW_MAP=os.path.join(ROOT, 'build', BUILD, 'tmp/TASWORD.map'),
               SDL_VIDEODRIVER='dummy')
    subprocess.run([sys.executable, HARNESS, scn, '--keep-image'], env=env)
    run = os.path.join(runs, 'spell', 'latest')
    res = os.path.join(run, 'result.txt')
    result = open(res).read() if os.path.exists(res) else 'no result.txt\n'
    print(result, end='')
    ok = result.startswith('PASS')

    image = os.path.realpath(os.path.join(run, 'sd.img'))
    got = os.path.join(run, 'user')
    os.makedirs(got, exist_ok=True)
    for name, (before, after) in sorted(users.items()):
        if after is None or after == before:
            continue
        dest = os.path.join(got, name)
        r = subprocess.run([HDFMONKEY, 'get', image, '/tasword/' + name, dest], capture_output=True, text=True)
        if r.returncode or not os.path.exists(dest):
            print('FAIL %s: not on the card (%s)' % (name, r.stderr.strip()))
            ok = False
            continue
        have = open(dest, 'rb').read()
        hlen = int.from_bytes(have[11:15], 'little') if have[:8] == b'PLUS3DOS' else None
        if have[128:] == after[128:] and hlen == len(have):
            print('same %s: %d bytes of data, header length %d' % (name, len(have) - 128, hlen))
        else:
            ok = False
            print('FAIL %s: port %r (header length %r), original %r' % (name, have[128:], hlen, after[128:]))
    if 'NEW.DCT' in users:
        dest = os.path.join(got, 'TASWORD.CFG')
        subprocess.run([HDFMONKEY, 'get', image, '/sys/TASWORD.CFG', dest], capture_output=True)
        cfg = open(dest, 'rb').read() if os.path.exists(dest) else b''
        want = b'TWSE2' + b'C:/TASWORD/NEW.DCT'.ljust(pathname_max(), b'\0')
        if cfg == want:
            print('same TASWORD.CFG: the path of NEW.DCT alone')
        else:
            ok = False
            print('FAIL TASWORD.CFG: %r' % cfg[:40])
    if os.path.realpath(image).startswith(os.path.realpath(IMAGES) + '/'):
        shutil.rmtree(os.path.dirname(image), ignore_errors=True)
        if os.path.islink(os.path.join(run, 'sd.img')):
            os.remove(os.path.join(run, 'sd.img'))
    print('PASS' if ok else 'FAIL')
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
