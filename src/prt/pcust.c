/* Customise I and T (TC3 of the original: 0x986E-0x98F8, 0x9B66-0x9C32,
 * 0x9DB7-0x9E25) and the printer table (TASTABLE 0xE700).
 *
 * The printer table holds a count, then records of a character, a length
 * and up to 32 bytes. Every byte the printer gets from the text goes
 * through it (prt.c, out_tab); record 0xFE is the initialisation sequence,
 * sent at the start of each copy. Customise I edits record 0xFE, T the
 * record of any other character; a sequence is typed as a comma list of
 * numbers 0-255, quoted text, ESC and BS (0x7FE7).
 *
 * The original's Customise C, the printer interface (serial or parallel,
 * the stop bits and the baud rate), is left out: on the Next the installed
 * "P" driver drives the printer. */
#include <ctype.h>
#include <string.h>
#include <arch/zxn/esxdos.h>
#include "../tw.h"
#include "prt.h"

extern uint8_t gp_table[TABLE_ROOM];
extern const uint8_t gp_c_defaults[], gp_c_init[], gp_c_trans[], gp_c_type[];
extern const uint8_t gp_c_seqfor[], gp_c_keys[], gp_c_seq[], gp_c_retry[];
extern const uint8_t gp_e1[], gp_e2[], gp_e3[], gp_e4[], gp_e5[], gp_e6[];

/* WORKAROUND(z88dk bank-array-integer-range): the plain form uses the
 * arrays gp_table and errs by those names; each is reached through a
 * pointer of that name. */
static uint8_t *const table = gp_table;
static const uint8_t *const err_list[6] = { gp_e1, gp_e2, gp_e3, gp_e4, gp_e5, gp_e6 };
static const uint8_t *const *const errs = err_list;

static const uint8_t seq_ends[] = { 0x0D, 0x07, 0 };            /* 0xA3E2 */
static const uint8_t trans_ends[] = { 0x0D, 0xC7, 0xC8, 0xC9, 0 };  /* 0x98F9 */

#define SEQBUF   (NAMEBUF + 1)          /* 0x6410: the sequence as typed */

uint8_t *prt_table(void)
{
    return table;
}

/* The end of the table: the place after its last record (0x80E3 with a
 * character no record has). */
static uint8_t *tab_end(void)
{
    uint8_t *p = table + 1, n = table[0];
    for (; n; --n)
        p += 2 + p[1];
    return p;
}

/* 0x9DB7: the sequence of len bytes at s as text into SEQBUF: ESC, BS,
 * a character from space to 0x7F as "c", others (and the quote and the
 * comma) as numbers, with commas between. Returns the text's length. */
static uint8_t seq_text(const uint8_t *s, uint8_t len)
{
    uint8_t *d = SEQBUF, c, num[5], i;
    while (len) {
        c = *s++;
        if (c == 0x1B) {
            *d++ = 'E';
            *d++ = 'S';
            *d++ = 'C';
        } else if (c == 0x08) {
            *d++ = 'B';
            *d++ = 'S';
        } else if (c < 0x20 || c >= 0x80 || c == '"' || c == ',') {
            num5(c, num);
            for (i = 0; i < 5; ++i)
                if (num[i] != ' ')
                    *d++ = num[i];
        } else {
            *d++ = '"';
            *d++ = c;
            *d++ = '"';
        }
        if (--len)
            *d++ = ',';
    }
    return (uint8_t)(d - SEQBUF);
}

/* 0x7FE7: the text in SEQBUF (ended by CR) as bytes after the length byte
 * at r; the length into r. 0, or the error number 1-6: too many codes,
 * double comma, invalid symbol, improper string, numeric error, no room. */
static uint8_t seq_parse(uint8_t *r)
{
    uint8_t *h = r + 1, *s = SEQBUF, b = 32, c, a;
    for (;;) {
        a = *s;
        if (a == 0x0D)
            break;
        if (!b)
            return 1;
        if (a == ',')
            return 2;
        if (a == '"') {
            /* 0x804D */
            if (*++s == '"')
                return 4;
            for (;;) {
                if (!b)
                    return 1;
                *h++ = *s++;
                --b;
                if (*s == 0x0D)
                    return 4;
                if (*s == '"')
                    break;
            }
            c = *--h;
            ++b;
        } else if (isdigit(a)) {
            /* 0x8073 */
            c = 0;
            for (;;) {
                if ((uint16_t)c + (uint8_t)(a - '0') > 255)
                    return 5;
                c += a - '0';
                if (s[1] == 0x0D || s[1] == ',')
                    break;
                a = *++s;
                if (!isdigit(a) || c > 25)
                    return 5;
                c *= 10;
            }
        } else if (a == 'E') {
            if (*++s != 'S' || *++s != 'C')
                return 3;
            c = 0x1B;
        } else if (a == 'B') {
            if (*++s != 'S')
                return 3;
            c = 0x08;
        } else
            return 3;
        /* 0x8039 */
        a = *++s;
        if (a == ',')
            ++s;
        else if (a != 0x0D)
            return 3;
        *h++ = c;
        --b;
    }
    *r = 32 - b;
    if (h >= table + TABLE_SIZE)
        return 6;
    return 0;
}

/* 0x9C0B: the record at old out of the table. */
static void tab_delete(uint8_t *old)
{
    uint8_t *next, *end;
    if (!table[0])
        return;
    end = tab_end();
    next = old + 2 + old[1];
    if (end != next)
        memmove(old, next, end - next);
    --table[0];
}

/* 0x9B66: the sequence of character ch: shown as text at row 16, edited,
 * parsed into a new record at the end of the table, which replaces the old
 * one. A sequence of just ch itself takes the character's record away. */
static void edit_seq(uint8_t ch)
{
    uint8_t *r, len, k, e, fake[2];
    uint16_t l16;
    const uint8_t *seq;
    r = (uint8_t *)tab_find(ch);
    if (r) {
        len = r[1];
        seq = r + 2;
    } else {
        fake[0] = ch;
        len = 1;
        seq = fake;
    }
    len = seq_text(seq, len);
    SEQBUF[len] = 0xFF;
    for (;;) {
        /* 0x9B92 */
        pr_strat(26, OL, gp_c_seq);
        pr_at(16, 0);
        k = line_input(SEQBUF, 0x7F, len, seq_ends, &l16);
        len = (uint8_t)l16;
        if (k == 0x07)
            return;
        SEQBUF[len] = 0x0D;
        r = tab_end();
        r[0] = ch;
        e = seq_parse(r + 1);
        if (!e)
            break;
        /* 0x80BA: the error on row 21, then ENTER to try again. */
        pr_clrrow(26);
        pr_strat(26, OL, errs[e - 1]);
        pr_clrrow(27);
        pr_strat(27, OL, gp_c_retry);
        do {
            k = waitkey();
            if (k == 0x07)
                return;
        } while (k != 0x0D);
        pr_clrrow(26);
        pr_clrrow(27);
    }
    /* 0x9BE9 */
    if (r[1] == 1 && r[2] == ch) {
        r = (uint8_t *)tab_find(ch);
        if (r)
            tab_delete(r);
        return;
    }
    {
        uint8_t *old = (uint8_t *)tab_find(ch);
        ++table[0];
        if (old)
            tab_delete(old);
    }
}

/* 0x9DA0 */
static void defaults_line(void)
{
    pr_strat(27, OL, gp_c_defaults);
}

/* 0x986E: I, the printer initialisation sequence. */
void *prt_cust_init(void)
{
    prt_title();
    pr_ink(2);
    pr_strat(4, OL, gp_c_init);
    pr_ink(1);
    edit_seq(0xFE);
    return 0;
}

/* 0x9887: T, the character translations, one character after another
 * until ENTER alone. SYMBOL SHIFT Q, W and E stand for line feed,
 * carriage return and form feed. */
void *prt_cust_trans(void)
{
    uint8_t k, ch;
    uint16_t len;
    for (;;) {
        prt_title();
        pr_ink(2);
        pr_strat(4, OL + 1, gp_c_trans);
        pr_ink(1);
        pr_strat(6, OL, gp_c_type);
        pr_strat(7, OL, gp_c_seqfor);
        pr_strat(11, OL, gp_c_keys);
        pr_at(9, OL + 15);
        k = line_input(SEQBUF, 1, 0, trans_ends, &len);
        if (k == 0xC7) {
            pr_char('L');
            pr_char('F');
            ch = 0x0A;
        } else if (k == 0xC9) {
            pr_char('C');
            pr_char('R');
            ch = 0x0D;
        } else if (k == 0xC8) {
            pr_char('F');
            pr_char('F');
            ch = 0x0C;
        } else {
            if (!len)
                return 0;
            ch = SEQBUF[0];
        }
        edit_seq(ch);
    }
}

/* The printer table to or from the settings file (settings.c), which is
 * open as cfg_fh. */
extern uint8_t cfg_fh, cfg_save;

void *prt_tabfile(void)
{
    if (cfg_save)
        esx_f_write(cfg_fh, table, TABLE_SIZE);
    else
        esx_f_read(cfg_fh, table, TABLE_SIZE);
    return 0;
}
