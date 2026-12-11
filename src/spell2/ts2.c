/* Bank spell2's screens: anagrams (0xD24E), wild characters (0xD7C0) and
 * view dictionary (0xB664), which the menu in bank spell calls. */

/* ---- view dictionary (0xB664) ------------------------------------------------------- */

static const uint8_t s_a[] = "A";

/* 0xA403 in mode 1: w is looked up from the index entry of its first two
 * letters; when it is not there, w becomes the word at which the search
 * stopped. The file is then at the word after it. A word past the last
 * entry starts again at A. A word after the last word of the dictionary
 * becomes the last word; the original decodes on past the end of the file
 * there and never stops (0xA670). */
static void lookup1(uint8_t *w)
{
    int16_t a, b, f41a, f412;
    int32_t pos;
    uint8_t *e = SW->eefa.w;
    for (f412 = 0; (cls_of(w[f412]) & 1) || w[f412] == '\''; ++f412)
        ;
    a = (int16_t)w[0] - 0x41;
    b = (int16_t)w[1] - 0x41;
    e[0] = 0;
    if (f412 < 2)
        b = 0;
    if (a < 0)
        a = 0;
    pos = inx(a, b);
    if (!a && !b)
        pos = 0;
    while (pos == -1) {
        pos = inx(a, b);
        if (++b == 26) {
            if (++a == 26) {
                a = 0;
                strcpy(w, s_a);
                pos = 0;
            }
            b = 0;
        }
    }
    if (!a && !b)
        pos = 0;
    SH->dpos = pos;
    decode(e);
    if (!strcmp(w, e))
        return;
    for (f41a = 2; f41a <= f412 && 1 < f412; ++f41a)
        while (strncmp(e, w, f41a) < 0 && decode(e))
            ;
    if (!strcmp(w, e))
        return;
    strcpy(w, e);
}

/* 0xB95C: n + 1 words from the file in three columns of 21 rows. 1 at the
 * end of the dictionary, the word ZWIEBACK, or the end of the file. */
static uint16_t b95c(int16_t n, uint8_t *buf, int16_t row, int16_t col)
{
    uint16_t l;
    for (; n >= 0; --n) {
        l = decode(buf);
        if (l)
            sp_at64((uint8_t)row, (uint8_t)col, buf);
        if (!l || !strcmp(buf, gs_v_last2)) {
            sp_at64(0x16, 0, gs_v_end2);
            sp_key();
            return 1;
        }
        ++row;
        if (20 < row && !col) {
            row = 0;
            col = 0x15;
        }
        if (20 < row && col == 0x15) {
            row = 0;
            col = 0x2A;
        }
    }
    return 0;
}

/* 0xB664: the dictionary from a word typed, a page at a time. ENTER or
 * cursor down ends, cursor right is the next page, EDIT another word. */
void *spell_view(void)
{
    uint16_t ef53 = 0;
    uint8_t ff9e = 7, *w = SW->ff9f.w, *e = SW->ef3a.w;
    int16_t len;
    for (;;) {
        if (ff9e == 7) {
            sp_cls();
            sp_printat(gs_v_title, 1, 8);
            sp_printat(gs_v_prompt, 3, 0);
            len = sp_input(w, 0);
            if (len >= -24)
                w[len] = 0;
            if (!w[0])
                return 0;
            e[0] = 0;
            lookup1(w);
            strcpy(e, w);
            sp_cls();
            if (!strcmp(e, gs_v_last)) {
                sp_at64(3, 0, e);
                sp_at64(0x16, 0, gs_v_end);
                sp_key();
                return 0;
            }
            sp_at64(0, 0, w);
            sp_at64(0x16, 0, gs_v_keys);
            ef53 = b95c(0x3D, e, 1, 0);
        }
        if (ff9e == 9 && ef53 != 1) {
            sp_cls();
            sp_at64(0x16, 0, gs_v_keys2);
            ef53 = b95c(0x3E, e, 0, 0);
        }
        if (ef53 == 1)
            return 0;
        ff9e = sp_key();
        if (ff9e == 0x0D || ff9e == 0x0A)
            return 0;
    }
}

/* ---- anagrams (0xD24E) ---------------------------------------------------------- */

/* 0xD6C5: Shell sort of the n characters of s, the gap halved each pass. */
static void sortch(uint8_t *s, int16_t n)
{
    int16_t gap, i, j;
    uint8_t t;
    for (gap = n >> 1; gap > 0; gap >>= 1)
        for (i = gap; i < n; ++i)
            for (j = i - gap; j >= 0 && s[j + gap] < s[j]; j -= gap) {
                t = s[j];
                s[j] = s[j + gap];
                s[j + gap] = t;
            }
}

/* 0xD24E: the words with the letters of the word typed, from the index
 * entries of each pair of its letters; three columns of 14 rows from row
 * 7, in 32 columns. A word with an apostrophe goes back to the menu. */
void *spell_anag(void)
{
    static int16_t f3ae, f3cb, f3cd, f3cf, f3d6, f3d8, f3da;
    static uint8_t f3b0, f3b1;
    uint8_t *w = SW->ffb6.w, *d = SW->ffcd.w;
    int32_t f3d2;
    uint16_t f3b2;
    for (;;) {
        f3da = f3d8 = f3d6 = 0;
        sp_cls();
        sp_printat(gs_a_title, 1, 0x0B);
        sp_printat(gs_a_prompt, 4, 0);
        f3ae = sp_input(w, 0);
        if (!f3ae)
            return 0;
        if (f3ae == 1) {
            sp_printat(gs_a_single, 7, 0);
            goto none;
        }
        sp_at64(0x17, 0x17, gs_a_wait);
        sortch(w, f3ae);
        if (w[0] == '\'')
            return 0;
        for (f3cb = 0; f3cb < f3ae - 1; ++f3cb) {
            if (0 < f3cb && w[f3cb - 1] == w[f3cb])
                continue;
            for (f3cd = f3cb + 1; f3cd < f3ae; ++f3cd) {
                if (f3cb + 1 < f3cd && w[f3cd - 1] == w[f3cd])
                    continue;
                for (f3cf = 0; f3cf < 2; ++f3cf) {
                    if (!f3cf) {
                        f3b0 = w[f3cb];
                        f3b1 = w[f3cd];
                    } else {
                        f3b0 = w[f3cd];
                        f3b1 = w[f3cb];
                    }
                    f3d2 = inx((int16_t)f3b0 - 0x41, (int16_t)f3b1 - 0x41);
                    if (f3d2 == -1)
                        continue;
                    SH->dpos = f3d2;
                    d[0] = 0;
                    for (;;) {
                        f3b2 = decode(d);
                        if (d[1] != f3b1 || d[0] != f3b0 || !f3b2)
                            break;
                        if (f3b2 != (uint16_t)f3ae)
                            continue;
                        strcpy(SW->f3b4.w, d);
                        sortch(SW->f3b4.w, f3b2);
                        if (strcmp(w, SW->f3b4.w))
                            continue;
                        f3d6 = 1;
                        sp_at((uint8_t)(f3d8 + 7), (uint8_t)(f3da * 0x15));
                        sp_puts(d);
                        if (++f3d8 == 0x0E) {
                            ++f3da;
                            f3d8 = 0;
                            if (f3da == 3)
                                f3da = 0;
                        }
                        sp_at((uint8_t)(f3d8 + 7), (uint8_t)(f3da * 0x15));
                        sp_puts(gs_a_blank);
                    }
                }
            }
        }
        sp_at64(0x17, 0x17, gs_a_unwait);
    none:
        p64r = 0x17;
        p64c = 0;
        r64r = 0xFF;
        if (!f3d6) {
            sp_puts64(gs_a_none);
            sp_key();
            p64r = 0x17;
            p64c = 0;
            r64r = 0xFF;
        }
        sp_puts64(gs_a_again);
        if (yes_no() == 'N')
            return 0;
    }
}

/* ---- wild characters (0xD7C0) ----------------------------------------------------- */

/* 0xD7C0: the words that match a word with ? for each unknown letter,
 * scanned from the index entry its first two characters give: "??" the
 * whole dictionary, "?X" each first letter with X, "X?" the words that
 * start with X, "XY" those that start with XY. Three columns of 20 rows
 * less the 12 rows of help above them, then pages of 17 rows. */
void *spell_wild(void)
{
    static int16_t f3e3, f3e5, f3f3, f3f9, f400, f402, f404;
    static uint8_t f3fd;
    uint8_t *w = SW->ffb6.w, *d = SW->ffcd.w;
    const uint8_t *p, *q;
    int32_t f3f5;
    f400 = 0x0C;
    for (;;) {
        f404 = f402 = 0;
        sp_cls();
        sp_printat(gs_w_title, 1, 9);
        sp_printat(gs_w_help, 3, 0);
        sp_printat(gs_w_prompt, 9, 0);
        f3e5 = sp_input(w, 1);
        if (!f3e5 || w[0] == '\'')
            return 0;
        if (w[0] == '?' && w[1] == '?') {
            f3f5 = 0;
            f3f3 = 3;
        } else if (w[0] == '?') {
            f3fd = 0;
            do
                f3f5 = inx(f3fd, (int16_t)w[1] - 0x41);
            while (f3f5 == -1 && ++f3fd != 0x1B);
            f3f3 = 2;
        } else if (w[1] == '?') {
            f3f9 = 0;
            do
                f3f5 = inx((int16_t)w[0] - 0x41, f3f9++);
            while (f3f5 == -1 && f3f9 < 27);
            f3f3 = 1;
        } else {
            f3f5 = inx((int16_t)w[0] - 0x41, (int16_t)w[1] - 0x41);
            f3f3 = 0;
        }
        /* No index entry for the letters: no word matches. The original
         * sets 0xF3F3 to -1 there, then to 0 in either case, and scans from
         * -1, past the end of the file, where it never ends as the first
         * dictionary read of a session (0xD957). */
        if (f3f5 == -1)
            goto again;
        SH->dpos = f3f5;
        d[0] = 0;
        for (;;) {
            f3e3 = decode(d);
            if (!f3e3)
                return 0;
            if (!strcmp(d, gs_w_last)) {
                sp_at64(0x16, 0, gs_w_end);
                sp_key();
                return 0;
            }
            if (!f3f3 && (d[0] != w[0] || d[1] != w[1]))
                break;
            if (f3f3 == 1 && d[0] != w[0])
                break;
            if (f3f3 == 2 && d[1] != w[1]) {
                for (;;) {
                    if (++f3fd == 0x1B)
                        break;
                    f3f5 = inx(f3fd, (int16_t)w[1] - 0x41);
                    if (f3f5 != -1)
                        break;
                }
                if (f3fd == 0x1B)
                    break;
                SH->dpos = f3f5;
                d[0] = 0;
            }
            if (f3e3 != f3e5)
                continue;
            p = w;
            q = d;
            do {
                if (*p != '?' && *q != *p)
                    break;
                ++q;
                ++p;
            } while (*p);
            if (*p)
                continue;
            sp_at64((uint8_t)(f400 + f404), (uint8_t)(f402 * 0x15), d);
            if (++f404 + f400 != 0x14)
                continue;
            ++f402;
            f404 = 0;
            if (f402 != 3)
                continue;
            if (!want(2))
                break;
            sp_cls();
            sp_printat(gs_w_title2, 1, 2);
            f400 = 3;
            f402 = 0;
        }
    again:
        sp_at64(0x17, 0, gs_w_again);
        f3fd = yes_no();
        if (f3fd == 'N')
            return 0;
        f400 = 0x0C;
    }
}
