/* Typing, word wrap, auto-insert, justify, rejustify, centre and the
 * character commands (TC1 of the original). Each routine carries the
 * original's address; the comments say what the original does where the C
 * alone does not show it. */
#include <ctype.h>
#include <string.h>
#include "ed.h"

uint8_t *cmp_end;
static uint8_t ff_col;
static uint8_t *ff_ptr;

/* 0xB7B1: one of : - ; ? . , ! */
uint8_t is_punct(uint8_t c)
{
    return c == ':' || c == '-' || c == ';' || c == '?' || c == '.' || c == ',' || c == '!';
}

/* 0xB811: the wrap is no longer pending. */
void wrap_end(void)
{
    cursorch = set_cursor;
    fl0b &= ~8;
}

/* 0xB789: a blank line is opened at the cursor. */
static void b789(void)
{
    fl0c |= 4;
    ins_blank();
    fulldraw();
}

/* 0xB780 */
static void b780(void)
{
    next_line();
    if (fl0c & 0x20)
        b789();
}

/* 0xB75E: the cursor reached the right margin. With word wrap on, the wrap
 * waits for the next key; the cursor goes to the next line, opening one in
 * insert mode. */
void wrap_arm(uint8_t c)
{
    if (!(fl0b & 4)) {
        fl0b |= 8;
        cursorch = 0x8F;
        if (c == ' ')
            wrapstate = 0;
        else if (is_punct(c))
            wrapstate = 3;
        else
            wrapstate = 1;
    }
    b780();
}

/* 0xB795: ENTER */
void k_enter(void)
{
    uint8_t ins;
    if (autoins & 1) {
        next_line();
        b789();
        return;
    }
    ins = fl0c & 0x20;
    fl0c |= 4;
    if (ins) {
        b780();
        return;
    }
    fl0c &= ~4;
    k_linestart();
    k_down();
}

/* 0xC100: the part-word at the end of the line above moves down to the
 * cursor at the left margin; the cursor goes after it. */
static void wrap_word(void)
{
    uint8_t *dst, *p, col, row;
    uint16_t c, n;
    no_fulldraw();
    dst = cur_addr();
    col = curcol;
    row = currow;
    k_wordl();
    p = cur_addr();
    curcol = col;
    currow = row;
    c = 0;
    do {
        if (++c & 0x80)
            return;
        --p;
    } while (*p != ' ');
    if (width < c + 1)
        return;
    n = c;
    ++p;
    memcpy(dst, p, n);
    memset(p, ' ', n);
    curcol = lmargin + n;
}

/* 0xBFF8: the line above is right-justified when R/J is on. */
void justify_prev(void)
{
    if (fl0c & 0x10)
        return;
    wrapstate = curcol;
    --currow;
    k_rejline();
    ++currow;
    curcol = wrapstate;
}

/* 0xB7C6: the key after a pending wrap. */
static void wrap_do(uint8_t c)
{
    uint8_t s;
    if (c == ' ') {
        if (wrapstate == 0) {
            justify_prev();
            curcol = lmargin;
            goto draw;
        }
        if (wrapstate == 3) {
            wrapstate = 2;
            return;
        }
        goto end;
    }
    wrapchar = c;
    if (wrapstate == 1) {
        wrap_word();
        justify_prev();
    } else if (wrapstate == 0)
        justify_prev();
    *cur_addr() = wrapchar;
    ++curcol;
draw:
    draw_curline();
    s = currow + helprows - 1;
    if (s < ROWS)
        draw_row(s);
end:
    wrap_end();
}

/* 0xB733: the character goes in at the cursor; the cursor moves right, and
 * at the right margin the wrap starts. */
void overtype(uint8_t c)
{
    uint8_t *p = cur_addr(), pend;
    mark_gone(*p);
    *p = c;
    pend = fl0b & 8;
    fl0b &= ~0x40;
    if (pend) {
        wrap_do(c);
        return;
    }
    draw_curline();
    ++curcol;
    if (curcol == rmargin) {
        wrap_arm(c);
        return;
    }
    if (curcol == 0x80)
        next_line();
}

/* 0xB5B9: 1 when the character at the right margin - 1 is not a space. */
static uint8_t last_char(void)
{
    uint8_t col = curcol, c;
    curcol = rmargin - 1;
    c = *cur_addr();
    curcol = col;
    return c != ' ';
}

/* 0xB71E: the column of the 0xFF mark in the cursor line (1 when found);
 * the cursor column is left at 0. */
static uint8_t find_ff(void)
{
    uint8_t *p;
    curcol = 0;
    p = cur_addr();
    for (ff_col = 0; ff_col < 128; ++ff_col, ++p)
        if (*p == 0xFF) {
            ff_ptr = p;
            return 1;
        }
    ff_ptr = p;
    return 0;
}

/* 0xB5CC: a printable key. Without auto-insert it overtypes; with it, the
 * character is inserted and the paragraph reflowed. A 0xFF marks the cursor
 * place while the line is compressed and reflowed. */
void type_char(uint8_t c)
{
    uint8_t *p, a, full, saved_row, d;
    uint32_t saved_top;
    if (!(autoins & 1)) {
        overtype(c);
        return;
    }
    if (in_margins())
        return;
    fl0c |= 4;
    if (fl0b & 8) {
        split();
        wrap_do(c);
        if (c == ' ') {
            del_winline();
            fulldraw();
            return;
        }
        k_left();
        saved_top = topline;
        saved_row = currow;
        goto b6be;
    }
    /* 0xB609 */
    p = cur_addr();
    a = *p;
    *p = 0xFF;
    full = last_char();
    unjustify();
    find_ff();
    curcol = ff_col;
    *cur_addr() = a;
    if (!last_char()) {
        k_right_txt();
        overtype(c);
        if (full) {
            p = cur_addr();
            a = *p;
            *p = 0xFF;
            if (!(fl0c & 0x10))
                k_rejline();
            find_ff();
            curcol = ff_col;
            *cur_addr() = a;
        }
        fl0c &= ~4;
        draw_curline();
        return;
    }
    /* 0xB65F: the line is full. */
    if (curcol == lmargin) {
        for (;;) {
            ++curcol;
            if (curcol == (uint8_t)(rmargin - 1)) {
                fulldraw();
                return;
            }
            if (*cur_addr() == ' ')
                break;
        }
        if (split()) {
            fulldraw();
            return;
        }
        curcol = lmargin;
    }
    /* 0xB68B */
    saved_top = topline;
    saved_row = currow;
    edwork = 0;
    p = cur_addr();
    if (*p == ' ' && p[-1] == ' ')
        edwork = 0xFF;
    if (split()) {
        fulldraw();
        return;
    }
    if (edwork) {
        edwork = 0;
        k_right();
    }
b6be:
    *cur_addr() = 0xFF;
    if (saved_top + saved_row != topline + currow)
        k_up();
    rejust_para();
    k_down();
    if (!find_ff())
        do
            k_up();
        while (!find_ff());
    curcol = ff_col + 1;
    *ff_ptr = c;
    if (rmargin == curcol)
        wrap_arm(c);
    /* 0xB707: the window scrolls back so the cursor row is as before. */
    d = saved_row - currow;
    if (d && (uint8_t)(d + 1)) {
        do
            scroll_up();
        while (--d);
    }
    fulldraw();
}

/* 0xC269: the line between the margins, at p, is copied to LINEBUF with each
 * run of spaces cut to one (two after a full stop with that setting).
 * Outside a paragraph reflow, leading spaces become 0xFE first so the indent
 * stays. Returns the length; cmp_end is the last character in LINEBUF and
 * justspare the room left in the width. */
uint8_t compress(uint8_t *p)
{
    uint8_t *d, *s, b, c;
    if (!(fl0c & 0x80)) {
        s = p;
        for (b = width; b && *s == ' '; --b)
            *s++ = 0xFE;
    }
    d = LINEBUF;
    *d = 0xFF;
    c = 1;
    for (b = width; b; --b, ++p) {
        uint8_t a = *p;
        if (!c) {
            if (a == ' ')
                c = 1;
        } else {
            if (a != ' ')
                c = 0;
            else {
                c = 1;
                if (set_fullstop == 1 || d[-2] != '.')
                    continue;
            }
        }
        *d++ = a;
    }
    c = (uint8_t)(d - LINEBUF);
    if (!c) {
        cmp_end = LINEBUF;
        return 0;
    }
    ++c;
    do {
        --d;
        --c;
    } while (*d == ' ');
    cmp_end = d;
    justspare = width - c;
    return c;
}

/* 0xC308: 0xFE bytes back to spaces. */
static void unfe(uint8_t *p, uint8_t n)
{
    while (n--) {
        if (*p == 0xFE)
            *p = ' ';
        ++p;
    }
}

/* 0xC2EA: n bytes of LINEBUF to the window at dst, then the room left as
 * spaces. */
static void put_line(uint8_t *dst, uint8_t n)
{
    unfe(LINEBUF, n);
    memcpy(dst, LINEBUF, n);
    if (!n || !justspare)
        return;
    memset(dst + n, ' ', justspare);
}

/* 0xC2D2: the cursor line compressed and put back left-aligned. */
void unjustify(void)
{
    uint8_t col = curcol, *p, n;
    k_linestart();
    p = cur_addr();
    n = compress(p);
    curcol = col;
    if (!n)
        unfe(p, width);
    else
        put_line(p, n);
}

/* 0xC330: the n characters of LINEBUF to the window at dst, the spare
 * spaces spread over the word gaps: each gap gets spare / gaps more, and the
 * rest go one each to a run of gaps that starts at gap (gaps - rest) / 2 + 1. */
static void spread(uint8_t *dst, uint8_t n)
{
    uint8_t *s = LINEBUF, gaps = 0, i, per, rest, start, a;
    for (i = 0; i < n; ++i)
        if (s[i] == ' ' && s[i - 1] != ' ')
            ++gaps;
    if (!gaps) {
        put_line(dst, n);
        return;
    }
    a = justspare - 1;
    per = 0;
    while (a >= gaps) {
        a -= gaps;
        ++per;
    }
    rest = a + 1;
    start = (uint8_t)((uint8_t)(gaps - rest) >> 1) + 1;
    for (i = 0; i < n; ++i) {
        a = s[i];
        if (a == ' ' && s[i - 1] != ' ') {
            uint8_t k;
            for (k = per; k; --k)
                *dst++ = ' ';
            if (rest) {
                if (!--start) {
                    start = 1;
                    --rest;
                    *dst++ = ' ';
                }
            }
        }
        if (a == 0xFE)
            a = ' ';
        *dst++ = a;
    }
}

/* 0xC313: EXT K, the cursor line right-justified. */
void k_rejline(void)
{
    uint8_t *p, n;
    k_linestart();
    p = cur_addr();
    curcol = rmargin - 1;
    n = compress(p);
    if (!n || !justspare) {
        unfe(p, width);
        return;
    }
    spread(p, n);
}

/* 0xC79B */
static void c79b(uint8_t n)
{
    put_line((uint8_t *)just_line, n);
}

/* 0xC781: LINEBUF back to the line being filled, justified when R/J is on
 * and there is room to spread, else left-aligned. */
static void just_out(void)
{
    uint8_t n = width - justspare;
    if (justspare && !(fl0c & 0x10))
        spread((uint8_t *)just_line, n);
    else
        c79b(n);
}

/* 0xC428: the paragraph from the cursor line down to a blank line (or a line
 * that starts with two spaces) is reflowed: each line takes whole words from
 * the next while they fit; a line that empties is deleted. */
uint8_t rejust_para(void)
{
    uint8_t *p, *q, *d, b;
    if (line_blank())
        return 0;
    fl0c |= 4;
    for (;;) {
        if (k_down())
            return 1;
        k_linestart();
        p = cur_addr();
        if (p[0] == ' ' && p[1] == ' ') {
            --currow;
            unjustify();
            ++currow;
            return 0;
        }
        unjustify();
        --currow;
        just_line = (uint16_t)cur_addr();
        compress((uint8_t *)just_line);
        fl0c |= 0x80;
        just_fill = (uint16_t)(cmp_end + 1);
        ++currow;
        p = cur_addr();
        if (justspare < 2)
            goto out;
        b = justspare - 1;
        q = p + b;
        for (;;) {
            if (*q == ' ')
                break;
            --q;
            if (!--b)
                goto out;
        }
        for (;;) {
            --q;
            if (*q != ' ')
                break;
            if (!--b)
                break;
        }
        d = (uint8_t *)just_fill;
        justspare = justspare - b - 1;
        *d++ = ' ';
        for (; b; --b) {
            *d++ = *p;
            *p++ = ' ';
        }
        if (!line_blank())
            goto out;
        del_winline();
        --currow;
        c79b(width - justspare);
        continue;
out:
        just_out();
    }
}

/* 0xC416: EXT J */
void k_rejpara(void)
{
    if (need_room())
        return;
    border(set_border2);
    rejust_para();
    extoff();
    fulldraw();
}

/* 0xC73A: the line above takes the paragraph's own margins: hard_lm spaces
 * at its start, spaces from hard_rm to the end of the row. Then 0xC766. */
static uint8_t c766(void);

static uint8_t c73a(void)
{
    uint8_t *p, n;
    --currow;
    p = cur_addr();
    for (n = hard_lm; n; --n)
        *p++ = ' ';
    p = (uint8_t *)((uint16_t)p | 0x7F);
    for (n = 0x80 - hard_rm; n; --n)
        *p-- = ' ';
    ++currow;
    return c766();
}

/* 0xC766: the paragraph's margins and width back. */
static uint8_t c766(void)
{
    rmargin = hard_rm;
    lmargin = hard_lm;
    curcol = hard_lm;
    just_line += hard_lm;
    width = edwork;
    return width;
}

/* 0xC5F7: EXT H, hard rejustify. Lines are joined with the margins opened to
 * 0-128, then each line is laid out in the margins kept at hard_rm and
 * hard_lm. */
void k_hardrej(void)
{
    uint8_t *p, *q, *d, b, a, n;
    fl0c |= 0x80;
    fl0c |= 4;
    curcol = 0;
    if (!linelen(cur_addr()))
        return;
    border(set_border2);
    edwork = width;
    width = 0x80;
    hard_rm = rmargin;
    rmargin = 0x80;
    hard_lm = lmargin;
    lmargin = 0;
    for (;;) {
        /* 0xC628 */
        if (line_blank() || k_down() || k_down())
            break;
        --currow;
        unjustify();
        --currow;
        just_line = (uint16_t)cur_addr();
        n = compress((uint8_t *)just_line);
        just_fill = (uint16_t)(cmp_end + 1);
        justspare -= 0x80 - edwork;
        if (edwork < n) {
            /* The line is longer than the width: it breaks at the last space
             * within it, or at the width. */
            uint8_t brk;
            hr_len = n;
            b = edwork;
            q = LINEBUF + edwork;
            for (;;) {
                if (*q == ' ')
                    break;
                --q;
                if (!--b) {
                    b = edwork;
                    break;
                }
            }
            brk = b;
            ++currow;
            if (ins_blank())
                break;
            a = c73a();
            justspare = a - brk;
            just_out();
            d = cur_addr();
            memcpy(d, LINEBUF + brk, hr_len - brk);
            goto next;
        }
        /* 0xC6B1: the line fits; words come up from the next line. */
        ++currow;
        p = cur_addr();
        if (justspare < 2)
            goto out;
        b = justspare - 1;
        q = p + b;
        for (;;) {
            if (*q == ' ')
                break;
            --q;
            if (!--b)
                goto out;
        }
        for (;;) {
            --q;
            if (*q != ' ')
                break;
            if (!--b) {
                a = c73a();
                c79b(a - justspare);
                goto end;
            }
        }
        d = (uint8_t *)just_fill;
        justspare = justspare - b - 1;
        *d++ = ' ';
        for (; b; --b) {
            *d++ = *p;
            *p++ = ' ';
        }
        if (!line_blank())
            goto out;
        del_winline();
        a = c73a();
        c79b(a - justspare);
        --currow;
        goto next;
out:
        c73a();
        just_out();
next:
        width = 0x80;
        rmargin = 0x80;
        lmargin = 0;
        curcol = 0;
    }
end:
    fulldraw();
    c766();
}

/* 0xC13F: SYM E, the text from the cursor to the right margin one place
 * right, when the last column is a space. */
void k_right_txt(void)
{
    uint8_t n, *p;
    if (need_room())
        return;
    no_fulldraw();
    if (in_margins())
        return;
    edtmp = curcol;
    curcol = rmargin - 1;
    n = curcol - edtmp;
    if (!n)
        return;
    p = cur_addr();
    if (*p != ' ') {
        curcol = edtmp;
        return;
    }
    memmove(p - n + 1, p - n, n);
    curcol = edtmp;
    *cur_addr() = ' ';
    draw_curline();
}

/* 0xC17F: SYM Q, the text from the left margin to the cursor one place left,
 * when the left margin column is a space. */
void k_left_txt(void)
{
    uint8_t n, *p;
    no_fulldraw();
    if (in_margins())
        return;
    edtmp = curcol;
    n = curcol - lmargin;
    if (!n)
        return;
    curcol = lmargin;
    p = cur_addr();
    if (*p != ' ') {
        curcol = edtmp;
        return;
    }
    memmove(p, p + 1, n);
    curcol = edtmp;
    *cur_addr() = ' ';
    draw_curline();
}

/* 0xC1A5: SYM W, the line centred between the margins (an odd space to the
 * left), cursor to the next line. */
void k_centre(void)
{
    uint8_t *s, *e, n;
    if (need_room())
        return;
    if (in_margins())
        return;
    if (!line_blank()) {
        k_linestart();
        s = cur_addr();
        while (*s == ' ')
            ++s;
        curcol = rmargin - 1;
        e = cur_addr() + 1;
        do
            --e;
        while (*e == ' ');
        ++e;
        n = (uint8_t)(e - s);
        memcpy(LINEBUF, s, n);
        k_linestart();
        s = cur_addr();
        memset(s, ' ', width);
        s += (uint8_t)(width - n + 1) >> 1;
        memcpy(s, LINEBUF, n);
        draw_curline();
    }
    next_line();
    no_fulldraw();
}

/* 0xC22A: the character under the cursor goes; the rest of the line up to the
 * right margin (or to column 127 past it) moves left. */
static void c22a(void)
{
    uint8_t *p = cur_addr(), n;
    mark_gone(*p);
    if (!in_margins())
        n = rmargin - 1 - curcol;
    else if ((uint8_t)(rmargin - 1) < curcol)
        n = 0x7F - curcol;
    else
        n = lmargin - curcol - 1;
    p = cur_addr();
    if (n) {
        memmove(p, p + 1, n);
        p += n;
    }
    *p = ' ';
    if (!del_keepcol)
        k_left();
}

/* 0xC216: SYM Y */
void k_delunder(void)
{
    del_keepcol = 1;
    c22a();
    del_keepcol = 0;
    draw_curline();
    no_fulldraw();
}

/* 0xC20E: DELETE */
void k_delleft(void)
{
    if (k_left())
        return;
    k_delunder();
}

/* 0xB58C, 0xB59B: EXT SYM M, EXT SYM N */
static void case_put(uint8_t c)
{
    fl0b &= ~8;
    fl0b |= 0x80;
    overtype(c);
}

void k_lower(void)
{
    uint8_t c = *cur_addr();
    if (c >= 'A' && c <= 'Z')
        c += 0x20;
    case_put(c);
}

void k_upper(void)
{
    case_put(toupper(*cur_addr()));
}

/* 0xC8F2: EXT U */
void k_unjust(void)
{
    unjustify();
    k_lineend();
    draw_curline();
}
