#!/usr/bin/env python3
"""The settings file of the settings test, as menu T writes it, with the
user dictionary path C:/tasword/MY.DCT and settings that are not the
defaults; the path field is __ESX_PATHNAME_MAX bytes (test/sdk.py).

    test/mkcfg.py OUT
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sdk import pathname_max  # noqa: E402

PATH = b'C:/tasword/MY.DCT'
# fl0b, fl0c, fl38, fl76, page length, cursor, borders, paper, pens,
# margins, full stops, the gaps; then the default tab stops.
SETTINGS = bytes([0x20, 0x18, 0x00, 0x00, 0x28, 0x8F, 0x01, 0x02, 0x07, 0x00, 0x04,
                  0x02, 0x46, 0x02, 0x01, 0x02, 0x03, 0x04])
TABS = bytes([5, 10, 15] + [0xFF] * 16 + [0xFE])

open(sys.argv[1], 'wb').write(b'TWSE2' + PATH.ljust(pathname_max(), b'\0') + SETTINGS + TABS)
