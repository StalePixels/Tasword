#!/usr/bin/env python3
"""Run the cases of a Tas-Spell case file with the original Tas-Spell +3 in
SkoolKit's simulator, and write what it showed for the port's test
(spell.lua).

    spellsim.py DSKDIR CASES OUT.lua

With SPELLSIM_CASES set to a regular expression, only the cases with a name
that it matches (from the start) are run and written.

DSKDIR is the disassembly build, build/dsk (run this script with its
venv's python). CASES is a file of cases (test/spellcases.txt gives the
format). The dictionary files come from the build's copy of the Tas-Spell
disk, side B, read whole with their PLUS3DOS headers (dskraw.py).

A case starts from Tasword's start-up state (simcmp.py's Original), types
its text or loads its text file with Tasword's own reader (0x7A97), packs
the window into the banks as the main menu does (0xA7A4, 0x6E36), then puts
TASSPELL.BIN at 0x9C00 and TC4.BIN at 0xF000, the user dictionary name
"USER.DCT" at 0x5F50 (0x9C37), and runs Tas-Spell's main routine 0xAB16
with the case's keys. An 'extw' case runs Tasword's check word key (EXT W,
0xB37C) instead, after its keys in the editor.

Traps replace the parts that reach the screen, the keys, the printer and
+3DOS; each is an OUT (n),A; RET written over the routine's start, and the
tracer does the routine's work with its arguments from the stack:

  0xAD93, ROM 0x0DAF  CLS
  0xDEEC  PRINT AT (the ROM's rules: column over 31 or row over 21 is the
          ROM's error, which ends the case)
  0xE3EE  one character through RST 0x10 (32 columns)
  0xE2EA, 0xDEFD  the 64-column position and character
  0xE9A7, 0xFC89  wait for a key: the screen is kept, then the case's next
          key is given; with none left the case ends
  0xAABE  the key poll of check text: none
  0xA3EE  a byte of Tasword's text, from its banks
  0xAAA8  a byte to the printer (kept)
  0xDD5C, 0xDD86, 0xDEBF, 0xDDC0  the dictionary files (file 15): open,
          close, read, set position
  0x5E88  the +3DOS gate for the user dictionary (file 5): DOS_OPEN,
          DOS_CLOSE, DOS_BYTE_READ, DOS_BYTE_WRITE, DOS_GET_POSITION,
          DOS_SET_POSITION, on a file with a PLUS3DOS header
  0xF8C8, 0xF8F2, 0xF90B, 0xF930, 0xF890, 0xFC3C  TC4's open, close, set
          position, read, length and print
  0xCC0A  Tasword's banner (EXT W): the banner's address is kept

The disc prompts that the port leaves out (0xAB31 "Please insert
dictionary disc", 0xAC66 "Please place a TASWORD disc") get a key without a
screen being kept.

A screen is 24 rows of 32 cells. A cell is either a character printed in
32 columns, written as the character then 0xFF, or a pair of 64-column
characters, left then right. A 64-column character written into a cell
that holds a 32-column character makes a pair with a space in the other
half, as the port's tilemap does.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from simcmp import parse_keys, lua_str  # noqa: E402
from prtsim import Printer  # noqa: E402
from dskraw import files as dsk_files  # noqa: E402

ROWS, COLS = 24, 32
P = {name: 0x43 + 4 * i for i, name in enumerate((
    'cls', 'at', 'putc', 'pos64', 'putc64', 'key', 'poll', 'lpt', 'fopen', 'fclose', 'fread', 'fseek',
    'gate', 'c4open', 'c4close', 'c4seek', 'c4read', 'c4len', 'c4puts', 'c4key', 'banner', 'tbyte'))}
PORT = {v: k for k, v in P.items()}

TRAPS_TS = {
    0xAD93: 'cls', 0x0DAF: 'cls', 0xDEEC: 'at', 0xE3EE: 'putc', 0xE2EA: 'pos64', 0xDEFD: 'putc64',
    0xE9A7: 'key', 0xAABE: 'poll', 0xAAA8: 'lpt', 0xDD5C: 'fopen', 0xDD86: 'fclose',
    0xDEBF: 'fread', 0xDDC0: 'fseek', 0x5E88: 'gate', 0xA3EE: 'tbyte',
}
TRAPS_TC4 = {
    0x0DAF: 'cls', 0xF8C8: 'c4open', 0xF8F2: 'c4close', 0xF90B: 'c4seek', 0xF930: 'c4read',
    0xF890: 'c4len', 0xFC3C: 'c4puts', 0xFC89: 'c4key', 0xCC0A: 'banner',
}
SKIP_WAITS = (0xAB34, 0xAC69)       # returns of the disc prompts' key waits
TC1_DIR = 'tasword-a'
# T-states from one key to the next after which the case counts as a loop
# that never ends.
RUNAWAY = 3000000000


class End(Exception):
    pass


class P3File:
    """A +3DOS file with a PLUS3DOS header: the 128-byte header and the data;
    positions count from the first data byte, as DOS_OPEN with open action 1
    gives them."""

    def __init__(self, raw):
        self.head = bytearray(raw[:128])
        self.data = bytearray(raw[128:])
        self.pos = 0

    def raw(self):
        h = bytearray(self.head)
        n = len(self.data) + 128
        h[11:15] = n.to_bytes(4, 'little')
        h[127] = sum(h[:127]) & 0xFF
        return bytes(h) + bytes(self.data)


def new_p3():
    h = bytearray(128)
    h[0:8] = b'PLUS3DOS'
    h[8], h[9], h[10] = 0x1A, 1, 0
    return P3File(bytes(h))


class Spell(Printer):
    def __init__(self, dskdir, ts_files, dict_files):
        super().__init__(dskdir + '/tasword.img')
        self.dskdir = dskdir
        self.ts_files = ts_files
        self.dfiles = dict_files            # upper-case name -> bytes (data, no header)
        self.p3 = {}                        # upper-case name -> P3File (user dictionaries)
        self.screens = []
        self.cells = [[(0x20, 0xFF)] * COLS for _ in range(ROWS)]
        self.row = self.col = 0
        self.lpt = bytearray()
        self.fh15 = None                    # (data, pos) of file 15
        self.f5 = None                      # the P3File open as file 5
        self.events = []
        self.banner = None
        self.spell_keys = []
        self.t0 = 0

    # ---- set-up --------------------------------------------------------------

    def load_text(self, name, raw):
        """Tasword's load of the +3DOS file raw (with its PLUS3DOS header):
        the header into 0x64C9 as DOS_REF_HEAD gives it, the file's bytes
        through the trap of 0x69FA, read into the text by 0x7A97, then the
        counts (0x6E36) and the window filled again (0xA753), as the
        editor does after the menu."""
        m = self.mem
        m[0x64C9:0x64D1] = raw[15:23]
        self.stream, self.pos = raw[128:], 0
        self.setup([], None)
        m[0x63F3] = 0
        self.call(0x7A97)
        self.call(0x6E36)
        self.call(0xA753)

    def enter_spell(self):
        m = self.mem
        self.call(0xA7A4)                   # FLUSHWIN
        self.call(0x6E36)                   # the counts
        self.mem.out7ffd(0x10)              # bank 0 at 0xC000
        ts = self.ts_files
        m[0xF000:0xF000 + len(ts['TC4.BIN'])] = ts['TC4.BIN']
        m[0x9C00:0x9C00 + len(ts['TASSPELL.BIN'])] = ts['TASSPELL.BIN']
        name = b'USER.DCT\xFF'
        m[0x5F50:0x5F50 + len(name)] = name
        # The port reads every word of a user dictionary and keeps no limit
        # of 25 words for add: the original's 24th-word end (0xBCCA, JP Z
        # becomes JP) goes, and its table of 26 words (0xC2A5) takes 27, as
        # many as its 27 rows hold, so a 25-word dictionary takes another.
        m[0xBCCA] = 0xC3
        for a in (0xC347, 0xC37B, 0xC467, 0xC538, 0xC65A):
            m[a] = 0x1B
        self.install(TRAPS_TS)

    def install(self, traps):
        m = self.mem
        for addr, name in traps.items():
            if addr < 0x4000:
                self.mem.roms[1][addr:addr + 3] = [0xD3, P[name], 0xC9]
            else:
                m[addr:addr + 3] = [0xD3, P[name], 0xC9]

    # ---- helpers ---------------------------------------------------------------

    def arg(self, n):
        """Argument n (0 first) of a C function at its trap: SP + 2 + 2n."""
        sp = self.r[12]
        return self.w16(sp + 2 + 2 * n)

    def ret_hl(self, v):
        r = self.r
        v &= 0xFFFF
        r[6], r[7] = v >> 8, v & 0xFF
        r[0] = (v >> 8) | (v & 0xFF)
        r[1] = (0x40 if v == 0 else 0) | (r[0] & 0x80)

    def cstr(self, a, end=0):
        out = bytearray()
        while self.mem[a] != end:
            out.append(self.mem[a])
            a += 1
        return bytes(out)

    def snapshot(self, where):
        rows = []
        for r in range(ROWS):
            rows.append(b''.join(bytes(c) for c in self.cells[r]))
        # The suggestions and their scores, 0xF264-0xF35D, as bytes.
        self.screens.append({'where': where, 'rows': rows, 'sugg': bytes(self.mem[0xF264:0xF35E]),
                             'chords': []})

    def put32(self, c):
        if c == 0x0D:
            self.col = 0
            self.row += 1
            return
        if c == 0x08:
            if self.col:
                self.col -= 1
            elif self.row:
                self.row -= 1
                self.col = 31
            return
        if c < 0x20:
            raise SystemExit('spellsim: control code %02X printed' % c)
        if self.col == 32:
            self.col = 0
            self.row += 1
        if self.row > 21:
            self.events.append('scroll')
            raise End('scroll')
        self.cells[self.row][self.col] = (c, 0xFF)
        self.col += 1

    def put64(self, c):
        m = self.mem
        row, col = m[0xDF7F], m[0xDF80]
        if row < ROWS:
            cell = self.cells[row][col >> 1]
            a, b = (0x20, 0x20) if cell[1] == 0xFF else cell
            self.cells[row][col >> 1] = (c, b) if not col & 1 else (a, c)
        if col + 1 < 0x40:
            m[0xDF80] = col + 1

    # ---- files -------------------------------------------------------------------

    def open15(self, name):
        data = self.dfiles.get(name.upper())
        if data is None:
            return False
        self.fh15 = [data, 0]
        return True

    def gate(self, r):
        """A +3DOS call through the gate: CALL 0x5E88, DEFW routine."""
        sp = r[12]
        ret = self.w16(sp)
        fn = self.w16(ret)
        m = self.mem
        m[sp], m[sp + 1] = (ret + 2) & 0xFF, (ret + 2) >> 8
        b = r[2]
        ok, err = True, 0
        if b != 5:
            raise SystemExit('spellsim: +3DOS %04X on file %d' % (fn, b))
        if fn == 0x0106:                    # DOS_OPEN
            hl = r[6] * 256 + r[7]
            name = self.cstr(hl, 0xFF).decode('latin-1').upper()
            if self.f5 is not None:
                ok, err = False, 30         # file number in use (access denied)
            elif name in self.p3:
                self.f5 = self.p3[name]
                self.f5.pos = 0
            elif r[4] == 1:                 # create action: a new file with a header
                self.p3[name] = self.f5 = new_p3()
            else:
                ok, err = False, 23         # file not found
        elif self.f5 is None:
            ok, err = False, 29             # file number not open
        elif fn == 0x0109:                  # DOS_CLOSE
            self.f5 = None
        elif fn == 0x0118:                  # DOS_BYTE_READ
            f = self.f5
            if f.pos < len(f.data):
                r[3] = f.data[f.pos]
                f.pos += 1
                r[1] = (r[1] | 1) & ~0x40
                if r[3] == 0x1A:
                    r[1] |= 0x40            # soft EOF
            else:
                ok, err = False, 25
        elif fn == 0x011B:                  # DOS_BYTE_WRITE
            f = self.f5
            while len(f.data) < f.pos:
                f.data.append(0)
            if f.pos < len(f.data):
                f.data[f.pos] = r[3]
            else:
                f.data.append(r[3])
            f.pos += 1
        elif fn == 0x0133:                  # DOS_GET_POSITION
            p = self.f5.pos
            r[4], r[5], r[6], r[7] = 0, (p >> 16) & 0xFF, (p >> 8) & 0xFF, p & 0xFF
        elif fn == 0x0136:                  # DOS_SET_POSITION
            self.f5.pos = (r[5] << 16) | (r[6] << 8) | r[7]
        else:
            raise SystemExit('spellsim: +3DOS %04X' % fn)
        if ok:
            if fn != 0x0118:
                r[1] = (r[1] | 1) & ~0x40
            return
        r[0] = err
        r[1] &= ~1
        if err not in (23, 25):
            # The gate shows the +3DOS message and waits for a key.
            self.events.append('doserror %d' % err)
            self.wait('doserror %d' % err)

    def seek_args(self):
        """The position of fseek (0xDDC0, 0xF90B): PUSH BC, then the file
        number at SP + 4 and the position's bytes at SP + 6 to SP + 8, each
        plus the carry flag (ADC HL,SP)."""
        r = self.r
        c = r[1] & 1
        base = r[12] - 2
        b = self.mem[base + 4 + c]
        top = base + 8 + c
        e, h, l = self.mem[top], self.mem[top - 1], self.mem[top - 2]
        return b, (e << 16) | (h << 8) | l

    # ---- keys ---------------------------------------------------------------------

    def wait(self, where):
        ret = self.w16(self.r[12])
        self.t0 = self.r[25]
        if ret in SKIP_WAITS:
            return 0x0D
        self.snapshot(where)
        while self.spell_keys:
            chord = self.spell_keys.pop(0)
            self.screens[-1]['chords'].append(chord)
            self.keys = [chord]
            code = self.next_code()
            if code is not None:
                return code
        raise End('keys')

    # ---- the traps -------------------------------------------------------------------

    def write_port(self, registers, port, value, offset=0):
        name = PORT.get(port & 0xFF)
        if name is None:
            return super().write_port(registers, port, value, offset)
        r, m = registers, self.mem
        if r[25] - self.t0 > RUNAWAY:
            # The original does not come back to a key: it is in a loop.
            self.events.append('runaway')
            self.snapshot('runaway')
            raise End('runaway')
        if name == 'cls':
            self.cells = [[(0x20, 0xFF)] * COLS for _ in range(ROWS)]
            self.row = self.col = 0
        elif name == 'at':
            row, col = (self.arg(0) - 1) & 0xFF, self.arg(1) & 0xFF
            if col > 31 or row > 21:
                self.events.append('rom error B at %d,%d' % (row, col))
                self.snapshot('rom error')
                raise End('rom error')
            self.row, self.col = row, col
            self.ret_hl(0)
        elif name == 'putc':
            c = self.arg(0) & 0xFF
            self.put32(0x0D if c == 0x0A else c)
            self.ret_hl(0)
        elif name == 'pos64':
            m[0xDF80] = self.arg(0) & 0xFF
            m[0xDF7F] = self.arg(1) & 0xFF
            self.ret_hl(0)
        elif name == 'putc64':
            self.put64(self.arg(0) & 0xFF)
            self.ret_hl(0)
        elif name in ('key', 'c4key'):
            code = self.wait('key')
            self.ret_hl(code)
        elif name == 'poll':
            r[6] = r[7] = 0
        elif name == 'lpt':
            self.lpt.append(self.arg(0) & 0xFF)
            self.ret_hl(0)
        elif name in ('fopen', 'c4open'):
            name_ = self.cstr(self.arg(0)).decode('latin-1')
            self.ret_hl(15 if self.open15(name_) else 0xFFFF)
            if name == 'c4open' and self.fh15 is None and name_.upper() in self.p3:
                self.fh15 = [bytes(self.p3[name_.upper()].data), 0]
                self.ret_hl(15)
        elif name in ('fclose', 'c4close'):
            ok = (self.arg(0) & 0xFF) == 15 and self.fh15 is not None
            self.fh15 = None
            self.ret_hl(0 if ok else 0xFFFF)
        elif name in ('fread', 'c4read'):
            fh, buf, n = self.arg(0) & 0xFF, self.arg(1), self.arg(2)
            if fh != 15 or self.fh15 is None:
                self.ret_hl(0xFFFF)
                return
            data, pos = self.fh15
            k = max(0, min(n, len(data) - pos))
            for i in range(k):
                m[(buf + i) & 0xFFFF] = data[pos + i]
            self.fh15[1] = pos + k
            self.ret_hl(k if k else 0xFFFF)
        elif name in ('fseek', 'c4seek'):
            fh, pos = self.seek_args()
            if fh == 15 and self.fh15 is not None:
                self.fh15[1] = pos
                self.ret_hl(0)
            else:
                self.ret_hl(0xFFFF)
        elif name == 'c4len':
            buf = self.arg(1)
            n = len(self.fh15[0]) if self.fh15 else 0
            m[buf], m[buf + 1], m[buf + 2], m[buf + 3] = n & 0xFF, (n >> 8) & 0xFF, (n >> 16) & 0xFF, 0
            r[1] |= 1
        elif name == 'c4puts':
            s = self.cstr(self.arg(0))
            for c in s:
                self.put32(c)
            self.put32(0x0D)
            self.ret_hl(0)
        elif name == 'gate':
            self.gate(r)
        elif name == 'tbyte':
            self.ret_hl(self.text_byte(self.arg(0)))
        elif name == 'banner':
            hl = r[6] * 256 + r[7]
            self.banner = 'found' if hl == 0xCCBE else 'not found' if hl == 0xCCD7 else '%04X' % hl
            r[1] |= 1

    # ---- running ---------------------------------------------------------------------

    def run_spell(self, keys):
        self.t0 = self.r[25]
        self.spell_keys = list(keys)
        self.enter_spell()
        try:
            self.call(0xAB16)
            self.snapshot('exit')
        except End:
            pass

    def run_extw(self, keys):
        """EXT W in the editor after the case's keys (TC4 loaded: 0x5C38 bit
        6), with a key for each prompt TC4 shows."""
        m = self.mem
        tc4 = self.ts_files['TC4.BIN']
        m[0xF000:0xF000 + len(tc4)] = tc4
        self.install(TRAPS_TC4)
        self.t0 = self.r[25]
        m[0x5C38] |= 0x40
        self.spell_keys = list(keys)
        try:
            self.call(0xB37C)
        except End:
            pass


def read_cases(path):
    """Cases: 'case NAME'; 'text TEXT' (typed into the editor first,
    joined); 'file NAME' (a text file of the Tasword disk, side A, loaded
    first); 'user NAME FILE' (a user dictionary on the disc: FILE is 'disk'
    for USER.DCT from the Tas-Spell disk, 'empty' for a new empty one, or
    words separated by commas); 'nodict NAME' (DICTION.ARY, DICTION.INX or
    a user dictionary left off the disc); 'keys TEXT' (joined: Tas-Spell's keys from its menu
    on, or for an extw case the keys for TC4's prompts); 'extw TEXT'
    (joined: keys in the editor, then EXT W)."""
    cases, cur = [], None
    for raw in open(path):
        line = raw.rstrip('\n')
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        word, _, rest = line.partition(' ')
        if word == 'case':
            cur = {'name': rest.strip(), 'text': '', 'file': None, 'user': {}, 'nodict': [],
                   'keys': '', 'extw': None}
            cases.append(cur)
        elif word == 'text':
            cur['text'] += rest
        elif word == 'file':
            cur['file'] = rest.strip()
        elif word == 'user':
            n, _, what = rest.strip().partition(' ')
            cur['user'][n.upper()] = what.strip()
        elif word == 'nodict':
            cur['nodict'].append(rest.strip().upper())
        elif word == 'keys':
            cur['keys'] += rest
        elif word == 'extw':
            cur['extw'] = (cur['extw'] or '') + rest
        else:
            raise SystemExit('spellsim: %s: cannot read %r' % (path, line))
    return cases


def user_file(what, disk_user):
    """A user dictionary file with its PLUS3DOS header."""
    if what == 'disk':
        return disk_user
    f = new_p3()
    if what != 'empty':
        for w in what.split(','):
            f.data += w.strip().encode() + b'\0'
    return f.raw()


def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    dskdir, casefile, out = sys.argv[1:]
    only = os.environ.get('SPELLSIM_CASES')
    side_b = dsk_files(os.path.join(dskdir, 'disks/tasspell/TasSpell Plus 3 - Side B.dsk'))
    side_a = dsk_files(os.path.join(dskdir, 'disks/tasword/TasWord Plus Three - Side A.dsk'))
    ts_files = {n: open(os.path.join(dskdir, 'tasspell-a', n + '.bin'), 'rb').read()
                for n in ('TASSPELL.BIN', 'TC4.BIN')}
    dict_all = {'DICTION.ARY': side_b['DICTION.ARY'],
                'DICTION.INX': side_b['DICTION.INX'][128:128 + 2916]}
    with open(out, 'w') as f:
        f.write('-- Generated by test/spellsim.py: the cases of %s and what the\n'
                '-- original Tas-Spell +3 showed in the simulator.\nreturn {\n' % casefile)
        for case in read_cases(casefile):
            if only and not re.match(only, case['name']):
                continue
            dfiles = {k: v for k, v in dict_all.items() if k not in case['nodict']}
            orig = Spell(dskdir, ts_files, dfiles)
            users = dict({'USER.DCT': 'disk'}, **case['user'])
            for n, what in users.items():
                if what != 'none' and n not in case['nodict']:
                    orig.p3[n] = P3File(user_file(what, side_b['USER.DCT']))
            before = {n: p.raw() for n, p in orig.p3.items()}
            if case['text']:
                orig.press(parse_keys(case['text']))
            if case['file']:
                orig.load_text(case['file'], side_a[case['file']])
            if case['extw'] is not None:
                orig.press(parse_keys(case['extw']))
                orig.run_extw(parse_keys(case['keys']))
            else:
                orig.run_spell(parse_keys(case['keys']))
            sys.stdout.flush()
            print('%-24s %3d screens%s%s' % (case['name'], len(orig.screens),
                                             (' banner ' + orig.banner) if orig.banner else '',
                                             (' ' + ', '.join(orig.events)) if orig.events else ''))
            f.write('  { name = %s,\n' % lua_str(case['name'].encode()))
            f.write('    text = %s,\n' % lua_str(case['text'].encode()))
            f.write('    file = %s,\n' % (lua_str(case['file'].encode()) if case['file'] else 'nil'))
            f.write('    nodict = {%s},\n' % ', '.join(lua_str(n.encode()) for n in case['nodict']))
            f.write('    extw = %s,\n' % (lua_str(case['extw'].encode()) if case['extw'] is not None else 'nil'))
            f.write('    banner = %s,\n' % (lua_str(orig.banner.encode()) if orig.banner else 'nil'))
            f.write('    extkeys = %s,\n' % (
                '{' + ', '.join('{' + ', '.join('"%s"' % k for k in c) + '}' for c in parse_keys(case['extw'])) + '}'
                if case['extw'] is not None else 'nil'))
            f.write('    events = {%s},\n' % ', '.join(lua_str(e.encode()) for e in orig.events))
            f.write('    lpt = %s,\n' % lua_str(bytes(orig.lpt)))
            f.write('    users = {\n')
            for n in users:
                if (users[n] == 'none' or n in case['nodict']) and n not in orig.p3:
                    continue
                f.write('      { name = %s, before = %s, after = %s },\n'
                        % (lua_str(n.encode()), lua_str(before[n]) if n in before else 'nil',
                           lua_str(orig.p3[n].raw()) if n in orig.p3 else 'nil'))
            for n in orig.p3:
                if n not in users:
                    f.write('      { name = %s, before = nil, after = %s },\n'
                            % (lua_str(n.encode()), lua_str(orig.p3[n].raw())))
            f.write('    },\n    screens = {\n')
            for sc in orig.screens:
                f.write('      { where = %s,\n' % lua_str(sc['where'].encode()))
                f.write('        rows = {\n')
                for row in sc['rows']:
                    f.write('          %s,\n' % lua_str(row))
                f.write('        },\n')
                f.write('        sugg = %s,\n' % lua_str(sc['sugg']))
                f.write('        chords = {%s} },\n' % ', '.join(
                    '{' + ', '.join('"%s"' % k for k in c) + '}' for c in sc['chords']))
            f.write('    } },\n')
        f.write('}\n')


if __name__ == '__main__':
    main()
