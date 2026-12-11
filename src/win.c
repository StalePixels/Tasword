/* The edit window and the gap buffer (original 0xA5DF-0xA7D6, 0x6716,
 * 0x6E36-0x6F82, 0x7DAB, 0x6FCB).
 *
 * The window rows hold the screen's lines unpacked, 128 bytes each, padded
 * with spaces. The text before the window is the before-gap text, from
 * textstart up to gaplo; the text after it runs from gaphi + 1 to textend.
 * A line is its characters with no trailing spaces, then 0x00. */
#include <string.h>
#include <ctype.h>
#include "tw.h"

/* A byte that a word is made of (0xA70D, 0x6F3A): a letter, a digit, or
 * 0xA0 and up. */
static uint8_t wordch(uint8_t c)
{
    uint8_t u = c & 0xDF;
    if (!u)
        return 0;
    if (u >= 'A' && u <= 'Z')
        return 1;
    if (c >= 0xA0)
        return 1;
    return isdigit(c);
}

/* 0x6716: the length of a window row without its trailing spaces. */
uint8_t linelen(const uint8_t *row)
{
    uint8_t c = 128;
    row += 128;
    while (c) {
        if (*--row != ' ')
            break;
        --c;
    }
    return c;
}

/* 0xA70D: the words in a window row. */
uint16_t linewords(const uint8_t *row)
{
    uint8_t n = 0, sep = 1, i;
    for (i = 0; i < 128; ++i) {
        if (wordch(row[i])) {
            if (sep) {
                sep = 0;
                ++n;
            }
        } else
            sep = 1;
    }
    return n;
}

/* 0xA5E2: the row goes onto the end of the before-gap text. */
void pushrow(uint8_t *row)
{
    uint8_t c;
    words += linewords(row);
    c = linelen(row);
    if (c)
        st_tobank(row, gaplo, c);
    st_poke(gaplo + c, 0);
    gaplo += c + 1;
    ++topline;
}

/* 0xA613: the row is blanked; the next after-gap line comes into it. The
 * line's length is counted in 8 bits and its first 128 characters copied,
 * as in the original. */
void pullrow(uint8_t *row)
{
    uint8_t c;
    taddr_t a;
    memset(row, ' ', 128);
    fl38 &= ~0x20;
    if (!linesbelow)
        return;
    fl38 |= 0x20;
    a = st_findf(gaphi + 1, 0);
    c = (uint8_t)(a - gaphi - 1);
    if (c)
        st_frombank(gaphi + 1, row, c > 128 ? 128 : c);
    gaphi += c + 1;
    --linesbelow;
    words -= linewords(row);
}

/* 0xA672: the row goes onto the start of the after-gap text; a blank row with
 * no text below it is dropped. */
void pushrowdn(uint8_t *row)
{
    uint8_t c;
    words += linewords(row);
    c = linelen(row);
    if (!c && textend == gaphi)
        return;
    gaphi -= c + 1;
    if (c) {
        if (memchr(row, 0xF0, c))
            fl38 |= 4;
        st_tobank(row, gaphi + 1, c);
    }
    st_poke(gaphi + 1 + c, 0);
    ++linesbelow;
}

/* 0xA6C7: the last before-gap line comes into the row. */
void pullrowup(uint8_t *row)
{
    uint8_t c;
    taddr_t a;
    --topline;
    memset(row, ' ', 128);
    a = st_findb(gaplo - 2, 0);
    c = (uint8_t)(gaplo - 2 - a);
    gaplo = a + 1;
    if (!c)
        return;
    st_frombank(gaplo, row, c > 128 ? 128 : c);
    words -= linewords(row);
}

/* 0xACA3 */
void blankwin(void)
{
    memset(wintop, ' ', (uint16_t)winrows << 7);
}

/* 0xA753: the window is filled from the text, with the gap at the cursor
 * line. */
void fillwin(void)
{
    uint8_t n, *row;
    if (topline < 256 && (uint8_t)topline < currow)
        currow = (uint8_t)topline;
    blankwin();
    row = wintop + ((uint16_t)currow << 7);
    for (n = winrows - currow; n; --n) {
        pullrow(row);
        row += 128;
    }
    row = wintop + ((uint16_t)currow << 7);
    for (n = currow; n; --n) {
        row -= 128;
        pullrowup(row);
    }
}

/* 0xA7A4: every window row goes back into the text; the gap is left at the
 * cursor line. */
void flushwin(void)
{
    uint8_t n, *row;
    row = LASTROW;
    for (n = winrows - currow; n; --n) {
        pushrowdn(row);
        row -= 128;
    }
    row = wintop;
    for (n = currow; n; --n) {
        pushrow(row);
        row += 128;
    }
}

/* 0x6F3A: lines (0x00 bytes) and words in the text from a up to end, a
 * page at a time. */
void countrange(taddr_t a, taddr_t end, uint32_t *lines, uint32_t *wds)
{
    uint8_t inword = 0, c;
    uint32_t nl = *lines, nw = *wds;
    while (a != end) {
        uint16_t ofs = (uint16_t)a & 0x1FFF, k = 0x2000 - ofs;
        const uint8_t *p = (const uint8_t *)(0xC000 + ofs);
        if (end - a < k)
            k = (uint16_t)(end - a);
        a += k;
        pmap_on(text_page[(uint8_t)(((a - k) >> 13))]);
        for (; k; --k) {
            c = *p++;
            if (!c) {
                ++nl;
                inword = 0;
            } else if (wordch(c)) {
                if (!inword) {
                    inword = 1;
                    ++nw;
                }
            } else
                inword = 0;
        }
        pmap_off();
    }
    *lines = nl;
    *wds = nw;
}

static taddr_t stats_de;

/* 0x6E36: textlines, textchars and textfree from the gap pointers. With no
 * text after the gap, empty lines at the end of the text are left out. */
void stats(void)
{
    textlines = topline + linesbelow;
    aftersize = textend - gaphi;
    if (aftersize) {
        beforesize = gaplo - textstart;
        textchars = beforesize + aftersize;
        aftstart = textend + 1;
        textfree = textend - textchars - textstart;
        stats_de = gaplo;
        return;
    }
    {
        taddr_t a = gaplo;
        uint32_t n = textlines;
        st_poke(a, 0);
        for (;;) {
            if (st_peek(a)) {
                a += 2;
                n += 2;
                break;
            }
            --n;
            if (a == textstart) {
                ++n;
                break;
            }
            --a;
        }
        textlines = n;
        aftstart = a;
        textfree = textend - a;
        textchars = a - textstart;
        beforesize = textchars;
        stats_de = a;
    }
}

/* 0x6ED6: lines and words counted over the whole text; topline and
 * linesbelow from them. Runs after stats(). */
void recount(void)
{
    uint32_t lines = 0, wds = 0;
    if (!textchars) {
        textlines = words = aftstart = linesbelow = topline = 0;
        return;
    }
    countrange(textstart, stats_de, &lines, &wds);
    topline = lines;
    countrange(gaphi + 1, textend + 1, &lines, &wds);
    words = wds;
    textlines = lines;
    linesbelow = lines - topline;
}

/* 0x7DAB */
void clear_text(void)
{
    curcol = lmargin;
    textstart = TEXT_BASE;
    gaplo = TEXT_BASE;
    gaphi = textend;
    fl38 |= 4;
    mark_f0 = mark_f1 = 0;
    currow = 0;
    topline = linesbelow = words = textchars = 0;
    st_poke(TEXT_BASE - 1, 0);
    st_poke(textend, 0);
    st_poke(textend + 1, 0);
    stats();
}

/* 0x6FCB */
void clrhf(void)
{
    memset(HEADLINE, ' ', 256);
}
