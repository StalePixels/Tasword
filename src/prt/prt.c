/* Printing (TC2 of the original: 0x7109-0x7543, 0x7807-0x7880, 0x7CBE-0x7D35,
 * 0x80E3-0x8316): main menu P, the print options, the page loop, the
 * output through the printer table, and print lists. Data merge is in
 * merge.c, customise I, T and C in pcust.c.
 *
 * Bytes leave through a 500-byte output buffer (0xA1FA) and prt_send
 * (prtio.c), which hands them to the NextZXOS "P" driver or the spool. The
 * text is read straight from the text store, stepping over the gap, as the
 * original reads its banks (0x73CA); the menu has flushed the window.
 *
 * The original keeps its print buffers in the edit window memory, which is
 * free while the menu runs; the port keeps them at the same places in WIN
 * (WIN + original address - 0x9800). As there, a print list copied to
 * 0x9C00 runs into the merge counters, the merge answers, the output buffer
 * and the name buffer when it is long. */
#include <string.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "../tw.h"
#include "prt.h"

extern const uint8_t gp_title[], gp_title2[], gp_title3[];
extern const uint8_t gp_press[], gp_enter[], gp_defaults[], gp_invvid[], gp_again[];
extern const uint8_t gp_truevid[], gp_toprint[], gp_edit[], gp_tomenu[];
extern const uint8_t gp_quit[], gp_paper[], gp_loading[], gp_notfound[], gp_anykey[];
extern const uint8_t gp_o_start[], gp_o_finish[], gp_o_copies[], gp_o_spacing[];
extern const uint8_t gp_o_single[], gp_o_ff[], gp_o_header[], gp_o_footer[];
extern const uint8_t gp_o_numbers[], gp_o_topbot[], gp_o_sides[], gp_o_startpg[];
extern const uint8_t gp_o_lmargin[], gp_o_ffend[];

void *files_mergeopen(void);
void *files_listload(void);

/* The print state (0x63BE-0x63CA, 0x63E0, 0x64A1, 0x64A2, 0x8195). */
static uint32_t p_from;         /* 0x63BE: start at line */
static uint32_t p_to;           /* 0x63C2: finish at line, plus 1 */
static taddr_t p_addr;          /* 0x63C0: the next line's text address */
uint16_t p_page;                /* 0x63C4: page number */
static uint16_t p_copies;       /* 0x63C6: copies still to print */
static uint32_t p_line;         /* 0x63C8: the line being printed */
static uint8_t p_pgline;        /* 0x63CA: line of the page, from 1 */
uint8_t p_brk;                  /* 0x63E0: a forced page break was printed */
static uint8_t pl_n;            /* 0x64A1: names in the print list */
static uint8_t pl_i;            /* 0x64A2: the name being printed, from 1 */
static uint16_t ob_n;           /* 0x8195: bytes in OBUF */
uint8_t m_quiet;                /* 0x84FA: merge output held by a false && */

static const uint8_t no_driver[] = "No printer driver\xFF";

/* ---- output ------------------------------------------------------------ */

/* 0x811D: one byte to the printer, again while it is busy; EDIT abandons
 * (0x5C76 bit 3), and nothing is sent once printing is abandoned. A key
 * other than EDIT is taken and dropped, as in the original. */
static void prt_byte(uint8_t c)
{
    for (;;) {
        if (fl76 & 8)
            return;
        if (getkey() && key_last == 0x07) {
            fl76 |= 8;
            return;
        }
        if (prt_send(c))
            return;
    }
}

/* 0x816D: the output buffer to the printer; empty after. */
void ob_flush(void)
{
    uint16_t i;
    if (!ob_n)
        return;
    for (i = 0; i < ob_n; ++i) {
        prt_byte(OBUF[i]);
        if (fl76 & 8)
            break;
    }
    ob_n = 0;
}

/* 0x813F: a byte into the output buffer; nothing while merge output is held.
 * The original's buffer is full at 500: it then sends 501 bytes (the 501st
 * is the byte after the buffer) and loses the byte being put. */
void ob_put(uint8_t c)
{
    uint16_t i;
    if (m_quiet)
        return;
    i = ob_n++;
    if (i == 500) {
        ob_flush();
        i = 0;
    }
    OBUF[i] = c;
}

/* 0x8588: the output buffer emptied without sending it. */
void ob_drop(void)
{
    ob_n = 0;
}

/* 0x80E3: the record of character c in the printer table, or 0. */
const uint8_t *tab_find(uint8_t c)
{
    const uint8_t *p = prt_table();
    uint8_t n = *p++;
    for (; n; --n) {
        if (*p == c)
            return p;
        p += 2 + p[1];
    }
    return 0;
}

/* 0x8108: c through the printer table: a character in it sends its
 * sequence, any other is sent as it is. */
void out_tab(uint8_t c)
{
    const uint8_t *r = tab_find(c);
    uint8_t n;
    if (!r) {
        ob_put(c);
        return;
    }
    for (n = r[1], r += 2; n; --n)
        ob_put(*r++);
}

/* 0x8100: a text character; codes below 0x1F print as a space. */
void out_text(uint8_t c)
{
    if (c < 0x1F)
        ob_put(' ');
    else
        out_tab(c);
}

/* 0x7D00: CR and LF through the table. */
static void out_crlf(void)
{
    out_tab(0x0D);
    out_tab(0x0A);
}

/* 0x73FB: n pairs of CR LF. */
static void out_crlfs(uint8_t n)
{
    for (; n; --n)
        out_crlf();
}

/* 0x828C: n spaces; 0x8288: the left print margin. */
void out_spaces(uint8_t n)
{
    for (; n; --n)
        ob_put(' ');
}

void out_lmargin(void)
{
    out_spaces(set_prtlm);
}

/* 0x8306: n spaces, where 0 sends 256. */
static void out_spaces256(uint8_t n)
{
    do
        ob_put(' ');
    while (--n);
}

/* 0x66CD: n as five digits, leading zeros as spaces. */
void num5(uint16_t n, uint8_t *d)
{
    uint8_t i;
    for (i = 5; i; --i) {
        d[i - 1] = '0' + (uint8_t)(n % 10);
        n /= 10;
    }
    for (i = 0; i < 4 && d[i] == '0'; ++i)
        d[i] = ' ';
}

/* 0x82FC: n characters from d, the spaces left out. */
void out_nospace(const uint8_t *d, uint8_t n)
{
    for (; n; --n, ++d)
        if (*d != ' ')
            ob_put(*d);
}

/* 0x826C: the end of a printed line: the line spacing, then the buffer
 * out. (The 0x5C38 bit 1 toggle belongs to Tasprint and never runs.) */
void end_line(void)
{
    out_crlfs(set_spacing);
    ob_flush();
}

/* 0x8297: the page number after the left print margin, as "- n -" centred
 * between the editor's margins, or at the sides: odd pages ending at the
 * right margin, even pages at the left margin. */
static void out_pagenum(void)
{
    uint8_t d[5], i, n;
    out_lmargin();
    num5(p_page, d);
    for (i = 0; i < 4 && d[i] == ' '; ++i)
        ;
    n = 5 - i;
    if (!(fl77 & 0x40)) {
        out_spaces256((uint8_t)(((uint8_t)(lmargin + rmargin) >> 1) - 2));
        ob_put('-');
        ob_put(' ');
        out_nospace(d + i, n);
        ob_put(' ');
        ob_put('-');
        return;
    }
    if (p_page & 1)
        out_spaces256((uint8_t)(rmargin - n));
    else if (lmargin)
        out_spaces256(lmargin);
    out_nospace(d + i, n);
}

/* ---- the text ---------------------------------------------------------- */

/* 0x73CA: the text byte at a, stepping from the gap to the text after it;
 * 0 at the end of the text (Z), else 1 with *a moved and the byte in *c. */
static uint8_t text_at(taddr_t *a, uint8_t *c)
{
    taddr_t h = *a;
    if (h == gaplo) {
        if (gaphi == textend)
            return 0;
        h = gaphi + 1;
    } else if (h == textend + 1)
        return 0;
    *a = h;
    *c = st_peek(h);
    return 1;
}

/* 0x7D0A: p_addr at line p_from, counting line ends from the start of the
 * text. 0 when the text ends first. The search for each line end starts
 * after the current byte, so an empty first line is not counted. */
static uint8_t find_start(void)
{
    taddr_t a = textstart;
    uint32_t n = p_from;
    uint8_t c;
    text_at(&a, &c);
    while (--n) {
        do
            ++a;
        while (st_peek(a));
        ++a;
        if (!text_at(&a, &c))
            return 0;
        if (!c)
            --a;
    }
    p_addr = a;
    return 1;
}

/* 0x7CD5: a header or footer line, without its trailing spaces, after the
 * left print margin; nothing when it is blank. */
static void out_hfline(const uint8_t *s)
{
    uint8_t n = linelen(s);
    if (!n)
        return;
    out_lmargin();
    for (; n; --n)
        out_text(*s++);
}

/* 0x7CF1: the line at p_addr, then p_addr to the next line. */
static void next_line(void)
{
    uint8_t c;
    taddr_t a = print_line(p_addr);
    text_at(&a, &c);
    p_addr = a;
}

/* 0x7827: the single-sheet pause, unless merge output is held. */
void sheet_wait(void)
{
    if (!(fl77 & 1) || m_quiet)
        return;
    ob_flush();
    scr_textmode();
    pr_strat(1, OL + 1, gp_paper);
    waitkey();
    scr_textmode();
}

/* 0x74A3 and 0x74EE: the end of a page: with the footer, or numbers at the
 * bottom, fill to the page length, then the footer and the bottom number,
 * and CR LF. */
static void page_end(void)
{
    if ((fl77 & 8) || (fl77 & 0x30) == 0x30) {
        if (set_pagelines >= p_pgline)
            out_crlfs(set_pagelines - p_pgline);
        if (fl77 & 8) {
            out_crlfs(set_gap[2] + 1);
            out_hfline(FOOTLINE);
        }
        if ((fl77 & 0x30) == 0x30) {
            out_crlfs(set_gap[3] + 1);
            out_pagenum();
        }
        out_crlf();
    }
}

/* 0x7406: lines p_from to p_to - 1, set_copies times, in pages. Returns 2
 * for the menu. */
uint8_t print_text(void)
{
    if (!textlines)
        return 2;
    ob_n = 0;
    m_quiet = 0;
    fl76 &= ~8;
    p_copies = set_copies;
    for (;;) {
        /* 0x7422 */
        if (!find_start())
            return 2;
        out_text(0xFE);
        p_line = p_from;
        if (!pl_n || pl_i == 1)
            p_page = set_startpg;
        for (;;) {
            /* 0x7446: a page. */
            p_pgline = 1;
            scr_textmode();
            pr_strat(1, OL + 1, gp_quit);
            if ((fl77 & 0x30) == 0x10) {
                out_pagenum();
                out_crlfs(set_gap[0] + 1);
            }
            if (fl77 & 4) {
                out_hfline(HEADLINE);
                out_crlfs(set_gap[1] + 1);
            }
            for (;;) {
                /* 0x7471 */
                next_line();
                if (fl76 & 8)
                    return 2;
                if (++p_line == p_to)
                    goto last;
                if (p_brk)
                    break;
                ++p_pgline;
                if ((fl77 & 2) && p_pgline == (uint8_t)(set_pagelines + 1))
                    break;
            }
            page_end();
            /* 0x74DB */
            out_tab(0x0C);
            ++p_page;
            sheet_wait();
        }
    last:
        page_end();
        if (fl77 & 0x80)
            out_tab(0x0C);
        if (!--p_copies)
            break;
        sheet_wait();
    }
    ob_flush();
    return 2;
}

/* ---- print lists ------------------------------------------------------- */

/* 0x7880: name i of the list (the i-th line after the first) into PLNAME,
 * 0xFF-ended, and as the path. */
static void list_name(uint8_t i)
{
    uint8_t *s = PLLIST, *d = PLNAME, n = 0;
    do
        while (*s++)
            ;
    while (--i);
    while (*s) {
        *d++ = *s;
        fpath[n++] = *s++;
    }
    *d = 0xFF;
    fpath[n] = 0;
}

/* 0x72A2: a text whose first character is the file print character is a
 * list of files, one name a line: each is loaded over the text and printed
 * once, the page numbers running on; the list comes back at the end. Only
 * for a list under 0x0900 bytes and 256 lines. */
static uint8_t print_list(void)
{
    taddr_t s_gaplo, s_gaphi;
    uint32_t s_after, s_before, s_chars, s_words, s_top, s_below;
    uint8_t *d = PLLIST, r;
    if (textchars >> 8 > 8)
        return 2;
    if (textlines >> 8 || (uint8_t)textlines == 1)
        return 2;
    pl_n = (uint8_t)textlines - 1;
    if (beforesize) {
        st_frombank(textstart, d, (uint16_t)beforesize);
        d += beforesize;
    }
    if (aftersize) {
        st_frombank(gaphi + 1, d, (uint16_t)aftersize);
        d += aftersize;
    }
    *d = 0xFF;
    pl_i = 1;
    fileop = 3;
    s_gaplo = gaplo;
    s_gaphi = gaphi;
    s_after = aftersize;
    s_before = beforesize;
    s_chars = textchars;
    s_words = words;
    s_top = topline;
    s_below = linesbelow;
    for (;;) {
        /* 0x730E */
        border(set_border2);
        scr_textmode();
        pr_strat(1, OL + 1, gp_loading);
        list_name(pl_i);
        pr_str(PLNAME);
        pr_char(0x0D);
        r = (uint8_t)(uint16_t)sp_far16(files_listload, SP_BANK16(FILES_BANK));
        if (r == 1) {
            pr_str(gp_notfound);
            pr_char(0x0D);
            pr_str(gp_anykey);
            waitkey();
        }
        if (r)
            break;
        scr_textmode();
        p_from = 1;
        set_copies = 1;
        p_to = textlines + 1;
        print_text();
        if (fl76 & 8)
            break;
        ++p_page;
        if (pl_i++ == pl_n)
            break;
        sheet_wait();
    }
    /* 0x737C */
    linesbelow = s_below;
    topline = s_top;
    words = s_words;
    textchars = s_chars;
    beforesize = s_before;
    aftersize = s_after;
    gaphi = s_gaphi;
    gaplo = s_gaplo;
    /* The text before the gap goes back with LDIR in the original, so the
     * block marker check of st_tobank (0x6F9F) is for the rest only. */
    d = PLLIST;
    {
        taddr_t a = textstart;
        uint16_t n = (uint16_t)beforesize;
        for (; n; --n)
            st_poke(a++, *d++);
    }
    if (aftersize)
        st_tobank(d, gaphi + 1, (uint16_t)aftersize);
    stats();
    return 2;
}

/* ---- the print options ------------------------------------------------- */

/* 0x70EB: CLS and the title lines. */
void prt_title(void)
{
    scr_textmode();
    pr_ink(1);
    pr_centre(0, gp_title);
    pr_centre(1, gp_title2);
    pr_centre(2, gp_title3);
    pr_lm = OL;
}

/* An entry of an option list (0x7DF9): its text, then nothing (OPT_NONE),
 * a flag of fl77 (the mask, and the letters for clear and set), or a
 * number (only its low byte shows). */
#define OPT_NONE 0
#define OPT_FLAG 1
#define OPT_NUM  2

typedef struct {
    const uint8_t *text;
    uint8_t kind, mask, clr, set;
    void *v;
} popt_t;

/* WORKAROUND(z88dk bank-array-integer-range): the plain form is the array
 * named options. */
static const popt_t option_list[14] = {     /* 0x8B97 */
    { gp_o_start, OPT_NONE, 0, 0, 0, 0 },
    { gp_o_finish, OPT_NONE, 0, 0, 0, 0 },
    { gp_o_copies, OPT_NUM, 0, 0, 0, &set_copies },
    { gp_o_spacing, OPT_NUM, 0, 0, 0, &set_spacing },
    { gp_o_single, OPT_FLAG, 0x01, 'C', 'S', &fl77 },
    { gp_o_ff, OPT_FLAG, 0x02, 'N', 'Y', &fl77 },
    { gp_o_header, OPT_FLAG, 0x04, 'N', 'Y', &fl77 },
    { gp_o_footer, OPT_FLAG, 0x08, 'N', 'Y', &fl77 },
    { gp_o_numbers, OPT_FLAG, 0x10, 'N', 'Y', &fl77 },
    { gp_o_topbot, OPT_FLAG, 0x20, 'T', 'B', &fl77 },
    { gp_o_sides, OPT_FLAG, 0x40, 'M', 'S', &fl77 },
    { gp_o_startpg, OPT_NUM, 0, 0, 0, &set_startpg },
    { gp_o_lmargin, OPT_NUM, 0, 0, 0, &set_prtlm },
    { gp_o_ffend, OPT_FLAG, 0x80, 'N', 'Y', &fl77 },
};
static const popt_t *const options = option_list;

/* 0x7DF9: an option list from row r, each value in brackets. */
void opt_show(uint8_t r, const popt_t *o, uint8_t n)
{
    for (; n; --n, ++o) {
        pr_strat(r++, OL, o->text);
        if (o->kind == OPT_FLAG) {
            pr_char((*(uint8_t *)o->v & o->mask) ? o->set : o->clr);
            pr_char(')');
        } else if (o->kind == OPT_NUM) {
            pr_num(*(uint8_t *)o->v);
            pr_char(')');
        }
        pr_char(0x0D);
    }
}

/* 0x7E40: the lines under n rows from row r, columns c0 to c1. */
void opt_lines(uint8_t n, uint8_t r, uint8_t c0, uint8_t c1)
{
    for (; n; --n, ++r)
        pr_uline(r, c0, c1);
}

/* 0x7E60: at column 27 of row r, clr clears mask in *v and set sets it;
 * ENTER keeps it. 0 to go on, or the key that leaves the list: INV VIDEO,
 * TRUE VIDEO or EDIT. */
uint8_t opt_flag(uint8_t r, uint8_t *v, uint8_t mask, uint8_t clr, uint8_t set)
{
    uint8_t k;
    pr_at(r, OL + 27);
    li_prompt();
    for (;;) {
        k = waitkey();
        if (k == 0x04 || k == 0x05 || k == 0x0D || k == 0x07) {
            pr_char(' ');
            return k == 0x0D ? 0 : k;
        }
        k &= 0xDF;
        if (k == clr || k == set)
            break;
    }
    pr_char(k);
    if (k == clr)
        *v &= ~mask;
    else
        *v |= mask;
    return 0;
}

/* 0x7813: a number of up to digits digits at column 27 of row r. Returns
 * INV VIDEO, TRUE VIDEO or EDIT to leave the list, else 0 with *typed 0
 * when nothing was typed. */
uint8_t opt_num(uint8_t r, uint32_t *n, uint8_t digits, uint8_t *typed)
{
    uint8_t k;
    pr_at(r, OL + 27);
    k = num_input32(n, digits);
    if (k == 0x04 || k == 0x05 || k == 0x07)
        return k;
    *typed = numlen != 0;
    return 0;
}

/* 0x7109: the option screen. */
static void opt_screen(void)
{
    prt_title();
    opt_lines(14, 4, OL + 16, OL + 25);
    opt_show(4, options, 14);
    pr_ink(2);
    pr_strat(24, OL + 1, gp_press);
    pr_ink(1);
    pr_str(gp_enter);
    pr_ink(2);
    pr_str(gp_defaults);
    pr_ink(1);
    pr_strat(25, OL + 8, gp_invvid);
    pr_ink(2);
    pr_str(gp_again);
    pr_ink(1);
    pr_strat(26, OL + 8, gp_truevid);
    pr_ink(2);
    pr_str(gp_toprint);
    pr_ink(1);
    pr_strat(27, OL + 8, gp_edit);
    pr_ink(2);
    pr_str(gp_tomenu);
    pr_ink(1);
}

/* 0x718E: each option in turn. ENTER keeps a value; INV VIDEO (start
 * again), TRUE VIDEO (print now) and EDIT (back to the menu) leave with
 * their code; 0 after the last option. */
static uint8_t opt_ask(void)
{
    uint32_t n;
    uint8_t k, t, i;
    p_to = textlines + 1;
    p_from = 1;
    /* The lines: the original takes four digits; the text can now have
     * more lines. */
    if ((k = opt_num(4, &n, 7, &t)))
        return k;
    if (t)
        p_from = n;
    if ((k = opt_num(5, &n, 7, &t)))
        return k;
    if (t)
        p_to = n + 1;
    if ((k = opt_num(6, &n, 4, &t)))
        return k;
    if (t)
        set_copies = (uint16_t)n;
    if ((k = opt_num(7, &n, 4, &t)))
        return k;
    if (t)
        set_spacing = (uint8_t)n;
    if ((k = opt_flag(8, &fl77, 0x01, 'C', 'S')))
        return k;
    if (fl77 & 1) {
        fl77 |= 2;
        pr_at(9, OL + 27);
        pr_char('Y');
    } else if ((k = opt_flag(9, &fl77, 0x02, 'N', 'Y')))
        return k;
    for (i = 0; i < 3; ++i)
        if ((k = opt_flag(10 + i, &fl77, options[6 + i].mask, 'N', 'Y')))
            return k;
    if (fl77 & 0x10) {
        if ((k = opt_flag(13, &fl77, 0x20, 'T', 'B')))
            return k;
        if ((k = opt_flag(14, &fl77, 0x40, 'M', 'S')))
            return k;
        if ((k = opt_num(15, &n, 4, &t)))
            return k;
        if (t)
            set_startpg = (uint16_t)n;
    }
    if ((k = opt_num(16, &n, 4, &t)))
        return k;
    if (t)
        set_prtlm = (uint8_t)n;
    return opt_flag(17, &fl77, 0x80, 'N', 'Y');
}

/* A message, then a key (the style of "File too big"). */
static void message(const uint8_t *s)
{
    scr_textmode();
    pr_at(0, 0);
    pr_str(s);
    pr_str(gp_anykey);
    waitkey();
}

/* 0x7271: main menu P and D (fileop 0 and 2). Returns the menu's answer. */
void *prt_main(void)
{
    uint8_t k, c;
    taddr_t a;
    if (!textchars)
        return (void *)2;
    do {
        opt_screen();
        k = opt_ask();
    } while (k == 0x05);
    if (k == 0x07)
        return (void *)2;
    /* The Next has no printer port: without a "P" driver nothing can print. */
    if (drv_call(0xF7, 0) == DRV_NONE) {
        message(no_driver);
        return (void *)2;
    }
    if (fileop == 2) {
        k = (uint8_t)(uint16_t)sp_far16(files_mergeopen, SP_BANK16(FILES_BANK));
        if (k != 3)
            return (void *)(uint16_t)k;
        return (void *)(uint16_t)merge_start();
    }
    pl_n = 0;
    a = textstart;
    text_at(&a, &c);
    if (c == set_filech)
        return (void *)(uint16_t)print_list();
    return (void *)(uint16_t)print_text();
}
