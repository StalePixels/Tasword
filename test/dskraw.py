#!/usr/bin/env python3
"""Write the +3DOS files of a disk image whole, with their PLUS3DOS header.

    dskraw.py DSK OUTDIR NAME...

tools/dsk/dskfiles.py writes each file's data without its header and cut to
the header's length field; a Tasword text file is longer than that field
(the field counts each line end as one byte, the file has CR LF and the
0x1A). The file round trip test compares whole files, so this script
writes them as +3DOS keeps them: the 128-byte header, then the data up to
the file length in the header.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools', 'dsk'))
from dskfiles import tracks  # noqa: E402


def files(dsk):
    trk = tracks(open(dsk, 'rb').read())
    first = min(trk[(0, 0)])
    if first != 0xC1:
        raise SystemExit('dskraw: only the data format (sectors 0xC1-0xC9) is read')
    nsec, ssz, bsz = 9, 512, 1024

    def sector(lsn):
        t, s = divmod(lsn, nsec)
        return trk[(t, 0)][first + s][:ssz]

    def block(n):
        per = bsz // ssz
        return b''.join(sector(n * per + k) for k in range(per))

    directory = block(0) + block(1)
    out = {}
    for i in range(0, len(directory), 32):
        e = directory[i:i + 32]
        if e[0] > 15:
            continue
        name = bytes(c & 0x7F for c in e[1:9]).decode('latin-1').rstrip()
        ext = bytes(c & 0x7F for c in e[9:12]).decode('latin-1').rstrip()
        full = '%s.%s' % (name, ext) if ext else name
        out.setdefault(full, []).append((e[12] + 32 * e[14], e[15], e[16:32]))
    data = {}
    for full, extents in out.items():
        d = b''
        for _, rc, al in sorted(extents):
            chunk = b''.join(block(p) for p in al if p)
            d += chunk[:rc * 128] if rc < 128 else chunk[:16384]
        if d[:8] == b'PLUS3DOS':
            d = d[:int.from_bytes(d[11:15], 'little')]
        data[full] = d
    return data


def main():
    if len(sys.argv) < 4:
        raise SystemExit(__doc__)
    dsk, outdir = sys.argv[1:3]
    allf = files(dsk)
    os.makedirs(outdir, exist_ok=True)
    for name in sys.argv[3:]:
        with open(os.path.join(outdir, name), 'wb') as f:
            f.write(allf[name])


if __name__ == '__main__':
    main()
