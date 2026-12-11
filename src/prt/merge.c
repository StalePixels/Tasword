/* A printed text line, and data merge (TC2 of the original: 0x81AC-0x8266,
 * 0x8317-0x8653, 0x7844-0x787F).
 *
 * Main menu D prints the text once for each record of a data file. A
 * record is lines of fields ended by a blank line; the text's merge codes,
 * the data merge character (& by default) and what follows it, take their
 * values from the record: &X a field, &"prompt" a line typed at print time,
 * &n a number counting up from n, && X op value ... && a condition. */
#include <ctype.h>
#include <string.h>
#include "../tw.h"
#include "prt.h"

extern const uint8_t gp_press[], gp_edit[], gp_tomenu[];
extern const uint8_t gp_dm_title[], gp_dm_all[], gp_dm_sel[], gp_dm_print[];
extern const uint8_t gp_dm_skip[], gp_dm_bad[], gp_dm_cont[];

static uint8_t m_all;           /* 0x6403: bit 0 all records, bit 7 the last */
static uint8_t m_prompt;        /* 0x84F8: &"prompt" number in the record */
static uint8_t m_num;           /* 0x84F9: &number number in the record */
static uint8_t m_op;            /* 0x84FB: '=', '<', '>', or 1 for '<>' */

/* 0x7914: the keys that end the line typed at a prompt: SYMBOL SHIFT A,
 * SYMBOL SHIFT B, EDIT, ENTER. */
static const uint8_t prompt_ends[] = { 0xE2, '*', 0x07, 0x0D, 0 };

/* ROM 0x2C8D ALPHA: 1 for a letter. */
static uint8_t is_alpha(uint8_t c)
{
    c &= 0xDF;
    return c >= 'A' && c <= 'Z';
}

/* 0x7844: a decimal number from the text at *a; *a after it. */
static uint16_t num_text(taddr_t *a)
{
    uint16_t n = 0;
    uint8_t c;
    while (isdigit(c = st_peek(*a))) {
        n = n * 10 + (c & 0x0F);
        ++*a;
    }
    return n;
}

/* 0x7869: a decimal number from memory at *p; *p after it. */
static uint16_t num_mem(const uint8_t **p)
{
    uint16_t n = 0;
    while (isdigit(**p)) {
        n = n * 10 + (**p & 0x0F);
        ++*p;
    }
    return n;
}

/* 0x844C: field letter c in the record from h: the merge character, then
 * c. Returns the place after them, or 0. */
static const uint8_t *m_find(const uint8_t *h, uint8_t c)
{
    uint8_t a;
    for (;;) {
        a = *h++;
        if (a == 0xFF)
            return 0;
        if (a != set_mergech)
            continue;
        a = *h++;
        if (a == 0xFF)
            return 0;
        if (a == c)
            return h;
    }
}

static const uint8_t *m_field(uint8_t c)
{
    return m_find(MREC, c);
}

/* 0x8469: &"prompt": the prompt up to its closing quote (or the line end),
 * the answer given at the same prompt of the last record, and a line of up
 * to 79 characters typed under it; nothing typed keeps the last answer.
 * The answer is printed. EDIT abandons printing. Returns the text address
 * after the prompt. */
static taddr_t m_prompt_code(taddr_t a)
{
    uint8_t c, k, *slot;
    uint16_t len;
    if (m_quiet)
        return a;
    pr_clrrow(10);
    pr_clrrow(12);
    pr_clrrow(13);
    pr_at(10, 1);
    for (;;) {
        c = st_peek(a++);
        if (c == '"' || !c)
            break;
        pr_char(c);
    }
    slot = MANS + m_prompt * 80;
    if (m_prompt + 1 < 6)
        ++m_prompt;
    pr_at(12, 1);
    pr_str(slot);
    pr_at(13, 1);
    k = line_input(NAMEBUF, 0x4F, 0, prompt_ends, &len);
    if (k == 0x07)
        fl76 |= 8;
    if (len) {
        memcpy(slot, NAMEBUF, len);
        slot[len] = 0xFF;
    }
    for (; *slot != 0xFF; ++slot)
        out_text(*slot);
    return a;
}

/* 0x84FC: &n: the n-th &number of the record prints its number plus a
 * count that goes up by one each time. Returns the text address after the
 * number. */
static taddr_t m_number(taddr_t a)
{
    uint8_t i, d[5];
    uint16_t n, *cnt;
    if (m_quiet)
        return a;
    --a;
    i = m_num;
    if (m_num + 1 < 16)
        ++m_num;
    cnt = MCOUNT + i;
    n = num_text(&a);
    num5(n + *cnt, d);
    ++*cnt;
    out_nospace(d, 5);
    return a;
}

/* 0x85B3: the comparison of an && condition into m_op. 1 when there is
 * none. */
static uint8_t m_readop(taddr_t *a)
{
    uint8_t c = st_peek((*a)++);
    if (c == '=' || c == '>') {
        m_op = c;
        return 0;
    }
    if (c != '<')
        return 1;
    c = st_peek((*a)++);
    if (c == '>')
        m_op = 1;
    else {
        --*a;
        m_op = '<';
    }
    return 0;
}

/* 0x8624: the field at h against the text at *a, a byte at a time, to the
 * end of the text line: '=', '<' (field before text) or '>'. */
static uint8_t m_textcmp(const uint8_t *h, taddr_t *a)
{
    uint8_t c, t;
    for (;;) {
        c = *h++;
        t = st_peek((*a)++);
        if (!t)
            return c ? '>' : '=';
        if (c == 0x0D || t > c) {
            while (st_peek((*a)++))
                ;
            return '<';
        }
        if (t < c) {
            while (st_peek((*a)++))
                ;
            return '>';
        }
    }
}

/* 0x8588: the condition is false: output held, and the line so far in the
 * output buffer dropped. */
static void m_false(void)
{
    ob_drop();
    m_quiet = 1;
}

/* 0x853B: && after the merge character. && then a space or the line end
 * ends a condition; && and a field letter starts one: false when the field
 * is missing; with an operator and a value, true or false by the compare,
 * as numbers when both are numbers (a number followed by a space or the
 * end), else as text to the end of the line. */
static taddr_t m_cond(taddr_t a)
{
    const uint8_t *h, *q;
    uint8_t c, r;
    taddr_t t;
    uint16_t fv, tv;
    c = st_peek(a++);
    if (!c || c == ' ') {
        m_quiet = 0;
        return a - 1;
    }
    if (!is_alpha(c))
        return a;
    h = m_field(c);
    if (!h) {
        m_false();
        return a;
    }
    if (m_readop(&a))
        return a;
    /* 0x855D: is the field a number? */
    q = h;
    num_mem(&q);
    if (*q != 0x0D && *q != ' ')
        goto text;
    /* 0x8577: is the text a number? */
    t = a;
    num_text(&t);
    c = st_peek(t);
    if (c && c != ' ')
        goto text;
    /* 0x85E6 */
    tv = num_text(&a);
    q = h;
    fv = num_mem(&q);
    if (m_op == '=')
        r = fv == tv;
    else if (m_op == 1)
        r = fv != tv;
    else if (m_op == '<')
        r = fv < tv;
    else
        r = fv > tv;
    if (r)
        m_quiet = 0;
    else
        m_false();
    return a;
text:
    /* 0x8596 */
    c = m_textcmp(h, &a);
    --a;
    if (m_op == 1)
        r = c != '=';
    else
        r = c == m_op;
    if (r)
        m_quiet = 0;
    else
        m_false();
    return a;
}

/* 0x81AC: the text line at a, after the left print margin; ends with the
 * line spacing. 0x1F (a forced page break) sets p_brk and prints as a
 * space. In data merge (fileop 2) the merge character starts a code; a
 * field's lines after its first each start a new printed line, indented to
 * the column of the code. Returns the address after the line. */
taddr_t print_line(taddr_t a)
{
    uint8_t c, mc, b = 0;
    const uint8_t *h;
    fl0b &= ~0x80;
    p_brk = 0;
    fl76 &= ~8;
    if (!st_peek(a)) {
        end_line();
        return a + 1;
    }
    out_lmargin();
    for (;;) {
        mc = set_mergech;
        c = st_peek(a++);
        if (!c)
            break;
        if (c == 0x1F) {
            p_brk = c;
            c = ' ';
        }
        if (c != mc || fileop != 2) {
            out_text(c);
            ++b;
            continue;
        }
        c = st_peek(a++);
        if (c == '"')
            a = m_prompt_code(a);
        else if (isdigit(c))
            a = m_number(a);
        else if (c == mc)
            a = m_cond(a);
        else if (is_alpha(c)) {
            /* 0x822C: the field, its lines up to the next field */
            h = m_field(c);
            if (!h)
                continue;
            for (;;) {
                c = *h++;
                if (c) {
                    out_text(c);
                    continue;
                }
                c = *h;
                if (c == 0xFF || c == mc)
                    break;
                end_line();
                out_lmargin();
                out_spaces(b);
            }
            continue;
        } else
            out_text(c);
        ++b;
    }
    end_line();
    return a;
}

/* ---- the data file ----------------------------------------------------- */

/* 0x8371: one record into MREC: CR LF or | ends a field line (a 0 in
 * MREC), a blank line or the end of the file ends the record, 0xFF after
 * it. The end of the file sets bit 7 of m_all. 0 when the record is too
 * long for MREC (the file "is not readable"). */
static uint8_t m_record(void)
{
    uint8_t *p = MREC, c;
    m_prompt = m_num = 0;
    tw_fgetc(&c);
    if (c == 0x1A)
        goto eof;
    for (;;) {
        *p++ = c;
        if (p == MREC_END)
            return 0;
        if (c == '|')
            goto field;
        if (c != 0x0D) {
            tw_fgetc(&c);
            if (c == 0x1A)
                goto eof;
            continue;
        }
        tw_fgetc(&c);
        if (c == 0x1A)
            goto eof;
    field:
        p[-1] = 0;
        tw_fgetc(&c);
        if (c == 0x1A)
            goto eof;
        if (c != 0x0D)
            continue;
        tw_fgetc(&c);
        if (c != 0x1A)
            goto end;
        break;
    }
eof:
    m_all |= 0x80;
end:
    *p = 0xFF;
    return 1;
}

/* 0x8317: data merge, with the data file open: the counts and the answers
 * cleared, All or Selected records, then each record: with Selected, its
 * first 18 lines shown and P to print it, S to skip it, EDIT to stop. The
 * text is printed for each record (0x7406). Returns 2, the menu again. */
uint8_t merge_start(void)
{
    uint8_t k, n, c;
    const uint8_t *p;
    memset(MCOUNT, 0, 0x33);
    memset(MANS, 0xFF, 0x1E1);
    scr_textmode();
    pr_strat(8, OL + 5, gp_dm_title);
    pr_strat(10, OL, gp_press);
    pr_strat(12, OL + 4, gp_dm_all);
    pr_strat(14, OL + 4, gp_dm_sel);
    pr_strat(16, OL + 4, gp_edit);
    pr_str(gp_tomenu);
    for (;;) {
        k = waitkey() & 0xDF;
        if (k == 0x07)
            goto close;
        if (k == 'A' || k == 'S')
            break;
    }
    m_all = k == 'A';
    for (;;) {
        /* 0x8371 */
        if (!m_record()) {
            tw_fclose();
            scr_textmode();
            pr_strat(10, OL + 1, gp_dm_bad);
            pr_strat(12, OL + 1, gp_dm_cont);
            waitkey();
            return 2;
        }
        if (!(m_all & 1)) {
            scr_textmode();
            pr_at(0, 0);
            for (p = MREC, n = 18; n && (c = *p++) != 0xFF;) {
                if (!c) {
                    c = 0x0D;
                    --n;
                }
                pr_char(c);
            }
            pr_strat(24, OL, gp_dm_print);
            pr_strat(25, OL + 7, gp_dm_skip);
            pr_strat(26, OL + 7, gp_edit);
            pr_str(gp_tomenu);
            for (;;) {
                k = waitkey() & 0xDF;
                if (k == 'S' || k == 0x07 || k == 'P')
                    break;
            }
            if (k == 0x07)
                goto close;
            if (k == 'S') {
                if (m_all & 0x80)
                    goto close;
                continue;
            }
        }
        /* 0x8410 */
        print_text();
        if ((fl76 & 8) || (m_all & 0x80))
            goto close;
        sheet_wait();
    }
close:
    tw_fclose();
    return 2;
}
