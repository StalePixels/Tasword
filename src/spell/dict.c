/* Bank spell's part of the dictionaries: loading DICTION.ARY and
 * DICTION.INX into RAM pages, the user dictionary (file 5), the lookup of
 * check text (0xA403 in mode 0, with the binary search 0xB21E), and TC4's
 * check of one word for EXT W (0xF003).
 *
 * DICTION.ARY and DICTION.INX are in the program's own file, appended by
 * the build (sp.py dotn append, Makefile): DICTION.ARY's length, 4 bytes
 * low byte first, then DICTION.ARY, then DICTION.INX. DICTION.ARY is read
 * whole into the RAM pages the program took for it at start (SH->page,
 * src/mem.c), then DICTION.INX after it in the same pages; both stay there
 * until the program ends. User dictionaries are files; a name without a
 * drive or a leading '/' is in the folder the program started in
 * (start_where, bank boot). */

#define DOS(x) do { key_noscan = 1; x; key_noscan = 0; } while (0)

/* 0xE375: n in decimal, with a minus sign when it is negative. */
static void sp_num(int32_t n)
{
    if (n < 0) {
        sp_putc('-');
        sp_num(-n);
    } else if (n >= 10) {
        sp_num((uint32_t)n / 10);
        sp_num((uint32_t)n % 10);
    } else
        sp_putc('0' + n);
}

static const uint8_t s_noram[] = "Not enough free RAM.";

/* No free RAM page for the dictionary. */
static void no_ram(void)
{
    sp_cls();
    sp_puts(s_noram);
    sp_key();
}

/* ---- loading -------------------------------------------------------------------- */

/* The full name of a file in the folder the program started in into
 * fpath, for F_OPEN. A name with a drive, or that starts with '/', is taken
 * as it is. The name ends with 0 or 0xFF. A name longer than NAME_MAX is
 * cut there. */
static void path_of(const uint8_t *name)
{
    char *p = fpath;
    const uint8_t *n;
    uint16_t room = NAME_MAX;
    for (n = name; *n && *n != 0xFF; ++n)
        if (*n == ':' || *name == '/')
            goto plain;
    pg_get(MOVE_PAGE, SETPATH_OFS, fpath, SETLEN);
    p += strlen(fpath);
    room -= (uint16_t)(p - fpath);
plain:
    while (*name && *name != 0xFF && room) {
        *p++ = *name++;
        --room;
    }
    *p = 0;
}

static struct esx_p3_hdr hdr;

/* The file of that name opened to read, or 0xFF. */
static uint8_t open_read(const uint8_t *name)
{
    uint8_t fh;
    path_of(name);
    errno = 0;
    DOS(fh = esx_f_open_p3(fpath, ESX_MODE_R | ESX_MODE_USE_HEADER | ESX_MODE_OPEN_EXIST, &hdr));
    return errno ? 0xFF : fh;
}

/* The pages for the bytes up to off; 0 when there are not enough. */
static uint8_t dclaim(uint32_t off)
{
    uint8_t n = ((uint8_t)(off >> 16) << 3) | ((uint8_t)(off >> 8) >> 5);
    while (SH->npages <= n) {
        if (SH->npages == DICT_PAGES)
            return 0;
        ++SH->npages;
    }
    return 1;
}

/* n bytes from src to offset off of the pages. */
static void dput(uint32_t off, const uint8_t *src, uint16_t n)
{
    uint16_t o, k;
    while (n) {
        o = (uint16_t)off & 0x1FFF;
        k = 0x2000 - o;
        if (k > n)
            k = n;
        pg_put(DPG(off), o, src, k);
        off += k;
        src += k;
        n -= k;
    }
}

/* The program's appended data opened, at pos: 0, or the error. */
static uint8_t dseek(uint32_t pos)
{
    uint8_t r;
    DOS(r = sp_dot_data_open());
    if (!r)
        DOS(r = sp_dot_data_seek(pos));
    return r;
}

/* Reads the appended data from where it is, max bytes, to offset off of
 * the pages through FILEBUF: 0 when all are read, 1 when the data ends or
 * will not read, 2 when the pages run out. */
static uint8_t dread(uint32_t off, uint32_t max)
{
    uint16_t n;
    while (max) {
        DOS(n = sp_dot_data_read(FILEBUF, max < 512 ? (uint16_t)max : 512));
        if (!n)
            return 1;
        if (!dclaim(off + n - 1))
            return 2;
        dput(off, FILEBUF, n);
        off += n;
        max -= n;
    }
    return 0;
}

/* DICTION.ARY into the pages, once: 0 when it is there, 1 when the
 * program has no dictionary, 2 when there is no RAM for it. */
static uint8_t load_ary(void)
{
    uint32_t len;
    uint16_t n;
    uint8_t r;
    if (SH->ary_len)
        return 0;
    if (dseek(0))
        return 1;
    DOS(n = sp_dot_data_read(&len, 4));
    if (n != 4)
        return 1;
    r = dread(0, len);
    if (!r)
        SH->ary_len = len;
    return r;
}

/* DICTION.INX after DICTION.ARY, once: 0 when it is there, 1 when the
 * program has no index, 2 when there is no RAM for it. */
static uint8_t load_inx(void)
{
    uint8_t r;
    if (SH->inx_ok)
        return 0;
    if (dseek(4 + SH->ary_len))
        return 1;
    r = dread(SH->ary_len, INX_LEN);
    if (!r)
        SH->inx_ok = 1;
    return r;
}

/* 0xDD5C on diction.inx: is the dictionary there? */
static uint8_t inx_there(void)
{
    uint8_t r;
    if (SH->inx_ok)
        return 1;
    DOS(r = sp_dot_data_open());
    return !r;
}

/* ---- the user dictionary, file 5 -------------------------------------------------- */

/* +3DOS keeps file 5 open with its place; the port keeps a NextZXOS handle
 * and a buffer. The original marks the place after the open (0xBD66) and
 * goes back to it (0xBD78); the port opens the file again for that. */

/* 0x5F50, the name, ending 0xFF, and 0x5F5F after it, a word typed for the
 * user dictionary; room before them for DELETE at the start of the input. */
struct un_t {
    uint8_t pad[24];
    uint8_t name[UPATH_LEN];
    uint8_t word[24];
};
/* WORKAROUND(z88dk bank-array-integer-range): the plain form is the
 * structure un used by name. */
static struct un_t un_s;
static struct un_t *const unp = &un_s;
#define un (*unp)
/* 0xFFF0: TC4's copy of the name, from Tas-Spell's last session; 0 before
 * the first session, for the name udefault gives. */
#define tc4name      ((uint8_t *)0x5690)   /* UPATH_LEN, in bank 5 */

/* The user dictionary a session starts with, ending with 0xFF, into buf:
 * the path the settings file had at start-up (settings_load), else
 * USER.DCT as in the original. */
static void udefault(uint8_t *buf)
{
    static const uint8_t def[] = "USER.DCT\xFF";
    uint16_t n;
    /* pg_get's buffer is outside 0xC000-0xFFFF, where this bank is. */
    pg_get(MOVE_PAGE, UPATH_OFS, fpath2, UPATH_LEN);
    if (!*fpath2) {
        memcpy(buf, def, sizeof(def));
        return;
    }
    n = strlen(fpath2);
    memcpy(buf, fpath2, n);
    buf[n] = 0xFF;
}
static uint8_t uf = 0xFF;
static uint8_t ucnt, ui, uwr, ucreate;

static void uflush(void)
{
    if (uwr && ui) {
        DOS(esx_f_write(uf, SW->ubuf, ui));
        ui = 0;
    }
}

static uint8_t uopen_(void)
{
    path_of(un.name);
    memset(&hdr, 0, sizeof(hdr));
    errno = 0;
    DOS(uf = esx_f_open_p3(fpath, ESX_MODE_RW | ESX_MODE_USE_HEADER |
                           (ucreate ? ESX_MODE_OPEN_CREAT : ESX_MODE_OPEN_EXIST), &hdr));
    if (errno) {
        uf = 0xFF;
        return 0;
    }
    ucnt = ui = uwr = 0;
    return 1;
}

/* 0xBD2E: DOS_OPEN of the name at 0x5F50 as file 5, to read and write, open
 * action 1 (with its header); with create (0xBD24, create action 1) a file
 * that is not there is made, with a header for a program of length 0. 1
 * when it is open. */
static uint8_t uopen(uint8_t create)
{
    if (uf != 0xFF)
        return 0;
    ucreate = create;
    return uopen_();
}

/* The +3DOS gate's message for an error (0xDE57): the port shows "Error"
 * and the +3DOS error's number, where the original shows the +3 ROM's
 * message, then "Press any key ..." and a key. The one error the port can
 * meet is 29, file 5 not open. */
static const uint8_t s_error[] = "Error ";

static void doserr(void)
{
    const uint8_t *p = gs_dos_key;
    sp_cls();
    sp_puts(s_error);
    sp_num(29);
    sp_putc(0x0D);
    while (*p != 0xFF)
        sp_putc(*p++);
    sp_key();
}

/* 0xB20A */
static void uclose(void)
{
    if (uf == 0xFF) {
        doserr();
        return;
    }
    uflush();
    DOS(esx_f_close(uf));
    uf = 0xFF;
}

/* 0xBD66: the place after the open, which the port keeps by opening again. */
static void umark(void)
{
    if (uf == 0xFF)
        doserr();
}

/* 0xBD78: back to the place after the open. */
static void urewind(void)
{
    if (uf == 0xFF) {
        doserr();
        return;
    }
    uclose();
    ucreate = 0;
    uopen_();
}

/* 0xDD9F: DOS_BYTE_READ; -1 at the end of the file. */
static int16_t ugetc(void)
{
    if (uf == 0xFF) {
        doserr();
        return -1;
    }
    if (uwr)
        return -1;
    if (ui == ucnt) {
        DOS(ucnt = (uint8_t)esx_f_read(uf, SW->ubuf, 128));
        ui = 0;
        if (!ucnt || ucnt > 128) {
            ucnt = 0;
            return -1;
        }
    }
    return SW->ubuf[ui++];
}

/* 0xBD4B: the bytes of s and its 0, with DOS_BYTE_WRITE. */
static void uputs(const uint8_t *s)
{
    if (!uwr) {
        uwr = 1;
        ui = 0;
    }
    do {
        if (uf == 0xFF)
            doserr();
        else {
            SW->ubuf[ui++] = *s;
            if (ui == 128)
                uflush();
        }
    } while (*s++);
}

/* 0xBC19: one word of file 5 into buf, up to 23 bytes. A letter or an
 * apostrophe is kept; 0 ends the word and gives its length; anything else
 * ends the dictionary, -1. The original also gives -1 for the 24th word
 * read in a session (0xFF9C, which it never sets back); the port reads
 * every word. */
static int16_t uread(uint8_t *buf)
{
    uint8_t ee0a;
    int16_t ee08;
    for (ee08 = 0; ee08 < 23;) {
        ee0a = (uint8_t)ugetc();
        if (!(cls_of(ee0a) & 1) && ee0a != '\'' && ee0a)
            ee0a = 0xFF;
        if (!ee0a) {
            buf[ee08] = 0;
            return ee08;
        }
        if (ee0a == 0xFF) {
            buf[ee08] = 0;
            return -1;
        }
        buf[ee08++] = ee0a;
    }
    buf[ee08] = 0;
    return -1;
}

/* ---- the lookup of check text ----------------------------------------------------- */

static uint8_t ef35;
static int16_t f412;            /* the letters lookup counted */
static uint8_t f40c;            /* single letter trapping */

/* 0xB3AA: on from the place to the byte after the next 0, the start of a
 * record that keeps no letters. */
static void sync(int32_t *pos)
{
    uint8_t n;
    for (;;) {
        n = dgetc(&ef35);
        if (!n || !ef35)
            break;
        ++*pos;
    }
    if (n)
        SH->dpos = *pos;
}

/* 0xB421: on from pos until the word or a word after it. 0 when found. */
static int16_t b421(const uint8_t *w, int32_t pos)
{
    int16_t r;
    SH->dpos = pos;
    sync(&pos);
    for (;;) {
        if (!decode(SW->ff82.w))
            return -1;
        r = strcmp(w, SW->ff82.w);
        if (!r)
            return 0;
        if (r < 0)
            return -1;
    }
}

/* 0xB21E: binary search for w between lo and hi by file position. 0 when
 * found, -1 when not. */
static int16_t b21e(const uint8_t *w, int32_t lo, int32_t hi)
{
    int32_t mid, ef2f = lo;
    int16_t r;
    for (;;) {
        if (lo == hi)
            return -1;
        mid = (lo + hi) >> 1;
        SH->dpos = mid;
        sync(&mid);
        if (mid < hi) {
            decode(SW->ff82.w);
            r = strncmp(SW->ff82.w, w, 23);
            if (!r)
                return 0;
            if (r < 0) {
                ef2f = lo;
                lo = mid;
            } else
                hi = mid;
            continue;
        }
        return b421(w, strcmp(SW->ff82.w, w) < 0 ? ef2f : lo);
    }
}

/* 0xA403 in mode 0: 1 when w is in DICTION.ARY. f412 is the count of
 * letters and apostrophes at its start. A word of one letter is in it when
 * single letter trapping is off, else only A and I are. The search runs from
 * the index entry of the first two letters to the next entry that is not
 * empty. */
static uint16_t lookup(const uint8_t *w)
{
    int16_t a, b;
    int32_t pos, end;
    for (f412 = 0; (cls_of(w[f412]) & 1) || w[f412] == '\''; ++f412)
        ;
    if (f412 < 2)
        return f40c != 1 || w[0] == 'A' || w[0] == 'I';
    a = (int16_t)w[0] - 0x41;
    b = (int16_t)w[1] - 0x41;
    SW->eefa.w[0] = 0;
    if (a < 0 || b < 0)
        return 0;
    pos = (!a && !b) ? 0 : inx(a, b);
    if (pos == -1)
        return 0;
    do {
        if (++b == 27) {
            b = 0;
            if (++a == 27)
                return 0;
        }
        end = inx(a, b);
    } while (end == -1);
    return b21e(w, pos, end) != -1;
}

/* ---- TC4: one word for EXT W ------------------------------------------------------ */

static uint8_t fed9;            /* TC4's record byte */
/* WORKAROUND(z88dk bank-array-integer-range): the plain form is the arrays
 * fe8c and feb4 used by name; z80asm warns at the high byte of their
 * addresses in the bank. */
static uint8_t fe8c_[130];
static uint8_t *const fe8c = fe8c_;     /* the word */
static uint8_t fee9[96];        /* the word decoded */
static uint8_t feb4_[64];
static uint8_t *const feb4 = feb4_;     /* a word of the user dictionary */

/* 0xF746: as 0xBAC9, but a read that fails ends the record. */
static uint16_t decode4(uint8_t *buf)
{
    uint8_t *p = buf, n;
    const uint8_t *s;
    if (!dgetc(&fed9))
        return 0;
    p += fed9 & 31;
    n = fed9 >> 5;
    if (n) {
        s = str_of(n);
        while ((*p++ = *s++))
            ;
    } else {
        for (;;) {
            if (!dgetc(&fed9))
                break;
            s = str_of(8 + (fed9 & 0x7F));
            while ((*p++ = *s++))
                ;
            --p;
            if (fed9 & 0x80)
                break;
        }
        ++p;
    }
    return (uint16_t)(p - buf - 1);
}

/* 0xF3D0 */
static int16_t f3d0(const uint8_t *w, int32_t pos)
{
    int16_t r;
    SH->dpos = pos;
    sync(&pos);
    for (;;) {
        if (!decode4(fee9))
            return -1;
        r = strcmp(w, fee9);
        if (!r)
            return 0;
        if (r < 0)
            return -1;
    }
}

/* A letter or an apostrophe (0xF28A). */
static uint8_t isw4(uint8_t c)
{
    return isalpha(c) || c == '\'';
}

/* TC4's messages: the screen cleared, two lines (0xFC3C), and a key, which
 * is printed (0xFC89). */
static void message4(const uint8_t *a, const uint8_t *b)
{
    sp_cls();
    sp_puts(a);
    sp_putc(0x0D);
    sp_puts(b);
    sp_putc(0x0D);
    sp_putc(sp_key());
}

/* 0xF48B: the user dictionary named at 0xFFF0, read through. 0 when the
 * word is in it. */
static int16_t user4(void)
{
    uint8_t fh, c, i, *p;
    uint16_t n;
    if (!tc4name[0])
        udefault(tc4name);
    if (tc4name[0] == 0xFF)
        return -1;
    fh = open_read(tc4name);
    if (fh == 0xFF) {
        message4(gs_4_nouser, gs_4_key2);
        return -1;
    }
    for (;;) {
        /* 0xF44A */
        p = feb4;
        i = 0;
        do {
            DOS(n = esx_f_read(fh, &c, 1));
            if (n != 1) {
                DOS(esx_f_close(fh));
                return -1;
            }
            if (i < 63) {
                *p++ = c;
                ++i;
            }
        } while (c);
        *p = 0;
        if (!strcmp(feb4, fe8c)) {
            DOS(esx_f_close(fh));
            return 0;
        }
    }
}

/* 0xF8B3, 0xF003: the word at SPELL_WORD in DICTION.ARY, by a binary search
 * over the whole file, then in the user dictionary. 1 (the original's carry)
 * when it is found. */
void *spell_tc4(void)
{
    const uint8_t *src = SPELL_WORD;
    int32_t lo = 0, hi, mid, fe84 = 0;
    int16_t r, feae = -1;
    uint8_t i, *d;
    uint16_t n;
    switch (load_ary()) {
    case 1:
        message4(gs_4_nodict, gs_4_key);
        return 0;
    case 2:
        no_ram();
        return 0;
    }
    /* 0xF28A: past what is not a letter or an apostrophe, then the word in
     * capitals. */
    for (n = 0; n < 0x800 && !isw4(*src); ++n)
        ++src;
    d = fe8c;
    for (i = 0;; ++i) {
        *d = toupper(*src++);
        if (!isw4(*d) || i == 128)
            break;
        ++d;
    }
    *d = 0;
    hi = (int32_t)SH->ary_len;
    while (lo < hi) {
        mid = (lo + hi) >> 1;
        SH->dpos = mid;
        sync(&mid);
        if ((uint32_t)mid >= SH->ary_len)
            break;
        if (mid < hi) {
            decode4(fee9);
            r = strcmp(fee9, fe8c);
            if (!r) {
                feae = 0;
                break;
            }
            if (r < 0) {
                fe84 = lo;
                lo = mid;
            } else
                hi = mid;
            continue;
        }
        feae = f3d0(fe8c, strcmp(fee9, fe8c) < 0 ? fe84 : lo);
        break;
    }
    if (feae == -1)
        feae = user4();
    return (void *)(uint16_t)(feae == 0);
}
