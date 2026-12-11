#!/usr/bin/env python3
"""Run the original Tasword +3 editor on test cases in SkoolKit's simulator,
and write the cases with its results for the port's test (fmt.lua).

    simcmp.py DSKDIR CASES OUT.lua

With SIMCMP_CASES set to a regular expression, only the cases with a name
that it matches (from the start) are run and written.

DSKDIR is the disassembly build, build/dsk (tasword.img and the
SkoolKit install in its venv; run this script with that venv's python).
CASES is a file of cases (test/cases.txt gives the format). OUT.lua gets,
for each case, the keys as chords on the Spectrum key matrix and what the
original ended with: every text line, the cursor's line and column.

The original runs in a 128K memory (ROM 1 is the 48K BASIC ROM, for ALPHA
and NUMERIC), with its banks 1, 3, 4 and 6 paged through port 0x7FFD as on
the +3. Each case starts from the start-up state (0xB320: margins, tabs, a
cleared text; the help area on, 0xA9D3; the window filled, 0xA753). Each
key runs the main loop's part for one key, from 0xC87E to the wait at
0xC85E, with the code the ROM's keyboard routine gives for it in the
current MODE (EXTEND and GRAPH as the interrupt handler toggles them). The
key reader 0x68CA is trapped, so a command that waits for a key gets the
case's next key. The interrupt entry 0x9797, which the screen scroll
routines jump to on their way out, is replaced by EI and RETI. CLS
(0x6980), the character print (0x7D7C) and RST 0x10 return at once, so the
prompt screens of find and replace print nothing.
"""
import os
import re
import sys

from skoolkit import ROM48, read_bin_file
from skoolkit.pagingtracer import SliceableMemory as Memory
from skoolkit.simulator import Simulator

ROM = read_bin_file(ROM48)
LETTERS = 'abcdefghijklmnopqrstuvwxyz'
# Shift-free characters typed with SYMBOL SHIFT, and the key for each.
SYM_KEY = {
    '+': 'k', '"': 'p', '=': 'l', ',': 'n', '.': 'm', ':': 'z', ';': 'o',
    '-': 'j', '_': '0', '?': 'c', '/': 'v', '*': 'b', '<': 'r', '>': 't',
    '!': '1', '@': '2', '#': '3', '$': '4', '%': '5', '&': '6', "'": '7',
    '(': '8', ')': '9', '^': 'h',
}
DIGIT_SYM = {'1': '!', '2': '@', '3': '#', '4': '$', '5': '%', '6': '&',
             '7': "'", '8': '(', '9': ')', '0': '_'}
NAMED = {
    'ENTER': ('ENTER',), 'DELETE': ('CAPS', '0'), 'EDIT': ('CAPS', '1'),
    'TRUEVIDEO': ('CAPS', '3'), 'INVVIDEO': ('CAPS', '4'), 'GRAPH': ('CAPS', '9'),
    'LEFT': ('CAPS', '5'), 'DOWN': ('CAPS', '6'), 'UP': ('CAPS', '7'), 'RIGHT': ('CAPS', '8'),
    'SPACE': ('SPACE',), 'EXTEND': ('CAPS', 'SYM'),
}

MODE, FLAGS2 = 0x5C41, 0x5C6A
STACK = 0x62C0
TRACE = False
TRAP_KEY = 0x68CA
WAIT = 0xC85E


def decode(chord, mode, caps_lock):
    """The code ROM 3's KEYBOARD (K-DECODE) gives for a chord, or None."""
    keys = set(chord)
    caps, sym = 'CAPS' in keys, 'SYM' in keys
    main = [k for k in keys if k not in ('CAPS', 'SYM')]
    if not main:
        return 0x0E if caps and sym else None
    k = main[0]
    if k == 'ENTER':
        return 0x0D
    if k == 'SPACE':
        return 0x20
    if k in LETTERS:
        i = LETTERS.index(k)
        if mode == 1:
            return ROM[0x0246 + i] if caps or sym else ROM[0x022C + i]
        if mode >= 2:
            return ord(k.upper()) + 0x4F
        if sym:
            return ROM[0x026A + i]
        return ord(k.upper()) if caps or caps_lock else ord(k)
    d = int(k)
    if mode == 1:
        if sym:
            return ROM[0x0284 + d]
        if k in '89':
            return (d - 6) - (2 if caps else 0)
        return 0x10 + d + (8 if caps else 0)
    if mode >= 2:
        if k in '09':
            return ROM[0x0260 + d]
        code = 0x80 + (d & 7)
        return code ^ 0x0F if caps or sym else code
    if sym:
        return ord(DIGIT_SYM[k])
    if caps:
        return ROM[0x0260 + d]
    return ord(k)


def parse_keys(text):
    """Key text to chords: characters, {NAME}, {NAME*n} (n times), {EXT x}
    (EXTEND then the chord for x), {SYM x} (SYMBOL SHIFT with key x),
    {CAPS x}."""
    out, i = [], 0
    while i < len(text):
        c = text[i]
        if c == '{':
            j = text.index('}', i)
            word = text[i + 1:j]
            i = j + 1
            parts = word.split()
            if parts[0] == 'EXT':
                out.append(NAMED['EXTEND'])
                rest = parts[1:]
                if rest[0] in ('SYM', 'CAPS'):
                    out.append((rest[0], rest[1]))
                elif rest[0] in NAMED:
                    out.append(NAMED[rest[0]])
                else:
                    out.extend(parse_keys(rest[0]))
            elif parts[0] == 'SYM':
                out.append(('SYM', parts[1]))
            elif parts[0] == 'CAPS':
                out.append(('CAPS', parts[1]))
            else:
                name, _, times = parts[0].partition('*')
                out.extend([NAMED[name]] * int(times or 1))
            continue
        i += 1
        if c == ' ':
            out.append(('SPACE',))
        elif c in SYM_KEY:
            out.append(('SYM', SYM_KEY[c]))
        elif c.isupper():
            out.append(('CAPS', c.lower()))
        else:
            out.append((c,))
    return out


class Original:
    def __init__(self, image):
        img = open(image, 'rb').read()
        banks = [[0] * 0x4000 for _ in range(8)]
        banks[5] = list(img[0x4000:0x8000])
        banks[2] = list(img[0x8000:0xC000])
        banks[0] = list(img[0xC000:0x10000])
        self.mem = Memory(banks, 0x10)
        self.mem.roms = (self.mem.roms[0], list(ROM))
        self.mem.out7ffd(0x10)
        sim = self.sim = Simulator(self.mem, {'SP': STACK, 'IY': 0x5C3A})
        sim.set_tracer(self)
        self.r = sim.registers
        m = self.mem
        m[TRAP_KEY:TRAP_KEY + 3] = [0xC3, WAIT & 0xFF, WAIT >> 8]
        m[0x9797:0x979A] = [0xFB, 0xED, 0x4D]
        # The prompt screens of find print through the ROM, which has no
        # channels here: CLS (0x6980) and the character print (0x7D7C)
        # return at once.
        m[0x6980] = 0xC9
        m[0x7D7C] = 0xC9
        self.mem.roms[1][0x0010] = 0xC9
        # 0x6405: the right margin the start-up sets, 80 as the port's
        # default, where the original's is 64.
        for a, v in ((0x5C0B, 0x20), (0x5C0C, 0x08), (0x5C38, 0), (0x5C76, 0x02),
                     (0x5C77, 0), (MODE, 0), (FLAGS2, 0), (0x64C8, 0), (0x6405, 80)):
            m[a] = v
        m[0x63F8], m[0x63F9] = 0x01, 0x08          # TEXTBASE 0x0801, no RAM disc
        self.keys = []
        self.call(0xB320)
        self.call(0xA9D3)
        self.call(0xA753)

    def write_port(self, registers, port, value, offset=0):
        if port & 0x8002 == 0:
            self.mem.out7ffd(value)

    def w16(self, a):
        return self.mem[a] | self.mem[a + 1] << 8

    def push(self, v):
        r = self.r
        r[12] = (r[12] - 2) & 0xFFFF
        self.mem[r[12]] = v & 0xFF
        self.mem[r[12] + 1] = v >> 8

    def pop(self):
        r = self.r
        v = self.mem[r[12]] | self.mem[r[12] + 1] << 8
        r[12] = (r[12] + 2) & 0xFFFF
        return v

    def next_code(self):
        while self.keys:
            chord = self.keys.pop(0)
            m = self.mem
            code = decode(chord, m[MODE] & 3, m[FLAGS2] & 8)
            if code is None:
                continue
            # What the interrupt handler does with the mode keys (0x96A3).
            if code == 0x0E:
                m[MODE] = (m[MODE] ^ 1) & 1
            elif code == 0x0F:
                m[MODE] = (m[MODE] ^ 2) & 2
            elif code in (0x06, 0x1A):
                code = 0x06
                m[FLAGS2] ^= 8
            return code
        return None

    def run_to_wait(self, limit=20000000):
        """Runs until the main loop waits; a call of the key reader gets the
        next key. Returns False when a reader wants a key and none is left."""
        sim, r = self.sim, self.r
        t0 = r[25]
        while True:
            sim.run(stop=WAIT)
            if r[12] == STACK:
                return True
            code = self.next_code()
            if code is None:
                return False
            # GETKEY: A = code, carry set; back to its caller.
            r[0] = code
            r[1] |= 1
            r[24] = self.pop()
            if r[25] - t0 > limit:
                raise SystemExit('simcmp: runaway')

    def call(self, addr):
        r = self.r
        r[12] = STACK
        self.push(0)
        self.sim.run(addr, 0)
        r[12] = STACK

    def key(self, code):
        r = self.r
        r[12] = STACK
        r[0] = code
        r[24] = 0xC87E
        return self.run_to_wait()

    def press(self, chords):
        self.keys = list(chords)
        while self.keys:
            code = self.next_code()
            if code is None:
                break
            if code == 0xE2:
                raise SystemExit('simcmp: SYM A (the main menu) is not for the simulator')
            self.key(code)
            if TRACE:
                m = self.mem
                print('  key %02X: line %d col %d mode %d' % (code, self.w16(0x638B) + m[0x6389], m[0x6388], m[MODE]))

    def text_byte(self, a):
        bank = (1, 3, 4, 6)[a >> 14]
        return self.mem.banks[bank][a & 0x3FFF]

    def result(self):
        m = self
        curcol = m.mem[0x6388]
        line = m.w16(0x638B) + m.mem[0x6389]
        self.call(0xA7A4)                       # FLUSHWIN: all text into the banks
        lines, cur = [], []

        def take(a, b):
            for x in range(a, b):
                c = self.text_byte(x)
                if c == 0:
                    lines.append(bytes(cur))
                    cur.clear()
                else:
                    cur.append(c)
        take(m.w16(0x63F6), m.w16(0x63AF))
        take(m.w16(0x63B1) + 1, m.w16(0x64A5) + 1)
        while lines and not lines[-1]:
            lines.pop()
        return lines, line, curcol


def lua_str(b):
    """A Lua string of the bytes b; escapes take three digits, so a digit
    after one is not read as part of it."""
    return '"' + ''.join(chr(c) if 32 <= c < 127 and chr(c) not in '"\\' else '\\%03d' % c
                         for c in b) + '"'


def read_cases(path):
    """Cases: 'case NAME', then 'keys TEXT' lines (joined), then 'undo TEXT'
    for keys that put the settings back after it (sent to the port only)."""
    cases, cur = [], None
    for raw in open(path):
        line = raw.rstrip('\n')
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        word, _, rest = line.partition(' ')
        if word == 'case':
            cur = {'name': rest.strip(), 'keys': '', 'undo': ''}
            cases.append(cur)
        elif word == 'keys':
            cur['keys'] += rest
        elif word == 'undo':
            cur['undo'] += rest
        else:
            raise SystemExit('simcmp: %s: cannot read %r' % (path, line))
    return cases


def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    global TRACE
    dskdir, casefile, out = sys.argv[1:]
    TRACE = bool(os.environ.get('SIMCMP_TRACE'))
    with open(out, 'w') as f:
        f.write('-- Generated by test/simcmp.py: the cases of %s and what the\n'
                '-- original Tasword +3 ended with in the simulator.\nreturn {\n' % casefile)
        only = os.environ.get('SIMCMP_CASES')
        for case in read_cases(casefile):
            if only and not re.match(only, case['name']):
                continue
            chords = parse_keys(case['keys'])
            orig = Original(dskdir + '/tasword.img')
            orig.press(chords)
            lines, line, col = orig.result()
            print('%-20s %3d lines, cursor line %d column %d' % (case['name'], len(lines), line, col))
            f.write('  { name = %s,\n' % lua_str(case['name'].encode()))
            for key, ch in (('chords', chords), ('undo', parse_keys(case['undo']))):
                f.write('    %s = {%s},\n' % (key, ', '.join(
                    '{' + ', '.join('"%s"' % k for k in c) + '}' for c in ch)))
            f.write('    lines = {\n')
            for l in lines:
                f.write('      %s,\n' % lua_str(l))
            f.write('    },\n    line = %d, col = %d },\n' % (line, col))
        f.write('}\n')


if __name__ == '__main__':
    main()
