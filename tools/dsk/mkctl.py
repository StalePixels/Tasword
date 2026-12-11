#!/usr/bin/env python3
"""Write the SkoolKit control file from the code map and the annotation.

    mkctl.py CODEMAP ANNOTATION START END OUT

CODEMAP is codemap.py's report. START and END (hex) bound the disassembly:
every byte from START up to END - 1 goes in a block. ANNOTATION is a tracked
map (tasword.map, tasspell.map), one entry per line, fields separated by
tabs:

    ADDR  KIND  LABEL  PART  TITLE

- ADDR: hex address where the entry starts.
- KIND: c code, b bytes, w words, t text, s zeros, u unused.
- LABEL: the label for ADDR, '-' for none.
- PART: the program part (the map's header lists them), or '-'.
- TITLE: the entry's title, written into the disassembly.

Lines that start with '#' are comments. A line whose KIND is 'L' only puts a
label at ADDR inside an entry, and a line whose KIND is 'C' only puts its
TITLE as the comment on the instruction at ADDR.

Every byte from START to END - 1 is in a block. A block starts at every
annotated entry, with the entry's KIND; at every CALL target and entry point
in the code map, as 'c'; and wherever the code map changes between code and
data, as 'c' or 'b'. A block with no entry of its own takes the PART of the
annotated entry it falls in, and names that entry in its title.
"""
import sys

def main():
    if len(sys.argv) != 6:
        raise SystemExit(__doc__)
    codemap, annotation, start, end, out = sys.argv[1:]
    START, END = int(start, 16), int(end, 16)

    kind = ['b'] * 65536
    called = set()
    for line in open(codemap):
        if line.startswith('CODE '):
            s, e = [int(x, 16) for x in line.split()[1].split('-')]
            for a in range(s, e + 1):
                kind[a] = 'c'
        elif line.startswith('CALL ') and ':call' in line:
            called.add(int(line.split()[1], 16))
        elif line.startswith('ENTRY '):
            called.add(int(line.split()[1], 16))

    entries = {}
    labels = {}
    comments = {}
    for n, line in enumerate(open(annotation), 1):
        line = line.rstrip('\n')
        if not line.strip() or line.startswith('#'):
            continue
        f = line.split('\t')
        if len(f) < 5:
            raise SystemExit('mkctl: %s:%d: needs 5 tab-separated fields' % (annotation, n))
        addr, k, label, part, title = int(f[0], 16), f[1], f[2], f[3], f[4]
        if label != '-':
            labels[addr] = label
        if k == 'L':
            continue
        if k == 'C':
            comments[addr] = title
            continue
        if k not in 'cbwtsu' or len(k) != 1:
            raise SystemExit('mkctl: %s:%d: unknown kind %r' % (annotation, n, k))
        entries[addr] = (k, part, title)

    # A block starts at every annotated entry and wherever the code map
    # changes between code and data; an annotated entry runs until either.
    starts = {}
    owner = None
    for a in range(START, END):
        if a in entries:
            starts[a] = entries[a]
            owner = a
        elif a == START or kind[a] != kind[a - 1] or (a in called and kind[a] == 'c'):
            part, title = '-', ''
            if owner is not None:
                part = entries[owner][1]
                title = '%s, inside %s' % ('Routine' if kind[a] == 'c' else 'Data',
                                           labels.get(owner, '$%04X' % owner))
            starts[a] = (kind[a], part, title)

    with open(out, 'w') as f:
        f.write('@ $%04X start\n@ $%04X org\n' % (START, START))
        for a in sorted(starts):
            k, part, title = starts[a]
            t = title or ('Routine' if k == 'c' else 'Data')
            if part not in ('-', ''):
                t = '[%s] %s' % (part, t)
            f.write('%s $%04X %s\n' % (k, a, t))
            if a in labels:
                f.write('@ $%04X label=%s\n' % (a, labels[a]))
        for a in sorted(labels):
            if a not in starts:
                f.write('@ $%04X label=%s\n' % (a, labels[a]))
        for a in sorted(comments):
            f.write('C $%04X %s\n' % (a, comments[a]))
        if END < 0x10000:
            f.write('i $%04X\n' % END)


if __name__ == '__main__':
    main()
