/* The frame interrupt and the keys (original 0x9602, 0x68C0-0x6901).
 *
 * As in the original, the interrupt calls the ROM 3 keyboard routine, so the
 * key codes, the EXTEND, GRAPH and CAPS LOCK modes and the key repeat are the
 * 48K ROM's. A new key goes into a 32-key queue; the oldest queued key is
 * handed to the editor through key_last and key_ready, the port's LAST_K and
 * FLAGS bit 5. The scan is skipped while store.c has a RAM page mapped or a
 * NextZXOS call is running (key_noscan), as the original skips it while
 * +3DOS is in. */
#include <arch/zxn.h>
#include <z80.h>
#include <intrinsic.h>
#include "irq/irq.h"
#include "tw.h"

volatile uint8_t key_noscan;
volatile uint8_t key_ready;
volatile uint8_t key_last;
volatile uint8_t frames;
volatile uint8_t flash_rows;

static uint8_t keyq[32];        /* 0x979A: oldest at the top */
static uint8_t keyq_n;
static uint8_t flash_on;        /* rows shown inverted now */
static uint8_t spooling;        /* the interrupt is in spool_feed */


/* ROM 3 KEYBOARD (0x02BF), with IY at the system variables. DivMMC is
 * over the ROM in a dot command: RST $18 calls a routine of the 48K BASIC
 * ROM (NextZXOS_and_esxDOS_APIs.pdf, "Calling external ROM routines"). */
static void rom_keyboard(void) __naked
{
__asm
    push iy
    ld iy,#0x5C3A
    rst 0x18
    defw 0x02BF
    pop iy
    ret
__endasm;
}

/* The FLASH of the status row (extend mode) and of the ruler row: paper
 * and ink of tilemap palette pairs 4-5 and 6-7 swapped, or put back.
 *
 * It runs in every interrupt, also while main code is in a NextZXOS call,
 * when NextZXOS has replaced 0x2000-0x3FFF, where the dot command keeps
 * z88dk's library: so it calls nothing (no arguments or locals, which
 * zsdcc would make with a call to ___sdcc_enter_ix there). */
extern uint8_t pal_paper, pal_ink;
static uint8_t fl_want, fl_sel, fl_idx;

static void flash_tick(void)
{
    if (SV_MODE & 1)
        flash_rows |= 2;
    else
        flash_rows &= ~2;
    /* FLASH swaps ink and paper every 16 frames, as the ULA does. */
    fl_want = (frames & 16) ? flash_rows : 0;
    if (fl_want == flash_on)
        return;
    fl_sel = ZXN_READ_REG(0x43);
    fl_idx = ZXN_READ_REG(0x40);
    ZXN_WRITE_REG(0x43, (fl_sel & 0x0F) | 0x30);
    ZXN_WRITE_REG(0x40, 4);
    ZXN_WRITE_REG(0x41, (fl_want & 2) ? pal_ink : pal_paper);
    ZXN_WRITE_REG(0x41, (fl_want & 2) ? pal_paper : pal_ink);
    ZXN_WRITE_REG(0x40, 6);
    ZXN_WRITE_REG(0x41, (fl_want & 1) ? pal_ink : pal_paper);
    ZXN_WRITE_REG(0x41, (fl_want & 1) ? pal_paper : pal_ink);
    ZXN_WRITE_REG(0x40, fl_idx);
    ZXN_WRITE_REG(0x43, fl_sel);
    flash_on = fl_want;
}

static void keys_scan(void);

/* The frame interrupt: only the count and the FLASH while key_noscan is
 * set, as they call nothing (flash_tick). */
static void isr(void)
{
    ++frames;
    flash_tick();
    if (!key_noscan)
        keys_scan();
}

/* The keyboard, the key queue and the spool. */
static void keys_scan(void)
{
    uint8_t lastk, flags, k, rep;

    lastk = SV_LAST_K;
    flags = SV_FLAGS;
    SV_FLAGS &= ~0x20;
    /* BREAK (CAPS SHIFT and SPACE) with SYMBOL SHIFT empties the print
     * spool, and the keyboard is not scanned this frame (0x965D). */
    if (!(z80_inp(0xFEFE) & 1) && !(z80_inp(0x7FFE) & 1) && !(z80_inp(0x7FFE) & 2)) {
        spool_reset();
        goto restore;
    }
    rom_keyboard();
    if (!(SV_FLAGS & 0x20))
        goto restore;
    /* A repeat goes in only when the queue is empty. */
    rep = (SV_KSTATE[4] != 0xFF) ? SV_KSTATE[6] : SV_KSTATE[2];
    if (rep < 5 && keyq_n)
        goto restore;
    if (keyq_n == 32)
        goto restore;
    k = SV_LAST_K;
    if (k == 0x0E)
        SV_MODE = (SV_MODE ^ 1) & 1;
    else if (k == 0x0F)
        SV_MODE = (SV_MODE ^ 2) & 2;
    else if (k == 0x06 || k == 0x1A) {
        k = 0x06;
        SV_FLAGS2 ^= 8;
    }
    {
        uint8_t i = keyq_n;
        while (i) {
            keyq[i] = keyq[i - 1];
            --i;
        }
        keyq[0] = k;
        ++keyq_n;
    }
restore:
    SV_FLAGS = flags;
    SV_LAST_K = lastk;
    if (!key_ready && keyq_n) {
        --keyq_n;
        key_last = keyq[keyq_n];
        key_ready = 1;
    }
    /* 0x9717: the print spool. A driver call that is slow can let the next
     * frame's interrupt in: it skips the spool (0x9792). */
    if (!spooling) {
        spooling = 1;
        spool_feed();
        spooling = 0;
    }
}

void keys_init(void)
{
    SV_KSTATE[0] = 0xFF;
    SV_KSTATE[4] = 0xFF;
    SV_REPDEL = 35;
    SV_REPPER = 2;
    SV_MODE = 0;
    SV_FLAGS |= 0x08;           /* L mode */
    SV_FLAGS &= ~0x20;
    keyq_n = 0;
    key_ready = 0;
    sp_irq_im2_on(VECTAB, isr);
}

uint8_t getkey(void)
{
    intrinsic_ei();
    if (!key_ready)
        return 0;
    key_ready = 0;
    return 1;
}

uint8_t waitkey(void)
{
    while (!getkey())
        ;
    SV_MODE &= ~1;
    return key_last;
}

void keyq_clear(void)
{
    intrinsic_di();
    keyq_n = 0;
    key_ready = 0;
    intrinsic_ei();
}
