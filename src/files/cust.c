/* Customise (the original's TC3 overlay, 0x9800-0xA3FF, which main menu C
 * loads over the edit window): a menu of L (page layout), I (printer
 * initialisation), T (character translations) and P (change program). I
 * and T are in bank prt (src/prt/pcust.c) with the printer table. P leaves
 * out the RAM disc size, and suppress catalogue, as the NextZXOS file
 * browser takes the catalogue's place. The original's C (configure
 * printer) is left out: the installed "P" driver drives the printer. */
#include <stdint.h>
#include "mem/mem.h"
#include "../tw.h"

extern const uint8_t gd_title[], gd_title2[], gd_title3[];
extern const uint8_t gd_c_exit[], gd_c_menu[], gd_c_defaults[], gd_c_confirm[];
extern const uint8_t gd_c_layout[], gd_c_dprinter[], gd_c_init[], gd_c_dprint[];
extern const uint8_t gd_c_trans[], gd_c_program[], gd_c_layout_t[];
extern const uint8_t gd_o_top[], gd_o_head[], gd_o_lines[], gd_o_foot[], gd_o_bot[];
extern const uint8_t gd_o_pen1[], gd_o_pen2[], gd_o_paper[], gd_o_bord1[], gd_o_bord2[];
extern const uint8_t gd_o_cursor[], gd_o_lmargin[], gd_o_rmargin[], gd_o_stops[];
extern const uint8_t gd_o_confirm[], gd_o_unlock[], gd_o_edge[];
extern const uint8_t gd_o_mergech[], gd_o_filech[], gd_o_spool[];

void *prt_cust_init(void);
void *prt_cust_trans(void);

/* An entry of an option list (0x7DF9): its text, then a number at *v, or
 * with mask set, the letter for the bit mask in *v. */
typedef struct {
    const uint8_t *text;
    uint8_t *v;
    uint8_t mask;
} opt_t;

/* WORKAROUND(z88dk bank-array-integer-range): the plain form is the arrays
 * layout, program and citems, used by those names; each is reached through a
 * pointer of that name. */
static const opt_t layout_list[] = {        /* 0x9F0B */
    { gd_o_top, &set_gap[0], 0 }, { gd_o_head, &set_gap[1], 0 },
    { gd_o_lines, &set_pagelines, 0 }, { gd_o_foot, &set_gap[2], 0 },
    { gd_o_bot, &set_gap[3], 0 },
};
static const opt_t *const layout = layout_list;

static const opt_t program_list[] = {       /* 0xA14E */
    { gd_o_pen1, &set_pen1, 0 }, { gd_o_pen2, &set_pen2, 0 },
    { gd_o_paper, &set_paper, 0 }, { gd_o_bord1, &set_border1, 0 },
    { gd_o_bord2, &set_border2, 0 }, { gd_o_cursor, &set_cursor, 0 },
    { gd_o_lmargin, &set_lmargin, 0 }, { gd_o_rmargin, &set_rmargin, 0 },
    { gd_o_mergech, &set_mergech, 0 }, { gd_o_filech, &set_filech, 0 },
    { gd_o_stops, &set_fullstop, 0 }, { gd_o_spool, &fl38, 0x08 },
    { gd_o_confirm, &fl76, 0x02 }, { gd_o_unlock, &fl76, 0x01 },
    { gd_o_edge, &fl0b, 0x20 },
};
#define NPROGRAM (sizeof(program_list) / sizeof(program_list[0]))
static const opt_t *const program = program_list;

/* 0x70EB: CLS and the title lines. */
void tw_title(void)
{
    scr_textmode();
    pr_ink(1);
    pr_centre(0, gd_title);
    pr_centre(1, gd_title2);
    pr_centre(2, gd_title3);
}

/* The option lists start at column OL; the value typed is at OL + 27. */
#define OL 24

/* 0x7DF9: the list from row r, each entry's value in brackets. */
static void opt_list(uint8_t r, const opt_t *o, uint8_t n)
{
    for (; n; --n, ++o) {
        pr_strat(r++, OL, o->text);
        if (o->mask)
            pr_char((*o->v & o->mask) ? 'Y' : 'N');
        else
            pr_num(*o->v);
        pr_char(')');
        pr_char(0x0D);
    }
}

/* 0x7E40: the lines under n rows from row r, from column OL + 12 to the
 * value. */
static void opt_lines(uint8_t n, uint8_t r)
{
    for (; n; --n, ++r)
        pr_uline(r, OL + 12, OL + 26);
}

/* 0x9C33 with 0x7D36: a number typed at column 27 of row r into *v. 0 to go
 * on; otherwise the key that ends the list: INV VIDEO, TRUE VIDEO or EDIT.
 * Nothing typed, or a number over 255, keeps the value; *typed says whether
 * one was stored. */
static uint8_t opt_number(uint8_t r, uint8_t *v, uint8_t *typed)
{
    uint16_t n;
    uint8_t k;
    *typed = 0;
    pr_at(r, OL + 27);
    k = num_input(&n);
    if (k == 0x05 || k == 0x04 || k == 0x07)
        return k;
    if (n > 255 || !numlen)
        return 0;
    *v = (uint8_t)n;
    *typed = 1;
    return 0;
}

static uint8_t yn_letter;       /* opt_yesno took Y or N */

/* 0x7E60: Y or N at column 27 of row r sets or clears mask in *v; ENTER
 * keeps it. 0 to go on, or INV VIDEO, TRUE VIDEO or EDIT. */
static uint8_t opt_yesno(uint8_t r, uint8_t *v, uint8_t mask)
{
    uint8_t k;
    yn_letter = 0;
    pr_at(r, OL + 27);
    li_prompt();
    for (;;) {
        k = waitkey();
        if (k == 0x04 || k == 0x05 || k == 0x0D || k == 0x07) {
            if (k != 0x07)
                pr_char(' ');
            return k == 0x0D ? 0 : k;
        }
        k &= 0xDF;
        if (k == 'N' || k == 'Y') {
            if (k == 'N')
                *v &= ~mask;
            else
                *v |= mask;
            yn_letter = 1;
            return 0;
        }
    }
}

/* 0x980F: L, the page layout. */
static void cust_layout(void)
{
    uint8_t i, k, t;
    do {
        tw_title();
        pr_strat(27, OL, gd_c_defaults);
        pr_ink(2);
        pr_centre(4, gd_c_layout_t);
        pr_ink(1);
        opt_lines(5, 7);
        opt_list(7, layout, 5);
        k = 0;
        for (i = 0; i < 5 && !k; ++i)
            k = opt_number(7 + i, layout[i].v, &t);
    } while (k == 0x05);
}

/* 0x98FE: P, change program. The left margin is shown from 1, as the
 * original shows it. */
static void cust_program(void)
{
    uint8_t i, k, t;
    do {
        tw_title();
        pr_strat(27, OL, gd_c_defaults);
        ++set_lmargin;
        opt_lines(NPROGRAM, 4);
        opt_list(4, program, NPROGRAM);
        --set_lmargin;
        k = 0;
        for (i = 0; i < NPROGRAM && !k; ++i) {
            const opt_t *o = &program[i];
            if (o->mask) {
                k = opt_yesno(4 + i, o->v, o->mask);
                /* 0x9A2B: Y or N to print spooling abandons printing
                 * and empties the spool (0x6991). */
                if (o->v == &fl38 && yn_letter) {
                    fl76 |= 8;
                    spool_empty();
                }
                continue;
            }
            k = opt_number(4 + i, o->v, &t);
            if (k)
                break;
            if (o->v == &set_cursor) {
                /* 0x9991 */
                if (set_cursor < 0x20)
                    set_cursor = 0x8C;
            } else if (o->v == &set_lmargin) {
                /* 0x99A6 */
                if (t) {
                    --set_lmargin;
                    if (set_lmargin >= 0x7F)
                        set_lmargin = 0x7E;
                }
            } else if (o->v == &set_rmargin) {
                /* 0x99BE */
                if (set_lmargin >= set_rmargin || set_rmargin >= 0x81)
                    set_rmargin = 0x80;
            } else if (o->v == &set_fullstop) {
                /* 0x99EF */
                if (set_fullstop != 1 && set_fullstop != 2)
                    set_fullstop = 1;
            }
        }
    } while (k == 0x05);
    /* 0x9929: the colours into use. */
    scr_palette();
    pr_ink(1);
}

typedef struct {
    uint8_t key, row;
    const uint8_t *text;
} citem_t;

static const citem_t citem_list[4] = {
    { 'L', 8, gd_c_layout }, { 'I', 11, gd_c_init }, { 'T', 14, gd_c_trans },
    { 'P', 16, gd_c_program },
};
#define CI_COL 26
static const citem_t *const citems = citem_list;

/* 0x9D6E: the item of key k, shown again; its index, or 0xFF. */
static uint8_t cust_match(uint8_t k)
{
    uint8_t i;
    for (i = 0; i < 4; ++i)
        if (citems[i].key == k) {
            pr_strat(citems[i].row, CI_COL, citems[i].text);
            return i;
        }
    return 0xFF;
}

/* 0x9C54: the customisation menu; an item's key, or EDIT. */
static uint8_t cust_menu(void)
{
    uint8_t k, i, ink, f, f0;
    border(set_border1);
    tw_title();
    pr_box(7, 22, 17, 57);
    pr_hline(9, 22, 57);
    pr_hline(12, 22, 57);
    pr_hline(15, 22, 57);
again:
    pr_ink(2);
    pr_centre(5, gd_c_menu);
    pr_ink(1);
    pr_strat(8, CI_COL, gd_c_layout);
    pr_strat(10, CI_COL, gd_c_dprinter);
    pr_strat(11, CI_COL, gd_c_init);
    pr_strat(13, CI_COL, gd_c_dprint);
    pr_strat(14, CI_COL, gd_c_trans);
    pr_strat(16, CI_COL, gd_c_program);
    pr_ink(2);
    pr_centre(24, gd_c_exit);
    for (;;) {
        k = waitkey();
        if (k == 0x07)
            return k;
        i = cust_match(k & 0xDF);
        if (i != 0xFF)
            break;
    }
    if (!(fl76 & 2)) {
        pr_ink(1);
        return citems[i].key;
    }
    pr_clrrow(24);
    pr_wrap32(23, 24, gd_c_confirm);
    ink = 0;
    f0 = 0;
    for (;;) {
        if (getkey()) {
            k = key_last;
            if (k == 0x0D)
                break;
            if (k == 0x0C) {
                pr_clrrow(23);
                pr_clrrow(24);
                goto again;
            }
            continue;
        }
        f = frames & 0x10;
        if (f == f0)
            continue;
        f0 = f;
        ink ^= 1;
        pr_ink(ink);
        cust_match(citems[i].key);
    }
    while (getkey())
        ;
    pr_ink(1);
    return citems[i].key;
}

/* 0x9800: main menu C. */
void customise(void)
{
    uint8_t k;
    while ((k = cust_menu()) != 0x07) {
        if (k == 'L')
            cust_layout();
        else if (k == 'P')
            cust_program();
        else if (k == 'I')
            sp_far16(prt_cust_init, SP_BANK16(PRT_BANK));
        else if (k == 'T')
            sp_far16(prt_cust_trans, SP_BANK16(PRT_BANK));
    }
}
