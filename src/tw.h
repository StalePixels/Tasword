/* Tasword for the Next: the state and the routines shared by every part.
 *
 * Names follow the labels of the original program in
 * disasm/tasword.skool. A comment gives the original address
 * of each variable and routine, so the port can be read against the original.
 */
#ifndef TW_H
#define TW_H

#include <stdint.h>
#include <arch/zxn/esxdos.h>

/* Banks (16K bank numbers, the program's own: NextZXOS gives each the RAM
 * page it likes, mem.md "Page numbers and dotn") and the RAM pages the
 * program uses. */
#define ED_BANK      16          /* the editor: src/ed */
#define BOOT_BANK    17          /* start-up: src/boot */
#define FILES_BANK   18          /* main menu and files: src/files */
#define PRT_BANK     19          /* printing, data merge: src/prt */
#define SPELL_BANK   20          /* Tas-Spell: src/spell */
#define SPELL2_BANK  21          /* Tas-Spell: src/spell2 */
#define TILE_PAGE    14          /* tile definitions, first half of bank 7 */
/* The 8K RAM pages the program takes from NextZXOS at start and gives back
 * before it ends (mem.c): its own pages in own_page, then the text store's
 * in text_page, as many as NextZXOS has free. */
#define BAK_PAGE0    2           /* 2-4: what bank 5 and page 14 held */
#define DICT_PAGE0   5           /* 5-28: Tas-Spell's dictionary */
#define NDICT        24
#define HELP_PAGE    own_page[DICT_PAGE0 + NDICT]  /* the help text */
#define ALL_PAGES    (DICT_PAGE0 + NDICT + 1)
extern uint8_t own_page[ALL_PAGES];
#define MOVE_PAGE    own_page[0]    /* the block move buffer, 0x1800 bytes, */
#define SETPATH_OFS  0x1800         /* then the start folder's full name */
#define SETLEN       384            /* (settings_where in boot/boot.c), */
#define UPATH_OFS    0x1980         /* then the user dictionary's path from */
#define UPATH_LEN    PATH_BUF       /* the settings file (settings.c) */
#define SPOOL_PAGE   own_page[1]    /* the print spool ring, 8K */
/* The text store's pages: at least TEXT_MINPAGES, at most TEXT_MAXPAGES
 * (the Next's 2MB is 256 pages). */
#define TEXT_MINPAGES 8
#define TEXT_MAXPAGES 224
#define text_page    ((uint8_t *)0x5414)   /* TEXT_MAXPAGES, in bank 5 */
extern uint8_t text_npages;
/* The help text: 36 rows of HELP_W in HELP_PAGE; the original's rows are
 * 64 columns, widened to 80 by tools/mkdata.py. */
#define HELP_W       80
#define HELP_LEN     (36 * HELP_W)
/* The help laid out for the 40-column mode (tools/mkdata.py, help40): each
 * page of six rows in two pages of six rows of 40, after the 80-column help
 * in HELP_PAGE; and two help bars of 40, one for each half of a page. */
#define HELP40_W     40
#define HELP40_OFS   HELP_LEN
#define HELP40_LEN   (72 * HELP40_W)
#define helpbar40    ((uint8_t *)0x5790)   /* 2 x HELP40_W */
/* The settings file, and the place of the user dictionary's path in it. */
#define CFG_PATH     "C:/SYS/TASWORD.CFG"
#define CFG_UPATH    5
/* Tas-Spell's dictionary: own_page[DICT_PAGE0] up, copied to SH->page
 * (src/spell/dict.c). */

/* The text store. Text addresses are 32 bits over the text pages: the
 * byte at address a is at offset a & 0x1FFF of page text_page[a >> 13].
 * TEXT_BASE is 1 so that the 0x00 before the first line (CLEAR_TEXT puts it
 * there) has an address; the last text byte is textend, with the 0x00 pair
 * of CLEAR_TEXT at textend and textend + 1, the last two bytes of the last
 * page (mem_start sets textend). */
typedef uint32_t taddr_t;
#define TEXT_BASE    1UL

/* Bank 5 (always mapped at 0x4000-0x7FFF). The ULA is off, so its screen
 * memory holds the window and the buffers. */
#define WIN          ((uint8_t *)0x4000)   /* 0x9800: 32 window rows of 128, ROWS in use */
#define HEADLINE     ((uint8_t *)0x5900)   /* 0xE600: header line */
#define FOOTLINE     ((uint8_t *)0x5980)   /* 0xE680: footer line */
                                           /* 0x5000: fpath, fpath2, text_page, helpbar, */
                                           /* banners, rmsg (defined below); 0x5690: */
                                           /* TC4's user dictionary (spell/dict.c); */
                                           /* 0x5790: helpbar40 */
#define NAMEBUF      ((uint8_t *)0x5A00)   /* 0x640F: flag or length, then 0x6410 */
                                           /* 0x5AE6: EXT W's word (spell/spell.h) */
                                           /* 0x5B00-0x5CFF: the ROM's and NextZXOS's */
#define FILEBUF      ((uint8_t *)0x5D00)   /* 0x9800 during file work: 512 bytes */
#define LINEBUF      ((uint8_t *)0x5F02)   /* 0x6587: 128 + 2 bytes of work line */
#define TMAP         ((uint8_t *)0x6000)   /* the tilemap, 80x32 or 40x32, 2 bytes a cell */
#define FONT4        ((uint8_t *)0x7400)   /* the font at half width, 4 dots a row (boot.c) */
#define DYNTAB       ((uint8_t *)0x7C80)   /* 3 x 256: keys of the made tiles */
#define VECTAB       ((void *)0x7FE0)      /* IM 2 vector table, 32 bytes */

/* The screen is tilemap rows 0-29, NTSC safe: rows 30 and 31 are blank,
 * and the tilemap's Y offset (NextReg 0x31, TMAP_YOFS) puts row 0 one text
 * line down from the top of the display. */
#define ROWS         30
#define TMAP_YOFS    0xF8
#define ROW(r)       (WIN + ((uint16_t)(r) << 7))
#define LASTROW      ROW(27)               /* 0xA280: last text row */
#define RULERROW     ROW(28)               /* 0xA300 */
#define STATROW      ROW(29)               /* 0xA380 */
#define BARROW       ROW(6)                /* 0x9B00 */
#define HELPROWS_ON  7
#define WINROWS_HELP 21                    /* 15 in the original */
#define WINROWS_FULL 28                    /* 22 in the original */
#define SR_RULER     28                    /* screen row of the ruler, 22 */
#define SR_STATUS    29                    /* 23 */
/* The screen of menus: rows 0-29 of the 80-column tilemap. */
#define SCR_COLS     80
/* File names and paths, sized from z88dk's limits for NextZXOS
 * (arch/zxn/esxdos.h): a path of ESX_PATHNAME_MAX bytes with its 0. */
#define NAME_MAX     (ESX_PATHNAME_MAX - 1)   /* longest file name typed */
#define PATH_BUF     (NAME_MAX + 1)
/* The file name of a NextZXOS call, 0-ended, and a second one (name.BAK,
 * the last name used), in main memory. */
#define fpath        ((char *)0x5000)      /* PATH_BUF */
#define fpath2       ((char *)0x5208)      /* PATH_BUF + 4 */
/* The places above hold what the SDK's limits ask for: the build stops
 * here when they do not. */
typedef char fpath_fits[(PATH_BUF + 4 <= 0x5208 - 0x5000 &&
                         PATH_BUF + 4 <= 0x5414 - 0x5208) ? 1 : -1];
/* The last name used (save's TRUE VIDEO), 0-ended, in MOVE_PAGE. */
#define LASTNAME_OFS (UPATH_OFS + UPATH_LEN)

/* ROM 3 system variables, read by the ROM keyboard routine. */
#define SV_KSTATE    ((volatile uint8_t *)0x5C00)
#define SV_LAST_K    (*(volatile uint8_t *)0x5C08)
#define SV_REPDEL    (*(volatile uint8_t *)0x5C09)
#define SV_REPPER    (*(volatile uint8_t *)0x5C0A)
#define SV_FLAGS     (*(volatile uint8_t *)0x5C3B)
#define SV_MODE      (*(volatile uint8_t *)0x5C41)
#define SV_FLAGS2    (*(volatile uint8_t *)0x5C6A)
#define SV_FRAMES    (*(volatile uint16_t *)0x5C78)

/* Flag bytes the original keeps in system variables (map: "Flags"). */
extern uint8_t fl0b;            /* 0x5C0B */
extern uint8_t fl0c;            /* 0x5C0C */
extern uint8_t fl38;            /* 0x5C38 */
extern uint8_t fl76;            /* 0x5C76 */
extern uint8_t fl77;            /* 0x5C77: the print options (Printing) */
extern uint8_t del_keepcol;     /* 0x63FA: delete-under leaves the cursor */

/* Editor variables, 0x6388-0x63FF. */
extern uint8_t curcol;          /* 0x6388 */
extern uint8_t currow;          /* 0x6389 */
extern uint8_t edwork;          /* 0x638A */
extern uint32_t topline;        /* 0x638B */
extern uint32_t linesbelow;     /* 0x638D */
extern uint8_t cursorch;        /* 0x638F */
extern uint8_t edtmp;           /* 0x6391 */
extern uint8_t wrapstate;       /* 0x6392 */
extern uint8_t wrapchar;        /* 0x6393 */
extern uint8_t justspare;       /* 0x6394 */
extern uint8_t pan80;           /* 0x6395 PAN64 */
extern uint8_t pan40;           /* 0x6396 PAN32 */
extern uint8_t lmargin;         /* 0x6397 */
extern uint8_t rmargin;         /* 0x6398 */
extern uint8_t tabs[20];        /* 0x6399: 19 slots, then 0xFE */
extern uint8_t helpofs;         /* 0x63AD */
extern uint8_t pgbrk;           /* 0x63AE */
extern taddr_t gaplo;           /* 0x63AF */
extern taddr_t gaphi;           /* 0x63B1 */
extern uint8_t rulermsg;        /* 0x63B3 */
extern uint32_t textchars;      /* 0x63B4 */
extern taddr_t aftstart;        /* 0x63B6 */
extern uint32_t textfree;       /* 0x63B8 */
extern uint32_t words;          /* 0x63BA */
extern uint32_t textlines;      /* 0x63BC */
extern uint8_t helpsave;        /* 0x63CE */
extern uint8_t hard_rm, hard_lm;/* 0x63CF, 0x63D0 */
extern uint16_t just_line;      /* 0x63E9: the window row being filled */
extern uint16_t just_fill;      /* 0x63EB */
extern uint32_t beforesize;     /* 0x63E1 */
extern uint32_t aftersize;      /* 0x63E3 */
extern uint8_t numbuf[8];       /* 0x63ED: number typed */
extern uint8_t fileop;          /* 0x63F3 */
extern taddr_t textstart;       /* 0x63F6 */
extern taddr_t textend;         /* 0x64A5 */
extern uint8_t mark_f0, mark_f1;/* 0x64A3, 0x64A4 */
extern taddr_t blk_s, blk_e;    /* 0x63E5, 0x63E7: the markers' text addresses */
extern uint8_t winrows;         /* 0x64C0 */
extern uint8_t *wintop;         /* 0x64C1 */
extern uint8_t helprows;        /* 0x64C3 */
extern uint8_t width;           /* 0x64C6 */
extern uint8_t doshdr[8];       /* 0x64C9 */
extern uint8_t autoins;         /* 0x6583 */
extern uint8_t helppage;        /* 0x6586 */
extern uint16_t hr_len;         /* 0x6607 */
extern uint8_t fnd_word;        /* 0x64FA: W or P */
extern uint8_t fnd_case;        /* 0x64FB: ignore case, Y or N */
extern uint8_t fnd_sel;         /* 0x64FC: S or A */
extern uint8_t fnd_pat[64];     /* 0x64FD: length, then the text to find */
extern uint8_t fnd_rep[64];     /* 0x653D: length, then the replacement */

/* Settings (the block save Tasword keeps). */
extern uint8_t set_pagelines;   /* 0x63F4 */
extern uint8_t set_cursor;      /* 0x63FC */
extern uint8_t set_border1;     /* 0x63FD */
extern uint8_t set_border2;     /* 0x63FE */
extern uint8_t set_paper;       /* 0x63FF */
extern uint8_t set_pen1;        /* 0x6400 */
extern uint8_t set_pen2;        /* 0x6401 */
extern uint8_t set_lmargin;     /* 0x6404 */
extern uint8_t set_rmargin;     /* 0x6405 */
extern uint8_t set_tabs[20];    /* 0x64A7 */
extern uint8_t set_fullstop;    /* 0x64C7 */
extern uint8_t set_gap[4];      /* 0x6406-0x6409: page layout gaps */
extern uint8_t set_prtlm;       /* 0x63F5: left print margin */
extern uint8_t set_spacing;     /* 0x6402: line spacing */
extern uint16_t set_startpg;    /* 0x640A: start page number */
extern uint16_t set_copies;     /* 0x640C: number of copies */
extern uint8_t set_mergech;     /* 0x640E: data merge character */
extern uint8_t set_filech;      /* 0x64A0: file print character */

/* Texts taken from the original by bank boot (tools/mkdata.py). */
extern uint8_t status_tpl[64];  /* 0xCCF0 */
extern uint8_t statusbuf[64];   /* 0x97C0 */
extern uint8_t onoff[9];        /* 0xCD30 */
extern uint8_t graphmsg[15];    /* 0xCD39 */
#define helpbar      ((uint8_t *)0x5500)   /* 0xCDD5, widened: HELP_W */
#define banners      ((uint8_t *)0x5550)   /* 0xCC5A: 150 */
#define rmsg         ((uint8_t (*)[40])0x55E8)  /* 0xCD48, 0xCEE1, 0xCF05, 0xCF29 */

/* Keys: the queue the interrupt fills (0x979A). */
extern volatile uint8_t key_noscan;  /* set while MMU6/7 hold a RAM page or a NextZXOS call runs */
extern volatile uint8_t key_ready;   /* FLAGS bit 5 for the editor */
extern volatile uint8_t key_last;    /* LAST_K for the editor */
extern volatile uint8_t frames;      /* frame count, for the cursor blink */
extern volatile uint8_t flash_rows;  /* bit 0 ruler row, bit 1 status row flash */

/* Banner numbers for err_show (0xCC5A + 25 * n). */
#define BN_FULL      0
#define BN_TOP       1
#define BN_BLKBIG    2
#define BN_NOLINE    3
#define BN_FOUND     4
#define BN_NOTFOUND  5

/* keys.c: the frame interrupt and key input. */
void keys_init(void);
uint8_t getkey(void);           /* 0x68CA: 1 with key_last taken, or 0 */
uint8_t waitkey(void);          /* 0x68C0 */
void keyq_clear(void);          /* 0x68F3 */

/* store.c: the text store in RAM pages. */
uint8_t st_peek(taddr_t a);
void st_poke(taddr_t a, uint8_t v);
void st_frombank(taddr_t src, uint8_t *dst, uint16_t n);        /* 0x6F83 */
void st_tobank(const uint8_t *src, taddr_t dst, uint16_t n);    /* 0x6F9F */
void st_moveup(taddr_t src, taddr_t dst, uint32_t n);           /* 0x6D69 */
void st_movedn(taddr_t srclast, taddr_t dstlast, uint32_t n);   /* 0x6DCB */
taddr_t st_findb(taddr_t a, uint8_t v);     /* last v at or below a */
taddr_t st_findf(taddr_t a, uint8_t v);     /* first v at or above a */
uint32_t st_cpir(taddr_t a, uint32_t n, uint8_t v);
void st_buf(taddr_t a, uint16_t n, uint8_t back);
/* A RAM page at 0xC000 (MMU6), the keyboard scan held; pmap_off puts back
 * MMU6 and MMU7. */
void pmap_on(uint8_t page);
void pmap_off(void);
/* One byte, or n bytes within the page, at ofs of a RAM page. The buffer is
 * outside 0xC000-0xFFFF. */
uint8_t pg_rd(uint8_t page, uint16_t ofs);
void pg_wr(uint8_t page, uint16_t ofs, uint8_t v);
void pg_put(uint8_t page, uint16_t ofs, const void *src, uint16_t n);
void pg_get(uint8_t page, uint16_t ofs, void *dst, uint16_t n);

/* win.c: the window and the gap buffer. */
uint8_t linelen(const uint8_t *row);        /* 0x6716 */
uint16_t linewords(const uint8_t *row);     /* 0xA70D */
void pushrow(uint8_t *row);                 /* 0xA5E2 */
void pullrow(uint8_t *row);                 /* 0xA613 */
void pushrowdn(uint8_t *row);               /* 0xA672 */
void pullrowup(uint8_t *row);               /* 0xA6C7 */
void blankwin(void);                        /* 0xACA3 */
void fillwin(void);                         /* 0xA753 */
void flushwin(void);                        /* 0xA7A4 */
void stats(void);                           /* 0x6E36 */
void recount(void);                         /* 0x6ED6 */
void countrange(taddr_t a, taddr_t end, uint32_t *lines, uint32_t *wds);  /* 0x6F3A */
void clear_text(void);                      /* 0x7DAB */
void clrhf(void);                           /* 0x6FCB */

/* fio.c: the file open for reading, shared by the files and prt banks. */
extern uint8_t tw_fh;           /* the open file */
extern uint16_t tw_fbix;        /* 0x6625: place in FILEBUF; 512 = empty */
uint8_t tw_fgetc(uint8_t *a);   /* 0x69FA */
void tw_fclose(void);           /* 0x6A79 */

/* prtio.c: the printer driver and the spool (0x882C, 0x9717, 0x6991). */
#define DRV_OK       0          /* sent, or ready */
#define DRV_BUSY     1          /* not ready, or the call failed */
#define DRV_NONE     2          /* no "P" driver installed */
uint8_t drv_call(uint8_t call, uint8_t c);  /* M_DRVAPI to the "P" driver */
uint8_t prt_send(uint8_t c);    /* 0x882C: 1 when taken, 0 when busy */
void spool_feed(void);          /* 0x9717, in the frame interrupt */
void spool_empty(void);         /* 0x6991 without the abandon flag */
void spool_reset(void);         /* the same, in the interrupt (0x966A) */

/* The uses of the NextZXOS file browser (files/files.c); bank files'
 * files_browse shows it for tw_brw, with the name picked in fpath. */
#define BR_LOAD      0
#define BR_MERGE     1
#define BR_VIEW      2
#define BR_DMERGE    3
#define BR_SAVE      4
#define BR_BLOCK     5
#define BR_ERASE     6
#define BR_RENAME    7
#define BR_DICT      8
extern uint8_t tw_brw;

/* main.c: the file named on the command line, or 0. */
extern const char *tw_arg;

/* mem.c: the pages, and what the program changes in NextZXOS's memory and
 * hardware. */
uint8_t mem_start(void);        /* 0 when NextZXOS has too few free pages */
void mem_end(void);             /* everything put back, the pages freed */
void mem_os(uint8_t scr) __z88dk_fastcall;  /* NextZXOS's memory and hardware back */
void mem_tw(uint8_t scr) __z88dk_fastcall;  /* the program's again */
/* The registers of a NextZXOS call through M_P3DOS: the call's address,
 * then AF (F in the low byte), BC, DE and HL, in and out. */
typedef struct {
    uint16_t call, af, bc, de, hl;
} p3dos_t;
void mem_p3dos(p3dos_t *r) __z88dk_fastcall;
#define BAK_14_PAGE  own_page[BAK_PAGE0 + 2]   /* NextZXOS's page 14 */

/* settings.c: the settings file. */
void settings_load(void);
uint8_t settings_save(void);
void settings_upath(const char *path);

/* screen.c: drawing. */
void scr_init(void);
void scr_palette(void);
void scr_editmode(void);
uint8_t panfit80(void);                     /* 0xA7F1 */
uint8_t panfit40(void);                     /* 0xA5BE */
void statusline(void);                      /* 0xA9F2 */
void redraw(void);                          /* 0xA805 */
void redraw_screen(void);                   /* 0xA808 */
void draw_row(uint8_t srow);                /* 0xBAD4 */
void pgbrk_draw(void);                      /* 0xA8F5 */
void cursor_on(void);                       /* 0xC7E6 */
void cursor_off(void);                      /* 0xC7D9 */
void blinkcur(void);                        /* 0xC7C6 */
uint8_t err_show(uint8_t n);                /* 0xCC0A, returns 1 (carry) */
/* A tile made from two half-width glyphs (kind 1), or another made tile; its
 * number, 256 and up, or 0 when every slot is in use. The tables at DYNTAB
 * keep each made tile's kind and glyphs. */
uint16_t dyn_tile(uint8_t kind, uint8_t a, uint8_t b);
void border(uint8_t c);                     /* 0x68B5 */
/* The screen of menus and prompts: 80 columns, rows 0-29. */
void scr_textmode(void);                    /* 0x6980 CLS */
void pr_at(uint8_t row, uint8_t col);       /* 0x6912 */
void pr_char(uint8_t c);                    /* 0x7D7C */
void pr_str(const uint8_t *s);              /* 0x7D72, 0xFF ends */
void pr_cstr(const char *s);                /* 0 ends */
void pr_strat(uint8_t row, uint8_t col, const uint8_t *s);  /* 0x7D62 */
uint8_t pr_len(const uint8_t *s);           /* of a 0xFF-ended string */
void pr_centre(uint8_t row, const uint8_t *s);
void pr_num(uint16_t n);                    /* 0x8197 */
void pr_num32(uint32_t n);
void pr_clrrow(uint8_t r);                  /* 0x68A6 */
void pr_scroll(uint8_t r0, uint8_t r1);     /* rows r0 + 1 to r1 up one */
/* Lines through the middle of the cells (the original's DRAW, 0x6958). */
#define LN_L 1
#define LN_R 2
#define LN_U 4
#define LN_D 8
void pr_hline(uint8_t row, uint8_t c0, uint8_t c1);
void pr_vline(uint8_t col, uint8_t r0, uint8_t r1);
void pr_box(uint8_t r0, uint8_t c0, uint8_t r1, uint8_t c1);
void pr_uline(uint8_t row, uint8_t c0, uint8_t c1);
void pr_put(uint8_t row, uint8_t col, uint8_t c);
void pr_tail(uint8_t row, uint8_t col, const char *s, uint8_t n);
void pr_wrap32(uint8_t row, uint8_t col, const uint8_t *s);
void pr_winrow(uint8_t s, uint8_t r);       /* 0xBAD4 on the screen of menus */
void pr_ink(uint8_t slot);                  /* 0x6927 */
extern uint8_t pr_row, pr_col;
/* The column a CR goes back to: 0 after scr_textmode; a screen laid out
 * as a block from column c sets it to c. */
extern uint8_t pr_lm;
/* 0x6743: one-line input at the print position into buf. */
uint8_t line_input(uint8_t *buf, uint16_t max, uint16_t have, const uint8_t *ends, uint16_t *len);
extern uint8_t li_digits;                   /* 0x5C38 bit 4: digits only */
uint8_t num_input(uint16_t *n);             /* 0x7D36 */
uint8_t num_input32(uint32_t *n, uint8_t digits);
extern uint8_t numlen;                      /* the digits num_input took */
void li_prompt(void);                       /* 0x6724 */

#endif
