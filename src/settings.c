/* The settings file. The original keeps its settings in its own program
 * files, which main menu T (save Tasword) writes back to the Tasword disc
 * (0x865E): the settings block of TC2, the flag bytes at 0x64BB and, in
 * TASTABLE, the help text and the header and footer lines. The port keeps
 * the same settings in C:/SYS/TASWORD.CFG (CFG_PATH): menu T writes it,
 * start-up reads it.
 *
 * The file: "TWSE2", the path of the last user dictionary made in
 * Tas-Spell (UPATH_LEN bytes, ending with 0; all 0 for none), then the
 * bytes of set_bytes in their order, the default tab stops, the help text
 * (HELP_LEN bytes, 36 rows of 80), the header and footer lines (0x100
 * bytes), the print settings (prt_bytes, the 16-bit ones low byte first)
 * and the printer table (0x8CE bytes, kept in bank prt). A shorter file
 * sets what it holds. Tas-Spell writes the path alone (spell/dict.c); menu
 * T keeps the path the file has. */
#include <string.h>
#include <errno.h>
#include <arch/zxn/esxdos.h>
#include "mem/mem.h"
#include "tw.h"

uint8_t cfg_fh;                 /* the file, for prt_tabfile */
uint8_t cfg_save;               /* prt_tabfile writes the table */
void *prt_tabfile(void);

static const char magic[5] = { 'T', 'W', 'S', 'E', '2' };
/* The magic and the path, before the settings. The path is read into and
 * written from fpath2, the rest of the head through FILEBUF. */
#define HEAD (CFG_UPATH + UPATH_LEN)

/* The help text between the file and HELP_PAGE, through FILEBUF. 1 when
 * all of it went. */
static uint8_t help_io(uint8_t fh, uint8_t save)
{
    uint16_t o, k;
    for (o = 0; o < HELP_LEN; o += k) {
        k = HELP_LEN - o < 512 ? HELP_LEN - o : 512;
        if (save) {
            pg_get(HELP_PAGE, o, FILEBUF, k);
            if (esx_f_write(fh, FILEBUF, k) != k)
                return 0;
        } else {
            if (esx_f_read(fh, FILEBUF, k) != k)
                return 0;
            pg_put(HELP_PAGE, o, FILEBUF, k);
        }
    }
    return 1;
}

/* The magic and the path of an open settings file; 1 when it is one. */
static uint8_t head_read(uint8_t fh)
{
    return esx_f_read(fh, FILEBUF, CFG_UPATH) == CFG_UPATH && !memcmp(FILEBUF, magic, sizeof(magic)) &&
           esx_f_read(fh, fpath2, UPATH_LEN) == UPATH_LEN;
}

/* The single-byte settings, in the file's order. */
static uint8_t *const set_bytes[] = {
    &fl0b, &fl0c, &fl38, &fl76,
    &set_pagelines, &set_cursor, &set_border1, &set_border2, &set_paper,
    &set_pen1, &set_pen2, &set_lmargin, &set_rmargin, &set_fullstop,
    &set_gap[0], &set_gap[1], &set_gap[2], &set_gap[3],
};
#define NSET (sizeof(set_bytes) / sizeof(set_bytes[0]))

/* The print settings, after the header and footer lines. */
static uint8_t *const prt_bytes[] = {
    &fl77, &set_prtlm, &set_spacing,
    (uint8_t *)&set_startpg, (uint8_t *)&set_startpg + 1,
    (uint8_t *)&set_copies, (uint8_t *)&set_copies + 1,
    &set_mergech, &set_filech,
};
#define NPRT (sizeof(prt_bytes) / sizeof(prt_bytes[0]))

/* The printer table through bank prt; the file is open. */
static void tabfile(uint8_t fh, uint8_t save)
{
    cfg_fh = fh;
    cfg_save = save;
    sp_far16(prt_tabfile, SP_BANK16(PRT_BANK));
}

/* The file into the settings, and the user dictionary's path into page
 * MOVE_PAGE at UPATH_OFS, at start-up; nothing when there is no file. */
void settings_load(void)
{
    uint8_t fh, i;
    uint16_t n;
    pg_wr(MOVE_PAGE, UPATH_OFS, 0);
    errno = 0;
    key_noscan = 1;
    fh = esx_f_open(CFG_PATH, ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (errno) {
        key_noscan = 0;
        return;
    }
    if (head_read(fh)) {
        fpath2[UPATH_LEN - 1] = 0;
        pg_put(MOVE_PAGE, UPATH_OFS, fpath2, UPATH_LEN);
        n = esx_f_read(fh, FILEBUF, NSET + 20);
        for (i = 0; i < NSET && n; ++i, --n)
            *set_bytes[i] = FILEBUF[i];
        if (n >= 20)
            memcpy(set_tabs, FILEBUF + NSET, 20);
        help_io(fh, 0);
        esx_f_read(fh, HEADLINE, 0x100);
        if (esx_f_read(fh, FILEBUF, NPRT) == NPRT) {
            for (i = 0; i < NPRT; ++i)
                *prt_bytes[i] = FILEBUF[i];
            tabfile(fh, 0);
        }
    }
    esx_f_close(fh);
    key_noscan = 0;
}

/* Menu T: the settings into the file, with the path the file had. 0, or
 * the NextZXOS error. */
uint8_t settings_save(void)
{
    uint8_t fh, i, pb[NPRT];
    errno = 0;
    key_noscan = 1;
    fh = esx_f_open(CFG_PATH, ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (errno || !head_read(fh))
        memset(fpath2, 0, UPATH_LEN);
    if (!errno)
        esx_f_close(fh);
    errno = 0;
    fh = esx_f_open(CFG_PATH, ESX_MODE_W | ESX_MODE_OPEN_CREAT_TRUNC);
    if (!errno) {
        memcpy(FILEBUF, magic, sizeof(magic));
        for (i = 0; i < NSET; ++i)
            FILEBUF[0x10 + i] = *set_bytes[i];
        memcpy(FILEBUF + 0x10 + NSET, set_tabs, 20);
        for (i = 0; i < NPRT; ++i)
            pb[i] = *prt_bytes[i];
        if (esx_f_write(fh, FILEBUF, CFG_UPATH) == CFG_UPATH &&
            esx_f_write(fh, fpath2, UPATH_LEN) == UPATH_LEN &&
            esx_f_write(fh, FILEBUF + 0x10, NSET + 20) == NSET + 20 &&
            help_io(fh, 1) &&
            esx_f_write(fh, HEADLINE, 0x100) == 0x100 &&
            esx_f_write(fh, pb, NPRT) == NPRT)
            tabfile(fh, 1);
        esx_f_close(fh);
    }
    key_noscan = 0;
    return errno;
}

/* Tas-Spell's new user dictionary: its path, ending with 0, into the file,
 * with no other setting. A file that is not there, or not a settings file,
 * is made with the path alone. */
void settings_upath(const char *path)
{
    uint8_t fh;
    uint16_t n = strlen(path);
    if (n >= UPATH_LEN)
        return;
    memset(fpath2, 0, UPATH_LEN);
    memcpy(fpath2, path, n);
    errno = 0;
    key_noscan = 1;
    fh = esx_f_open(CFG_PATH, ESX_MODE_RW | ESX_MODE_OPEN_EXIST);
    if (!errno) {
        if (esx_f_read(fh, FILEBUF, sizeof(magic)) == sizeof(magic) && !memcmp(FILEBUF, magic, sizeof(magic)))
            esx_f_seek(fh, CFG_UPATH, ESX_SEEK_SET);
        else {
            esx_f_close(fh);
            errno = 1;
        }
    }
    if (errno) {
        errno = 0;
        fh = esx_f_open(CFG_PATH, ESX_MODE_W | ESX_MODE_OPEN_CREAT_TRUNC);
        if (!errno)
            esx_f_write(fh, magic, sizeof(magic));
    }
    if (!errno) {
        esx_f_write(fh, fpath2, UPATH_LEN);
        esx_f_close(fh);
    }
    key_noscan = 0;
}
