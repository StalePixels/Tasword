#!/usr/bin/env python3
"""Write TWHOG.DRV, a NextZXOS driver for the Tasword tests only: it holds
many 8K ZX RAM pages and does nothing else, so a test can see that the
program keeps out of pages a driver holds (src/mem.c). Never shipped.

    mkhog.py OUT.DRV [PAGES]

.install allocates the PAGES pages (default 120) highest first and writes
each page's number into the driver at its patch offset; each page is
preloaded with "TWHOG" and its index (two bytes), which a test finds again
unchanged. The driver's API returns carry set with A = 0 for every call.
The .DRV format is in tbblue/src/asm/dot_commands/install.asm."""
import sys

DRIVER_ID = 0x7A                # not in tbblue/docs/nextzxos/DriverIDs.txt


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit(__doc__)
    pages = int(sys.argv[2]) if len(sys.argv) == 3 else 120
    if not 1 <= pages <= 200 or 0x10 + pages > 512:
        raise SystemExit('mkhog: PAGES is 1 to 200')
    drv = bytearray(512)
    drv[0:3] = b'\xAF\x37\xC9'          # xor a; scf; ret
    out = bytearray(b'NDRV') + bytes([DRIVER_ID, 0, 0, pages]) + drv
    for i in range(pages):
        pre = b'TWHOG' + bytes([i & 0xFF, i >> 8])
        out += bytes([1, len(pre) & 0xFF, len(pre) >> 8]) + pre
        patch = 0x10 + i                # a byte of the driver for each page id
        out += bytes([patch & 0xFF, patch >> 8])
    open(sys.argv[1], 'wb').write(out)


if __name__ == '__main__':
    main()
