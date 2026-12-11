/* Blocks (original 0xBC90-0xBFD4): the marker lines, move, copy, delete and
 * save. A block is the whole lines between a line holding the start marker
 * 0xF0 and a line holding the end marker 0xF1, each in column 0. Every
 * command packs the window into the text first, so the markers are found in
 * the text store: after the gap when 0x5C38 bit 2 is set, before it when
 * clear. Each routine carries the original's address. */
#include "mem/mem.h"
#include "ed.h"

void *files_saveblk(void);

static uint8_t blkmode;         /* 0x6585: 0 move, 1 copy, 2 copy keeping the markers */
static uint32_t blk_lines;      /* DE after BLK_COUNT */
static uint32_t blk_words;      /* BC after BLK_COUNT */

/* 0xBCAA: a line inserted at the cursor holding c in column 0. */
static void mark_line(uint8_t c)
{
    if (ins_blank())
        return;
    curcol = 0;
    *cur_addr() = c;
    curcol = lmargin;
    extoff();
    fulldraw();
}

/* 0xBC90: EXT V, the end marker on a new line below the cursor line. */
void k_markend(void)
{
    if (mark_f1)
        return;
    if (k_down())
        return;
    mark_f1 = 0xF1;
    mark_line(0xF1);
}

/* 0xBCA0: EXT B, the start marker on a new line at the cursor line. */
void k_markstart(void)
{
    if (mark_f0)
        return;
    mark_f0 = 0xF0;
    mark_line(0xF0);
}

/* 0xBD05: n bytes of text from *a searched for v. Returns 1 (Z) when found,
 * with *a after the byte and *n the bytes left; also 1 when n is 0, with *a
 * as it was, as the original's CPIR loop does. */
uint8_t bank_cpir(taddr_t *a, uint32_t *n, uint8_t v)
{
    uint32_t k;
    if (!*n)
        return 1;
    k = st_cpir(*a, *n, v);
    if (!k) {
        *a += *n;
        *n = 0;
        return 0;
    }
    *a += k;
    *n -= k;
    return 1;
}

/* 0xBCC5: both markers, after the gap or before it, into blk_s and blk_e;
 * 1 (carry) when either is missing. */
static uint8_t blk_find(void)
{
    taddr_t a;
    uint32_t n;
    if (!mark_f1 || !mark_f0)
        return 1;
    if (fl38 & 4) {
        a = gaphi + 1;
        n = textend + 1 - a;
    } else {
        a = textstart;
        n = gaplo - a;
    }
    if (!bank_cpir(&a, &n, 0xF0))
        return 1;
    blk_s = a - 1;
    if (!bank_cpir(&a, &n, 0xF1))
        return 1;
    blk_e = a - 1;
    return 0;
}

/* 0xBE5C: lines and words from the start marker to the end marker's line
 * end, marker lines included. */
static void blk_count(void)
{
    blk_lines = blk_words = 0;
    countrange(blk_s, blk_e + 2, &blk_lines, &blk_words);
}

/* 0xBDFE: the block and its marker lines leave the text; both marker flags
 * clear. */
static void blk_remove(void)
{
    uint32_t m;
    words -= blk_words;
    if (fl38 & 4) {
        linesbelow -= blk_lines;
        m = blk_s - 1 - gaphi;
        if (m)
            st_movedn(blk_s - 1, blk_e + 1, m);
        gaphi = blk_e + 1 - m;
    } else {
        topline -= blk_lines;
        m = gaplo - (blk_e + 2);
        if (m)
            st_moveup(blk_e + 2, blk_s, m);
        gaplo = blk_s + m;
    }
    mark_f0 = mark_f1 = 0;
}

/* 0xBFB9: one line fewer after the gap or before it, not below 0. */
static void bfb9(void)
{
    if (fl38 & 4) {
        if (linesbelow)
            --linesbelow;
    } else if (topline)
        --topline;
}

/* 0xBDC3: EXT D, DELETE BLOCK - CONFIRM? (Y/N). */
void k_delblk(void)
{
    uint8_t k;
    if (need_room())
        return;
    rulermsg = 4;
    extoff();
    flash_rows |= 1;
    redraw();
    rulermsg = 0;
    for (;;) {
        k = waitkey();
        flash_rows &= ~1;
        k &= 0xDF;
        if (k == 'N')
            return;
        if (k == 'Y')
            break;
    }
    border(set_border2);
    flushwin();
    if (!blk_find()) {
        blk_count();
        blk_remove();
    }
    fillwin();
}

/* 0xBF45: a move with too little room in the gap. A block of up to 0x1800
 * bytes is held in a RAM page (the original holds it in the screen memory)
 * while the original lines are removed, then goes in after the gap. A
 * bigger block, or any copy, shows BLOCK TOO BIG. */
static void blk_viabuf(uint32_t n)
{
    if (blkmode || n > 0x1800) {
        fillwin();
        err_show(BN_BLKBIG);
        return;
    }
    st_buf(blk_s + 2, (uint16_t)n, 0);
    blk_count();
    words += blk_words - 2;
    linesbelow += blk_lines - 2;
    blk_remove();
    gaphi -= n;
    st_buf(gaphi + 1, (uint16_t)n, 1);
    fillwin();
}

/* 0xBE86: move (0), copy (1) or copy keeping the markers (2) of the block
 * to above the cursor line. */
static void blk_movecopy(uint8_t mode)
{
    uint32_t n;
    blkmode = mode;
    if (need_room())
        return;
    border(set_border2);
    flushwin();
    if (blk_find()) {
        fillwin();
        return;
    }
    n = (blk_e - 1) - (blk_s + 1);
    /* An empty block returns with the window packed and not filled again,
     * as in the original (0xBEA5). */
    if (!n)
        return;
    if (gapfits(n)) {
        blk_viabuf(n);
        return;
    }
    st_movedn(blk_e - 1, gaphi, n);
    gaphi -= n;
    blk_count();
    words += blk_words - 2;
    linesbelow += blk_lines - 2;
    if (!mode) {
        blk_remove();
        fillwin();
        return;
    }
    if (mode == 2) {
        fillwin();
        return;
    }
    /* 0xBEDE: each marker and the line end before it become spaces. */
    st_poke(blk_e, ' ');
    st_poke(blk_e - 1, ' ');
    if (textstart == blk_s) {
        st_poke(textstart + 1, 0);
        textstart += 2;
    } else {
        st_poke(blk_s, ' ');
        st_poke(blk_s - 1, ' ');
    }
    mark_f0 = mark_f1 = 0;
    bfb9();
    bfb9();
    words -= 2;
    if (!(fl38 & 4)) {
        currow -= 2;
        if (currow >= 0xFE)
            currow = 0;
    }
    fillwin();
}

void k_move(void)     { blk_movecopy(0); }  /* 0xBE85: EXT M */
void k_copy(void)     { blk_movecopy(1); }  /* 0xBE81: EXT C */
void k_copykeep(void) { blk_movecopy(2); }  /* 0xBE7D: EXT O */

/* 0xBD42: EXT S, the block's lines saved as a text file. The browser, the
 * name prompt and the file are in bank files. */
void k_saveblk(void)
{
    if (need_room())
        return;
    extoff();
    scr_textmode();
    flushwin();
    if (blk_find()) {
        fillwin();
        return;
    }
    sp_far16(files_saveblk, SP_BANK16(FILES_BANK));
    fillwin();
    if (helprows)
        a9e3();
}
