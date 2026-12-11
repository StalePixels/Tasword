/* Start-up: the font into the tile definitions, the texts taken from the
 * original into place, the screen and the frame interrupt. Runs once, with
 * bank boot mapped. */
#include <string.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include "../tw.h"

extern const uint8_t gd_cp437[0x800];
extern const uint8_t gd_help[HELP_LEN], gd_hf[0x100];
extern const uint8_t gd_help40[HELP40_LEN], gd_helpbar40[2 * HELP40_W];
extern const uint8_t gd_status_tpl[64], gd_onoff[9], gd_graph[15], gd_helpbar[HELP_W];
extern const uint8_t gd_banners[150];
extern const uint8_t gd_rmsg1[], gd_rmsg2[], gd_rmsg3[], gd_rmsg4[];

/* Tasword's character codes as CP437 characters (font/cp437.txt): tile n
 * shows glyph map[n] of the font, inverted for the codes of the original's
 * inverse letters (INV_LO to 0x1F, and 0x00). The original's own glyphs for
 * 0x00-0x1F are inverse letters for the help's titles and bar, and ruler
 * marks; for 0x80-0x8F the ZX block graphics that draw the help's boxes;
 * 0xEC and 0xED the SYMBOL SHIFT and EXTEND marks; 0xF0 and 0xF1 the block
 * markers; 0x5E, 0x60 and 0x7F the Spectrum's arrow, pound and copyright.
 * The other codes are the CP437 characters of the same codes. */
#define INV_LO 0x04
/* WORKAROUND(z88dk bank-array-integer-range): the plain form uses the
 * arrays map_lo, map_80 and gd_cp437 by name; each is reached through a
 * pointer. */
static const uint8_t map_lo_[32] = {
    0xF0, 0xC4, 0xC2, 0xBA, '<', '>', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J',
    'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
};
static const uint8_t map_80_[16] = {
    0xFE, 0xDE, 0xDD, 0xC4, 0xDC, 0xB3, 0xB1, 0xBF, 0xDC, 0xB1, 0xB3, 0xDA, 0xDC, 0xD9, 0xC0, 0xDB,
};
static const uint8_t *const map_lo = map_lo_;
static const uint8_t *const map_80 = map_80_;
static const uint8_t *const font = gd_cp437;

static uint8_t tw_char(uint8_t n)
{
    if (n < 0x20)
        return map_lo[n];
    if (n >= 0x80 && n < 0x90)
        return map_80[n - 0x80];
    switch (n) {
    case 0x5E: return 0x18;
    case 0x60: return 0x9C;
    case 0x7F: return 'c';
    case 0xEC: return 0x04;
    case 0xED: return 0x1A;
    case 0xF0: return 0x10;
    case 0xF1: return 0x11;
    }
    return n;
}

/* An 8-pixel row as the 4 dots of a half-width glyph (low nibble), each dot
 * set when either of its two pixels is. */
static uint8_t half(uint8_t g)
{
    uint8_t r = 0, m = 0xC0;
    for (; m; m >>= 2) {
        r <<= 1;
        if (g & m)
            r |= 1;
    }
    return r;
}



static void ffcopy(uint8_t *d, const uint8_t *s)
{
    do
        *d = *s++;
    while (*d++ != 0xFF);
}

/* The full name of the current folder, the one the dot command started
 * in, ending with '/', into MOVE_PAGE: user dictionary names are taken
 * from there (spell/dict.c). */
static void start_where(void)
{
    char *p = (char *)FILEBUF;
    uint8_t drv;
    key_noscan = 1;
    drv = esx_m_getdrv();
    p[0] = 0;
    esx_f_getcwd((unsigned char *)p + 2);
    key_noscan = 0;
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
    pg_put(MOVE_PAGE, SETPATH_OFS, FILEBUF, SETLEN);
}

void *boot_main(void)
{
    uint16_t i;

    ZXN_WRITE_REG(0x68, ZXN_READ_REG(0x68) | 0x80);     /* ULA off */

    /* The tile definitions (screen.c) are made in WIN and copied to the
     * tile page: this code is at 0xC000, where the page is mapped. Both
     * column modes use the same 8x8 glyphs; FONT4 has them at half width,
     * for the tiles made from two (screen.c, dyn_tile). */
    for (i = 0; i < 0x800; ++i) {
        uint8_t n = (uint8_t)(i >> 3), g = font[((uint16_t)tw_char(n) << 3) | (i & 7)];
        if (n < 0x20 && (n >= INV_LO || !n))
            g = ~g;
        WIN[i] = g;
        FONT4[i] = half(g);
    }
    pg_put(TILE_PAGE, 0x0000, WIN, 0x800);
    pg_put(TILE_PAGE, 0x1000, WIN, 0x800);

    memcpy(HEADLINE, gd_hf, 0x100);
    memcpy(status_tpl, gd_status_tpl, 64);
    memcpy(onoff, gd_onoff, 9);
    memcpy(graphmsg, gd_graph, 15);
    memcpy(helpbar, gd_helpbar, HELP_W);
    memcpy(banners, gd_banners, 150);
    ffcopy(rmsg[0], gd_rmsg1);
    ffcopy(rmsg[1], gd_rmsg2);
    ffcopy(rmsg[2], gd_rmsg3);
    ffcopy(rmsg[3], gd_rmsg4);
    /* The help text into its page, through WIN: the page is mapped where
     * this bank is. */
    memcpy(WIN, gd_help, HELP_LEN);
    pg_put(HELP_PAGE, 0, WIN, HELP_LEN);
    memcpy(WIN, gd_help40, HELP40_LEN);
    pg_put(HELP_PAGE, HELP40_OFS, WIN, HELP40_LEN);
    memcpy(helpbar40, gd_helpbar40, 2 * HELP40_W);
    LINEBUF[-2] = 0;
    LINEBUF[-1] = 0;
    NAMEBUF[0] = 0;
    pg_wr(MOVE_PAGE, LASTNAME_OFS, 0);
    memset(WIN, ' ', ROWS * 128);

    scr_init();
    keys_init();
    start_where();
    settings_load();
    return 0;
}
