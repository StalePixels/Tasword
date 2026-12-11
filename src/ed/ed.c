/* The editor: start-up, the main loop, the key table, cursor movement,
 * scrolling, lines, tabs, margins, the help area and help page, pages and
 * goto line (TC1 of the original, 0xA400-0xCFFF). Typing, wrap and justify
 * are in fmt.c. Each routine carries the original's address. */
#include <ctype.h>
#include <string.h>
#include "mem/mem.h"
#include "ed.h"

uint8_t im_a;

extern const uint8_t gd_clr1[], gd_clr2[], gd_clr3[], gd_clr4[];
extern const uint8_t gd_helpline[24], gd_askline[], gd_askpage[];
extern uint8_t status_pan;
void blink_reset(void);
void *files_menu(void);
void *files_startload(void);

/* 0xC014: the cursor's place in the window. */
uint8_t *cur_addr(void)
{
    return wintop + curcol + ((uint16_t)currow << 7);
}

static uint8_t *row_of(uint8_t *p)
{
    return (uint8_t *)((uint16_t)p & 0xFF80);
}

void no_fulldraw(void)  { fl0b &= ~0x40; }     /* 0xC225 */
void fulldraw(void)     { fl0b |= 0x40; }      /* 0xC423 */
void keep_ext(void)     { fl0b |= 0x80; }      /* 0xADCA */

/* 0xA4BF: extend mode off. The interrupt shows the status row FLASH while
 * extend mode is on (0xA4C3). */
void extoff(void)
{
    SV_MODE &= ~1;
    keep_ext();
}

/* 0xC171 */
void draw_curline(void)
{
    draw_row(currow + helprows);
}

/* 0xAC53, 0xAC56: 1 (carry) when col is outside the margins; im_a is
 * col - lmargin. */
uint8_t in_margins_a(uint8_t col)
{
    if ((uint8_t)(rmargin - 1) < col)
        return 1;
    im_a = col - lmargin;
    return col < lmargin;
}

uint8_t in_margins(void)
{
    return in_margins_a(curcol);
}

/* 0xAC4C */
void k_linestart(void)
{
    curcol = lmargin;
}

/* 0xC7A8: 1 (Z) when the cursor line is spaces between the margins. */
uint8_t line_blank(void)
{
    const uint8_t *p = wintop + ((uint16_t)currow << 7) + lmargin;
    uint8_t n = width;
    while (n--)
        if (*p++ != ' ')
            return 0;
    return 1;
}

uint8_t err_full(void) { return err_show(BN_FULL); }   /* 0xCC02 */
uint8_t err_top(void)  { return err_show(BN_TOP); }    /* 0xCC07 */

/* 0xB81C: 0 (NC) when the gap can take the whole window back. */
uint8_t room(void)
{
    uint32_t gap = gaphi - gaplo;
    uint16_t need = 0;
    uint8_t n, *row = wintop;
    if (gap >= (uint16_t)WINROWS_FULL * 129 + 1)
        return 0;
    for (n = winrows; n; --n) {
        need += linelen(row) + 1;
        row += 128;
    }
    return gap < need + 1;
}

/* 0xB862: FILE FULL when there is not room. */
uint8_t need_room(void)
{
    if (!room())
        return 0;
    return err_full();
}

/* 0xCB63: 1 (carry) when n bytes do not fit in the gap. */
uint8_t gapfits(uint32_t n)
{
    return gaphi - gaplo < n;
}

/* 0xCABB, 0xCACE */
static void win_up(void)
{
    memmove(wintop, wintop + 128, LASTROW - wintop);
}

static void win_down(void)
{
    memmove(wintop + 128, wintop, LASTROW - wintop);
}

/* The text rows on screen after a scroll (the original moves the screen
 * bytes and draws the new row, 0xBA85 and 0xBA91). */
static void draw_textrows(void)
{
    uint8_t s;
    for (s = helprows; s < helprows + winrows; ++s)
        draw_row(s);
}

/* 0xCAEA: the window moves up one line; the cursor stays on its line. */
uint8_t scroll_up(void)
{
    if (!topline)
        return err_top();
    if (textend != gaphi && gapfits(linelen(LASTROW) + 2))
        return err_full();
    pushrowdn(LASTROW);
    win_down();
    pullrowup(wintop);
    if (!(fl0c & 4))
        draw_textrows();
    if ((uint8_t)(winrows - 1) != currow)
        ++currow;
    return 0;
}

/* 0xCB29: the window moves down one line. */
uint8_t scroll_dn(void)
{
    if (gapfits(linelen(wintop) + 2))
        return err_full();
    pushrow(wintop);
    win_up();
    pullrow(LASTROW);
    if (!(fl0c & 4))
        draw_textrows();
    if (currow)
        --currow;
    return 0;
}

/* 0xCAE3, 0xCB22 */
static void k_scrollup(void)
{
    if (scroll_up())
        return;
    no_fulldraw();
}

static void k_scrolldn(void)
{
    if (scroll_dn())
        return;
    no_fulldraw();
}

/* 0xCB6F */
uint8_t k_right(void)
{
    no_fulldraw();
    if (curcol != 0x7F) {
        ++curcol;
        return 0;
    }
    return cb7d();
}

uint8_t cb7d(void)
{
    if (k_down())
        return 1;
    curcol = lmargin;
    return 0;
}

/* 0xB758 */
void next_line(void)
{
    cb7d();
}

/* 0xCB88: down; scrolls at the last row, or four rows before it when the
 * screen edge scroll setting is N (0x5C0B bit 5 clear). */
uint8_t k_down(void)
{
    no_fulldraw();
    ++currow;
    if (currow != winrows) {
        if (fl0b & 0x20)
            return 0;
        if ((uint8_t)(winrows - 4) >= currow)
            return 0;
        if (gapfits(linelen(LASTROW) + 2))
            return 0;
    }
    if (!scroll_dn())
        return 0;
    currow = winrows - 1;
    wrap_end();
    return 1;
}

/* 0xCBB3 */
uint8_t k_left(void)
{
    no_fulldraw();
    if (curcol) {
        --curcol;
        return 0;
    }
    if (k_up())
        return 1;
    curcol = rmargin - 1;
    return 0;
}

/* 0xCBCC */
uint8_t k_up(void)
{
    uint8_t c;
    no_fulldraw();
    if (currow == 0) {
        c = scroll_up();
        currow = 0;
        return c;
    }
    --currow;
    if (fl0b & 0x20)
        return 0;
    if ((uint8_t)(currow + 1) >= 4)
        return 0;
    if (!topline)
        return 0;
    return scroll_up();
}

/* 0xA93C: left until inside the margins. */
uint8_t a93c(void)
{
    do {
        if (k_left())
            return 1;
    } while (in_margins());
    return 0;
}

/* 0xC95B: right until inside the margins, to the end of the text at its end.
 * Returns the Z flag (1 when the cursor is at the left margin). */
static uint8_t cur_right_wrap(void)
{
    do {
        if (k_right()) {
            k_textend();
            return 1;
        }
    } while (in_margins());
    return im_a == 0;
}

/* 0xC3E9: the cursor row is deleted; the rows below move up and the next
 * after-gap line comes into the last row. */
void del_winline(void)
{
    uint8_t col = curcol, *p;
    curcol = 0;
    p = wintop + ((uint16_t)currow << 7);
    if (p != LASTROW)
        memmove(p, p + 128, LASTROW - p);
    pullrow(LASTROW);
    curcol = col;
}

/* 0xC4C5: a blank row is made at the cursor. */
uint8_t ins_winline(void)
{
    uint8_t *p;
    if (k_down())
        return 1;
    k_up();
    if (!room())
        pushrowdn(LASTROW);
    else {
        if (gaphi != textend)
            return err_full();
        if (linelen(LASTROW))
            return err_full();
    }
    p = wintop + ((uint16_t)currow << 7);
    if (p != LASTROW)
        memmove(p + 128, p, LASTROW - p);
    return 0;
}

/* 0xC51A */
uint8_t ins_blank(void)
{
    if (ins_winline())
        return 1;
    memset(row_of(cur_addr()), ' ', 128);
    k_linestart();
    return 0;
}

/* 0xC510, 0xC532 */
static void k_insline(void)
{
    fl0c |= 4;
    ins_blank();
    fulldraw();
}

static void k_split(void)
{
    fl0c |= 4;
    split();
    fulldraw();
}

/* 0xC53C: a line is inserted below; the text from the cursor to the right
 * margin moves to it, at the left margin, leading spaces dropped. */
uint8_t split(void)
{
    uint8_t *src, *dst, n, skip = 1, a;
    if (in_margins())
        return 1;
    edtmp = curcol;
    if (k_down())
        return 1;
    if (ins_blank())
        return k_up();
    dst = cur_addr();
    curcol = edtmp;
    --currow;
    src = cur_addr();
    for (n = rmargin - curcol; n; --n) {
        a = *src;
        *src++ = ' ';
        if (skip) {
            if (a == ' ')
                continue;
            skip = 0;
        }
        *dst++ = a;
    }
    return 0;
}

/* 0xC3D0: the rows from the cursor row down. */
void draw_below(void)
{
    uint8_t s = currow + helprows;
    if (s < 2) {
        redraw_screen();
        return;
    }
    for (; s != SR_RULER; ++s)
        draw_row(s);
}

/* 0xC39F */
void mark_gone(uint8_t c)
{
    if (c == 0xF0)
        mark_f0 = 0;
    else if (c == 0xF1)
        mark_f1 = 0;
}

/* 0xC3B0: EXT DELETE keeps the line for undelete. */
static void k_delline(void)
{
    uint8_t *r = row_of(cur_addr());
    mark_gone(r[0]);
    NAMEBUF[0] = 0xFF;
    memcpy(NAMEBUF + 1, r, 128);
    no_fulldraw();
    del_winline();
    keep_ext();
    draw_below();
}

/* 0xBFD5: EXT Z */
static void k_undelete(void)
{
    no_fulldraw();
    extoff();
    if (NAMEBUF[0] != 0xFF)
        return;
    if (ins_winline())
        return;
    curcol = 0;
    memcpy(cur_addr(), NAMEBUF + 1, 128);
    draw_below();
}

/* 0xAC64-0xAC9F: header and footer lines. */
static void k_gethf(uint8_t *line)
{
    if (ins_blank())
        return;
    memcpy(row_of(cur_addr()), line, 128);
    extoff();
    fulldraw();
}

static void k_puthf(uint8_t *line)
{
    memcpy(line, row_of(cur_addr()), 128);
    del_winline();
    extoff();
}

/* 0xC5D2: EXT right, to the column after the line's last character. */
void k_lineend(void)
{
    uint8_t b = width;
    curcol = rmargin - 1;
    if (*cur_addr() != ' ')
        return;
    for (--b; b; --b) {
        --curcol;
        if (*cur_addr() != ' ') {
            ++curcol;
            return;
        }
    }
}

/* 0xACB8: EXT down, to the end of the text. */
void k_textend(void)
{
    uint8_t rm, lm;
    if (need_room())
        return;
    border(set_border2);
    rm = rmargin;
    rmargin = 0x80;
    lm = lmargin;
    lmargin = 0;
    currow = winrows;
    curcol = 0;
    flushwin();
    fl38 &= ~4;
    if (textend != gaphi) {
        uint32_t n = textend - gaphi;
        st_moveup(gaphi + 1, gaplo, n);
        gaplo += n;
        topline += linesbelow;
    }
    linesbelow = 0;
    gaphi = textend;
    fillwin();
    currow = winrows - 1;
    fl0c |= 4;
    for (;;) {
        if (!line_blank())
            break;
        if (scroll_up()) {
            k_wordl();
            break;
        }
    }
    lmargin = lm;
    rmargin = rm;
    k_lineend();
    fl38 &= ~0x80;
    fulldraw();
    extoff();
}

/* 0xC02F */
static void home(void)
{
    curcol = lmargin;
    currow = 0;
    topline = 0;
}

/* 0xC583: EXT up, to the start of the text. */
uint8_t k_textstart(void)
{
    uint32_t n;
    if (need_room())
        return 1;
    border(set_border2);
    linesbelow += topline;
    home();
    if (textstart == gaplo)
        return 0;
    flushwin();
    n = gaplo - textstart;
    st_movedn(gaplo - 1, gaphi, n);
    gaphi -= n;
    textstart = gaplo = TEXT_BASE;
    fl38 |= 4;
    fillwin();
    return 0;
}

/* 0xAD88, 0xADAE: a window height up or down. */
static void k_fastup(void)
{
    uint8_t r;
    if (need_room())
        return;
    if (!topline) {
        err_top();
        return;
    }
    r = currow;
    currow = 0;
    flushwin();
    currow = winrows;
    fillwin();
    currow = r;
    keep_ext();
}

static void k_fastdn(void)
{
    uint8_t r;
    if (need_room())
        return;
    r = currow;
    currow = winrows;
    flushwin();
    currow = 0;
    fillwin();
    currow = r;
    keep_ext();
}

/* 0xABCD: EXT T */
uint8_t k_wordl(void)
{
    for (;;) {
        keep_ext();
        if (*cur_addr() == ' ' || curcol == lmargin)
            break;
        if (a93c())
            return 1;
    }
    do {
        if (a93c())
            return 1;
    } while (*cur_addr() == ' ');
    return 0;
}

/* 0xC06D: returns Z (1) to stop. */
static uint8_t c06d(void)
{
    if (!cur_right_wrap())
        return 0;
    return !(fl38 & 0x20);
}

/* 0xC047: EXT Y */
static void k_wordr(void)
{
    for (;;) {
        keep_ext();
        if (*cur_addr() == ' ' || curcol == (uint8_t)(rmargin - 1))
            break;
        if (c06d())
            return;
    }
    do {
        if (c06d())
            break;
    } while (*cur_addr() == ' ');
    draw_curline();
}

/* 0xAB73: 1 (carry) when the cursor column is not a tab stop. */
static uint8_t tab_at(void)
{
    uint8_t i;
    if (curcol == lmargin)
        return 0;
    for (i = 0; ; ++i) {
        if (tabs[i] == 0xFE)
            return 1;
        if (tabs[i] == curcol)
            return 0;
    }
}

/* 0xAB60: SYM D */
static void k_tab(void)
{
    for (;;) {
        if (k_right()) {
            k_textend();
            return;
        }
        if (in_margins())
            continue;
        if (!tab_at())
            break;
    }
    draw_curline();
}

/* 0xAB89-0xABC1: tab stops. */
static void k_tabset(void)
{
    uint8_t i;
    if (in_margins())
        return;
    for (i = 0; tabs[i] != 0xFE; ++i)
        if (tabs[i] == 0xFF) {
            tabs[i] = curcol;
            return;
        }
}

static void k_tabclr(void)
{
    uint8_t i;
    if (in_margins())
        return;
    for (i = 0; tabs[i] != 0xFE; ++i)
        if (tabs[i] == curcol) {
            tabs[i] = 0xFF;
            return;
        }
}

static void k_tabnone(void)
{
    uint8_t i;
    for (i = 0; tabs[i] != 0xFE; ++i)
        tabs[i] = 0xFF;
}

void k_tabreset(void)
{
    memcpy(tabs, set_tabs, 20);
}

/* 0xAC13 */
void set_width(void)
{
    width = rmargin - lmargin;
}

/* 0xABEF, 0xAC02, 0xCAAF: margins. */
static void k_rmargin(void)
{
    if (curcol < (uint8_t)(lmargin + 1))
        return;
    rmargin = curcol + 1;
    set_width();
}

static void k_lmargin(void)
{
    if ((uint8_t)(rmargin - 1) < (uint8_t)(curcol + 1))
        return;
    lmargin = curcol;
    set_width();
}

void k_clrmargins(void)
{
    lmargin = set_lmargin;
    rmargin = set_rmargin;
    set_width();
}

/* 0xAC32: up to the first line of the paragraph. */
static void para_start(void)
{
    for (;;) {
        if (k_up())
            break;
        if (*cur_addr() == ' ')
            break;
    }
    if (line_blank())
        k_down();
}

/* 0xBC76: the cursor line's place in its page, cursor to the left margin. */
static uint8_t page_pos(void)
{
    uint32_t h;
    k_linestart();
    h = topline + currow;
    while (h >= set_pagelines)
        h -= set_pagelines;
    return (uint8_t)h;
}

/* 0xBC07: EXT Q */
static void k_pagestart(void)
{
    uint8_t b = page_pos();
    if (b) {
        do {
            if (k_up())
                break;
        } while (--b);
        if (!currow)
            scroll_up();
    }
    extoff();
}

/* 0xBC64: EXT A */
static void k_nextpage(void)
{
    uint8_t b = set_pagelines - page_pos();
    do {
        if (k_down())
            break;
    } while (--b);
    keep_ext();
}

/* 0xBC20: EXT E, DELETE PARAGRAPH with Y. */
static void k_delpara(void)
{
    uint8_t k;
    uint8_t blank = line_blank();
    k_linestart();
    if (blank)
        goto out;
    for (;;) {
        rulermsg = 3;
        extoff();
        flash_rows |= 1;
        redraw();
        cursor_on();
        rulermsg = 0;
        k = waitkey();
        flash_rows &= ~1;
        k &= 0xDF;
        if (k == 'Y')
            break;
        if (k == 'N') {
            extoff();
            return;
        }
    }
    para_start();
    do
        del_winline();
    while (*cur_addr() != ' ');
    if (line_blank())
        del_winline();
out:
    extoff();
    fulldraw();
}

/* 0xADCF: a key that is b or c (in capitals) or EDIT; 1 (carry) for ENTER. */
uint8_t ask_key(uint8_t b, uint8_t c, uint8_t *k)
{
    for (;;) {
        uint8_t a = toupper(waitkey());
        *k = a;
        if (a == b || a == c || a == 0x07)
            return 0;
        if (a == 0x0D)
            return 1;
    }
}

/* 0xAD40: EXT X, CLEAR TEXT FILE. */
static void k_clear(void)
{
    uint8_t k;
    extoff();
    scr_textmode();
    pr_centre(1, gd_clr1);
    pr_strat(6, 32, gd_clr2);
    pr_strat(9, 24, gd_clr3);
    pr_strat(11, 24, gd_clr4);
    while (ask_key('Y', 'N', &k))
        ;
    if (k == 'N')
        return;
    clear_text();
    clrhf();
    fillwin();
}

/* 0xB3EA: to line n (0-based). */
static void goto_line(uint32_t n)
{
    if (n < 8) {
        k_textstart();
        currow = (uint8_t)n;
        return;
    }
    border(set_border2);
    flushwin();
    if (n == topline) {
        fillwin();
        return;
    }
    if (n < topline) {
        /* 0xB42C: lines move from before the gap to after it. */
        uint32_t z = topline - n + 1, m;
        taddr_t a = gaplo - 1;
        topline = n;
        linesbelow += z - 1;
        for (;;) {
            a = st_findb(a, 0);
            if (!--z)
                break;
            --a;
        }
        m = gaplo - 1 - a;
        if (m)
            st_movedn(gaplo - 1, gaphi, m);
        gaphi -= m;
        gaplo = a + 1;
    } else {
        /* 0xB4F1: lines move from after the gap to before it. The original
         * makes the line count with CPL and NEG, which is 256 out when the
         * distance is a multiple of 256; the port counts right. */
        uint32_t z = n - topline, m;
        taddr_t a = gaphi + 1;
        if (linesbelow < z) {
            fillwin();
            err_show(BN_NOLINE);
            return;
        }
        linesbelow -= z;
        topline = n;
        for (;;) {
            a = st_findf(a, 0) + 1;
            if (!--z)
                break;
        }
        m = a - gaphi - 1;
        st_moveup(gaphi + 1, gaplo, m);
        gaplo += m;
        gaphi = a - 1;
    }
    currow = winrows >> 1;
    fillwin();
}

/* 0xB3CD, 0xB39D: EXT L, EXT P. */
static void k_goto(uint8_t page)
{
    uint8_t k;
    uint32_t n;
    extoff();
    if (need_room())
        return;
    scr_textmode();
    pr_strat(4, 24, page ? gd_askpage : gd_askline);
    pr_at(4, 44);
    /* The original takes four digits; the text can now have more lines. */
    k = num_input32(&n, 7);
    if (k != 0x0D)
        return;
    if (!n)
        return;
    if (page)
        n = (n - 1) * set_pagelines + 1;
    goto_line(n - 1);
}

/* ---- the help area -------------------------------------------------- */

/* In the 40-column mode each help page shows in two halves: the half on
 * show (0 or 1) of the page at helpofs. */
static uint8_t help40half;

/* 0xA48E: the place of the help rows shown, in HELP_PAGE. */
static uint16_t helpaddr(void)
{
    return (uint16_t)helpofs * HELP_W;
}

/* 0xA96D: n help rows of w from ofs into window rows from dst. */
static void copyrows(uint16_t ofs, uint8_t *dst, uint8_t n, uint8_t w)
{
    while (n--) {
        pg_get(HELP_PAGE, ofs, dst, w);
        ofs += w;
        dst += 128;
    }
}

/* 0xA965: the help rows on show, laid out for the display mode. */
void helpfill(void)
{
    if (fl0c & 8)
        copyrows(helpaddr(), WIN, 6, HELP_W);
    else
        copyrows(HELP40_OFS + ((uint16_t)(helpofs * 2 + help40half * 6) * HELP40_W), WIN, 6, HELP40_W);
}

/* 0xA479: EXT 3 */
static void helpget(void)
{
    if (need_room())
        return;
    if (!(fl76 & 1))
        return;
    copyrows(helpaddr(), wintop, 6, HELP_W);
}

/* 0xA49E: EXT 4 */
static void helpput(void)
{
    uint8_t n;
    uint16_t d;
    uint8_t *s;
    if (!(fl76 & 1) || !helprows)
        return;
    d = helpaddr();
    s = wintop;
    for (n = 6; n; --n) {
        pg_put(HELP_PAGE, d, s, HELP_W);
        d += HELP_W;
        s += 128;
    }
    helpfill();
}

/* 0xA946, 0xA955: TRUE VIDEO, INV VIDEO */
static void helpback(void)
{
    if (!helprows)
        return;
    if (!(fl0c & 8) && help40half) {
        help40half = 0;
        a9e3();
        return;
    }
    if (!helpofs)
        return;
    helpofs -= 6;
    help40half = (fl0c & 8) ? 0 : 1;
    a9e3();
}

static void helpfwd(void)
{
    if (!helprows)
        return;
    if (!(fl0c & 8) && !help40half) {
        help40half = 1;
        a9e3();
        return;
    }
    if (helpofs == 30)
        return;
    helpofs += 6;
    help40half = 0;
    a9e3();
}

/* 0xA9D3, 0xA9E3 */
void a9d3(void)
{
    wintop = ROW(HELPROWS_ON);
    helprows = HELPROWS_ON;
    winrows = WINROWS_HELP;
    a9e3();
}

void a9e3(void)
{
    helpfill();
    if (fl0c & 8)
        memcpy(BARROW, helpbar, HELP_W);
    else
        memcpy(BARROW, helpbar40 + help40half * HELP40_W, HELP40_W);
}

/* 0xA97B */
static void helpoff(void)
{
    uint8_t n;
    if (!helprows)
        return;
    wintop = WIN;
    helprows = 0;
    winrows = WINROWS_FULL;
    for (n = 7; n; --n) {
        win_up();
        pullrow(LASTROW);
    }
}

/* 0xA99C */
static void helpon(void)
{
    uint16_t need = 0;
    uint8_t n, *row = RULERROW;
    for (n = 7; n; --n) {
        row -= 128;
        need += linelen(row) + 1;
    }
    if (gapfits(need))
        return;
    for (n = 7; n; --n) {
        pushrowdn(LASTROW);
        win_down();
    }
    if (currow >= WINROWS_HELP)
        currow = WINROWS_HELP - 1;
    a9d3();
}

/* 0xCA49: EXT 1 */
static void helptog(void)
{
    if (need_room())
        return;
    if (helprows)
        helpoff();
    else
        helpon();
}

/* 0xCAA5 */
static void helpshow(uint8_t ofs)
{
    helpsave = helpofs;
    helpofs = ofs;
    help40half = 0;
    helpfill();
    fulldraw();
}

/* 0xCA8B */
static void helpback_saved(void)
{
    helpofs = helpsave;
    helpfill();
    fulldraw();
}

/* 0xCA57: SYM S */
static void k_charset2(void)
{
    if (need_room())
        return;
    fl0b |= 0x10;
    cursorch = 0x9F;
    if (helprows)
        helpshow(0x1E);
}

/* 0xCA6D */
static void charset2_key(uint8_t k)
{
    if (k != 0x0D) {
        if (k < 0x20 || k >= 0x6E)
            return;
        overtype(k + 0x80);
    }
    if (!(fl0b & 8))
        wrap_end();
    fl0b &= ~0x10;
    if (helprows)
        helpback_saved();
}

/* 0xCA97: GRAPH */
static void k_graph(void)
{
    if (!helprows) {
        fulldraw();
        return;
    }
    if (!(SV_MODE & 2))
        helpback_saved();
    else
        helpshow(0x18);
}

/* 0xC087: EDIT, the full help page. */
static void helppage_k(void)
{
    uint8_t col, row, save0c, k;
    if (need_room())
        return;
    flushwin();
    col = curcol;
    row = currow;
    helppage = 0;
    curcol = 0;
    if (pgbrk)
        pgbrk = 0xFF;
    for (;;) {
        memset(WIN, ' ', ROWS * 128);
        /* 28 of the 36 help rows: the first 28, or the last 28. */
        copyrows(helppage ? 8 * HELP_W : 0, WIN, 28, HELP_W);
        memcpy(STATROW + SCR_COLS - 24, gd_helpline, 24);
        extoff();
        save0c = fl0c;
        fl0c |= 8;
        status_pan = 0;
        redraw_screen();
        fl0c = save0c;
        for (;;) {
            while (!getkey())
                ;
            k = key_last;
            if (k == 0x07 || k == 0x0D)
                break;
        }
        if (k == 0x0D)
            break;
        helppage ^= 3;
    }
    if (pgbrk == 0xFF)
        pgbrk = 1;
    curcol = col;
    currow = row;
    if (helprows)
        a9e3();
    fillwin();
}

/* 0xB36A */
void b36a(void)
{
    memcpy(statusbuf, status_tpl, 64);
    cursorch = set_cursor;
}

/* 0xB2DD: start-up of the editor. tasprint.bin is left out. TC4.BIN, the
 * word check of EXT W, is part of bank spell: 0x5C38 bit 6 says it is
 * there, as the original sets it when it loads the file (0xB31C). */
static void ed_startup(void)
{
    fl38 |= 0x40;
    pg_wr(MOVE_PAGE, LASTNAME_OFS, 0);
    SV_REPPER = 2;
    k_clrmargins();
    k_tabreset();
    blankwin();
    scr_palette();
    clear_text();
    b36a();
}

/* ---- the key table and the main loop -------------------------------- */

static void k_pgbrk(void)  { pgbrk ^= 1; }                  /* 0xA934 */
/* 0xA5D2; the help rows are laid out again for the new mode. */
static void k_winsize(void)
{
    fl0c ^= 8;
    SV_REPPER = 2;
    help40half = 0;
    if (helprows)
        a9e3();
}
static void k_rj(void)     { fl0c ^= 0x10; }                /* 0xA7D7 */
static void k_wrap(void)   { fl0b ^= 4; }                   /* 0xAD80 */
static void k_insert(void) { fl0c ^= 0x20; }                /* 0xC03F */
static void k_autoins(void) { fl0c &= ~0x20; autoins ^= 1; } /* 0xB5AB */
static void k_extend(void) { keep_ext(); }                  /* 0xA4C3 */
static void k_linestart_k(void) { k_linestart(); }
static void k_left_k(void)  { k_left(); }
static void k_right_k(void) { k_right(); }
static void k_up_k(void)    { k_up(); }
static void k_down_k(void)  { k_down(); }
static void k_textstart_k(void) { k_textstart(); }
static void k_wordl_k(void) { k_wordl(); }
static void k_gethead(void) { k_gethf(HEADLINE); }
static void k_getfoot(void) { k_gethf(FOOTLINE); }
static void k_puthead(void) { k_puthf(HEADLINE); }
static void k_putfoot(void) { k_puthf(FOOTLINE); }
static void k_gotoline(void) { k_goto(0); }
static void k_gotopage(void) { k_goto(1); }

typedef void (*keyfn_t)(void);

typedef struct {
    uint8_t key;
    keyfn_t fn;
} keyent_t;

void *spell_tc4(void);

/* 0xB37C: EXT W, the word at the cursor checked with TC4 (bank spell):
 * the cursor goes to the word's start, and the banner says whether the
 * word is in the dictionary. */
static void k_chkword(void)
{
    if (!(fl38 & 0x40) || *cur_addr() == ' ')
        return;
    if (!k_wordl())
        k_wordr();
    *(uint8_t **)0x5AE6 = cur_addr();
    err_show(sp_far16(spell_tc4, SP_BANK16(SPELL_BANK)) ? BN_FOUND : BN_NOTFOUND);
}

/* 0xC967, in the original's order. */
static const keyent_t keytab[] = {
    { 0x0E, k_extend }, { 0x0D, k_enter }, { 0x07, helppage_k }, { 0x06, no_fulldraw },
    { 0x04, helpback }, { 0x05, helpfwd }, { 0x08, k_left_k }, { 0x0A, k_down_k },
    { 0x0B, k_up_k }, { 0x09, k_right_k }, { 0x0C, k_delleft }, { 0xCD, k_tab },
    { 0xC8, k_right_txt }, { 0xCC, k_scrolldn }, { 0xCB, k_scrollup }, { 0xAC, k_insline },
    { 0xC7, k_left_txt }, { 0xC3, k_charset2 }, { 0xC5, k_split }, { 0xC9, k_centre },
    { 0xC6, k_delunder }, { 0x11, helptog }, { 0x13, helpget }, { 0x14, helpput },
    { 0x15, k_getfoot }, { 0x16, k_gethead }, { 0x17, k_puthead }, { 0x02, k_putfoot },
    { 0xE3, k_nextpage }, { 0xC4, k_markstart }, { 0xE0, k_copy }, { 0xE4, k_delblk },
    { 0xB4, k_delpara }, { 0xBC, k_fastdn }, { 0xBD, k_fastup }, { 0xBB, k_hardrej },
    { 0xB0, k_rejpara }, { 0xB1, k_rejline }, { 0xC0, k_gotoline }, { 0xA7, k_move },
    { 0xA6, k_findnext }, { 0xBE, k_copykeep }, { 0xAD, k_gotopage }, { 0xB2, k_pagestart },
    { 0xBA, k_find }, { 0xE5, k_saveblk }, { 0xA5, k_wordl_k }, { 0xC2, k_unjust },
    { 0xE1, k_markend }, { 0xB9, k_clear }, { 0xC1, k_wordr }, { 0xB8, k_undelete }, { 0xB3, k_chkword },
    { 0x19, helppage_k },
    { 0x1A, keep_ext }, { 0x1D, k_linestart_k }, { 0x1E, k_textend }, { 0x1F, k_textstart_k },
    { 0x00, k_lineend }, { 0x18, k_delline }, { 0xA9, k_lmargin }, { 0xCF, k_rmargin },
    { 0xD0, k_clrmargins }, { 0xDC, k_pgbrk }, { 0xDA, k_winsize }, { 0xD8, k_tabnone },
    { 0xBF, k_insert }, { 0xAE, k_tabclr }, { 0xAA, k_tabset }, { 0xAB, k_tabreset },
    { 0xDD, k_lower }, { 0xDE, k_upper }, { 0xDF, k_autoins }, { 0xD6, k_rj },
    { 0xB6, k_wrap },
};

/* 0xC8FB */
void dispatch(uint8_t k)
{
    uint8_t i;
    if (fl0b & 0x10) {
        charset2_key(k);
        return;
    }
    if (k >= 0x1B) {
        if (k == 0x1B) {
            type_char(0x1F);
            return;
        }
        if (k == 0x1C) {
            type_char(0xF5);
            return;
        }
        if (k < 0x20)
            goto lookup;
        if (k < 0xA0) {
            if (need_room())
                return;
            if (!(SV_MODE & 2)) {
                type_char(k);
                return;
            }
            overtype(k);
            SV_MODE &= ~2;
            k_graph();
            return;
        }
    }
    if (k == 0x0F) {
        k_graph();
        return;
    }
    if (SV_MODE & 2)
        return;
lookup:
    if (k != 0xC3)
        wrap_end();
    for (i = 0; i < sizeof(keytab) / sizeof(keytab[0]); ++i)
        if (keytab[i].key == k) {
            keytab[i].fn();
            return;
        }
}

/* 0xC851: blink the cursor until a key comes, do it, redraw. Returns when
 * SYM A asks for the main menu. */
static void mainloop(void)
{
    uint8_t k, pan;
    fl0b &= ~1;
    border(set_border1);
full:
    redraw();
    for (;;) {
        do
            blinkcur();
        while (!getkey());
        k = key_last;
        if (fl38 & 0x80) {
            fl38 &= ~0x80;
            statusline();
            draw_row(SR_RULER);
        }
        if (k == 0xE2) {
            /* 0xC078 */
            if (need_room())
                continue;
            cursor_off();
            flushwin();
            stats();
            return;
        }
        blink_reset();
        fulldraw();
        cursor_off();
        dispatch(k);
        border(set_border1);
        fl0c &= ~0x80;
        fl38 |= 0x20;
        k = fl0b & 0x80;
        fl0b &= ~0x81;
        if (!k)
            extoff();
        fl0c &= ~4;
        if (fl0b & 0x40)
            goto full;
        if (fl0c & 8) {
            pan = panfit80();
            if (pan != pan80)
                goto full;
        } else {
            pan = panfit40();
            if (pan != pan40)
                goto full;
        }
        /* 0xC8DC */
        statusline();
        draw_row(SR_STATUS);
        pgbrk_draw();
    }
}

/* 0xA466 then the menu loop 0x6672: the editor, the main menu, back,
 * until main menu B. */
void *ed_main(void)
{
    uint8_t r;
    ed_startup();
    keyq_clear();
    if (helprows)
        a9d3();
    fillwin();
    /* A file named on the command line is loaded as main menu L loads it,
     * with its screens and errors; the editor follows. */
    if (tw_arg) {
        flushwin();
        stats();
        if ((uint8_t)(uint16_t)sp_far16(files_startload, SP_BANK16(FILES_BANK)) == 1) {
            b36a();
            if (helprows)
                a9e3();
        }
        fillwin();
    }
    for (r = 0; ; r = 1) {
        mainloop();
        /* 0x6675: after a return from the menu, IM 2 is set up again and the
         * key queue emptied before the menu shows. */
        if (r)
            keyq_clear();
        do {
            r = (uint8_t)(uint16_t)sp_far16(files_menu, SP_BANK16(FILES_BANK));
            /* 0x6687: into BASIC. The dot command ends: main puts back
             * what the program changed (mem_end) and returns to NextZXOS. */
            if (!r)
                return 0;
        } while (r != 1);
        /* 0xA45A */
        b36a();
        if (helprows)
            a9e3();
        fillwin();
    }
}
