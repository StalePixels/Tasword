/* The RAM pages the program takes from NextZXOS, and what it changes in
 * NextZXOS's memory and hardware.
 *
 * At start sp_page_alloc takes every page in own_page: the block move
 * buffer, the spool ring, Tas-Spell's dictionary, and three pages that keep
 * what bank 5 and page 14 held. Then the text store takes every page
 * NextZXOS still has free, up to TEXT_MAXPAGES, into text_page. The program uses bank 5 and page
 * 14 as its own (tw.h): the tilemap and its definitions can only be there.
 * In a dot command bank 5 holds the ULA screen, NextZXOS's system variables
 * and the BASIC program, and page 14 is NextZXOS's. mem_start copies them
 * to the pages, with the NextRegs, the palette entries and the interrupt
 * register the program changes. mem_end, at main menu B, puts all of it
 * back: bank 5 except 0x5B00-0x5CFF, but with the system variables the ROM
 * keyboard routine writes; page 14; the NextRegs, palette, interrupt mode
 * and border. Then it frees the pages.
 *
 * Leaving a dot command cleanly: getting-started.md in the framework. */
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>
#include "mem/mem.h"
#include "palette/palette.h"
#include "tw.h"
#include "spell/spell.h"

uint8_t own_page[ALL_PAGES];
uint8_t text_npages;
uint8_t border_now;

#define BAK_LO   own_page[BAK_PAGE0]        /* 0x4000-0x5FFF */
#define BAK_HI   own_page[BAK_PAGE0 + 1]    /* 0x6000-0x7FFF */
#define BAK_14   own_page[BAK_PAGE0 + 2]    /* page 14 */
#define PAL_TILEMAP0  0x30                  /* NextReg 0x43: tilemap palette 0 */
#define NPAL     10                         /* the entries scr_palette writes */

/* The NextRegs the program changes: speed, the global transparent colour
 * and the Y offset (scr_init), ULA, tilemap (sp_tmap_setup), the fallback
 * colour (border()), interrupts (sp_irq_im2_on). */
static const uint8_t regs[] = { 0x07, 0x14, 0x68, 0x6B, 0x6C, 0x6E, 0x6F, 0x31, 0x4A, 0xC0, 0xC4, 0xC5, 0xC6 };
#define NREGS sizeof(regs)

/* NextZXOS's values. */
static uint8_t reg_v[NREGS];
static uint8_t pal_v[2 * NPAL];
static uint8_t i_v;

/* The system variables of the ROM keyboard routine (keys.c): KSTATE to
 * REPPER, FLAGS, MODE, FLAGS2. */
static const uint16_t kvars[] = { 0x5C00, 0x5C01, 0x5C02, 0x5C03, 0x5C04, 0x5C05, 0x5C06, 0x5C07,
    0x5C08, 0x5C09, 0x5C0A, 0x5C3B, 0x5C41, 0x5C6A };
#define NKVARS (sizeof(kvars) / sizeof(kvars[0]))

static uint8_t get_i(void) __naked
{
__asm
    ld a,i
    ld l,a
    ret
__endasm;
}

static void set_i_im1(uint8_t i) __naked __z88dk_fastcall
{
    (void)i;
__asm
    ld a,l
    ld i,a
    im 1
    ret
__endasm;
}

/* Takes the pages, keeps what bank 5, page 14 and the NextRegs hold, and
 * clears the program's parts of bank 5. 0 when NextZXOS has too few free
 * pages; nothing is changed then. Interrupts are off. */
uint8_t mem_start(void)
{
    uint8_t i, tp[TEXT_MAXPAGES];
    if (sp_page_alloc(ALL_PAGES, own_page))
        return 0;
    for (text_npages = 0; text_npages < TEXT_MAXPAGES; ++text_npages)
        if (sp_page_alloc(1, tp + text_npages))
            break;
    if (text_npages < TEXT_MINPAGES) {
        sp_page_free(text_npages, tp);
        sp_page_free(ALL_PAGES, own_page);
        return 0;
    }
    textend = ((taddr_t)text_npages << 13) - 2;
    for (i = 0; i < NREGS; ++i)
        reg_v[i] = ZXN_READ_REG(regs[i]);
    sp_pal_9bit_save(PAL_TILEMAP0, 0, pal_v, NPAL);
    i_v = get_i();
    pg_put(BAK_LO, 0, (const void *)0x4000, 0x2000);
    pg_put(BAK_HI, 0, (const void *)0x6000, 0x2000);
    pmap_on(TILE_PAGE);
    ZXN_WRITE_MMU7(BAK_14);
    memcpy((void *)0xE000, (const void *)0xC000, 0x2000);
    pmap_off();
    memset((void *)0x4000, 0, 0x1B00);
    memset((void *)0x5D00, 0, 0x2300);
    /* text_page is in bank 5. */
    memcpy(text_page, tp, text_npages);
    memcpy(SH->page, own_page + DICT_PAGE0, NDICT);
    return 1;
}

/* NextZXOS's memory and hardware back for a NextZXOS call that shows its
 * own screen (IDE_BROWSER), and the program's after it. mem_os puts back
 * NextZXOS's NextRegs, except the speed, and exchanges what bank 5 holds,
 * except 0x5B00-0x5CFF, and page 14 with the copies mem_start made, then
 * runs NextZXOS's interrupt mode. mem_tw exchanges them again, puts back
 * the program's NextRegs and starts its interrupt again (keys_init). The ULA
 * and the tilemap are off while the memory is exchanged. With a RAM page
 * scr (0 for none), mem_os keeps NextZXOS's screen there and mem_tw puts
 * it back, so the call's screen is gone when the program ends. */
static uint8_t reg_tw[NREGS];

/* n bytes at a and at b exchanged; n is not 0. */
static void swap(uint8_t *a, uint8_t *b, uint16_t n) __naked __z88dk_callee
{
    (void)a;
    (void)b;
    (void)n;
__asm
    pop af                      ; the return address
    pop hl                      ; a
    pop de                      ; b
    pop bc                      ; n
    push af
mem_swap_byte:
    ld a,(de)
    ldi                         ; (b) = (a), on to the next of each
    dec hl
    ld (hl),a
    inc hl
    jp pe,mem_swap_byte         ; until n is 0
    ret
__endasm;
}

static void mem_swap(void)
{
    pmap_on(BAK_LO);
    swap((uint8_t *)0x4000, (uint8_t *)0xC000, 0x1B00);
    swap((uint8_t *)0x5D00, (uint8_t *)0xDD00, 0x0300);
    ZXN_WRITE_MMU6(BAK_HI);
    swap((uint8_t *)0x6000, (uint8_t *)0xC000, 0x2000);
    ZXN_WRITE_MMU6(TILE_PAGE);
    ZXN_WRITE_MMU7(BAK_14);
    swap((uint8_t *)0xC000, (uint8_t *)0xE000, 0x2000);
    pmap_off();
}

/* The NextRegs after the speed set to v, each one's value first into
 * keep. */
static void regs_set(const uint8_t *v, uint8_t *keep)
{
    uint8_t i;
    for (i = 1; i < NREGS; ++i) {
        keep[i] = ZXN_READ_REG(regs[i]);
        ZXN_WRITE_REG(regs[i], v[i]);
    }
}

void mem_os(uint8_t scr) __z88dk_fastcall
{
    intrinsic_di();
    key_noscan = 1;
    ZXN_WRITE_REG(0x6B, 0);
    mem_swap();
    regs_set(reg_v, reg_tw);
    if (scr)
        pg_put(scr, 0, (const void *)0x4000, 0x1B00);
    set_i_im1(i_v);
    z80_outp(0xFE, (*(const uint8_t *)0x5C48 >> 3) & 7);
    intrinsic_ei();
}

void mem_tw(uint8_t scr) __z88dk_fastcall
{
    uint8_t os[NREGS];
    intrinsic_di();
    if (scr)
        pg_get(scr, 0, (void *)0x4000, 0x1B00);
    ZXN_WRITE_REG(0x68, 0x80);
    mem_swap();
    regs_set(reg_tw, os);
    keys_init();
    key_noscan = 0;
}

/* A NextZXOS call through M_P3DOS with RAM bank 7 paged in, between
 * mem_os and mem_tw: r's af, bc, de and hl in, its results out. The code
 * is in main memory, as NextZXOS pages bank 7 at 0xC000 for the call, and
 * r and the data it points to are at 0x4000-0xBFDF, here on the stack. */
void mem_p3dos(p3dos_t *r) __naked __z88dk_fastcall
{
    (void)r;
__asm
    push ix
    push iy
    push hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    push de                     ; the call
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    push de                     ; af
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    pop af
    exx                         ; the call's bc, de and hl in the other set
    pop de
    ld c,#7
    ld iy,#0x5C3A
    rst 0x08
    defb 0x94
    ex (sp),hl                  ; hl = r, the result's hl kept
    inc hl
    inc hl
    push de
    push af
    pop de
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (hl),c
    inc hl
    ld (hl),b
    inc hl
    pop de
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    pop de
    ld (hl),e
    inc hl
    ld (hl),d
    pop iy
    pop ix
    ret
__endasm;
}

/* Main menu B: everything mem_start kept put back, and the pages freed.
 * Interrupts stay off; the dot command's exit code turns them on. */
void mem_end(void)
{
    uint8_t i;
    intrinsic_di();
    /* The text pages first: text_page is in bank 5, which goes back. */
    sp_page_free(text_npages, text_page);
    for (i = 0; i < NREGS; ++i)
        ZXN_WRITE_REG(regs[i], reg_v[i]);
    sp_pal_9bit_load(PAL_TILEMAP0, 0, pal_v, NPAL);
    set_i_im1(i_v);
    pmap_on(BAK_LO);
    memcpy((void *)0x4000, (const void *)0xC000, 0x1B00);
    for (i = 0; i < NKVARS; ++i)
        *(uint8_t *)kvars[i] = *(const uint8_t *)(kvars[i] + 0x8000);
    memcpy((void *)0x5D00, (const void *)0xDD00, 0x0300);
    pmap_off();
    pg_get(BAK_HI, 0, (void *)0x6000, 0x2000);
    pmap_on(TILE_PAGE);
    ZXN_WRITE_MMU7(BAK_14);
    memcpy((void *)0xC000, (const void *)0xE000, 0x2000);
    pmap_off();
    /* BORDCR keeps NextZXOS's border colour in bits 5:3. */
    z80_outp(0xFE, (*(const uint8_t *)0x5C48 >> 3) & 7);
    sp_page_free(ALL_PAGES, own_page);
}

