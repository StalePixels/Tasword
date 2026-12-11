#!/usr/bin/env python3
"""Extract the +3DOS files from a +3 disk image (.dsk).

    dskfiles.py DSK OUTDIR

DSK is a standard or extended CPCEMU disk image of a +3 disk. The disk
specification in track 0 sector 1 gives the geometry; a disk whose first
sector is not a specification is taken as the +3 default (40 tracks, 9
sectors of 512 bytes, 1 reserved track, 1K blocks, 2 directory blocks).

Writes OUTDIR/files.txt, one line per file with the user number, name, its
+3DOS header (type, length, param1, param2) or 'headerless', and the file
name written, and OUTDIR/<NAME.EXT>.bin for each file: the data after the
128-byte PLUS3DOS header when there is one (its checksum is checked), else
the whole file. Entries in user 0xE5 (deleted) are left out.
"""
import os
import sys

TYPES = {0: 'program', 1: 'number array', 2: 'character array', 3: 'bytes'}


def tracks(data):
    """Return {(track, side): {sector_id: bytes}} from a DSK image."""
    sig = data[:8]
    ext = sig == b'EXTENDED'
    if not ext and data[:8] != b'MV - CPC':
        raise SystemExit('dskfiles: not a DSK image')
    ntracks, nsides = data[0x30], data[0x31]
    sizes = []
    for i in range(ntracks * nsides):
        sizes.append(data[0x34 + i] * 256 if ext else data[0x32] | data[0x33] << 8)
    out = {}
    off = 0x100
    for i, size in enumerate(sizes):
        if size == 0:
            continue
        t = data[off:off + size]
        if t[:10] != b'Track-Info':
            raise SystemExit('dskfiles: no Track-Info at 0x%X' % off)
        nsec = t[0x15]
        p = off + 0x100
        secs = {}
        for s in range(nsec):
            e = t[0x18 + 8 * s:0x20 + 8 * s]
            sid = e[2]
            n = e[6] | e[7] << 8 if ext else 128 << e[3]
            secs[sid] = data[p:p + n]
            p += n
        out[(t[0x10], t[0x11])] = secs
        off += size
    return out


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    dsk, outdir = sys.argv[1:]
    trk = tracks(open(dsk, 'rb').read())
    first = min(trk[(0, 0)])
    spec = trk[(0, 0)].get(1, b'')
    if first == 0xC1:
        # Amstrad CPC data format, which +3DOS also reads: sectors 0xC1-0xC9,
        # no reserved tracks, the directory from track 0.
        ntr, nsec, ssz, resv, bsz, dirblk = 40, 9, 512, 0, 1024, 2
    elif first == 0x41:
        # Amstrad CPC system format: two reserved tracks.
        ntr, nsec, ssz, resv, bsz, dirblk = 40, 9, 512, 2, 1024, 2
    elif spec and spec[0] in (0, 3) and spec[3]:
        ntr, nsec, ssz = spec[2], spec[3], 128 << spec[4]
        resv, bsz, dirblk = spec[5], 128 << spec[6], spec[7]
    else:
        ntr, nsec, ssz, resv, bsz, dirblk = 40, 9, 512, 1, 1024, 2

    def sector(lsn):
        t, s = divmod(lsn, nsec)
        return trk[(t, 0)][first + s][:ssz]

    def block(n):
        per = bsz // ssz
        base = resv * nsec + n * per
        return b''.join(sector(base + k) for k in range(per))

    directory = b''.join(block(n) for n in range(dirblk))
    files = {}
    for i in range(0, len(directory), 32):
        e = directory[i:i + 32]
        if e[0] > 15:
            continue
        name = bytes(c & 0x7F for c in e[1:9]).decode('latin-1').rstrip()
        ext = bytes(c & 0x7F for c in e[9:12]).decode('latin-1').rstrip()
        key = (e[0], name, ext)
        extent = e[12] + 32 * e[14]
        files.setdefault(key, []).append((extent, e[15], e[16:32]))

    os.makedirs(outdir, exist_ok=True)
    big = ntr * nsec * ssz // bsz > 255
    lines = ['# user\tname\ttype\tlength\tparam1\tparam2\tfile']
    for (user, name, ext), extents in sorted(files.items(), key=lambda kv: kv[0]):
        # Each directory entry is one 16K logical extent; RC counts its
        # 128-byte records.
        data = b''
        for extent, rc, al in sorted(extents):
            ptrs = ([al[k] | al[k + 1] << 8 for k in range(0, 16, 2)] if big
                    else list(al))
            chunk = b''.join(block(p) for p in ptrs if p)
            data += chunk[:rc * 128] if rc < 128 else chunk[:16384]
        full = '%s.%s' % (name, ext) if ext else name
        if data[:8] == b'PLUS3DOS':
            if sum(data[:127]) & 0xFF != data[127]:
                raise SystemExit('dskfiles: %s: bad PLUS3DOS header checksum' % full)
            total = int.from_bytes(data[11:15], 'little')
            h = data[15:23]
            kind = h[0]
            length = h[1] | h[2] << 8
            p1 = h[3] | h[4] << 8
            p2 = h[5] | h[6] << 8
            body = data[128:total]
            if len(body) < length:
                raise SystemExit('dskfiles: %s: header says %d bytes, file has %d'
                                 % (full, length, len(body)))
            body = body[:length]
            info = '%s\t%d\t%d\t%d' % (TYPES.get(kind, 'type %d' % kind), length, p1, p2)
        else:
            body = data
            info = 'headerless\t%d\t-\t-' % len(body)
        safe = ''.join(c if c.isalnum() or c in '.-_' else '_' for c in full) or 'noname'
        fname = '%s.bin' % safe
        with open(os.path.join(outdir, fname), 'wb') as f:
            f.write(body)
        lines.append('%d\t%s\t%s\t%s' % (user, full, info, fname))
    with open(os.path.join(outdir, 'files.txt'), 'w') as f:
        f.write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
