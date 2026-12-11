#!/usr/bin/env python3
"""The real-use test: a text larger than 64K, files in deep folders with
long names and paths at the length limit, a user dictionary of many
words (USER.DCT, the one Tas-Spell starts with), and the two Tas-Spell
searches that hung.

    test/real.py

Writes the files to put on the SD card clone and the values real.lua
checks (TW_REAL), runs real.lua in Pinesy (run.py, kept image), then copies
the files the program saved off the image with hdfmonkey and checks them.
The run folder is under $TW_RUNS like test/run.sh's; the image is deleted
at the end.

The paths at the limit are LIMIT characters: the SDK's __ESX_PATHNAME_MAX,
the bytes of a path with its 0 (test/sdk.py), less one. A long name is also
loaded by its name alone from inside its folder.
"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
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
DSKB = os.path.join(ROOT, 'build/dsk/disks/tasspell/TasSpell Plus 3 - Side B.dsk')

# The big text: 12000 lines, more than 64K, headerless.
BIG_LINES = ['Line %05d quick fox.' % (i + 1) for i in range(12000)]

# The deep folder; a file in it makes an absolute path of LIMIT characters.
LIMIT = pathname_max() - 1
DEEP = '/tasword/deep/' + '/'.join(('Folder_%d_' % i + 'abcdefghij' * 6)[:52] for i in range(3))
# The folders of the files at the limit: NextZXOS makes them (MKDIR in the
# autoexec), and Tasword saves the files in them.
LIMDIR_PARTS = ['/tasword/lim'] + [('Level_%d_' % i + 'abcdefghij' * 6)[:52] for i in range(3)]
LIMDIRS = ['/'.join(LIMDIR_PARTS[:i + 1]) for i in range(len(LIMDIR_PARTS))]
LIMDIR = LIMDIRS[-1]
NAMELIM = ('Text_at_the_limit_' + 'k' * LIMIT)[:LIMIT - len(LIMDIR) - 1 - 4] + '.txt'
NAMELIM_NEW = ('Saved_at_the_limit_' + 'm' * LIMIT)[:LIMIT - len(LIMDIR) - 1 - 4] + '.txt'
NAMELIM_REN = ('Renamed_at_the_limit_' + 'n' * LIMIT)[:LIMIT - len(LIMDIR) - 1 - 4] + '.txt'
# A long name in the deep folder, its full path past LIMIT: loaded from
# inside the folder.
REL_LONG = ('A_long_name_reached_from_inside_its_folder_' + 'q' * 120)[:120] + '.txt'
LIST1 = ('Print_list_entry_one_' + 'r' * 40)[:50] + '.txt'
LIST2 = ('Print_list_entry_two_' + 's' * 40)[:50] + '.txt'
MDATA = ('Data_merge_file_with_a_long_name_' + 't' * 40)[:60] + '.dat'
# A user dictionary whose full path is at the limit, named in its folder.
UDICT = ('User_dict_' + 'u' * LIMIT)[:LIMIT - len(LIMDIR) - 1 - 4] + '.dct'

# The user dictionary of many words: letters only, in order.
LETTERS = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'
MANY = ['QX' + LETTERS[i // 26 % 26] + LETTERS[i % 26] + 'W' for i in range(300)]


def text_file(lines):
    return b''.join(l.encode() + b'\r\n' for l in lines) + b'\x1a'


def lua_str(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def user_dict(words, header):
    """A user dictionary as Tas-Spell writes it: the words, each ending with
    0, then an empty word, then 0x1A, after a PLUS3DOS header (from the
    disk's USER.DCT, with the file length changed)."""
    data = b''.join(w.encode() + b'\0' for w in words) + b'\0\x1a\0'
    h = bytearray(header[:128])
    h[11:15] = (128 + len(data)).to_bytes(4, 'little')
    h[127] = sum(h[:127]) & 0xFF
    return bytes(h) + data


def main():
    runs = os.environ.get('TW_RUNS', os.path.join(ROOT, 'build', 'runs'))
    data = os.path.join(runs, 'real-data')
    shutil.rmtree(data, ignore_errors=True)
    os.makedirs(data)
    user_hdr = dsk_files(DSKB)['USER.DCT']

    files = {
        '/tasword/big/BIG.TXT': text_file(BIG_LINES),
        DEEP + '/' + REL_LONG: text_file(['Found from inside its folder.']),
        DEEP + '/' + LIST1: text_file(['First file of the print list.']),
        DEEP + '/' + LIST2: text_file(['Second file of the print list.']),
        DEEP + '/' + MDATA: b'&NAlice\r\n\r\n&NBob\r\n\x1a',
        '/tasword/USER.DCT': user_dict(MANY, user_hdr),
    }
    scn = os.path.join(data, 'real.scn')
    with open(scn, 'w') as f:
        f.write('put %s/build/%s/TASWORD /dot/TASWORD\n' % (ROOT, BUILD))
        f.write('put %s/build/twcap/TWCAP.DRV /tasword/TWCAP.DRV\n' % ROOT)
        for i, (remote, b) in enumerate(files.items()):
            local = os.path.join(data, 'f%d' % i)
            open(local, 'wb').write(b)
            f.write('put %s %s\n' % (local, remote))
        for d in LIMDIRS:
            f.write('autostart MKDIR "%s"\n' % d)
        f.write('autostart .install /tasword/TWCAP.DRV\nautostart CD "/tasword"\n'
                'autostart REM end\n'
                # The autoexec runs longer here: the menu comes later.
                'key 25 l\nkey 27 .TASWORD{ENTER}\n'
                'no-network\nmame -nothrottle\nseconds 20000\ntimeout 3000\n')

    words = sum(len(l.split()) for l in BIG_LINES)
    chars = sum(len(l) + 1 for l in BIG_LINES)
    expect = os.path.join(data, 'real-expect.lua')
    with open(expect, 'w') as f:
        f.write('return {\n')
        f.write('  big_lines = %d, big_chars = %d, big_words = %d,\n' % (len(BIG_LINES), chars, words))
        f.write('  big_last = %s,\n' % lua_str(BIG_LINES[-1]))
        f.write('  line_11000 = %s,\n' % lua_str(BIG_LINES[10999]))
        f.write('  limit = %d,\n' % LIMIT)
        for k in ('DEEP', 'LIMDIR', 'NAMELIM', 'NAMELIM_NEW', 'NAMELIM_REN', 'REL_LONG', 'LIST1', 'LIST2', 'MDATA', 'UDICT'):
            f.write('  %s = %s,\n' % (k.lower(), lua_str(globals()[k])))
        f.write('  many_last = %s,\n' % lua_str(MANY[-1]))
        f.write('}\n')

    env = dict(os.environ,
               PINESY_HARNESS_RUNS=runs,
               PINESY_HARNESS_IMAGES=IMAGES,
               PINESY_HARNESS_PROBE=os.path.join(HERE, 'real.lua'),
               TW_TEST=HERE, TW_REAL=expect,
               TW_MAP=os.path.join(ROOT, 'build', BUILD, 'tmp/TASWORD.map'),
               SDL_VIDEODRIVER='dummy')
    subprocess.run([sys.executable, HARNESS, scn, '--keep-image'], env=env)
    run = os.path.join(runs, 'real', 'latest')
    res = os.path.join(run, 'result.txt')
    result = open(res).read() if os.path.exists(res) else 'no result.txt\n'
    print(result, end='')
    ok = result.startswith('PASS')

    image = os.path.realpath(os.path.join(run, 'sd.img'))
    got = os.path.join(run, 'saved')
    os.makedirs(got, exist_ok=True)

    def get(remote, name):
        dest = os.path.join(got, name)
        r = subprocess.run([HDFMONKEY, 'get', image, remote, dest], capture_output=True, text=True)
        if r.returncode or not os.path.exists(dest):
            return None
        return open(dest, 'rb').read()

    def check(what, good, detail=''):
        nonlocal ok
        print('%s %s%s' % ('ok  ' if good else 'FAIL', what, (' (%s)' % detail) if detail and not good else ''))
        ok = ok and good

    # The big text saved: the lines and the one typed at the end, the
    # PLUS3DOS header with the length over 16 bits written as 0xFFFF.
    out = get('/tasword/big/OUT.TXT', 'OUT.TXT')
    want = text_file(BIG_LINES + ['THE END'])
    check('big text saved', out is not None and out[128:] == want,
          'missing' if out is None else '%d bytes, want %d' % (len(out) - 128, len(want)))
    if out:
        check('big text: header length 0xFFFF', out[16:18] == b'\xff\xff', out[15:23].hex())
        check('big text: header lines', int.from_bytes(out[18:20], 'little') == len(BIG_LINES) + 1,
              str(int.from_bytes(out[18:20], 'little')))
    # The text saved at a path at the limit, renamed at that length; the
    # first name is gone.
    check('saved at the limit, renamed', get(LIMDIR + '/' + NAMELIM_REN, 'ren.txt') is not None)
    check('the name before the rename is gone', get(LIMDIR + '/' + NAMELIM_NEW, 'new.txt') is None)
    # Block save from inside the folder.
    blk = get(DEEP + '/' + REL_LONG.replace('.txt', '.blk'), 'blk.txt')
    check('block saved by a long name', blk is not None and blk[128:] == text_file(['Found from inside its folder.']),
          repr(blk[128:] if blk else None))
    # The user dictionary made at a long name, with a word added.
    lim = get(LIMDIR + '/' + NAMELIM, 'lim.txt')
    check('saved by Tasword at the limit', lim is not None)
    ud = get(LIMDIR + '/' + UDICT, 'udict.dct')
    check('user dictionary at a path at the limit', ud is not None and ud[128:].startswith(b'LONGPATH\0'),
          repr(ud[128:] if ud else None))
    cfg = get('/sys/TASWORD.CFG', 'TASWORD.CFG')
    # The path is the folder as NextZXOS gives it (by its short names), then
    # the name typed.
    upath = cfg[5:].split(b'\0')[0] if cfg else b''
    check('settings file: the user dictionary path',
          upath.startswith(b'C:/TASWORD/LIM/') and upath.endswith(b'/' + UDICT.upper().encode()),
          repr(upath))
    # The user dictionary of many words: one added in its place, one deleted,
    # the list ending as Tas-Spell ends it.
    many = get('/tasword/USER.DCT', 'USER.DCT')
    words = sorted(set(MANY + ['QXMMMW']) - {'QXAKW'})
    want = b''.join(w.encode() + b'\0' for w in words) + b'\0\x1a'
    check('user dictionary of %d words: add and delete' % len(words), many is not None and many[128:].startswith(want),
          repr(many[128:128 + 40] if many else None))

    if os.path.realpath(image).startswith(os.path.realpath(IMAGES) + '/'):
        shutil.rmtree(os.path.dirname(image), ignore_errors=True)
        if os.path.islink(os.path.join(run, 'sd.img')):
            os.remove(os.path.join(run, 'sd.img'))
    print('PASS' if ok else 'FAIL')
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
