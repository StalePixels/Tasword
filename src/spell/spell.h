/* Tas-Spell for the Next (TASSPELL.BIN and TC4.BIN of the original), in two
 * banks: spell (20: the menu, check text, check word, the user dictionary,
 * TC4's check of one word for EXT W) and spell2 (21: anagrams, wild
 * characters, view dictionary). Each bank is one source file, spell1.c and
 * spell2.c, that includes core.c, the routines both banks use.
 *
 * Variables and routines are named by the original's addresses
 * (disasm/tasspell.skool). */
#ifndef SPELL_H
#define SPELL_H

#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include "../tw.h"

/* Input buffers: room before the word for DELETE at the start of an input,
 * which goes on below 0 as in the original (core.c, sp_input). */
typedef struct {
    uint8_t pad[24];
    uint8_t w[32];
} inbuf_t;

/* A decode buffer, with the 0 before it at which the backward comparison of
 * the suggestion scan (0xCE4A) stops. */
typedef struct {
    uint8_t z;
    uint8_t w[95];
} decbuf_t;

/* What lasts the program's whole run, in bank 5 (0x7C41-0x7C7F) where both
 * banks see it: the dictionary's RAM pages, and the state the original keeps
 * between its routines. */
typedef struct {
    uint8_t page[24];           /* RAM pages: DICTION.ARY, then DICTION.INX */
    uint8_t npages;
    uint32_t ary_len;           /* DICTION.ARY's length: 0 when not loaded */
    uint8_t inx_ok;             /* DICTION.INX is loaded after it */
    int32_t dpos;               /* the place in DICTION.ARY (file 15) */
    uint8_t ef71;               /* 0xEF71: the record byte last read */
    uint8_t spw;                /* set while waiting for a key (spell.lua) */
} spsh_t;
#define SH           ((spsh_t *)0x7C41)
#define DICT_PAGES   NDICT
#define INX_LEN      2916

/* What lasts one session of Tas-Spell, from main menu K back to the menu:
 * in the window's memory, which the editor fills again after the menu. */
typedef struct {
    uint8_t efb2[24];           /* 0xEFB2: a word of the user dictionary */
    uint8_t f264[10][23];       /* 0xF264: suggestions */
    int16_t f34a[10];           /* 0xF34A: their scores */
    uint8_t ubuf[128];          /* file 5's bytes */
    decbuf_t ff82;              /* 0xFF82: the binary search's word */
    decbuf_t eefa;              /* 0xEEFA: the lookup's word */
    decbuf_t f38d;              /* 0xF38D: the suggestion scan's word */
    decbuf_t ef3a;              /* 0xEF3A: view's word */
    decbuf_t ffcd;              /* 0xFFCD: anagrams' and wild's word */
    decbuf_t f3b4;              /* 0xF3B4: its letters in order */
    struct {
        uint8_t w[23];          /* 0xEEA8: check text's word */
        uint8_t u[24];          /* 0xEEBF: the user dictionary's word */
    } ct;
    inbuf_t ff9f;               /* 0xFF9F: view's word */
    inbuf_t f24d;               /* 0xF24D: check word's word */
    inbuf_t ffb6;               /* 0xFFB6: anagrams' and wild's word */
    uint8_t ef9a[UPATH_LEN];    /* 0xEF9A: the name before a change */
    uint8_t ef76[24];           /* 0xEF76 */
} spwin_t;
#define SW           ((spwin_t *)0x4000)

/* EXT W's word: its address in the window, set by the editor before it
 * calls spell_tc4. */
#define SPELL_WORD   (*(uint8_t **)0x5AE6)

void *spell_main(void);         /* main menu K (bank spell) */
void *spell_tc4(void);          /* EXT W (bank spell): 1 when found */
void *spell_anag(void);         /* bank spell2 */
void *spell_wild(void);
void *spell_view(void);

#endif
