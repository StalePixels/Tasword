/* Bank spell's screens: the menu (0xAB16), check text (0x9CCE), check word
 * with its suggestions (0xC76C, 0xCE4A) and the user dictionary (0xBE70).
 * Anagrams, wild characters and view dictionary are in bank spell2. */

/* ---- check text (0x9CCE) ---------------------------------------------------------- */

/* f410 and f414 count lines, ece8 the characters of the text: 16 bits in
 * the original, 32 for a text past 64K. */
static int32_t f410, f414, ece8;
static int16_t f416, f418, f40e;
static uint8_t eeea;

/* 0xA390: 1 for a character that is not a letter or an apostrophe. */
static uint8_t issep(uint8_t c)
{
    return !(c == '\'' || isalpha(c));
}

/* 0xA139: the next word of the text from text address addr into buf, up to
 * 22 letters, with its line (f410) and column (f418). Returns the address
 * after it, or TEXT_EOT at the end of the text. A word cut at 22 letters
 * gets no 0 after it, as in the original. */
#define TEXT_EOT 0xFFFFFFFFUL
static taddr_t nextword(taddr_t addr, uint8_t *buf)
{
    uint8_t *start;
    f416 = f418;
    if (addr == textstart) {
        f416 = f418 = f414 = 1;
        ece8 = 0;
        f410 = 1;
    }
    for (;;) {
        eeea = toupper(st_peek(addr));
        ++f416;
        ++addr;
        if (!eeea) {
            f418 = f416;
            f410 = f414;
            f416 = 1;
            ++f414;
        }
        ++ece8;
        if (addr == gaplo)
            addr = gaphi + 1;
        if ((uint32_t)ece8 == textchars || textstart + textchars == addr) {
            f418 = f416;
            f410 = f414;
            *buf = 0;
            return TEXT_EOT;
        }
        if (!issep(eeea))
            break;
    }
    --addr;
    --ece8;
    --f416;
    start = buf;
    while (buf - start < 22) {
        eeea = toupper(st_peek(addr));
        ++addr;
        ++f416;
        ++ece8;
        if (addr == gaplo)
            addr = gaphi + 1;
        if ((uint32_t)ece8 == textchars || textstart + textchars == addr) {
            f418 = f416;
            f410 = f414;
            if (!issep(eeea))
                *buf++ = eeea;
            *buf = 0;
            return TEXT_EOT;
        }
        if (issep(eeea)) {
            *buf = 0;
            break;
        }
        *buf++ = eeea;
    }
    f40e = f416;
    if (!eeea) {
        f416 = 1;
        ++f414;
    }
    f418 = f416;
    f410 = f414;
    return addr;
}

/* 0xA920: 1 when w is one of the common words of 0xEA2C. 0xA802, which
 * would put a word there, never runs: the lookup never gives -1. */
static uint8_t cache_hit(const uint8_t *w)
{
    const uint8_t *p = gs_common;
    uint8_t n;
    for (n = 0; n < 30; ++n) {
        if (!strcmp(p, w))
            return 1;
        while (*p++)
            ;
    }
    return 0;
}

/* 0xAAA8: a byte to the printer through TC2's slot 0x62DA (0x8890), which
 * tries until the printer takes it. With no "P" driver the byte goes
 * nowhere. */
static void lpt(uint8_t c)
{
    uint8_t r;
    for (;;) {
        r = drv_call(0xF7, 0);
        if (r == DRV_NONE)
            return;
        if (r == DRV_OK && drv_call(0xFB, c) == DRV_OK)
            return;
    }
}

/* 0xAA2F */
static void lpt_num(int32_t n)
{
    if (n < 0) {
        lpt('-');
        lpt_num(-n);
    } else if (n >= 10) {
        lpt_num((uint32_t)n / 10);
        lpt_num((uint32_t)n % 10);
    } else
        lpt('0' + n);
}

/* 0xA982: a word, padded to 23, its line and column, CR LF. */
static void a982(const uint8_t *w, int32_t line, int16_t col)
{
    int16_t n = 0;
    while (w[n])
        lpt(w[n++]);
    for (n = 23 - n; 0 < n; --n)
        lpt(' ');
    lpt_num(line);
    lpt(' ');
    lpt_num(col);
    lpt(0x0D);
    lpt(0x0A);
}

/* 0xAACF: 1 when w is in the open user dictionary. */
static uint16_t ulookup(const uint8_t *w, uint8_t *buf)
{
    for (;;) {
        if (!(1 < uread(buf)))
            return 0;
        if (!strcmp(w, buf))
            return 1;
    }
}

/* 0x9CCE: the words of the text that are in neither the common words, the
 * dictionary nor the user dictionary, with their line and column, on the
 * screen a page at a time or on the printer. */
static void check_text(void)
{
    taddr_t eed6;
    uint16_t eee2;
    int16_t eeda, eee6, i;
    uint8_t eede, eed8, k;
    uint8_t *w = SW->ct.w;
    if (!textchars)
        return;
    eed6 = textstart;
    if (textstart == gaplo)
        eed6 = gaphi + 1;
    /* The count of characters read starts at 0 for each check. The
     * original sets it to 0 only at the start of a session and when it reads
     * from the start of the text before the gap (0xA16A). */
    ece8 = 0;
    eeda = 0;
    f412 = 0;
    eee6 = 3;
    SW->ct.u[0] = 0;
    f418 = f416 = f414 = f410 = 1;
    eede = 0;
    f40c = 0;
    sp_cls();
    eed8 = uopen(0);
    /* 0xAACA: no key yet. */
    keyq_clear();
    sp_printat(gs_t_printer, 8, 0);
    if (toupper(sp_key()) == 'Y')
        eede = 1;
    sp_printat(gs_t_single, 10, 0);
    if (toupper(sp_key()) == 'Y')
        f40c = 1;
    sp_cls();
    while (eed6 != TEXT_EOT) {
        sp_at64(0x16, 0, gs_t_quit);
        /* 0xAABE: a key typed meanwhile; EDIT stops. */
        if (getkey() && key_last == 7)
            break;
        keyq_clear();
        eed6 = nextword(eed6, w);
        if (0x1D < eeda) {
            eeda = 0;
            sp_printat(gs_t_blank, 1, 0);
        }
        sp_at(0, (uint8_t)eeda);
        sp_puts(w);
        for (i = 0; w[i]; ++i)
            ++eeda;
        ++eeda;
        if (cache_hit(w))
            eee2 = 0xFF;
        else
            eee2 = lookup(w);
        if (!eee2 && eed8 == 1) {
            urewind();
            eee2 = ulookup(w, SW->ct.u);
        }
        if (eee2)
            continue;
        if (eede == 1) {
            if (f416 == 1)
                a982(w, f410 - 1, f40e - f412 - 1);
            else
                a982(w, f410, f418 - f412 - 1);
            if (f410 == f414 - 1)
                f418 = f416;
            continue;
        }
        sp_at((uint8_t)(eee6 - 1), 0);
        ++eee6;
        sp_puts(w);
        sp_at((uint8_t)(eee6 - 2), 0x19);
        if (f416 == 1) {
            sp_num(f410 - 1);
            sp_at((uint8_t)(eee6 - 2), 0x1D);
            sp_num(f40e - f412 - 1);
        } else {
            sp_num(f410);
            sp_at((uint8_t)(eee6 - 2), 0x1D);
            sp_num(f418 - f412 - 1);
        }
        if (f410 == f414 - 1)
            f418 = f416;
        if (eee6 == 0x15) {
            sp_at64(0x16, 0, gs_t_more);
            if (toupper(sp_key()) == 'N')
                break;
            eee6 = 3;
            sp_cls();
        }
    }
    sp_at64(0x16, 0, gs_t_done);
    if (eed8 == 1)
        uclose();
    do
        k = toupper(sp_key());
    while (k != 0x0D);
}

/* ---- check word (0xC76C) ----------------------------------------------------------- */

/* 0xCE4A: scans the dictionary from pos and keeps the 10 words with the
 * lowest scores, |la - lb| + (la - c) + (lb - c), c being the letters that
 * match from the front and from the back, no more than either length. Mode
 * 2 takes the words that start with the same two letters, mode 1 those with
 * the same first letter and another second letter. Returns 0 when the word
 * itself is found. */
static uint16_t suggest(uint8_t mode, int32_t pos, const uint8_t *w)
{
    static int16_t f36c, f36e, f370, f376, f383, f385, f387, f3a6, i;
    static uint8_t f382;
    const uint8_t *f374, *f380, *f372;
    uint8_t *f378 = SW->f38d.w;
    f36c = 0;
    *f378 = 0;
    f376 = 0;
    for (f372 = w; *f372++;)
        ++f376;
    f372 -= 2;
    SH->dpos = pos;
    for (;;) {
        f382 = (uint8_t)decode(f378);
        /* 0: the end of the file, where the original decodes on. */
        if (f382 == 0x1A || !f382)
            return 1;
        if (mode == 1) {
            if (f378[0] != w[0])
                return 1;
            if (f378[1] == w[1])
                continue;
        }
        if (mode == 2 && (f378[0] != w[0] || f378[1] != w[1]))
            return 1;
        /* The front: on past both ends when the words are the same. */
        f380 = f378;
        f374 = w;
        f383 = 0;
        while (*f374 == *f380) {
            ++f383;
            if (!*f374)
                break;
            ++f374;
            ++f380;
        }
        if (f376 < f383)
            return 0;
        f380 = f378 + f382 - 1;
        f374 = f372;
        f385 = 0;
        while (*f374-- == *f380--)
            ++f385;
        f387 = f383 + f385;
        if (f376 < f387)
            f387 = f376;
        if (f382 < f387)
            f387 = f382;
        f3a6 = (f376 > f382 ? f376 - f382 : f382 - f376) + f382 + (f376 - f387) - f387;
        if (f36c < 10) {
            SW->f34a[f36c] = f3a6;
            strcpy(SW->f264[f36c], f378);
            if (f36c != 9) {
                ++f36c;
                continue;
            }
            ++f36c;
        } else {
            if (!(f3a6 < f36e))
                continue;
            SW->f34a[f370] = f3a6;
            strcpy(SW->f264[f370], f378);
        }
        /* The highest score and its place, the first of equal ones. */
        f36e = SW->f34a[0];
        f370 = 0;
        for (i = 1; i < 10; ++i)
            if (f36e < SW->f34a[i]) {
                f370 = i;
                f36e = SW->f34a[i];
            }
    }
}

/* The suggestions of score 2 (Close Match), 4 (Fair) and 6 (Poor) in three
 * columns from row top + 1; the other scores do not show. first: the first
 * list (0xC94F), which says "none" at row 7; the second (0xCAB2) stops a
 * column at row 21 and says "none" at row top + 2. Returns the longest
 * column. */
static int16_t columns(int16_t top, uint8_t first)
{
    int16_t f361, f363, f367, f369 = 0;
    for (f367 = 0; f367 < 3; ++f367) {
        f363 = 0;
        for (f361 = 0; f361 < 10; ++f361)
            if (SW->f34a[f361] == (f367 + 1) * 2) {
                ++f363;
                if (!first && f363 + top == 0x15)
                    break;
                sp_at64((uint8_t)(f363 + top + 1 - first), (uint8_t)(f367 * 0x15), SW->f264[f361]);
            }
        if (f369 < f363)
            f369 = f363;
        if (!f363)
            sp_at64(first ? 7 : (uint8_t)(top + 2), (uint8_t)(f367 * 0x15), first ? gs_c_none : gs_c_none2);
    }
    return f369;
}

/* 0xC76C */
static void check_word(void)
{
    int16_t f361, f369;
    uint16_t f365;
    int32_t ee0f;
    uint8_t *w = SW->f24d.w;
    for (;;) {
        sp_cls();
        p64r = 0;
        p64c = 0x17;
        r64r = 0xFF;
        sp_printat(gs_c_title, 1, 0x0B);
        sp_printat(gs_c_prompt, 3, 0);
        f361 = sp_input(w, 0);
        if (!f361)
            return;
        if (f361 == 1 || w[0] == '\'') {
            sp_at64(5, 0, w);
            sp_puts64(w[0] == 'A' || w[0] == 'I' ? gs_c_isin1 : gs_c_notin1);
            goto again;
        }
        sp_at64(0x17, 0x17, gs_c_wait);
        f365 = 1;
        ee0f = inx((int16_t)w[0] - 0x41, (int16_t)w[1] - 0x41);
        if (w[0] == 'A' && w[1] == 'A')
            ee0f = 0;
        if (ee0f != -1)
            f365 = suggest(2, ee0f, w);
        sp_at64(0x17, 0x17, gs_c_unwait);
        sp_at64(5, 0, w);
        if (!f365) {
            sp_puts64(gs_c_isin);
            goto again;
        }
        sp_puts64(gs_c_notin);
        if (!want(0))
            goto again;
        sp_at64(6, 0, gs_c_heads);
        f369 = columns(6, 1);
        if (!f369)
            ++f369;
        if (!want(1))
            goto again;
        sp_at64(0x17, 0x17, gs_c_wait2);
        f361 = 0;
        do
            ee0f = inx((int16_t)w[0] - 0x41, f361++);
        while (ee0f == -1);
        suggest(1, ee0f, w);
        columns(f369 + 6, 0);
    again:
        sp_at64(0x17, 0, gs_c_again);
        if (yes_no() == 'N')
            return;
    }
}

/* ---- the user dictionary (0xBE70) -------------------------------------------------- */

/* 0xBD8A: the words of the user dictionary in two columns of 13. The
 * original prints on past the second column; the port asks for a key and
 * goes on with the next two columns on a new screen. */
static void uv_title(void)
{
    sp_cls();
    sp_at(1, 5);
    sp_puts(gs_u_vtitle);
}

static void uview(void)
{
    int16_t ef95 = 2, ef8f = 3, ef91 = 0;
    urewind();
    uv_title();
    while (1 < ef95) {
        ef95 = uread(SW->ef76);
        if (ef91 == 2 && SW->ef76[0]) {
            sp_at64(0x16, 0x0E, gs_u_vkey);
            sp_key();
            uv_title();
            ef91 = 0;
        }
        sp_at64((uint8_t)ef8f, (uint8_t)(ef91 * 0x1F), SW->ef76);
        if (++ef8f == 0x10) {
            ef8f = 3;
            ++ef91;
        }
    }
    sp_at64(0x16, 0x0E, gs_u_vkey);
    sp_key();
}

/* 0xC10B: another user dictionary, picked in the browser; or after SPACE,
 * a name typed for one in the folder the user went to, and with Y it is
 * made when it is not there. When it will not open, the one before comes
 * back. 0xEFB0 is set only when a dictionary is picked or a name typed, so
 * EDIT keeps what the last change left. A dictionary in the folder the
 * program started in keeps its name alone, as path_of takes it. */
static uint8_t efb0;
void *files_browse(void);

/* The length of the start folder's full name when fpath begins with it,
 * else 0. */
static uint16_t in_start(void)
{
    uint16_t n;
    pg_get(MOVE_PAGE, SETPATH_OFS, fpath2, SETLEN);
    n = strlen(fpath2);
    return strncmp(fpath, fpath2, n) ? 0 : n;
}

static void uchange(void)
{
    int16_t len;
    uint16_t n, k;
    memcpy(SW->ef9a, un.name, UPATH_LEN);
    tw_brw = BR_DICT;
    if (sp_far16(files_browse, SP_BANK16(FILES_BANK))) {
        /* The full name of the file picked, in fpath. */
        k = in_start();
        n = strlen(fpath + k);
        if (n < UPATH_LEN) {
            memcpy(un.name, fpath + k, n + 1);
            efb0 = uopen(0);
        }
    } else {
        /* fpath holds the folder the user went to, ending with '/'. */
        k = in_start();
        n = strlen(fpath);
        sp_cls();
        sp_at(1, 0);
        sp_puts(gs_u_name);
        len = sp_input(un.name, 3);
        if (len) {
            uint8_t *p = un.name;
            while (*p && *p != 0xFF && *p != ':')
                ++p;
            if (len > 0 && k != n && *p != ':' && un.name[0] != '/' && n + len < UPATH_LEN) {
                memmove(un.name + n, un.name, len + 1);
                memcpy(un.name, fpath, n);
            }
            efb0 = uopen(0);
        }
    }
    SW->ff9f.w[0] = 0;
    if (!efb0) {
        sp_at64(0x16, 0, gs_u_create);
        if (toupper(sp_key()) == 'Y') {
            efb0 = uopen(1);
            /* The new dictionary's path into the settings file, alone. */
            if (efb0) {
                path_of(un.name);
                settings_upath(fpath);
            }
        }
        if (!efb0) {
            memcpy(un.name, SW->ef9a, UPATH_LEN);
            uopen(0);
        }
    }
    umark();
}

/* 0xC2A5: add (mode 0) or delete (mode 1) a word, keeping the words in
 * order, and write them all again. The original reads up to 26 words into
 * a table, and add says the dictionary is full after 25. The port reads
 * every word into the free memory of the text store, the gap between the
 * text before and after the cursor, which the menu has packed; the
 * dictionary is full when its words do not fit there. As in the original,
 * the list ends with an empty word, then 0x1A and the rest of the word
 * typed, and the file is written over from its start. */
static void uaddel(uint8_t mode)
{
    int16_t f247, f245;
    uint8_t *efe5 = un.word, *w = SW->efb2, l;
    taddr_t a, base = gaplo + 2;
    uint32_t n, i, at = 0xFFFFFFFFUL;
    for (;;) {
        sp_cls();
        sp_printat(gs_u_type, 2, 0);
        f247 = sp_input(efe5, 1);
        if (f247 < 1)
            return;
        if (f247 < 2 || 22 < f247)
            continue;
        break;
    }
    /* The words, each with its 0, from base; the read that ends the list
     * is not one of them. */
    f245 = 2;
    urewind();
    a = base;
    for (n = 0;; ++n) {
        f245 = uread(w);
        if (f245 < 2)
            break;
        l = (uint8_t)f245 + 1;
        if (a + l >= gaphi) {
            sp_at64(0x16, 0, gs_u_full);
            sp_key();
            return;
        }
        st_tobank(w, a, l);
        a += l;
    }
    /* The place of the word: the first word after it for add, the word
     * itself for delete. */
    for (i = 0, a = base; i < n; ++i) {
        st_frombank(a, w, gaphi - a < 24 ? (uint16_t)(gaphi - a) : 24);
        f245 = strcmp(efe5, w);
        if (!f245) {
            if (!mode) {
                sp_at64(0x16, 0, gs_u_isin);
                sp_key();
                return;
            }
            at = i;
            break;
        }
        if (f245 < 0 && !mode) {
            at = i;
            break;
        }
        a += strlen((char *)w) + 1;
    }
    if (mode == 1 && at == 0xFFFFFFFFUL) {
        sp_at64(0x16, 0, gs_u_notin);
        sp_key();
        return;
    }
    urewind();
    for (i = 0, a = base; i < n; ++i) {
        st_frombank(a, w, gaphi - a < 24 ? (uint16_t)(gaphi - a) : 24);
        a += strlen((char *)w) + 1;
        if (i == at) {
            if (mode)
                continue;
            uputs(efe5);
        }
        uputs(w);
    }
    if (!mode && at == 0xFFFFFFFFUL)
        uputs(efe5);
    else {
        *efe5 = 0;
        uputs(efe5);
    }
    *efe5 = 0x1A;
    uputs(efe5);
}

/* 0xBE70 */
static void user(void)
{
    uint8_t ef99 = 0, *p;
    if (!uopen(0))
        return;
    while (ef99 != 7) {
        sp_cls();
        for (p = un.name; *p != 0xFF; ++p)
            ;
        if (p != un.name) {
            *p = 0;
            sp_printat(gs_u_current, 0x15, 0);
            /* A name longer than the rows left before the question rows
             * shows its end. */
            if ((uint16_t)(p - un.name) <= (uint16_t)(22 - p32r) * 32 - p32c)
                sp_puts(un.name);
            else
                pr_tail(sp_row(p32r), col32(), (const char *)un.name, 2);
        }
        for (p = un.name; *p; ++p)
            ;
        *p = 0xFF;
        sp_printat(gs_u_title, 3, 8);
        sp_printat(gs_u_add, 6, 3);
        sp_printat(gs_u_view, 0x0A, 3);
        sp_printat(gs_u_delete, 8, 3);
        sp_printat(gs_u_change, 0x0C, 3);
        sp_printat(gs_u_exit, 0x0E, 3);
        ef99 = toupper(sp_key());
        switch (ef99) {
        case 'A':
        case 'D':
            urewind();
            uaddel(ef99 == 'D');
            uclose();
            uopen(0);
            umark();
            break;
        case 'C':
            uclose();
            uchange();
            break;
        case 'V':
            urewind();
            uview();
            break;
        }
    }
    uclose();
}

/* ---- the menu (0xAB16) ------------------------------------------------------------- */

static void menu(void)
{
    sp_cls();
    sp_printat(gs_m_title, 3, 0x0C);
    sp_printat(gs_m_text, 6, 3);
    sp_printat(gs_m_word, 8, 3);
    sp_printat(gs_m_anag, 0x0A, 3);
    sp_printat(gs_m_wild, 0x0C, 3);
    sp_printat(gs_m_view, 0x0E, 3);
    sp_printat(gs_m_user, 0x10, 3);
    sp_printat(gs_m_exit, 0x12, 3);
}

/* Main menu K: a session of Tas-Spell, then the main menu again (2). The
 * original's disc prompts at the start (0xAB1C) and at the end (0xAC5B)
 * are left out: the files stay in RAM pages. */
void *spell_main(void)
{
    uint8_t eceb, r;
    /* What TASSPELL.BIN and the memory after it start with each time
     * Tasword loads it (0x9C37 copies the name). */
    memset(SW, 0, sizeof(spwin_t));
    memcpy(SW->f264, gs_tc4_sugg, sizeof(gs_tc4_sugg));
    udefault(un.name);
    SH->ef71 = 0;
    ece8 = 0;
    efb0 = 0;
    sp_cls();
    if (!inx_there()) {
        sp_printat(gs_nodict, 1, 0);
        eceb = toupper(sp_key());
        if (eceb != 0x0D || !inx_there())
            goto out;
    }
    r = load_ary();
    if (!r)
        r = load_inx();
    if (r == 1) {
        /* 0xAC45: the original calls 0xAD9D without its row and column, so
         * it takes them from the stack and stops in the ROM's error B; the
         * port prints the message at the top. */
        sp_cls();
        sp_printat(gs_noary, 1, 0);
        sp_key();
        goto out;
    }
    if (r) {
        no_ram();
        goto out;
    }
    for (eceb = 0; eceb != 7;) {
        menu();
        eceb = sp_key();
        if (eceb >= 'A' && eceb <= 'Z')
            eceb += 0x20;
        switch (eceb) {
        case 'a': sp_far16(spell_anag, SP_BANK16(SPELL2_BANK)); break;
        case 'c': check_word(); break;
        case 't': check_text(); break;
        case 'u': user(); break;
        case 'v': sp_far16(spell_view, SP_BANK16(SPELL2_BANK)); break;
        case 'w': sp_far16(spell_wild, SP_BANK16(SPELL2_BANK)); break;
        }
    }
out:
    /* 0x9C9A: TC4 takes the name of the last user dictionary. */
    memcpy(tc4name, un.name, UPATH_LEN);
    return (void *)2;
}
