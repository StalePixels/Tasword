/* The routines both Tas-Spell banks use, included into each bank's one
 * source file: the original's library (strings, the screen, keys), the word
 * input (0xAF34), the dictionary in RAM pages and its decoding (0xBAC9).
 *
 * The original prints in two ways on its 32x24 screen: through the ROM in
 * 32 columns (RST 0x10, with its PRINT AT and its line wrap), and with its
 * own 4x8 font in 64 columns (0xDEFD). The port prints both with the
 * program's font on the 80x30 screen of menus. A print position of the
 * original is spread over the 80 columns: 32-column column c is column 5c/2, 64-column
 * column c is 5c/4, and the characters printed from there follow one a
 * column. Rows 0-21 stay where they are; rows 22 and 23, where Tas-Spell
 * asks its questions, are the screen's last rows, 28 and 29.
 *
 * DICTION.ARY is in RAM pages (SH->page), DICTION.INX after it. A place in
 * DICTION.ARY works as a +3DOS file position: a read at or past the end of
 * the file gets nothing and leaves the byte it was to fill as it was. */

/* ---- strings ------------------------------------------------------------- */

/* 0xEE13 + 1 + c: bit 0 for a capital letter (and _). For c from 0x80 the
 * original reads its own variables after the table; the port gives 0. */
static uint8_t cls_of(uint8_t c)
{
    return c < 0x80 ? gs_class[c] : 0;
}

/* ---- the dictionary in RAM pages ---------------------------------------------- */

/* The page of the byte at offset off of the pages. */
#define DPG(off) SH->page[((uint8_t)((off) >> 16) << 3) | ((uint8_t)((off) >> 8) >> 5)]

/* The byte at offset off of the pages. */
static uint8_t drd(uint32_t off)
{
    return pg_rd(DPG(off), (uint16_t)off & 0x1FFF);
}

/* 0xDEBF for one byte of DICTION.ARY: 0 at the end, c as it was. */
static uint8_t dgetc(uint8_t *c)
{
    if ((uint32_t)SH->dpos >= SH->ary_len)
        return 0;
    *c = drd(SH->dpos);
    ++SH->dpos;
    return 1;
}

/* The index entry at 0xF41C + 108 a + 4 b. A character that is not a
 * letter can put it outside the index: an apostrophe as the second letter is
 * b = -26, and with a first letter A the original reads before the index,
 * its own variables, where the port gives -1, no words; an underscore,
 * which the class table counts as a letter, is a = 30, and the original
 * reads past 0xFFFF in the ROM; the port reads the same addresses, where
 * the dot command has DivMMC over the ROM. */
static int32_t inx(int16_t a, int16_t b)
{
    int16_t off = a * 108 + b * 4;
    uint32_t v = 0;
    uint8_t i;
    if (off >= 0 && off <= INX_LEN - 4) {
        for (i = 4; i;) {
            --i;
            v = (v << 8) | drd(SH->ary_len + off + i);
        }
        return (int32_t)v;
    }
    if (off >= 0x10000 - 0xF41C && off < 0x10000 - 0xF41C + 0x4000)
        return *(const int32_t *)(off - (0x10000 - 0xF41C));
    return -1;
}

static const uint8_t *str_of(uint8_t n)
{
    return gs_strs + (gs_stroff[2 * n] | (gs_stroff[2 * n + 1] << 8));
}

/* 0xBAC9: the next record into buf, which holds the word before: h AND 31
 * of its letters stay, then an ending (h >> 5), or fragments until one with
 * bit 7 set. Returns the word's length. At the end of the file it returns 0
 * with buf as it was; the original decodes on there with the record byte
 * left from before, which can repeat a word or never end (0xD957, 0xA670). */
static uint16_t decode(uint8_t *buf)
{
    uint8_t *p = buf, n;
    const uint8_t *s;
    if (!dgetc(&SH->ef71))
        return 0;
    p += SH->ef71 & 31;
    n = SH->ef71 >> 5;
    if (n) {
        s = str_of(n);
        while ((*p++ = *s++))
            ;
    } else {
        for (;;) {
            if (!dgetc(&SH->ef71))
                break;
            s = str_of(8 + (SH->ef71 & 0x7F));
            while ((*p++ = *s++))
                ;
            --p;
            if (SH->ef71 & 0x80)
                break;
        }
        ++p;
    }
    return (uint16_t)(p - buf - 1);
}

/* ---- screen and keys ---------------------------------------------------------- */

static uint8_t p64r, p64c;      /* 0xDF7F, 0xDF80 */
static uint8_t p32r, p32c;      /* the ROM's print position, 32 columns */
/* Where the run of characters being printed started: its row and column
 * in the original's columns, and its column on the screen. */
static uint8_t r32r, r32c, d32, r64r, r64c, d64;

/* The screen row of the original's row r. */
static uint8_t sp_row(uint8_t r)
{
    return r < 22 ? r : r + 6;
}

/* 0xAD93 */
static void sp_cls(void)
{
    scr_textmode();
    p32r = p32c = 0;
    r32r = 0xFF;
}

/* Character c at row, col. A space also clears the columns up to end, the
 * end of the original's cell on the screen, so that a row of spaces blanks
 * what the original blanks. */
static void put_cell(uint8_t row, uint8_t col, uint8_t c, uint8_t end)
{
    pr_put(row, col, c);
    if (c == ' ')
        while (++col < end)
            pr_put(row, col, ' ');
}

/* PRINT AT row, col in 32 columns. */
static void sp_at(uint8_t row, uint8_t col)
{
    p32r = row;
    p32c = col;
    r32r = 0xFF;
}

/* The screen column of the next 32-column character; a new run starts at
 * a PRINT AT, a new row, or a place left of the run's start. */
static uint8_t col32(void)
{
    if (p32r != r32r || p32c < r32c) {
        r32r = p32r;
        r32c = p32c;
        d32 = (uint8_t)((p32c * 5) >> 1);
    }
    return d32 + (p32c - r32c);
}

/* 0xE3EE: a character through RST 0x10, as the ROM prints it: CR (and LF)
 * to the next row, BS back a column, and after the last column the next
 * character on the next row. */
static void sp_putc(uint8_t c)
{
    if (c == 0x0A || c == 0x0D) {
        p32c = 0;
        ++p32r;
        return;
    }
    if (c == 0x08) {
        if (p32c)
            --p32c;
        else if (p32r) {
            --p32r;
            p32c = 31;
        }
        return;
    }
    if (c < 0x20)
        return;
    if (p32c >= 32) {
        p32c = 0;
        ++p32r;
    }
    if (p32r < 24)
        put_cell(sp_row(p32r), col32(), c, (uint8_t)(((p32c + 1) * 5) >> 1));
    ++p32c;
}

/* 0xE342 */
static void sp_puts(const uint8_t *s)
{
    while (*s)
        sp_putc(*s++);
}

/* 0xAD9D: s at PRINT AT row1 - 1, col (0xDEEC). */
static void sp_printat(const uint8_t *s, uint8_t row1, uint8_t col)
{
    sp_at(row1 - 1, col);
    sp_puts(s);
}

/* 0xDEFD: a character in 64 columns. */
static void sp_putc64(uint8_t c)
{
    if (p64r != r64r || p64c < r64c) {
        r64r = p64r;
        r64c = p64c;
        d64 = (uint8_t)((p64c * 5) >> 2);
    }
    if (p64r < 24)
        put_cell(sp_row(p64r), d64 + (p64c - r64c), c, (uint8_t)(((p64c + 1) * 5) >> 2));
    if (p64c + 1 < 0x40)
        ++p64c;
}

/* 0xE30C */
static void sp_puts64(const uint8_t *s)
{
    while (*s)
        sp_putc64(*s++);
}

/* 0xC750 then 0xE30C: s in 64 columns at row, col. */
static void sp_at64(uint8_t row, uint8_t col, const uint8_t *s)
{
    p64r = row;
    p64c = col;
    r64r = 0xFF;
    sp_puts64(s);
}

/* 0xE9A7: waits for a key. */
static uint8_t sp_key(void)
{
    uint8_t k;
    SH->spw = 1;
    k = waitkey();
    SH->spw = 0;
    return k;
}

/* Y or N, in capitals (the key loops at 0xCB96, 0xCD53, 0xD587, 0xDBEF). */
static uint8_t yes_no(void)
{
    uint8_t k;
    do
        k = toupper(sp_key());
    while (k != 'N' && k != 'Y');
    return k;
}

/* 0xCCF9: "Do you want ..." (n: 0 suggested spellings, 1 more of them, 2
 * more matched words) and Y or N, then the row blank; 1 for Y. */
static uint8_t want(uint8_t n)
{
    uint8_t k;
    sp_at64(0x17, 0, gs_q_want);
    sp_puts64(n == 0 ? gs_q_sugg : n == 1 ? gs_q_more : gs_q_match);
    k = yes_no();
    sp_at64(0x17, 0, gs_q_blank);
    return k != 'N';
}

/* 0xAF34: a word typed at the print position into buf. Mode 0 takes
 * letters and apostrophes, up to 22 (the 22nd is taken back when a key
 * comes after it); mode 1 also question marks; mode 3, a user dictionary's
 * name, any character below 0x80, and ends the name with 0xFF: the
 * original takes 13, the port a path of up to NAME_MAX. DELETE at the
 * start goes on below 0, as in the original; buf has 24 bytes before it for
 * that, and a write further down is left out. Returns the length, or 0 for
 * EDIT. */
static int16_t sp_input(uint8_t *buf, uint8_t mode)
{
    int16_t len = 0;
    uint8_t k, done = 0;
    sp_putc(' ');
    sp_putc(0x8C);
    while (done != 0xFF) {
        k = toupper(sp_key());
        if (k == 0x0A || k == 0x0D || (mode != 3 && len == 22) || (mode == 3 && len == NAME_MAX)) {
            if (mode != 3 && len == 22)
                --len;
            done = 0xFF;
        }
        if (k == 0x0C) {
            sp_putc(8);
            sp_putc(' ');
            sp_putc(8);
            sp_putc(8);
            sp_putc(' ');
            sp_putc(8);
            sp_putc(0x8C);
            --len;
            continue;
        }
        if (k == 7)
            return 0;
        if (!(cls_of(k) & 1)) {
            if (mode == 1 && k == '?' && len < 23)
                goto store;
            if (mode == 3 && !(k & 0x80) && len < NAME_MAX && done != 0xFF)
                goto store;
            if (k != '\'')
                continue;
        }
    store:
        if (len >= -24)
            buf[len] = k;
        ++len;
        sp_putc(8);
        sp_putc(k);
        sp_putc(0x8C);
    }
    sp_putc(8);
    sp_putc(' ');
    if (len >= -24)
        buf[len] = mode == 3 ? 0xFF : 0;
    return len;
}
