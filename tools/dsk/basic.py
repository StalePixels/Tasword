#!/usr/bin/env python3
"""List a +3 BASIC program as text.

    basic.py PROGRAM [OUT]

PROGRAM is a program file's data (dskfiles.py strips the PLUS3DOS header).
Keywords are the 48K set plus the 128K SPECTRUM and PLAY. The five-byte
number after each 0x0E is left out; other control codes and bytes above
0x7F that are not keywords print as {xx}.
"""
import sys

KEYWORDS = (
    'SPECTRUM PLAY RND INKEY$ PI FN POINT SCREEN$ ATTR AT TAB VAL$ CODE VAL '
    'LEN SIN COS TAN ASN ACS ATN LN EXP INT SQR SGN ABS PEEK IN USR STR$ CHR$ '
    'NOT BIN OR AND <= >= <> LINE THEN TO STEP DEF FN CAT FORMAT MOVE '
    'ERASE OPEN # CLOSE # MERGE VERIFY BEEP CIRCLE INK PAPER FLASH '
    'BRIGHT INVERSE OVER OUT LPRINT LLIST STOP READ DATA RESTORE NEW BORDER '
    'CONTINUE DIM REM FOR GO TO GO SUB INPUT LOAD LIST LET PAUSE NEXT '
    'POKE PRINT PLOT RUN SAVE RANDOMIZE IF CLS DRAW CLEAR RETURN COPY').split(' ')
KEYWORDS = [k.replace(' ', ' ') for k in KEYWORDS]


def listing(data):
    out = []
    i = 0
    while i + 4 <= len(data):
        num = data[i] << 8 | data[i + 1]
        n = data[i + 2] | data[i + 3] << 8
        if num > 9999:
            break
        line = data[i + 4:i + 4 + n]
        text = []
        j = 0
        while j < len(line):
            c = line[j]
            if c == 0x0E:
                j += 6
                continue
            if c == 0x0D:
                break
            if c >= 0xA3:
                text.append(' %s ' % KEYWORDS[c - 0xA3])
            elif 0x20 <= c < 0x7F:
                text.append(chr(c))
            elif c == 0x7F:
                text.append('(c)')
            else:
                text.append('{%02x}' % c)
            j += 1
        out.append('%4d %s' % (num, ' '.join(''.join(text).split())))
        i += 4 + n
    return '\n'.join(out) + '\n'


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit(__doc__)
    text = listing(open(sys.argv[1], 'rb').read())
    if len(sys.argv) == 3:
        with open(sys.argv[2], 'w') as f:
            f.write(text)
    else:
        sys.stdout.write(text)


if __name__ == '__main__':
    main()
