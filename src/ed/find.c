/* Find and replace (original 0xADFF-0xB2DC). EXT R asks for the text, the
 * case, word or part word, the replacement and selective or all, then
 * searches the text after the cursor; EXT N searches again. The search runs
 * on the text store with the window packed, a line at a time; a replace
 * splits the line into the text before the match, a line with the
 * replacement and the rest, and the paragraph is rejustified when the
 * search moves past it. Each routine carries the original's address. */
#include <ctype.h>
#include "ed.h"

extern const uint8_t gd_f_title[], gd_f_what[], gd_f_case[], gd_f_yn[];
extern const uint8_t gd_f_word[], gd_f_wp[], gd_f_with[], gd_f_sel[], gd_f_sa[];

static taddr_t f_line;          /* 0x657D: the start of the line searched */
static taddr_t para_lo;         /* 0x657F: GAPLO at the replaced paragraph */
static uint32_t para_top;       /* 0x6581: TOPLINE there */

static const uint8_t ends_text[] = { 0x07, 0x0D, 0 };     /* 0xAF02 */

/* 0xB12C: the gap goes back to the start of the paragraph of the last
 * replace, which is rejustified (0xC428). 1 (carry) when that fails. */
static uint8_t find_reform(void)
{
    uint32_t n;
    fl0c &= ~2;
    linesbelow = topline - para_top + linesbelow;
    topline = para_top;
    n = gaplo - para_lo;
    st_movedn(gaplo - 1, gaphi, n);
    gaphi -= n;
    gaplo -= n;
    k_linestart();
    fillwin();
    if (rejust_para())
        return 1;
    flushwin();
    currow = winrows - 7;
    return 0;
}

static taddr_t f_hl;            /* HL of the search: a line end after scan */
static uint32_t f_lines;        /* BC': the lines left to search */

/* 0xAFF5: b start columns of a line from de. Returns 1 for a match, with the
 * gap moved to its line and the cursor column set; 0 with f_hl at the line
 * end. When b is 0 the loop runs to the line end, as in the original. */
static uint8_t scan(taddr_t de, uint8_t b)
{
    taddr_t hl;
    uint32_t n;
    uint8_t a, i;
    do {
        a = st_peek(de);
        if (!a) {
            f_hl = de;
            return 0;
        }
        ++de;
        a -= fnd_pat[1];
        if (a && !(a == 0x20 && (fl0c & 1) && toupper((uint8_t)(fnd_pat[1] + 0x20)) == fnd_pat[1]))
            continue;
        /* 0xB073: the first character matches; the rest. */
        hl = de;
        for (i = 2; i <= fnd_pat[0]; ++i) {
            a = st_peek(hl);
            if (fl0c & 1)
                a = toupper(a);
            if (a != fnd_pat[i])
                break;
            ++hl;
        }
        if (i <= fnd_pat[0])
            continue;
        if (fnd_word != 'P') {
            a = st_peek(hl);
            if (a && a != ' ' && !is_punct(a))
                continue;
            a = st_peek(de - 2);
            if (a && a != ' ' && !is_punct(a))
                continue;
        }
        /* 0xB0E2: a match. */
        curcol = (uint8_t)(edtmp - b) + lmargin;
        topline += linesbelow - f_lines;
        linesbelow = f_lines;
        n = f_line - (gaphi + 1);
        if (n)
            st_moveup(gaphi + 1, gaplo, n);
        gaplo += n;
        gaphi = f_line - 1;
        return 1;
    } while (--b);
    /* 0xB00A: no start column left: to the line end. */
    n = 0x82;
    bank_cpir(&de, &n, 0);
    f_hl = de - 1;
    return 0;
}

/* 0xAF91: the next match after the cursor, in the text after the gap. A
 * match starts at a column from the left margin to the last one where the
 * text still ends inside the right margin; in word mode a space, a line end
 * or punctuation is on each side of it. A match moves the gap to its line
 * and sets the cursor column. 1 (carry) when there is none. */
static uint8_t find_next(void)
{
    taddr_t hl;
    uint32_t n;
    uint8_t b, z;

    for (;;) {
        if (!linesbelow)
            return 1;
        f_lines = linesbelow;
        hl = gaphi + 1;
        f_line = hl;
        edtmp = width - fnd_pat[0] + 1;
        /* 0xAFB4: the cursor line ends at or before the cursor: next line. */
        b = curcol + 1;
        --hl;
        do {
            ++hl;
            if (!st_peek(hl))
                break;
        } while (--b);
        if (b)
            f_hl = hl;
        else if (curcol >= (uint8_t)(edtmp + lmargin)) {
            n = 0x82;
            bank_cpir(&hl, &n, 0);
            f_hl = hl - 1;
        } else if (scan(hl + 1, edtmp - (uint8_t)(curcol - lmargin) - 1))
            return 0;
        /* 0xB01E: the next lines. */
        for (;;) {
            hl = f_hl + 1;
            f_line = hl;
            if (!--f_lines)
                return 1;
            n = lmargin + 1;
            z = bank_cpir(&hl, &n, 0);
            --hl;
            if (fl0c & 2) {
                /* A paragraph waits for its reflow: a line that ends before
                 * the left margin, or one with two spaces at the left
                 * margin, ends it. After one space there the scan starts a
                 * column later with the column count unchanged, as in the
                 * original (0xB050). */
                if (!z && st_peek(hl) == ' ')
                    z = st_peek(++hl) == ' ';
                if (z)
                    break;
            }
            if (scan(hl, edtmp))
                return 0;
        }
        if (find_reform())
            return 1;
    }
}

/* 0xB17B: the match at the cursor is replaced. The text before it becomes
 * a line, the replacement another (at the left margin, with a punctuation
 * mark that followed the match), and the rest of the line starts the next
 * one at the left margin. 1 (carry) with FILE FULL. */
static uint8_t replace(void)
{
    taddr_t hl, de;
    uint32_t sw;
    uint8_t a, b, c, e, i;

    hl = gaplo + (uint8_t)(lmargin + fnd_rep[0]);
    if (gaphi - 2 <= hl)
        goto full;
    if (!(fl0c & 2)) {
        para_lo = gaplo;
        para_top = topline;
    }
    hl = gaphi + 1;
    f_line = hl;
    a = curcol - lmargin;
    if (a) {
        /* 0xB1BD: f_line moves to the match only here; with the match at
         * the left margin it stays at the line start, as in the original. */
        hl += curcol;
        f_line = hl;
        b = a;
        do {
            --hl;
            if (st_peek(hl) != ' ')
                goto before;
        } while (--b);
    }
    hl = gaplo - 1;
    goto repl;
before:
    /* 0xB1DD: the text before the match, trailing spaces dropped. */
    ++hl;
    de = hl - (gaphi + 1);
    ++topline;
    st_moveup(gaphi + 1, gaplo, de);
    hl = gaplo + de;
    st_poke(hl, 0);
repl:
    /* 0xB200 */
    for (b = lmargin; b; --b)
        st_poke(++hl, ' ');
    de = hl;
    for (i = 1; i <= fnd_rep[0]; ++i)
        st_poke(++de, fnd_rep[i]);
    st_poke(++de, 0);
    gaplo = de + 1;
    ++topline;
    /* 0xB22F: punctuation after the match goes with the replacement. */
    e = fnd_pat[0];
    hl = f_line + e;
    a = st_peek(hl);
    if (is_punct(a)) {
        st_poke(gaplo - 1, a);
        st_poke(gaplo, 0);
        ++gaplo;
        ++hl;
        ++e;
    }
    /* 0xB25D: the rest of the line up to the right margin. */
    a = rmargin - (uint8_t)(curcol + e);
    if (a) {
        b = a;
        do {
            c = st_peek(hl);
            if (!c)
                break;
            if (c != ' ')
                goto rest;
            ++hl;
        } while (--b);
    }
    /* 0xB279: nothing more before the right margin; the rest of the line
     * goes, through the last window row. */
    sw = words;
    pullrow(LASTROW);
    words = sw;
    goto after;
rest:
    /* 0xB289 */
    for (b = lmargin; b; --b)
        st_poke(--hl, ' ');
    gaphi = hl - 1;
after:
    /* 0xB29E: the next line starts a new paragraph (a line end before the
     * left margin, or two spaces there): reflow now; else later. */
    k_linestart();
    hl = gaphi + 1;
    de = lmargin + 1;
    if (bank_cpir(&hl, &de, 0))
        return find_reform();
    --hl;
    b = st_peek(hl);
    c = st_peek(hl + 1);
    if (b == ' ' && (c == ' ' || !c))
        return find_reform();
    fl0c |= 2;
    return 0;
full:
    fillwin();
    return err_full();
}

/* 0xAF05: finds, and for a replace asks REPLACE? at each match (selective)
 * or replaces every match (all). */
static void find_run(void)
{
    uint8_t k;
    fl0c &= ~2;
    flushwin();
    for (;;) {
        currow = winrows - 7;
        if (find_next())
            break;
        if (!fnd_rep[0] || fnd_word == 'P') {
            fillwin();
            return;
        }
        if (fnd_sel != 'A') {
            fillwin();
            rulermsg = 2;
            redraw();
            cursor_on();
            do
                flash_rows |= 1;
            while (ask_key('Y', 'N', &k));
            flash_rows &= ~1;
            flushwin();
            if (k == 0x07)
                break;
            if (k == 'N')
                continue;
        }
        if (replace())
            return;
    }
    /* 0xAF68 */
    if (fl38 & 0x80)
        return;
    if ((fl0c & 2) && find_reform())
        return;
    fillwin();
}

/* The find screen is a block from column FL. */
#define FL 8

/* 0xADE4 then 0x6743: the text at row, shown and edited; at most the line
 * width or 63 characters. Returns the key that ended it; *len the length. */
static uint8_t ask_text(uint8_t row, uint8_t *buf, uint16_t *len)
{
    uint8_t max = width < 0x40 ? width : 0x3F;
    pr_at(row, FL);
    return line_input(buf + 1, max, buf[0], ends_text, len);
}

/* A Y/N-style answer: the current one, the choices, and the key typed. 0
 * for EDIT; ENTER keeps the answer. */
static uint8_t ask_answer(uint8_t row, const uint8_t *s, const uint8_t *t,
                          uint8_t *ans, uint8_t b, uint8_t c)
{
    uint8_t k;
    pr_strat(row, FL, s);
    pr_char(*ans);
    pr_str(t);
    if (ask_key(b, c, &k))
        return 1;
    if (k == 0x07)
        return 0;
    *ans = k;
    pr_char(k);
    return 1;
}

/* 0xADFF: EXT R, FIND / FIND AND REPLACE. */
void k_find(void)
{
    uint8_t k, i;
    uint16_t len;
    if (need_room())
        return;
    if (in_margins())
        k_linestart();
    extoff();
    scr_textmode();
    fl0c |= 4;
    pr_centre(1, gd_f_title);
    pr_strat(3, FL, gd_f_what);
    k = ask_text(4, fnd_pat, &len);
    if (!len || k == 0x07)
        return;
    fnd_pat[0] = (uint8_t)len;
    if (!ask_answer(7, gd_f_case, gd_f_yn, &fnd_case, 'Y', 'N'))
        return;
    if (!ask_answer(9, gd_f_word, gd_f_wp, &fnd_word, 'W', 'P'))
        return;
    if (fnd_word != 'P') {
        pr_strat(11, FL, gd_f_with);
        k = ask_text(12, fnd_rep, &len);
        if (k == 0x07)
            return;
        fnd_rep[0] = (uint8_t)len;
        if (len && !ask_answer(15, gd_f_sel, gd_f_sa, &fnd_sel, 'S', 'A'))
            return;
    }
    /* 0xAED7 */
    fl0c &= ~1;
    if (fnd_case != 'N') {
        fl0c |= 1;
        for (i = 1; i <= fnd_pat[0]; ++i)
            fnd_pat[i] = toupper(fnd_pat[i]);
    }
    border(set_border2);
    find_run();
    rulermsg = 0;
    fulldraw();
}

/* 0xAF79: EXT N, the next match of the last search. */
void k_findnext(void)
{
    if (need_room())
        return;
    fl0c &= ~2;
    flushwin();
    currow = 8;
    find_next();
    fillwin();
}
