#!/usr/bin/env python3
"""Static code map of a program's memory image.

    codemap.py IMAGE ENTRIES OUT

IMAGE is the 64K memory image written by image.py. ENTRIES is the tracked
list of entry points (tasword.entries, tasspell.entries): one hex address per line, with an optional
comment after '#'. A line 'inline ADDR N' says that a CALL to ADDR is
followed by N bytes of data, which the routine at ADDR steps over. A line
'extern ADDR' says that ADDR is code from another file, loaded over this
image when it runs: calls and jumps to it are listed but not followed. Indirect jumps (JP (HL), jump tables, addresses pushed as
return addresses) are not followed, so every target the code reaches that
way must be listed there.

The map follows code from every entry by recursive descent: unconditional
jumps and returns end a path, conditional ones and calls continue it. It
writes OUT, a text report with:

- CODE lines: the address ranges that are reached as instructions;
- ENTRY lines: the entry points from ENTRIES;
- CALL lines: each call or jump target and the addresses that reach it;
- ROM lines: calls, jumps and RSTs into 0x0000-0x3FFF;
- SCREEN lines: instructions with an immediate address in 0x4000-0x5AFF;
- PORT lines: every IN and OUT;
- SMC lines: instructions that store to an address inside reached code;
- OVERLAP lines: bytes reached as the start of two different instructions'
  bytes (a sign of a wrong entry or of data read as code).
"""
import re
import sys
from types import SimpleNamespace

from skoolkit.disassembler import Disassembler


class Instr:
    def __init__(self, address, operation, data):
        self.address = address
        self.operation = operation
        self.bytes = data


def disassembler(mem):
    cfg = SimpleNamespace(defb_size=8, defm_size=65, defw_size=1,
                          handle_rst=False, imaker=Instr, wrap=False,
                          opcodes='', asm_hex=True, asm_lower=False)
    return Disassembler(mem, cfg)


ADDR = re.compile(r'\$([0-9A-F]{4})')


def flow(op):
    """Return (targets, falls_through, kind) for one instruction."""
    m = ADDR.search(op)
    target = int(m.group(1), 16) if m else None
    if op.startswith(('JP (', 'RET', 'RETI', 'RETN')):
        if op in ('RET', 'RETI', 'RETN') or op.startswith('JP ('):
            return [], False, 'end'
        return [], True, 'ret_cc'
    if op.startswith('JP ') or op.startswith('JR '):
        if ',' in op:
            return [target], True, 'jump'
        return [target], False, 'jump'
    if op.startswith('DJNZ'):
        return [target], True, 'jump'
    if op.startswith('CALL'):
        return [target], True, 'call'
    if op.startswith('RST'):
        n = int(op.split('$')[1], 16)
        return [n], True, 'rst'
    return [], True, None


def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    image, entries_file, out = sys.argv[1:]
    mem = bytearray(open(image, 'rb').read())
    if len(mem) != 65536:
        raise SystemExit('codemap: image must be 65536 bytes')
    dis = disassembler(mem)

    entries = []
    inline = {}
    extern = set()
    for line in open(entries_file):
        line = line.split('#', 1)[0].strip()
        if line.startswith('inline '):
            _, addr, n = line.split()
            inline[int(addr, 16)] = int(n)
        elif line.startswith('extern '):
            extern.add(int(line.split()[1], 16))
        elif line:
            entries.append(int(line, 16))

    instr = {}          # address -> Instr
    owner = {}          # byte address -> instruction address
    refs = {}           # target -> set of source addresses
    rom = []
    overlaps = set()
    todo = list(entries)
    while todo:
        a = todo.pop()
        while 0x4000 <= a < 0x10000 and a not in instr:
            i = dis.disassemble(a, a + 1, 'h')[0]
            instr[a] = i
            for k in range(len(i.bytes)):
                b = a + k
                if b in owner and owner[b] != a:
                    overlaps.add(b)
                owner[b] = a
            targets, through, kind = flow(i.operation)
            for t in targets:
                if t is None:
                    continue
                refs.setdefault(t, set()).add((a, kind))
                if t < 0x4000:
                    rom.append((a, i.operation))
                elif t not in extern:
                    todo.append(t)
            if not through:
                break
            a += len(i.bytes)
            if kind == 'call' and targets[0] in inline:
                a += inline[targets[0]]

    code = sorted(owner)
    ranges = []
    for b in code:
        if ranges and ranges[-1][1] == b - 1:
            ranges[-1][1] = b
        else:
            ranges.append([b, b])

    lines = ['# codemap of %s from %d entries' % (image, len(entries))]
    lines.append('# code bytes: %d' % len(code))
    for s, e in ranges:
        lines.append('CODE %04X-%04X %d' % (s, e, e - s + 1))
    for e in entries:
        lines.append('ENTRY %04X' % e)
    for t in sorted(refs):
        src = ' '.join('%04X:%s' % (a, k) for a, k in sorted(refs[t]))
        lines.append('CALL %04X <- %s' % (t, src))
    for a, op in rom:
        lines.append('ROM %04X %s' % (a, op))
    for a in sorted(instr):
        op = instr[a].operation
        for m in ADDR.finditer(op):
            v = int(m.group(1), 16)
            if 0x4000 <= v <= 0x5AFF:
                lines.append('SCREEN %04X %s' % (a, op))
        if op.startswith(('IN ', 'OUT ', 'INI', 'IND', 'OUTI', 'OUTD', 'INIR',
                          'INDR', 'OTIR', 'OTDR')):
            lines.append('PORT %04X %s' % (a, op))
        m = re.match(r'LD \(\$([0-9A-F]{4})\),', op)
        if m:
            t = int(m.group(1), 16)
            if t in owner:
                lines.append('SMC %04X %s -> instruction at %04X'
                             % (a, op, owner[t]))
    for b in sorted(overlaps):
        lines.append('OVERLAP %04X' % b)
    with open(out, 'w') as f:
        f.write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
