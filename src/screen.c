/* The screen: the window, help, ruler and status rows in the tilemap
 * (original 0xA4E4-0xA934, 0xA9F2, 0xC7C6-0xC850, 0xCC0A), and the screen
 * of menus and prompts (0x6912, 0x6980, 0x7D62-0x7DAA, 0x6743).
 *
 * Every screen uses one 8x8 font, CP437 (font/cp437.txt), with Tasword's
 * character codes mapped onto it (boot.c). The 64-column mode is the
 * tilemap's 80x32 text mode, the 32-column mode the 40x32 text mode. The
 * help rows, the bar and the status line are 80 columns in the 80x32 mode.
 * In the 40x32 mode the help rows and the bar are laid out for 40 columns
 * (ed.c, helpfill), and each cell of the status line is a tile made from
 * two glyphs at half width (FONT4).
 *
 * The screen of menus, which the original prints in 32 columns through the
 * ROM, is the 80x32 mode's rows 0-29. Lines are made tiles: a cell's line
 * runs through its middle to the sides it joins.
 *
 * Tile definitions, page 14 (8K, at 0xC000 while screen.c writes them):
 *   0x0000  the font (80-column mode, NextReg 0x6F = 0x80)
 *   0x0800  tiles made as needed in the 80-column mode (tiles 256-511)
 *   0x1000  the font again (40-column mode, NextReg 0x6F = 0x90)
 *   0x1800  tiles made as needed in the 40-column mode (tiles 256-511)
 * Tiles made as needed are the pairs of half-width glyphs, the glyphs with
 * the dotted page-break line or a line in their bottom row, and the lines. */
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <arch/zxn.h>
#include <z80.h>
#include "tilemap/tilemap.h"
#include "tw.h"

uint8_t pal_paper, pal_ink;
uint8_t pr_row, pr_col;
uint8_t pr_lm;                  /* the column a CR goes back to */
uint8_t li_digits;
uint8_t numlen;

static uint8_t mode80;          /* the tilemap is in 80x32 mode */
static uint8_t textscr;         /* the screen of menus is showing */
static uint8_t cols;            /* 80 or 40 */
uint8_t status_pan;             /* the column the status line was copied to */
static uint8_t pgbrk_row = 0xFF;/* screen row with the page-break line */
static uint8_t dyn_n;           /* tiles made since the last reset */
static uint8_t blink_last, blink_force;
static uint8_t cur_save[2];
static uint8_t pr_attr;

#define DK_KIND  (DYNTAB)
#define DK_A     (DYNTAB + 256)
#define DK_B     (DYNTAB + 512)
#define KIND_PAIR   1
#define KIND_DOT    2
#define KIND_LINE   3   /* a line: a = the sides it joins (LN_ in tw.h) */
#define KIND_ULINE  4   /* glyph a with a line in its bottom row */

static const uint8_t ula_rgb[8] = { 0x00, 0x02, 0xA0, 0xA2, 0x14, 0x16, 0xB4, 0xB6 };

/* 0x68B5: the border. The ULA is off, so the border area shows the
 * fallback colour, NextReg 0x4A; port 0xFE gets the colour too. */
void border(uint8_t c)
{
    c &= 7;
    z80_outp(0xFE, c);
    ZXN_WRITE_REG(0x4A, ula_rgb[c]);
}

/* Colour slots (0x6923): paper, pen 1, pen 2. Palette pairs: attribute 0 is
 * pen 1 on paper, 2 pen 2 on paper, 4 the status row, 6 the ruler row (the
 * interrupt swaps 4-5 and 6-7 for FLASH), 8 paper on paper (ink slot 0). */
void scr_palette(void)
{
    uint8_t i, sel;
    pal_paper = ula_rgb[set_paper & 7];
    pal_ink = ula_rgb[set_pen1 & 7];
    sel = ZXN_READ_REG(0x43);
    ZXN_WRITE_REG(0x43, (sel & 0x0F) | 0x30);
    ZXN_WRITE_REG(0x40, 0);
    for (i = 0; i < 5; ++i) {
        ZXN_WRITE_REG(0x41, pal_paper);
        ZXN_WRITE_REG(0x41, i == 1 ? ula_rgb[set_pen2 & 7] : i == 4 ? pal_paper : pal_ink);
    }
    ZXN_WRITE_REG(0x43, sel);
}

static void set_tilemap(uint8_t m80)
{
    mode80 = m80;
    cols = m80 ? 80 : 40;
    sp_tmap_setup(TMAP, 0x20, m80 ? 0x80 : 0x90, 0,
                  RTC_ENABLE_TILEMAP | RTC_ACTIVATE_TEXT_MODE | RTC_ACTIVATE_512_TILE_MODE |
                  (m80 ? RTC_80x32_MODE : 0));
}

/* Sets the tilemap for the editor's display mode (0x5C0C bit 3). */
void scr_editmode(void)
{
    uint8_t m = (fl0c & 8) ? 1 : 0;
    if (textscr || m != mode80) {
        textscr = 0;
        set_tilemap(m);
        dyn_n = 0;
        memset(DK_KIND, 0, 256);
    }
}

/* The global transparent colour (NextReg 0x14), which the tilemap's text
 * mode compares its pixels with: 0xE3, which no ula_rgb entry is, so ink
 * and paper show whatever value NextZXOS left there. */
#define TRANSPARENT 0xE3

void scr_init(void)
{
    ZXN_WRITE_REG(0x14, TRANSPARENT);
    ZXN_WRITE_REG(0x31, TMAP_YOFS);
    textscr = 1;
    mode80 = 2;
    scr_palette();
    scr_editmode();
}

static void put(uint8_t row, uint8_t col, uint16_t tile, uint8_t attr)
{
    uint8_t *p = TMAP + (((uint16_t)row * cols + col) << 1);
    p[0] = (uint8_t)tile;
    p[1] = attr | (uint8_t)(tile >> 8);
}

/* The tile definition area of the current mode, mapped at 0xC000. */
static uint8_t *defs_on(void)
{
    pmap_on(TILE_PAGE);
    return (uint8_t *)(mode80 ? 0xC000 : 0xD000);
}


/* A made tile: a pair of half-width glyphs, or a glyph with the dotted line. Its
 * number is 256 + a slot found by hashing; 0 when every slot is in use. */
uint16_t dyn_tile(uint8_t kind, uint8_t a, uint8_t b)
{
    uint8_t h = (uint8_t)(a * 31 + b * 7 + kind), n;
    uint8_t *d, *t, y;
    for (n = 0; ; ++h) {
        if (!DK_KIND[h])
            break;
        if (DK_KIND[h] == kind && DK_A[h] == a && DK_B[h] == b)
            return 256 + h;
        if (++n == 0)
            return 0;
    }
    DK_KIND[h] = kind;
    DK_A[h] = a;
    DK_B[h] = b;
    ++dyn_n;
    d = defs_on();
    t = d + 0x800 + ((uint16_t)h << 3);
    if (kind == KIND_PAIR) {
        const uint8_t *ga = FONT4 + ((uint16_t)a << 3), *gb = FONT4 + ((uint16_t)b << 3);
        for (y = 0; y < 8; ++y)
            t[y] = (uint8_t)((ga[y] << 4) | (gb[y] & 0x0F));
    } else if (kind == KIND_ULINE) {
        memcpy(t, d + ((uint16_t)a << 3), 7);
        t[7] = 0xFF;
    } else if (kind == KIND_LINE) {
        uint8_t v = (a & (LN_U | LN_D)) ? 0x18 : 0;
        for (y = 0; y < 8; ++y)
            t[y] = ((a & LN_U) && y < 4) || ((a & LN_D) && y >= 3) ? v : 0;
        if (a & LN_L)
            t[3] |= 0xF8;
        if (a & LN_R)
            t[3] |= 0x1F;
    } else {
        memcpy(t, d + ((uint16_t)a << 3), 7);
        t[7] = mode80 ? 0xCC : 0xAA;
    }
    pmap_off();
    return 256 + h;
}

/* 0xA7F1, 0xA5BE: the pan that keeps the cursor in view with the least
 * movement. */
uint8_t panfit80(void)
{
    if (curcol < pan80)
        return curcol;
    if ((uint8_t)(pan80 + 79) >= curcol)
        return pan80;
    return curcol - 79;
}

uint8_t panfit40(void)
{
    if (curcol < pan40)
        return curcol;
    if ((uint8_t)(pan40 + 39) >= curcol)
        return pan40;
    return curcol - 39;
}

/* One screen row from its window row. */
static void drawrow(uint8_t s)
{
    const uint8_t *src = ROW(s);
    uint8_t *p = TMAP + (((uint16_t)s * cols) << 1);
    uint8_t c, attr = 0, dot = (s == pgbrk_row);
    if (s == SR_STATUS)
        attr = 4;
    else if (s == SR_RULER)
        attr = 6;
    if (s < helprows || s == SR_STATUS) {
        if (s == SR_STATUS)
            src += status_pan;
        if (mode80) {
            for (c = 0; c < 80; ++c) {
                *p++ = *src++;
                *p++ = attr;
            }
        } else if (s != SR_STATUS) {
            /* The help rows, laid out for 40 columns (ed.c, helpfill). */
            for (c = 0; c < 40; ++c) {
                *p++ = *src++;
                *p++ = attr;
            }
        } else {
            for (c = 0; c < 40; ++c) {
                uint8_t a = *src++, b = *src++;
                uint16_t t;
                t = dyn_tile(KIND_PAIR, a, b);
                *p++ = (uint8_t)t;
                *p++ = attr | (uint8_t)(t >> 8);
            }
        }
    } else {
        src += mode80 ? pan80 : pan40;
        if (!dot) {
            for (c = cols; c; --c) {
                *p++ = *src++;
                *p++ = attr;
            }
        } else {
            for (c = cols; c; --c) {
                uint8_t ch = *src++;
                uint16_t t = dyn_tile(KIND_DOT, ch, 0);
                if (!t)
                    t = ch;
                *p++ = (uint8_t)t;
                *p++ = attr | (uint8_t)(t >> 8);
            }
        }
    }
}

/* 0xBAD4: one screen row, unless 0x5C0C bit 2 holds row redraws back. */
void draw_row(uint8_t s)
{
    if (fl0c & 4)
        return;
    drawrow(s);
}

/* 0xA8F5: with the page-break display on, the dotted line under the window
 * row whose line is the next multiple of the page length. */
void pgbrk_draw(void)
{
    uint32_t h = 0;
    uint8_t l, s;
    if (pgbrk != 1 || !set_pagelines)
        return;
    do
        h += set_pagelines;
    while (h <= topline);
    h -= topline;
    if (h > winrows)
        return;
    l = (uint8_t)h;
    s = helprows + l;
    if (!s)
        return;
    pgbrk_row = s - 1;
    drawrow(pgbrk_row);
}

/* 0xA808: the whole screen in the current mode. */
void redraw_screen(void)
{
    uint8_t s;
    scr_editmode();
    dyn_n = 0;
    memset(DK_KIND, 0, 256);
    pgbrk_row = 0xFF;
    if (mode80)
        pan80 = panfit80();
    else
        pan40 = panfit40();
    for (s = 0; s < ROWS; ++s)
        drawrow(s);
    /* The rows under the screen, blank. */
    {
        uint8_t *p = TMAP + (((uint16_t)ROWS * cols) << 1);
        uint16_t n;
        for (n = (32 - ROWS) * cols; n; --n) {
            *p++ = ' ';
            *p++ = 0;
        }
    }
    pgbrk_draw();
}

/* 0x66CA: n as four digits, leading zeros blanked. A number of more digits
 * (a text can now have more lines than four digits count) takes the places
 * before d, as many as it needs. */
static void num4(uint32_t n, uint8_t *d)
{
    char t[11];
    uint8_t l;
    ultoa(n, t, 10);
    l = (uint8_t)strlen(t);
    if (l < 4) {
        memset(d, ' ', 4 - l);
        memcpy(d + 4 - l, t, l);
    } else
        memcpy(d + 4 - l, t, l);
}

/* 0xA9F2: the status line and the ruler. */
void statusline(void)
{
    const uint8_t *p;
    uint8_t i, pan;
    num4(topline + currow + 1, statusbuf + 5);
    num4(curcol + 1, statusbuf + 12);
    statusbuf[12] = 'l';
    memcpy(statusbuf + 0x15, onoff + ((fl0c & 0x10) ? 3 : 0), 3);
    memcpy(statusbuf + 0x1D, onoff + ((fl0b & 4) ? 3 : 0), 3);
    p = (fl0c & 0x20) ? onoff : onoff + 3;
    if (autoins & 1)
        p = onoff + 6;
    memcpy(statusbuf + 0x28, p, 3);
    memcpy(statusbuf + 0x32, onoff + (pgbrk ? 0 : 3), 3);
    if (!(fl38 & 0x80)) {
        uint8_t *r = RULERROW;
        memset(r, 0x5F, 128);
        r[lmargin] = 2;
        for (i = lmargin + 1; i < rmargin; ++i)
            r[i] = 1;
        r[rmargin - 1] = 2;
        for (i = 0; tabs[i] != 0xFE; ++i) {
            uint8_t t = tabs[i];
            if (t != 0xFF && t <= (uint8_t)(rmargin - 1) && t >= lmargin)
                r[t] = 2;
        }
        pan = mode80 ? panfit80() : panfit40();
        if (rulermsg) {
            p = rmsg[rulermsg - 1];
            for (i = 0; p[i] != 0xFF && pan + i < 128; ++i)
                r[pan + i] = p[i];
        }
        if (SV_MODE & 2)
            memcpy(r + pan + (mode80 ? 65 : 25), graphmsg, 15);
    }
    status_pan = panfit80();
    {
        uint8_t *r = STATROW;
        memset(r, ' ', 128);
        for (i = 0; i < 64; ++i) {
            uint8_t c = statusbuf[i];
            r[status_pan + i] = (SV_FLAGS2 & 8) ? toupper(c) : c;
        }
    }
}

/* 0xA805 */
void redraw(void)
{
    statusline();
    redraw_screen();
}

/* The cursor's cell (0xA423). */
static uint8_t *cur_cell(void)
{
    uint8_t pan = mode80 ? pan80 : pan40;
    return TMAP + (((uint16_t)(currow + helprows) * cols + (uint8_t)(curcol - pan)) << 1);
}

/* 0xC7D9 */
void cursor_off(void)
{
    uint8_t *p = cur_cell();
    fl0b &= ~1;
    p[0] = cur_save[0];
    p[1] = cur_save[1];
}

/* 0xC7E6 */
void cursor_on(void)
{
    uint8_t *p = cur_cell();
    fl0b |= 1;
    cur_save[0] = p[0];
    cur_save[1] = p[1];
    p[0] = cursorch;
    p[1] = 0;
}

/* 0xC7C6: the cursor blinks every 16 frames; blink_reset shows it at the
 * next call (0xC882 sets the countdown to 0). */
void blinkcur(void)
{
    if (!blink_force && (uint8_t)(frames - blink_last) < 16)
        return;
    blink_force = 0;
    blink_last = frames;
    if (fl0b & 1)
        cursor_off();
    else
        cursor_on();
}

void blink_reset(void)
{
    blink_force = 1;
}

/* 0xCC0A: a banner on the ruler row until the next key; returns 1, the
 * original's carry. */
uint8_t err_show(uint8_t n)
{
    uint8_t *r, pan;
    statusline();
    if (mode80) {
        pan = pan80 = panfit80();
        r = RULERROW + pan;
        memset(r, 0x8F, 80);
        memcpy(r + 27, banners + n * 25, 25);
    } else {
        pan = pan40 = panfit40();
        r = RULERROW + pan;
        memset(r, 0x8F, 40);
        memcpy(r + 7, banners + n * 25, 25);
    }
    redraw_screen();
    keyq_clear();
    fl38 |= 0x80;
    fl0b |= 0x40;
    return 1;
}

/* ---- the screen of menus and prompts ------------------------------------ */

/* 0x6980 CLS: the 80x32 tilemap, all blank. */
void scr_textmode(void)
{
    uint8_t *p;
    uint16_t n;
    textscr = 1;
    set_tilemap(1);
    dyn_n = 0;
    memset(DK_KIND, 0, 256);
    for (p = TMAP, n = 80 * 32; n; --n) {
        *p++ = ' ';
        *p++ = 0;
    }
    pr_row = pr_col = pr_lm = 0;
    pr_attr = 0;
}

/* 0x6927: ink from colour slot 0 (the paper colour), 1 (pen 1) or 2
 * (pen 2). */
void pr_ink(uint8_t slot)
{
    pr_attr = slot == 2 ? 2 : slot ? 0 : 8;
}

void pr_at(uint8_t row, uint8_t col)
{
    pr_row = row;
    pr_col = col;
}

/* 0x7D7C, RST 0x10: one character at the print position. */
void pr_char(uint8_t c)
{
    if (c == 0x0D) {
        pr_col = pr_lm;
        ++pr_row;
        return;
    }
    if (c == 0x08) {
        if (pr_col)
            --pr_col;
        else if (pr_row) {
            --pr_row;
            pr_col = SCR_COLS - 1;
        }
        return;
    }
    if (c < 0x20)
        return;
    /* As the ROM: after the last column the position waits there, and the
     * next character goes to the next row; a CR from there makes no empty
     * row. */
    if (pr_col == SCR_COLS) {
        pr_col = 0;
        ++pr_row;
    }
    if (pr_row < ROWS)
        put(pr_row, pr_col, c, pr_attr);
    ++pr_col;
}

/* 0x68A6: row r of spaces. */
void pr_clrrow(uint8_t r)
{
    uint8_t n;
    pr_at(r, 0);
    for (n = SCR_COLS; n; --n)
        pr_char(' ');
    pr_at(r, 0);
}

/* Rows r0 + 1 to r1 up one row, and row r1 blank. */
void pr_scroll(uint8_t r0, uint8_t r1)
{
    uint8_t *p = TMAP + (uint16_t)r0 * (SCR_COLS * 2);
    memmove(p, p + SCR_COLS * 2, (uint16_t)(r1 - r0) * (SCR_COLS * 2));
    pr_clrrow(r1);
}

/* The line sides of the cell at row, col, joined with sides. */
static void line_cell(uint8_t row, uint8_t col, uint8_t sides)
{
    uint8_t *p = TMAP + (((uint16_t)row * SCR_COLS + col) << 1);
    uint16_t t = p[0] | ((uint16_t)(p[1] & 1) << 8);
    if (t >= 256 && DK_KIND[t - 256] == KIND_LINE)
        sides |= DK_A[t - 256];
    t = dyn_tile(KIND_LINE, sides, 0);
    if (t)
        put(row, col, t, pr_attr);
}

/* A line across row from column c0 to c1, or down column from row r0 to
 * r1; where it meets another line the cell joins both. */
void pr_hline(uint8_t row, uint8_t c0, uint8_t c1)
{
    uint8_t c;
    for (c = c0; c <= c1; ++c)
        line_cell(row, c, (c > c0 ? LN_L : 0) | (c < c1 ? LN_R : 0));
}

void pr_vline(uint8_t col, uint8_t r0, uint8_t r1)
{
    uint8_t r;
    for (r = r0; r <= r1; ++r)
        line_cell(r, col, (r > r0 ? LN_U : 0) | (r < r1 ? LN_D : 0));
}

/* Character c at row, col of the screen of menus. */
void pr_put(uint8_t row, uint8_t col, uint8_t c)
{
    if (row < ROWS && col < SCR_COLS)
        put(row, col, c, pr_attr);
}

/* s from row, col, at most n rows; when it is longer, "..." and its end,
 * which holds the name of the file. */
void pr_tail(uint8_t row, uint8_t col, const char *s, uint8_t n)
{
    uint16_t len = strlen(s), room = (uint16_t)n * SCR_COLS - col;
    pr_at(row, col);
    if (len > room) {
        pr_cstr("...");
        s += len - (room - 3);
    }
    pr_cstr(s);
}

/* A line in the bottom row of the cells of row from column c0 to c1 (the
 * original's lines under its option lists, 0x7E40); a character printed
 * there later takes its cell back. */
void pr_uline(uint8_t row, uint8_t c0, uint8_t c1)
{
    uint8_t *p = TMAP + (((uint16_t)row * SCR_COLS + c0) << 1);
    for (; c0 <= c1; ++c0, p += 2) {
        uint16_t t = dyn_tile(KIND_ULINE, p[0], 0);
        if (t)
            put(row, c0, t, pr_attr);
    }
}

/* A box from row r0, column c0 to row r1, column c1. */
void pr_box(uint8_t r0, uint8_t c0, uint8_t r1, uint8_t c1)
{
    pr_hline(r0, c0, c1);
    pr_hline(r1, c0, c1);
    pr_vline(c0, r0, r1);
    pr_vline(c1, r0, r1);
}

/* 0xBAD4 on the screen of menus: window row s drawn at screen row r, its
 * first 80 characters. */
void pr_winrow(uint8_t s, uint8_t r)
{
    const uint8_t *src = ROW(s);
    uint8_t c;
    for (c = 0; c < SCR_COLS; ++c)
        put(r, c, *src++, 0);
}

void pr_str(const uint8_t *s)
{
    while (*s != 0xFF)
        pr_char(*s++);
}

/* A 0-ended string. */
void pr_cstr(const char *s)
{
    while (*s)
        pr_char(*s++);
}

void pr_strat(uint8_t row, uint8_t col, const uint8_t *s)
{
    pr_at(row, col);
    pr_str(s);
}

/* A text the original lays out for 32 columns, with the ROM's line wrap:
 * from row, col, each 32 characters on a row of their own. */
void pr_wrap32(uint8_t row, uint8_t col, const uint8_t *s)
{
    uint8_t n = 0;
    pr_at(row, col);
    while (*s != 0xFF) {
        if (n == 32) {
            n = 0;
            pr_at(++row, col);
        }
        pr_char(*s++);
        ++n;
    }
}

/* The length of a 0xFF-ended string. */
uint8_t pr_len(const uint8_t *s)
{
    uint8_t n = 0;
    while (s[n] != 0xFF)
        ++n;
    return n;
}

/* s in the middle of row. */
void pr_centre(uint8_t row, const uint8_t *s)
{
    pr_strat(row, (uint8_t)((SCR_COLS - pr_len(s)) >> 1), s);
}

/* 0x8197: n in decimal. */
void pr_num(uint16_t n)
{
    pr_num32(n);
}

void pr_num32(uint32_t n)
{
    char d[11], *p;
    ultoa(n, d, 10);
    for (p = d; *p; ++p)
        pr_char(*p);
}

/* 0x6724: the prompt cursor, then back over it. */
void li_prompt(void)
{
    uint8_t c = (SV_FLAGS2 & 8) ? 0x8F : 0x8C;
    if (SV_MODE & 2)
        c = 0x9E;
    if (fl0b & 0x10)
        c = 0x9F;
    pr_char(c);
    pr_char(0x08);
}

static void li_show(uint8_t c)
{
    pr_char(c);
    pr_char(0x08);
}

/* The field of line_input: one row from li_c to the right edge, showing
 * the part of the text from li_off; it scrolls to keep the cursor in it. */
static uint8_t li_r, li_c, li_w;
static uint16_t li_off;

/* 0x6895: the field drawn again, with the cursor at cur; the print
 * position at the cursor. */
static void li_draw(const uint8_t *buf, uint16_t have, uint16_t cur)
{
    uint8_t i;
    if (cur < li_off)
        li_off = cur;
    else if (cur - li_off >= li_w)
        li_off = cur - li_w + 1;
    for (i = 0; i < li_w; ++i) {
        uint16_t k = li_off + i;
        put(li_r, li_c + i, k < have ? buf[k] : ' ', pr_attr);
    }
    pr_row = li_r;
    pr_col = li_c + (uint8_t)(cur - li_off);
}

/* 0x6743: one-line input at the print position into buf, at most max
 * characters, have already there with the cursor after them. The original
 * wraps a long input over the rows below; here it stays in one row, which
 * scrolls. Ends on a key in the 0-ended list ends and returns it, with the
 * print position after the text; *len is the length. */
uint8_t line_input(uint8_t *buf, uint16_t max, uint16_t have, const uint8_t *ends, uint16_t *len)
{
    uint16_t cur = have;
    uint8_t k;
    const uint8_t *e;
    li_r = pr_row;
    li_c = pr_col;
    li_w = SCR_COLS - li_c;
    li_off = 0;
    buf[have] = ' ';
    li_draw(buf, have, cur);
    SV_MODE = 0;
    fl0b &= ~0x10;
    for (;;) {
        uint8_t shown = 0;
        blink_last = frames;
        blink_force = 1;
        for (;;) {
            if (blink_force || (uint8_t)(frames - blink_last) >= 16) {
                blink_force = 0;
                blink_last = frames;
                if (shown)
                    li_show(buf[cur]);
                else
                    li_prompt();
                shown ^= 1;
            }
            if (getkey())
                break;
        }
        k = key_last;
        li_show(buf[cur]);
        for (e = ends; *e; ++e)
            if (*e == k)
                goto done;
        if (k == 0x0F) {
            fl0b &= ~0x10;
            continue;
        }
        if (k == 0xC3) {
            fl0b ^= 0x10;
            SV_MODE = 0;
            continue;
        }
        if (k == 0x0C) {
            if (!cur)
                continue;
            memmove(buf + cur - 1, buf + cur, have - cur + 1);
            --cur;
            --have;
            li_draw(buf, have, cur);
            continue;
        }
        if (k == 0x08) {
            if (!cur)
                continue;
            li_draw(buf, have, --cur);
            continue;
        }
        if (k == 0x09) {
            if (cur == have)
                continue;
            li_draw(buf, have, ++cur);
            continue;
        }
        if (k < 0x20 || k >= 0xA0)
            continue;
        if (fl0b & 0x10) {
            fl0b &= ~0x10;
            if (k >= 0x6E)
                continue;
            k += 0x80;
        }
        if (li_digits && !isdigit(k))
            continue;
        if (have == max)
            continue;
        memmove(buf + cur + 1, buf + cur, have - cur + 1);
        buf[cur++] = k;
        ++have;
        li_draw(buf, have, cur);
        fl0b &= ~0x10;
        SV_MODE = 0;
    }
done:
    SV_MODE = 0;
    fl0b &= ~0x10;
    li_draw(buf, have, have);
    *len = have;
    return k;
}

/* 0x7D36: a number of up to four digits; ENTER, TRUE VIDEO, INV VIDEO and
 * EDIT end it. num_input32 takes up to digits digits (at most 7). */
uint8_t num_input32(uint32_t *n, uint8_t digits)
{
    static const uint8_t ends[] = { 0x0D, 0x04, 0x05, 0x07, 0 };
    uint8_t k, i;
    uint16_t len;
    uint32_t v = 0;
    li_digits = 1;
    k = line_input(numbuf, digits, 0, ends, &len);
    numlen = (uint8_t)len;
    for (i = 0; i < len && isdigit(numbuf[i]); ++i)
        v = v * 10 + (numbuf[i] & 0x0F);
    li_digits = 0;
    *n = v;
    return k;
}

uint8_t num_input(uint16_t *n)
{
    uint32_t v;
    uint8_t k = num_input32(&v, 4);
    *n = (uint16_t)v;
    return k;
}
