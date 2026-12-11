#!/usr/bin/env python3
"""Print the cases of a print case file with the original Tasword +3 in
SkoolKit's simulator, and write the bytes it sent to the printer for the
port's test (prt.lua).

    prtsim.py DSKDIR CASES OUT.lua

With PRTSIM_CASES set to a regular expression, only the cases with a name
that it matches (from the start) are run and written.

DSKDIR is the disassembly build, build/dsk (run this script with its
venv's python). CASES is a file of cases (test/prtcases.txt gives the
format). Each case types its text into the editor as simcmp.py does, packs
the window into the banks as SYMBOL SHIFT A does (0xA7A4, 0x6E36), and runs
the print entry 0x7271 (main menu P, or D for data merge) with the case's
keys for the print options and after them.

Traps replace the parts that reach hardware, the ROM's keyboard or +3DOS:
each is an OUT (n),A; RET written over the routine's start, and the
tracer does the routine's work:

  0x8890  the printer routine: the byte is kept, carry set (sent)
  0x68CA  take a key: the case's next key, or none (carry clear); none
          for the print loop (0x811D), which takes keys between bytes
  0x68C0  wait for a key: the case's next key; none left stops the case
  0x69A0  open a file: a file of the case by its name, without a header
  0x69FA  the next byte of the open file; 0x1A after its end
  0x6A79  close the file (RET)
  0x9602  the interrupt body, which the print loop calls while not
          spooling to read the keys (RET)

For data merge, 0x79A5 (the data file's name prompt and open) jumps to
0x8317 with the case's data file open. A case's 'table' lines change the
printer table at 0xE700 before it prints, as customise I and T would.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from simcmp import Original, parse_keys  # noqa: E402

P_PRINTER, P_TAKE, P_WAIT, P_OPEN, P_BYTE = 0x23, 0x27, 0x2B, 0x2F, 0x33
FILE_DIR = os.path.dirname(os.path.abspath(__file__))

# The print options in the order the option screen asks them (0x718E).
NUM = ('from', 'to', 'copies', 'spacing')
FLAG = {'single': 'CS', 'ff': 'NY', 'header': 'NY', 'footer': 'NY', 'numbers': 'NY',
        'topbot': 'TB', 'sides': 'MS', 'ffend': 'NY'}


def opt_keys(opts):
    """The keys for the option screen: each number typed and ENTER (ENTER
    alone when it is not given), each letter typed (ENTER alone when not
    given). 'FF at page breaks' is not asked on single sheets; top or
    bottom, middle or sides and the start page only with page numbers."""
    keys = ''

    def num(name):
        return (opts[name] if name in opts else '') + '{ENTER}'

    def flag(name):
        return opts[name] if name in opts else '{ENTER}'
    for n in NUM:
        keys += num(n)
    keys += flag('single')
    if opts.get('single', 'C').upper() != 'S':
        keys += flag('ff')
    keys += flag('header') + flag('footer') + flag('numbers')
    if opts.get('numbers', 'N').upper() == 'Y':
        keys += flag('topbot') + flag('sides') + num('startpg')
    keys += num('lmargin') + flag('ffend')
    return keys


class Printer(Original):
    def __init__(self, image):
        super().__init__(image)
        self.out = bytearray()
        self.stream = b''
        self.pos = 0
        self.files = {}

    def trap(self, addr, port):
        self.mem[addr:addr + 3] = [0xD3, port, 0xC9]

    def setup(self, keys, merge):
        m = self.mem
        self.trap(0x8890, P_PRINTER)
        self.trap(0x68CA, P_TAKE)
        self.trap(0x68C0, P_WAIT)
        self.trap(0x69A0, P_OPEN)
        self.trap(0x69FA, P_BYTE)
        m[0x6A79] = 0xC9
        m[0x9602] = 0xC9
        if merge is not None:
            m[0x79A5:0x79A8] = [0xC3, 0x17, 0x83]
            self.stream = merge
            self.pos = 0
        self.keys = list(keys)

    def write_port(self, registers, port, value, offset=0):
        r = registers
        low = port & 0xFF
        if low == P_PRINTER:
            self.out.append(value)
            r[1] |= 1
        elif low == P_TAKE:
            # The print loop (0x811D) reads the keys between bytes: it gets
            # none, so the case's keys are for the prompts that wait.
            ret = self.mem[r[12]] | self.mem[r[12] + 1] << 8
            code = None if ret == 0x812D else self.next_code()
            if code is None:
                r[1] &= ~1
            else:
                r[0] = code
                r[1] |= 1
        elif low == P_WAIT:
            code = self.next_code()
            if code is None:
                ret = self.mem[r[12]] | self.mem[r[12] + 1] << 8
                raise SystemExit('prtsim: the original waits for a key (called from 0x%04X) and the '
                                 'case has none left; printed so far: %r' % (ret - 3, bytes(self.out)))
            r[0] = code
            self.mem[0x5C41] &= ~1
        elif low == P_OPEN:
            hl = r[6] * 256 + r[7]
            name = bytearray()
            while self.mem[hl] != 0xFF:
                name.append(self.mem[hl])
                hl += 1
            data = self.files.get(bytes(name))
            if data is None:
                r[1] &= ~0x41                   # carry and Z clear: not found
            else:
                self.stream, self.pos = data, 0
                self.mem[0x64C9] = 0xFF
                self.mem[0x6625:0x6627] = [0x00, 0x02]
                r[0] = 0xFF
                r[1] |= 0x41                    # carry and Z: open, no header
        elif low == P_BYTE:
            if self.pos < len(self.stream):
                b = self.stream[self.pos]
                self.pos += 1
            else:
                b = 0x1A
            r[0] = b
            r[1] = (r[1] | 1) & ~0x40
            if b == 0x1A:
                r[1] |= 0x40
        else:
            super().write_port(registers, port, value, offset)

    def set_table(self, changes):
        """Records of the printer table at 0xE700 changed: {char: bytes},
        None to take the record away."""
        m, recs, p = self.mem, [], 0xE701
        for _ in range(m[0xE700]):
            recs.append((m[p], bytes(m[p + 2:p + 2 + m[p + 1]])))
            p += 2 + m[p + 1]
        for ch, seq in changes.items():
            recs = [r for r in recs if r[0] != ch]
            if seq is not None:
                recs.append((ch, seq))
        out = bytearray([len(recs)])
        for ch, seq in recs:
            out += bytes([ch, len(seq)]) + seq
        m[0xE700:0xE700 + len(out)] = out

    def print_it(self, fileop):
        self.call(0xA7A4)                       # FLUSHWIN
        self.call(0x6E36)                       # the counts
        self.mem[0x63F3] = fileop
        self.call(0x7271)
        if self.keys:
            print('  %d keys left over' % len(self.keys))
        return bytes(self.out)


def read_cases(path):
    """Cases: 'case NAME', 'keys TEXT' (joined), 'opts NAME=VALUE ...',
    'merge FILE', 'then TEXT' (joined), 'file NAME' (a file a print list
    names, in test/; the list names it as /tasword/NAME), 'table CH=B,B,...'
    (the printer table's record of CH, or '-' for none)."""
    cases, cur = [], None
    for raw in open(path):
        line = raw.rstrip('\n')
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        word, _, rest = line.partition(' ')
        if word == 'case':
            cur = {'name': rest.strip(), 'keys': '', 'opts': {}, 'merge': None,
                   'then': '', 'files': [], 'table': {}}
            cases.append(cur)
        elif word == 'keys':
            cur['keys'] += rest
        elif word == 'opts':
            for item in rest.split():
                k, _, v = item.partition('=')
                if k not in NUM + tuple(FLAG) + ('startpg', 'lmargin'):
                    raise SystemExit('prtsim: unknown option %r' % k)
                cur['opts'][k] = v
        elif word == 'merge':
            cur['merge'] = rest.strip()
        elif word == 'then':
            cur['then'] += rest
        elif word == 'file':
            cur['files'].append(rest.strip())
        elif word == 'table':
            ch, _, seq = rest.strip().partition('=')
            cur['table'][int(ch, 0)] = None if seq == '-' else bytes(
                int(v, 0) for v in seq.split(',') if v)
        else:
            raise SystemExit('prtsim: %s: cannot read %r' % (path, line))
    return cases


def lua_str(b):
    """A Lua string of the bytes b; escapes take three digits, so a digit
    after one is not read as part of it."""
    return '"' + ''.join(chr(c) if 32 <= c < 127 and chr(c) not in '"\\' else '\\%03d' % c
                         for c in b) + '"'


def chords_lua(chords):
    return '{' + ', '.join('{' + ', '.join('"%s"' % k for k in c) + '}' for c in chords) + '}'


def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    dskdir, casefile, out = sys.argv[1:]
    only = os.environ.get('PRTSIM_CASES')
    with open(out, 'w') as f:
        f.write('-- Generated by test/prtsim.py: the cases of %s and the bytes the\n'
                '-- original Tasword +3 sent to the printer in the simulator.\nreturn {\n' % casefile)
        for case in read_cases(casefile):
            if only and not re.match(only, case['name']):
                continue
            text = parse_keys(case['keys'])
            opts = parse_keys(opt_keys(case['opts']))
            then = parse_keys(case['then'])
            orig = Printer(dskdir + '/tasword.img')
            orig.press(text)
            for name in case['files']:
                orig.files[('/tasword/' + name).encode()] = open(os.path.join(FILE_DIR, name), 'rb').read()
            merge = None
            if case['merge']:
                merge = open(os.path.join(FILE_DIR, case['merge']), 'rb').read()
            orig.set_table(case['table'])
            orig.setup(opts + then, merge)
            data = orig.print_it(2 if merge is not None else 0)
            print('%-20s %5d bytes' % (case['name'], len(data)))
            f.write('  { name = %s,\n' % lua_str(case['name'].encode()))
            f.write('    text = %s,\n' % chords_lua(text))
            f.write('    opts = %s,\n' % chords_lua(opts))
            f.write('    merge = %s,\n' % (lua_str(case['merge'].encode()) if case['merge'] else 'nil'))
            f.write('    after = %s,\n' % chords_lua(then))
            f.write('    bytes = %s },\n' % lua_str(data))
        f.write('}\n')


if __name__ == '__main__':
    main()
