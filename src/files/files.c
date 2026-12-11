/* The main menu and the file screens (TC2 of the original: 0x7553-0x7806,
 * 0x703C-0x70E8, 0x78A8-0x7C91, 0x7F12-0x7FE6, 0x8798-0x882B, and the file
 * calls 0x69A0-0x6AD7).
 *
 * File names are NextZXOS paths. The files go through the NextZXOS file API
 * (z88dk's esx_f_* calls), with the PLUS3DOS header that +3DOS gives the
 * original's files. Where the original shows its catalogue and asks for a
 * name, the port shows the NextZXOS file browser (IDE_BROWSER): the user
 * picks the file there, changes the drive and the folder there, and erases
 * and renames files there. */
#include <string.h>
#include <errno.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include "mem/mem.h"
#include "../tw.h"

extern const uint8_t gd_title[], gd_title2[], gd_title3[];
extern const uint8_t gd_m_print[], gd_m_dmerge[], gd_m_save[], gd_m_load[], gd_m_merge[];
extern const uint8_t gd_m_view[], gd_m_erase[], gd_m_rename[], gd_m_return[], gd_m_spell[];
extern const uint8_t gd_m_cust[], gd_m_savetw[], gd_m_basic[];
extern const uint8_t gd_words[], gd_chars[], gd_lines[], gd_free[], gd_drive[];
extern const uint8_t gd_press[], gd_enter[], gd_toconfirm[], gd_delete[], gd_tochange[];
extern const uint8_t gd_either[], gd_typename[], gd_truevid[], gd_editret[];
extern const uint8_t gd_ask_save[], gd_ask_load[], gd_ask_merge[], gd_ask_view[];
extern const uint8_t gd_ask_dmerge[];
extern const uint8_t gd_toobig[], gd_anykey[], gd_wrongtype[], gd_notfound[];
extern const uint8_t gd_respecify[], gd_editret2[], gd_blkname[];
extern const uint8_t gd_v_title[], gd_v_pause[], gd_v_quit[], gd_v_end[];
extern const uint8_t gd_t_option[], gd_t_press[], gd_t_proceed[];

#define fh      tw_fh                   /* the open file (fio.c) */
#define fbix    tw_fbix                 /* 0x6625: place in FILEBUF */
#define fgetc_  tw_fgetc
#define fclose_ tw_fclose
static struct esx_p3_hdr hdr;
#define path    fpath                   /* the name, 0-ended */
#define bak     fpath2                  /* name.BAK */

/* WORKAROUND(z88dk bank-array-integer-range): the plain form uses the
 * array name_keys as ends_name. */
static const uint8_t name_keys[] = { 0x04, 0x07, 0x0D, 0 };              /* 0x7913 */
static const uint8_t *const ends_name = name_keys;
static const uint8_t ends_text[] = { 0x07, 0x0D, 0 };                    /* 0xAF02 */

/* NextZXOS calls page DivMMC over the ROM; the keyboard scan waits. */
#define DOS(x) do { key_noscan = 1; x; key_noscan = 0; } while (0)

/* 0x68B5, 0x68BB */
static void border1(void) { border(set_border1); }
static void border2(void) { border(set_border2); }

/* M_GETERR with B=1: the message of esxDOS error e into buf, 32 bytes, its
 * last character with bit 7 set. M_GETERR writes in BASIC's workspace
 * (WORKSP), which is the program's memory while it runs: the bytes there
 * are kept on the stack and put back. */
static uint8_t ge_code;
static char *ge_buf;

static void geterr_call(void) __naked
{
__asm
    ld a,(_ge_code)
    ld de,(_ge_buf)
    ld b,#1
    rst 0x08
    defb 0x93
    ret
__endasm;
}

/* A NextZXOS error's message on the screen of menus (where the original
 * shows the +3 ROM's, 0x6C4F), then a key. */
static void msg_show(const char *msg)
{
    scr_textmode();
    pr_at(0, 0);
    pr_cstr(msg);
    pr_char(0x0D);
    pr_str(gd_anykey);
    waitkey();
}

/* The message of the esxDOS error in errno, then a key. */
static void dos_error(void)
{
    char msg[33], keep[32];
    uint8_t *ws = *(uint8_t **)0x5C61, i;
    memcpy(keep, ws, 32);
    ge_code = (uint8_t)errno;
    ge_buf = msg;
    msg[32] = 0;
    DOS(geterr_call());
    memcpy(ws, keep, 32);
    for (i = 0; i < 32; ++i)
        if (msg[i] & 0x80) {
            msg[i] &= 0x7F;
            msg[i + 1] = 0;
            break;
        }
    msg_show(msg);
}

/* A +3DOS error code, which NextZXOS calls through M_P3DOS (IDE_BROWSER)
 * return: the NextZXOS API has no call that gives its message, and
 * M_GETERR takes only esxDOS codes, so "Error" and the code show, then a
 * key. */
static void p3_error(uint8_t e)
{
    char msg[10];
    memcpy(msg, "Error ", 6);
    msg[6] = '0' + e / 100;
    msg[7] = '0' + e / 10 % 10;
    msg[8] = '0' + e % 10;
    msg[9] = 0;
    msg_show(msg);
}

/* 0x7EB3: ENTER (1) or EDIT (0, the border back). */
static uint8_t enter_or_edit(void)
{
    for (;;) {
        uint8_t k = waitkey();
        if (k == 0x0D)
            return 1;
        if (k == 0x07) {
            border1();
            return 0;
        }
    }
}

/* ---- the screen ------------------------------------------------------ */

/* The rows of the file screens' prompts. The original's rows 15-22 are
 * R_ASK to R_EDITRET. */
#define R_ASK      19           /* "Name of text file for ...?" */
#define R_NAME     20           /* the name typed */
#define R_EITHER   23
#define R_TRUEVID  24
#define R_PRESS    25
#define R_TYPENAME 26
#define R_EDITRET  27

/* ---- the file browser ------------------------------------------------ */

/* The uses of the browser (tw.h): the help it shows on its bottom two
 * rows, and what it lets the user do. BR_LOAD to BR_DMERGE and BR_DICT
 * return a file picked with ENTER; the others return only with SPACE or
 * BREAK, in the folder the user went to. */
#define BR_COLS   51            /* a help row */

/* WORKAROUND(z88dk bank-array-integer-range): the plain form is the array
 * named br_help. */
static const char *const br_help_list[] = {
    "Load text file: choose it and press ENTER.",
    "Merge text file: choose it and press ENTER.",
    "View text file: choose it and press ENTER.",
    "Data merge file: choose it and press ENTER.",
    "Save text file: go to its folder, press SPACE.",
    "Save block: go to its folder and press SPACE.",
    "Erase file: highlight it and press E.",
    "Rename file: highlight it and press R.",
    "User dictionary: choose it and press ENTER.",
};
static const char *const *const br_help = br_help_list;
static const char br_keys[] = "D drive, EDIT up a folder, SPACE back to the menu.";
static const char br_keys_save[] = "D drive, EDIT up a folder, ENTER into a folder.";
static const char br_keys_dict[] = "SPACE to type a new name, D drive, EDIT up a folder";

/* IDE_BROWSER's extended capabilities: z88dk names the others
 * (ESX_BROWSERCAP_*), but not these, from the NextZXOS API. */
#define BROWSERCAPS_CAPS2  0x40
#define BROWSERCAPS2_SORT  0x08

/* The browser sorts in RAM pages it takes from NextZXOS (IDE_BANK), and
 * the program has taken them all for the text store. The pages of the
 * text store that hold none of the text, in the gap, serve the browser:
 * the first keeps NextZXOS's screen (mem_os), and up to BR_PAGES more go
 * back to NextZXOS while the browser runs and are taken again after it. */
#define BR_PAGES 4

/* IDE_BANK, reason why, page e, in RAM page memory: the page (the one
 * taken for rc_bank_alloc), or 0xFF when the call fails. Called between
 * mem_os and mem_tw, with NextZXOS's memory in place. */
static uint8_t bank_call(uint8_t why, uint8_t e)
{
    p3dos_t r;
    r.call = __NEXTOS_IDE_BANK;
    r.hl = ((uint16_t)__nextos_rc_banktype_zx << 8) | why;
    r.de = e;
    mem_p3dos(&r);
    if (!((uint8_t)r.af & 1))
        return 0xFF;
    return why == __nextos_rc_bank_alloc ? (uint8_t)r.de : e;
}

/* Up to n characters of s into d, then spaces to n; the end. */
static uint8_t *br_row(uint8_t *d, const char *s, uint8_t n)
{
    while (*s && n) {
        *d++ = *s++;
        --n;
    }
    while (n--)
        *d++ = ' ';
    return d;
}

/* The current drive and folder, ending with '/', into path, as boot's
 * start_where makes the start folder's full name; the length. */
static uint16_t cwd_full(void)
{
    char *p = path;
    uint8_t drv;
    DOS(drv = esx_m_getdrv());
    p[0] = 0;
    DOS(esx_f_getcwd((unsigned char *)p + 2));
    if (p[3] == ':')
        memmove(p, p + 2, strlen(p + 2) + 1);
    else {
        p[0] = 'A' + (drv >> 3);
        p[1] = ':';
    }
    p += strlen(p);
    if (p[-1] != '/')
        *p++ = '/';
    *p = 0;
    return (uint16_t)(p - path);
}

/* The browser for use u. Returns 1 with the file picked: its full name in
 * path, or its long name alone when the full name is longer than NAME_MAX;
 * 0 after SPACE or BREAK, or when the browser fails, which shows the
 * error's message, with the full
 * name of the folder the user went to in path. That drive and folder stay
 * the current ones. The program's screen is back as it was. */
static uint8_t browse(uint8_t u)
{
    /* The file types (all files for a pick, none for the others) and the
     * help, on the stack: M_P3DOS takes data at 0x4000-0xBFDF. */
    uint8_t buf[4 + 2 * BR_COLS + 1], *b = buf, caps = 0, f, c;
    uint8_t ix[BR_PAGES + 1], pg[BR_PAGES + 1], np = 0, i, scr;
    uint16_t n, a;
    taddr_t t;
    p3dos_t r;
    for (t = (gaplo + 2 + 0x1FFF) & ~(taddr_t)0x1FFF; np <= BR_PAGES && t + 0x1FFF <= gaphi; t += 0x2000) {
        ix[np] = (uint8_t)(t >> 13);
        pg[np] = text_page[ix[np]];
        ++np;
    }
    scr = np ? pg[0] : 0;
    if (u <= BR_DMERGE || u == BR_DICT) {
        *b++ = 2;
        *b++ = '*';
        *b++ = ':';
    }
    *b++ = 0xFF;
    r.de = (uint16_t)b;
    b = br_row(b, br_help[u], BR_COLS);
    b = br_row(b, u == BR_DICT ? br_keys_dict : (u == BR_SAVE || u == BR_BLOCK) ? br_keys_save : br_keys, BR_COLS);
    *b = 0xFF;
    if (u == BR_ERASE)
        caps = ESX_BROWSERCAP_ERASE;
    else if (u == BR_RENAME)
        caps = ESX_BROWSERCAP_RENAME;
    r.call = __NEXTOS_IDE_BROWSER;
    r.af = (uint16_t)(caps | BROWSERCAPS_CAPS2) << 8;
    r.bc = (uint16_t)BROWSERCAPS2_SORT << 8;
    r.hl = (uint16_t)buf;
    mem_os(scr);
    for (i = 1; i < np; ++i)
        bank_call(__nextos_rc_bank_free, pg[i]);
    mem_p3dos(&r);
    /* The same pages again; another when one is still taken. */
    for (i = 1; i < np; ++i)
        if (bank_call(__nextos_rc_bank_reserve, pg[i]) == 0xFF) {
            c = bank_call(__nextos_rc_bank_alloc, 0);
            if (c != 0xFF)
                pg[i] = c;
        }
    mem_tw(scr);
    for (i = 1; i < np; ++i)
        text_page[ix[i]] = pg[i];
    f = (uint8_t)r.af;
    /* Zero set: a file picked, its long name at DE in RAM
     * bank 7, ending with 0xFF. Page 14, its first half, is in the copy
     * mem_os keeps; page 15 is NextZXOS's. */
    n = cwd_full();
    /* Carry reset: the browser failed, with a +3DOS error code in A. */
    if (!(f & 1)) {
        p3_error((uint8_t)(r.af >> 8));
        return 0;
    }
    if (!(f & 0x40))
        return 0;
    /* A full name longer than NAME_MAX: the long name alone, in the
     * current folder. */
    for (a = r.de; pg_rd(a < 0xE000 ? BAK_14_PAGE : 15, a & 0x1FFF) != 0xFF; ++a)
        ;
    if (n + (a - r.de) > NAME_MAX)
        n = 0;
    for (a = r.de; n < NAME_MAX; ++a) {
        c = pg_rd(a < 0xE000 ? BAK_14_PAGE : 15, a & 0x1FFF);
        if (c == 0xFF)
            break;
        path[n++] = c;
    }
    path[n] = 0;
    return 1;
}

/* Bank spell's way in: the browser for tw_brw. */
void *files_browse(void)
{
    return (void *)(uint16_t)browse(tw_brw);
}

/* A name that is a folder: it becomes the current folder. 1 when it was
 * one. */
static uint8_t folder(void)
{
    uint8_t r;
    errno = 0;
    DOS(esx_f_chdir(path));
    r = !errno;
    errno = 0;
    return r;
}

/* 0x7919: the file name typed at R_NAME into path, after the browser's
 * folder; TRUE VIDEO takes the last name used. Returns 1 with a name, 0
 * for EDIT. */
static uint8_t name_prompt(void)
{
    uint8_t k;
    uint16_t len;
    for (;;) {
        pr_clrrow(R_NAME);
        pr_at(R_NAME, 0);
        k = line_input((uint8_t *)path, NAME_MAX, 0, ends_name, &len);
        if (k == 0x07)
            return 0;
        if (k == 0x04) {
            pg_get(MOVE_PAGE, LASTNAME_OFS, path, PATH_BUF);
            if (!path[0])
                continue;
            pr_tail(R_NAME, 0, path, 1);
            break;
        }
        if (!len)
            continue;
        path[len] = 0;
        break;
    }
    /* 0x7980 */
    for (k = R_NAME + 1; k <= R_EDITRET; ++k)
        pr_clrrow(k);
    return 1;
}

/* 0x70C1, 0x7A18: "File not found", then ENTER to type the name again (1)
 * or EDIT for the menu (0). */
static uint8_t not_found(void)
{
    pr_strat(R_PRESS, 0, gd_press);
    pr_strat(R_EITHER, 3, gd_notfound);
    pr_strat(R_TYPENAME, 3, gd_respecify);
    pr_strat(R_EDITRET, 3, gd_editret2);
    return enter_or_edit();
}

/* 0x7BCD-style message, then a key. */
static void message(const uint8_t *s)
{
    scr_textmode();
    pr_at(0, 0);
    pr_str(s);
    pr_str(gd_anykey);
    waitkey();
}

/* 0x6A35: a byte into FILEBUF; written when full or after 0x1A. */
static uint8_t fputc_(uint8_t a)
{
    FILEBUF[fbix++] = a;
    if (fbix == 512 || a == 0x1A) {
        uint16_t n, want = fbix;
        DOS(n = esx_f_write(fh, FILEBUF, want));
        fbix = 0;
        if (n != want)
            return 0;
    }
    return 1;
}

/* 0x7BCD */
static void too_big(void)
{
    message(gd_toobig);
    fclose_();
}

/* 0x7B59: bytes into the text from a up to end. 0x1A ends; CR ends a line,
 * stored as 0x00, and the byte after it is dropped; TAB becomes spaces to the
 * next multiple of 8; 0xF0 and 0xF1 set the block marker flags. Returns 1
 * (carry) at the end of the file, 0 when the text area is full (too_big has
 * run); *ap is the address after the last byte. */
static uint8_t read_bytes(taddr_t *ap, taddr_t end)
{
    taddr_t a = *ap;
    uint8_t c = 0, b, n;
    for (;;) {
        fgetc_(&b);
        if (b == 0x1A)
            break;
        if (b == 0xF0) {
            fl38 |= 4;
            mark_f0 = 0xF0;
        }
        if (b == 0xF1)
            mark_f1 = 0xF1;
        if (b == 0x0D) {
            uint8_t lf;
            c = 0xFF;
            fgetc_(&lf);
            if (lf == 0x1A)
                break;
            b = 0;
        }
        st_poke(a, b);
        ++c;
        if (b == 0x09) {
            --c;
            n = (uint8_t)((c | 7) + 1 - c);
            c = (c | 7) + 1;
            if (a + n >= end) {
                *ap = a;
                too_big();
                return 0;
            }
            while (n--)
                st_poke(a++, ' ');
            if (a - 1 == end) {
                *ap = a;
                too_big();
                return 0;
            }
            continue;
        }
        ++a;
        if (a - 1 == end) {
            *ap = a;
            too_big();
            return 0;
        }
    }
    *ap = a;
    return 1;
}

/* 0x7A97: the file into the text, after the gap. The header and footer
 * lines come first when the header says so (a merge skips them). The
 * original reads a file with a PLUS3DOS header straight in below the
 * after-gap text, by the length in the header, and adds the header's line
 * and word counts; the header keeps the length in 16 bits, so the port
 * reads every file as the original reads a headerless one: up from the gap,
 * then moved up. The header's counts are taken when its length is the
 * length read; otherwise the menu counts the text again (read_counted 0). */
static uint8_t read_counted;

static uint8_t read_text(void)
{
    taddr_t a;
    uint32_t n, len = doshdr[1] | ((uint16_t)doshdr[2] << 8);
    uint8_t ok, i, j, b;
    fbix = 512;
    if (doshdr[0] != 0xFF && doshdr[7]) {
        uint8_t *d = HEADLINE;
        for (j = 0; j < 2; ++j) {
            for (i = 0; i < 128; ++i, ++d) {
                fgetc_(&b);
                if (!fileop)
                    *d = b;
            }
            fgetc_(&b);
            fgetc_(&b);
        }
    }
    a = gaplo;
    ok = read_bytes(&a, gaphi);
    if (st_peek(a - 1)) {
        st_poke(a, 0);
        ++a;
    }
    if (!ok)
        return 0;
    n = a - gaplo;
    if (n)
        st_movedn(a - 1, gaphi, n);
    gaphi -= n;
    read_counted = doshdr[0] != 0xFF && n == len;
    if (read_counted) {
        linesbelow += doshdr[3] | ((uint16_t)doshdr[4] << 8);
        words += doshdr[5] | ((uint16_t)doshdr[6] << 8);
    }
    return 1;
}

/* 0x7C92: the text from a up to end, each 0x00 as CR LF. */
static uint8_t write_range(taddr_t a, taddr_t end)
{
    while (a != end) {
        uint8_t b = st_peek(a++);
        if (!b) {
            if (!fputc_(0x0D))
                return 0;
            b = 0x0A;
        }
        if (!fputc_(b))
            return 0;
    }
    return 1;
}

/* The PLUS3DOS header of a text file: type 4, the length, the lines and the
 * words. These are 16 bits in the header; a larger count is written as
 * 0xFFFF, and the length then never matches, so a load counts again. */
static uint16_t hdr16(uint32_t n)
{
    return n > 0xFFFF ? 0xFFFF : (uint16_t)n;
}

static void text_hdr(uint32_t len, uint32_t lines, uint32_t wds)
{
    uint16_t l = hdr16(lines), w = hdr16(wds);
    hdr.type = 4;
    hdr.length = hdr16(len);
    hdr.data[0] = (uint8_t)l;
    hdr.data[1] = l >> 8;
    hdr.data[2] = (uint8_t)w;
    hdr.data[3] = w >> 8;
}

/* 0x7C13: the text file: header type 4 with the length, lines and words, and
 * byte 7 set when there are header and footer lines; those two lines; the
 * text; 0x1A. */
static uint8_t write_text(void)
{
    uint8_t j, i;
    if (hdr.unused) {
        const uint8_t *s = HEADLINE;
        for (j = 0; j < 2; ++j) {
            for (i = 0; i < 128; ++i)
                if (!fputc_(*s++))
                    return 0;
            if (!fputc_(0x0D) || !fputc_(0x0A))
                return 0;
        }
    }
    if (beforesize) {
        taddr_t end = aftersize ? gaplo : aftstart;
        if (!write_range(textstart, end))
            return 0;
    }
    if (aftersize)
        if (!write_range(gaphi + 1, textend + 1))
            return 0;
    return fputc_(0x1A);
}

/* The +3DOS open action 3 for NextZXOS: an old file of the name becomes
 * name.BAK (an old .BAK goes first). */
static void make_bak(void)
{
    char *dot = 0, *p;
    strcpy(bak, path);
    for (p = bak; *p; ++p) {
        if (*p == '/' || *p == ':')
            dot = 0;
        else if (*p == '.')
            dot = p;
    }
    strcpy(dot ? dot : p, ".BAK");
    DOS(esx_f_unlink(bak));
    DOS(esx_f_rename(path, bak));
}

/* The options of the file screens: the lines under the name prompt. */
static void name_lines(void)
{
    border1();
    pr_strat(R_EITHER, 0, gd_either);
    pr_strat(R_TYPENAME, 0, gd_typename);
}

/* The last name used, after a load or a save. */
static void last_keep(void)
{
    pg_put(MOVE_PAGE, LASTNAME_OFS, path, strlen(path) + 1);
}

/* 0x78A8: S, save the text: the folder in the browser, then the name. A
 * folder's name goes into the folder and shows the browser again. */
static uint8_t menu_save(void)
{
    for (;;) {
        browse(BR_SAVE);
        scr_textmode();
        name_lines();
        pg_get(MOVE_PAGE, LASTNAME_OFS, fpath2, PATH_BUF);
        if (fpath2[0]) {
            pr_strat(R_TRUEVID, 0, gd_truevid);
            pr_tail(R_TRUEVID, pr_col, fpath2, 1);
        }
        pr_strat(R_EDITRET, 0, gd_editret);
        pr_strat(R_ASK, 0, gd_ask_save);
        if (!name_prompt())
            return 2;
        if (!folder())
            break;
    }
    border2();
    text_hdr(textchars, textlines, words);
    hdr.unused = (linelen(HEADLINE) || linelen(FOOTLINE)) ? 1 : 0;
    make_bak();
    errno = 0;
    DOS(fh = esx_f_open_p3(path, ESX_MODE_W | ESX_MODE_USE_HEADER | ESX_MODE_OPEN_CREAT_TRUNC, &hdr));
    if (errno)
        dos_error();
    else {
        fbix = 0;
        write_text();
        fclose_();
    }
    border1();
    return 2;
}

/* The rows of view: the file's lines scroll in rows V_TOP to V_BOT. */
#define V_TOP 6
#define V_BOT 29

/* 0x7F12: V, the file shown a line at a time in the bottom row of a window
 * that scrolls up; SPACE pauses, EDIT quits. */
static uint8_t view_line(void)
{
    /* 0x7FB3: up to 80 characters (the original's 64) into window row 21;
     * TAB to the next multiple of 8; the rest of a longer line is dropped.
     * 0 at the end of the file, 1 for more. */
    uint8_t *p = ROW(21), b = SCR_COLS, a;
    for (;;) {
        fgetc_(&a);
        if (a == 0x1A)
            return 0;
        if (a == 0x0D)
            goto lf;
        if (a == 0x09) {
            uint8_t l = (uint8_t)(p - ROW(21)), e = l | 7, d = e - l;
            if (b <= d)
                break;
            b -= d;
            p = ROW(21) + e;
            a = ' ';
        }
        *p++ = a;
        if (!--b)
            break;
    }
    for (;;) {
        fgetc_(&a);
        if (a == 0x1A)
            return 0;
        if (a == 0x0D)
            break;
    }
lf:
    fgetc_(&a);
    return a != 0x1A;
}

static uint8_t view(void)
{
    uint8_t r, k;
    scr_textmode();
    pr_centre(0, gd_title);
    pr_strat(2, 0, gd_v_title);
    pr_tail(3, 10, path, 1);
    pr_strat(4, 0, gd_v_pause);
    memset(ROW(6), 0x8C, SCR_COLS);
    pr_winrow(6, V_TOP - 1);
    pan80 = pan40 = 0;
    helprows = 7;
    fbix = 512;
    for (;;) {
        if (getkey() && key_last == ' ') {
            pr_clrrow(4);
            pr_strat(4, 0, gd_v_quit);
            k = waitkey();
            if (k == 0x07) {
                fclose_();
                break;
            }
            pr_clrrow(4);
            pr_strat(4, 0, gd_v_pause);
        }
        memset(ROW(21), ' ', SCR_COLS);
        r = view_line();
        /* 0xBA85: the rows up one, then window row 21 drawn. */
        pr_scroll(V_TOP, V_BOT);
        pr_winrow(21, V_BOT);
        if (r)
            continue;
        pr_clrrow(4);
        pr_strat(4, 0, gd_v_end);
        waitkey();
        fclose_();
        break;
    }
    /* 0x7FA6 */
    if (winrows != WINROWS_HELP)
        helprows = 0;
    return 2;
}

/* The PLUS3DOS header of the open file into doshdr. 0 when its type is not
 * a text file's (0x7A42: type 4, type 0 and headerless files are text). */
static uint8_t hdr_text(void)
{
    doshdr[0] = hdr.type;
    doshdr[1] = (uint8_t)hdr.length;
    doshdr[2] = hdr.length >> 8;
    memcpy(doshdr + 3, hdr.data, 4);
    doshdr[7] = hdr.unused;
    return doshdr[0] == 0xFF || !doshdr[0] || doshdr[0] == 4;
}

/* The prompts of L, M, V and D, by their uses of the browser. */
/* WORKAROUND(z88dk bank-array-integer-range): the plain form is the array
 * named asks. */
static const uint8_t *const ask_list[] = { gd_ask_load, gd_ask_merge, gd_ask_view, gd_ask_dmerge };
static const uint8_t *const *const asks = ask_list;

/* A name given before menu_load runs (the command line's, tw_arg): taken
 * as the file picked. A folder's name goes into the folder, and the
 * browser shows it. */
static uint8_t preset;

/* 0x79A5: L, M and V (fileop 0, 1 and 0xFF), and the data file of main
 * menu D (fileop 2), which stays open: then 3. */
static uint8_t menu_load(uint8_t op)
{
    uint8_t ok, u = BR_LOAD;
    fileop = op;
    if (op == 1)
        u = BR_MERGE;
    else if (op == 0xFF)
        u = BR_VIEW;
    else if (op == 2)
        u = BR_DMERGE;
    if (preset) {
        const char *s = tw_arg;
        uint16_t n = 0;
        preset = 0;
        while (*s && n < NAME_MAX)
            path[n++] = *s++;
        path[n] = 0;
        if (!folder())
            goto open;
    }
pick:
    if (!browse(u)) {
        border1();
        return 2;
    }
open:
    border2();
    errno = 0;
    DOS(fh = esx_f_open_p3(path, ESX_MODE_R | ESX_MODE_USE_HEADER | ESX_MODE_OPEN_EXIST, &hdr));
    border1();
    if (errno) {
        if (errno != ESX_ENOENT) {
            dos_error();
            border1();
            return 2;
        }
        scr_textmode();
        pr_strat(R_ASK, 0, asks[u]);
        pr_tail(R_NAME, 0, path, 1);
        if (!not_found())
            return set_border1;
        goto pick;
    }
    if (!hdr_text()) {
        fclose_();
        message(gd_wrongtype);
        border1();
        return 2;
    }
    if (op == 0xFF)
        return view();
    if (op == 2) {
        /* 0x8317 runs in bank prt with the data file open. */
        fbix = 512;
        return 3;
    }
    if (!op) {
        clear_text();
        clrhf();
    }
    ok = read_text();
    if (ok)
        fclose_();
    last_keep();
    if (!ok)
        return 2;
    scr_textmode();
    stats();
    if (!read_counted)
        recount();
    return 1;
}

/* 0x87CB: E, erase files, in the browser. */
static uint8_t menu_erase(void)
{
    browse(BR_ERASE);
    return 2;
}

/* 0x704B: N, rename files, in the browser. */
static uint8_t menu_rename(void)
{
    browse(BR_RENAME);
    return 2;
}

/* 0xBD55: EXT S in the editor, the block's lines (blk_s + 2 up to blk_e) as
 * a text file, with their line and word counts in the header: the folder
 * in the browser, then the name. A folder's name goes into the folder and
 * shows the browser again. */
void *files_saveblk(void)
{
    uint8_t k;
    uint16_t len;
    uint32_t lines = 0, wds = 0;
    for (;;) {
        browse(BR_BLOCK);
        scr_textmode();
        pr_wrap32(R_ASK, 0, gd_blkname);
        pr_at(R_EITHER, 0);
        k = line_input((uint8_t *)path, NAME_MAX, 0, ends_text, &len);
        if (!len || k == 0x07)
            return 0;
        path[len] = 0;
        if (!folder())
            break;
    }
    countrange(blk_s, blk_e + 2, &lines, &wds);
    lines -= 2;
    wds -= 2;
    text_hdr(blk_e - (blk_s + 2), lines, wds);
    hdr.unused = 0;
    make_bak();
    errno = 0;
    DOS(fh = esx_f_open_p3(path, ESX_MODE_W | ESX_MODE_USE_HEADER | ESX_MODE_OPEN_CREAT_TRUNC, &hdr));
    if (errno) {
        dos_error();
        return 0;
    }
    fbix = 0;
    if (write_range(blk_s + 2, blk_e) && fputc_(0x1A))
        fclose_();
    return 0;
}

/* .TASWORD NAME: the file loaded as main menu L loads it, with the name
 * taken as typed. Returns as menu_load does: 1 with the text loaded. */
void *files_startload(void)
{
    preset = 1;
    return (void *)(uint16_t)menu_load(0);
}

/* 0x79A5 for main menu D: the data file's name, and the file opened.
 * Returns 3 with the file open, else the menu's answer. */
void *files_mergeopen(void)
{
    return (void *)(uint16_t)menu_load(2);
}

/* 0x731B-0x7343: a file of a print list, named in path, loaded as the text
 * (fileop 3: the header and footer lines stay, the name is not kept).
 * Returns 0 when loaded, 1 when there is no such file, 2 after another
 * error, which has been shown. */
void *files_listload(void)
{
    uint8_t ok;
    fileop = 3;
    errno = 0;
    DOS(fh = esx_f_open_p3(path, ESX_MODE_R | ESX_MODE_USE_HEADER | ESX_MODE_OPEN_EXIST, &hdr));
    if (errno) {
        if (errno == ESX_ENOENT)
            return (void *)1;
        dos_error();
        return (void *)2;
    }
    if (!hdr_text()) {
        fclose_();
        message(gd_wrongtype);
        border1();
        return (void *)2;
    }
    clear_text();
    ok = read_text();
    if (!ok)
        return (void *)2;
    fclose_();
    scr_textmode();
    stats();
    if (!read_counted)
        recount();
    return 0;
}

/* ---- the menu ------------------------------------------------------- */

typedef struct {
    uint8_t key, row;
    const uint8_t *text;
} item_t;

/* The options in the order of the dispatch table 0x93CF; each is picked by
 * the last letter of its text. The rows are the menu's on the 80x30
 * screen, in the box of menu_pick. */
/* WORKAROUND(z88dk bank-array-integer-range): the plain form is the array
 * named items. */
static const item_t item_list[13] = {
    { 'P', 3, gd_m_print }, { 'D', 4, gd_m_dmerge }, { 'S', 6, gd_m_save },
    { 'L', 7, gd_m_load }, { 'M', 8, gd_m_merge }, { 'V', 10, gd_m_view },
    { 'E', 11, gd_m_erase }, { 'N', 12, gd_m_rename }, { 'R', 14, gd_m_return },
    { 'K', 15, gd_m_spell }, { 'C', 17, gd_m_cust }, { 'T', 18, gd_m_savetw },
    { 'B', 20, gd_m_basic },
};
static const item_t *const items = item_list;

/* The menu's box: the columns of its sides, the column of the options, and
 * the rows of the counts under it. */
#define MB_C0  24
#define MB_C1  55
#define MI_COL 28
#define MC_ROW 24
#define MC_COL 16

/* 0x75AD: the options, the counts and the drive. */
static void menu_body(void)
{
    uint8_t i, drv;
    pr_ink(1);
    for (i = 0; i < 13; ++i)
        pr_strat(items[i].row, MI_COL, items[i].text);
    pr_ink(2);
    pr_at(MC_ROW, MC_COL);
    pr_num32(words);
    pr_str(gd_words);
    pr_at(MC_ROW, MC_COL + 20);
    pr_num32(textchars - textlines);
    pr_str(gd_chars);
    pr_at(MC_ROW + 1, MC_COL);
    pr_num32(textlines);
    pr_str(gd_lines);
    pr_at(MC_ROW + 1, MC_COL + 20);
    pr_num32(textfree);
    pr_str(gd_free);
    pr_strat(MC_ROW, MC_COL + 41, gd_drive);
    DOS(drv = esx_m_getdrv());
    pr_at(MC_ROW, MC_COL + 47);
    pr_char('A' + (drv >> 3));
}

/* 0x7755: the option of key k (in capitals), shown again; its index, or 0xFF. */
static uint8_t menu_match(uint8_t k)
{
    uint8_t i;
    for (i = 0; i < 13; ++i)
        if (items[i].key == k) {
            pr_strat(items[i].row, MI_COL, items[i].text);
            return i;
        }
    return 0xFF;
}

/* 0x7553: the menu, a key, and with menu confirmation on, ENTER to confirm
 * or DELETE to pick again. Returns the option's index. */
static uint8_t menu_pick(void)
{
    uint8_t k, i, ink, f, f0;
    scr_textmode();
    pr_ink(1);
    pr_centre(0, gd_title);
    /* The box and the lines between the groups of options. */
    pr_box(2, MB_C0, 21, MB_C1);
    pr_hline(5, MB_C0, MB_C1);
    pr_hline(9, MB_C0, MB_C1);
    pr_hline(13, MB_C0, MB_C1);
    pr_hline(16, MB_C0, MB_C1);
    pr_hline(19, MB_C0, MB_C1);
body:
    menu_body();
    for (;;) {
        k = waitkey();
        i = menu_match(k & 0xDF);
        if (i != 0xFF)
            break;
    }
    if (!(fl76 & 2)) {
        pr_ink(1);
        return i;
    }
    /* 0x765E: menu confirmation. */
    pr_clrrow(MC_ROW);
    pr_clrrow(MC_ROW + 1);
    pr_ink(2);
    pr_strat(MC_ROW, MC_COL + 6, gd_press);
    pr_ink(1);
    pr_str(gd_enter);
    pr_ink(2);
    pr_str(gd_toconfirm);
    pr_ink(1);
    pr_strat(MC_ROW + 1, MC_COL + 12, gd_delete);
    pr_ink(2);
    pr_str(gd_tochange);
    pr_ink(1);
    ink = 0;
    f0 = 0;
    for (;;) {
        if (getkey()) {
            k = key_last;
            if (k == 0x0D)
                break;
            if (k == 0x0C) {
                pr_clrrow(MC_ROW);
                pr_clrrow(MC_ROW + 1);
                goto body;
            }
            continue;
        }
        /* 0x76B3: the option flashes, its ink changed every 16 frames. */
        f = frames & 0x10;
        if (f == f0)
            continue;
        f0 = f;
        ink ^= 1;
        pr_ink(ink);
        menu_match(items[i].key);
    }
    /* 0x76E2: until the key is up. */
    while (getkey())
        ;
    pr_ink(1);
    return i;
}

void tw_title(void);
void customise(void);

/* 0x865E: T, save Tasword. The original writes its program files with the
 * settings in them to the Tasword disc; the port writes the settings file
 * (src/settings.c). As in the original, "unlock help" goes off first and the
 * tab stops become the default ones. The disc prompts of the original (the
 * Tasword disc to check, a formatted disc to write) have no use on the Next
 * and are left out. */
static uint8_t menu_savetw(void)
{
    tw_title();
    pr_ink(2);
    pr_centre(5, gd_t_option);
    pr_ink(1);
    pr_strat(8, 24, gd_t_press);
    pr_strat(9, 27, gd_t_proceed);
    pr_strat(10, 27, gd_editret2);
    if (!enter_or_edit())
        return set_border1;
    /* 0x8692 (0x6991): printing abandoned and the spool emptied. */
    fl76 |= 8;
    spool_empty();
    fl76 &= ~1;
    memcpy(set_tabs, tabs, 20);
    errno = settings_save();
    if (errno)
        dos_error();
    return 2;
}

void *prt_main(void);
void *spell_main(void);

/* 0x6FD9: the menu and the option picked. Returns 0 for into BASIC, 1 to go
 * back to the text, 2 for the menu again. */
void *files_menu(void)
{
    uint8_t r = 2, i = menu_pick();
    switch (i) {
    case 0:
    case 1:
        /* 0x6FEE, 0x6FEA: P and D (fileop 0 and 2), printing in bank prt. */
        fileop = i << 1;
        r = (uint8_t)(uint16_t)sp_far16(prt_main, SP_BANK16(PRT_BANK));
        break;
    case 2: r = menu_save(); break;
    case 3: r = menu_load(0); break;
    case 4: r = menu_load(1); break;
    case 5: r = menu_load(0xFF); break;
    case 6: r = menu_erase(); break;
    case 7: r = menu_rename(); break;
    case 8: r = 1; break;
    case 9:
        /* 0x7009: Tas-Spell, in bank spell. The original's prompt for the
         * Tas-Spell disc before it loads TASSPELL.BIN is left out. */
        r = (uint8_t)(uint16_t)sp_far16(spell_main, SP_BANK16(SPELL_BANK));
        break;
    case 10: scr_textmode(); customise(); break;
    case 11: r = menu_savetw(); break;
    case 12: r = 0; break;
    }
    return (void *)(uint16_t)r;
}
