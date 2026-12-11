#!/usr/bin/env python3
"""Build the lcs tilemap font from its text source, or draw a contact sheet.

    font.py build cp437.txt out.bin    write the 2,048-byte font binary
    font.py sheet cp437.txt out.png    write a PNG of all 256 glyphs

The text source has one block per glyph: a header line that starts with the
code in decimal, then 8 rows of 8 characters, '#' for a set pixel and '.' for
a clear one. Lines that start with ';' and blank lines are ignored.

The binary has 8 bytes per glyph, glyph n at offset n * 8, one byte per row
from the top, bit 7 the leftmost pixel. This is the Next tilemap 1-bit text
mode tile format.
"""

import struct
import sys
import zlib


def parse(path):
    """Return a list of 256 glyphs, each a list of 8 row bytes."""
    glyphs = [None] * 256
    code = None
    rows = []
    with open(path, encoding="utf-8") as f:
        for number, line in enumerate(f, 1):
            line = line.rstrip("\n")
            where = f"{path}:{number}"
            if not line.strip() or line.startswith(";"):
                continue
            if code is None:
                code = int(line.split()[0])
                if not 0 <= code <= 255:
                    sys.exit(f"{where}: code {code} is not 0-255")
                if glyphs[code] is not None:
                    sys.exit(f"{where}: code {code} is defined twice")
                continue
            if len(line) != 8 or set(line) - set("#."):
                sys.exit(f"{where}: a row must be 8 characters of '#' and '.'")
            rows.append(int(line.replace("#", "1").replace(".", "0"), 2))
            if len(rows) == 8:
                glyphs[code] = rows
                code = None
                rows = []
    if code is not None:
        sys.exit(f"{path}: glyph {code} has fewer than 8 rows")
    missing = [n for n in range(256) if glyphs[n] is None]
    if missing:
        sys.exit(f"{path}: no glyph for codes {missing}")
    return glyphs


def build(src, out):
    data = bytes(row for glyph in parse(src) for row in glyph)
    with open(out, "wb") as f:
        f.write(data)


# 3x5 digits for the code labels on the contact sheet.
DIGITS = ["111101101101111", "010110010010111", "111001111100111",
          "111001111001111", "101101111001001", "111100111001111",
          "111100111101111", "111001010010010", "111101111101111",
          "111101111001111"]

INK = (255, 255, 255)
PAPER = (0, 0, 160)
BACK = (24, 24, 24)
LABEL = (200, 200, 200)

CELL_W = 14   # sheet units per cell: glyph 8 wide plus gutter
CELL_H = 25   # label 5, gap 1, glyph 16 tall, gutter 3
SCALE = 4     # each sheet unit becomes SCALE x SCALE PNG pixels


def write_png(path, width, height, pixels):
    """Write an RGB PNG. pixels is a list of rows of (r, g, b)."""
    raw = b"".join(b"\0" + bytes(c for p in row for c in p) for row in pixels)

    def chunk(kind, body):
        return (struct.pack(">I", len(body)) + kind + body
                + struct.pack(">I", zlib.crc32(kind + body)))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        f.write(chunk(b"IEND", b""))


def sheet(src, out):
    """Draw the glyphs in a 16x16 grid as the Next shows them in 80 columns.

    In the 80-column tilemap a font pixel is half as wide as it is tall, so
    each glyph is drawn 8 units wide and 16 units tall. Each cell has its
    code in decimal above it.
    """
    glyphs = parse(src)
    w, h = 16 * CELL_W, 16 * CELL_H
    grid = [[BACK] * w for _ in range(h)]
    for code, glyph in enumerate(glyphs):
        x0 = (code % 16) * CELL_W + 3
        y0 = (code // 16) * CELL_H + 1
        for i, digit in enumerate(f"{code:3d}"):
            if digit == " ":
                continue
            bits = DIGITS[int(digit)]
            for dy in range(5):
                for dx in range(3):
                    if bits[dy * 3 + dx] == "1":
                        grid[y0 + dy][x0 - 2 + i * 4 + dx] = LABEL
        for y, row in enumerate(glyph):
            for x in range(8):
                colour = INK if row & (0x80 >> x) else PAPER
                grid[y0 + 6 + 2 * y][x0 + x] = colour
                grid[y0 + 7 + 2 * y][x0 + x] = colour
    pixels = []
    for row in grid:
        wide = [p for p in row for _ in range(SCALE)]
        pixels.extend([wide] * SCALE)
    write_png(out, w * SCALE, h * SCALE, pixels)


def main():
    if len(sys.argv) != 4 or sys.argv[1] not in ("build", "sheet"):
        sys.exit(__doc__.strip().split("\n\n")[1])
    {"build": build, "sheet": sheet}[sys.argv[1]](sys.argv[2], sys.argv[3])


if __name__ == "__main__":
    main()
