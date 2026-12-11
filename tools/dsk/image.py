#!/usr/bin/env python3
"""Build a 64K memory image from files that dskfiles.py extracted.

    image.py PROGRAM FILEDIR IMAGE

PROGRAM is 'tasword' or 'tasspell'. FILEDIR is dskfiles.py's output for the
side that holds the files. IMAGE is a 65536-byte file with each file at the
address the loader puts it, zero elsewhere:

tasword (the RUN loader, line 140, and the overlay loader at 0x6ED4):
    TC2.BIN       at 0x62D4 (LOAD "tc2.bin" CODE 25300); entry 0x62D4
    TC3.BIN       at 0x9800, the customise overlay
    TC1.BIN       at 0xA400 (LOAD "tc1.bin" CODE 41984)
    TASTABLE.BIN  at 0xD000 (LOAD "tastable.bin" CODE 53248)

tasspell (Tas-Spell's side A; the address each file runs at, not the
PLUS3DOS load address, 30000, in both headers):
    TASSPELL.BIN  at 0x9C00, loaded by Tasword's main menu (TC2 0x7015) over
                  TC1 and most of TASTABLE; entry 0x9C00
    TC4.BIN       at 0xF000, the check-word overlay that Tasword's TC1
                  loads (0xB307) and calls (0xB38E)
Tas-Spell's TC1.BIN replaces Tasword's at 0xA400 and is not in this image.

Every file is checked against the SHA-256 of the files on the disk images in
disks/, so annotation is never applied to other bytes.
"""
import hashlib
import os
import sys

PROGRAMS = {
    'tasword': [
        ('TC2.BIN.bin', 0x62D4, 'b54886ad070108dc65ba69148d220b915f00a61aea6bc3b11470d10e3956b42d'),
        ('TC3.BIN.bin', 0x9800, '7e15641dd4c94978bede2b78aebb1259632658f52a9d972dec00679a9aec62fc'),
        ('TC1.BIN.bin', 0xA400, '83b55ecb820cff64dffecd9b89b5e104f637eb24de9a6342ab4c81f732517ac7'),
        ('TASTABLE.BIN.bin', 0xD000, 'cec0e799e190700e81a79f4566eed41db5842b12ba34f0898b238f25310f42f8'),
    ],
    'tasspell': [
        ('TASSPELL.BIN.bin', 0x9C00, '32cf2810e9abe4bda96266e24662fc7dbf677f8f2991f2c6ea448c4638a8f4a8'),
        ('TC4.BIN.bin', 0xF000, 'cf8ee6ea751c4ec1412b5ab0c97697e6495543d51ca3ef0d4e7495ca741820e8'),
    ],
}


def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    program, filedir, image = sys.argv[1:]
    mem = bytearray(65536)
    for name, org, digest in PROGRAMS[program]:
        data = open(os.path.join(filedir, name), 'rb').read()
        if hashlib.sha256(data).hexdigest() != digest:
            raise SystemExit('image: %s is not the file from the original disk' % name)
        if org + len(data) > 65536:
            raise SystemExit('image: %s runs past 0xFFFF' % name)
        mem[org:org + len(data)] = data
    with open(image, 'wb') as f:
        f.write(mem)


if __name__ == '__main__':
    main()
