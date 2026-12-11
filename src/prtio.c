/* The printer: the NextZXOS "P" driver and the print spool (original
 * 0x882C, 0x8890, 0x9717 and 0x6991).
 *
 * The original drives the +3's printer port itself (0x8890). The port sends
 * each byte to whatever "P" driver NextZXOS has installed, through M_DRVAPI
 * (RST 8, hook 0x92) with the standard printer calls of
 * tbblue/src/asm/sample_prt/sample_prt.asm: 0xF7 returns the output status
 * (BC = 0xFFFF ready, 0x0000 busy) and 0xFB sends the character in E. A call
 * to a driver id that is not installed returns carry set with A = 0
 * (NextZXOS_and_esxDOS_APIs.pdf, M_DRVAPI). A byte goes to the driver only
 * after a status call says ready, so the driver's own wait while busy never
 * runs and a busy printer gives the original's "busy" return (0x8890 NC).
 *
 * With print spooling on (0x5C38 bit 3) bytes go into a ring in RAM page
 * SPOOL_PAGE instead, and the frame interrupt sends up to five a frame from
 * it, stopping for the frame when the printer is busy, as the original's
 * interrupt sends them from its ring in bank 7 (0xC000-0xDAFF). The ring is
 * the whole 8K page: it is full when the write offset is one behind the read
 * offset. SYMBOL SHIFT with BREAK empties it (keys.c).
 *
 * Every call here is in main memory: the interrupt can arrive with any bank
 * mapped, and the ring is reached through pg_rd and pg_wr (store.c). The
 * interrupt calls the driver only while key_noscan is clear, that is while
 * no RAM page is mapped by store.c and no NextZXOS call runs, as RST 8
 * needs. */
#include <intrinsic.h>
#include "tw.h"

#define RING_MASK  0x1FFF

static volatile uint16_t spool_rd;      /* 0x9793 */
static volatile uint16_t spool_wr;      /* 0x9795 */

/* M_DRVAPI to driver "P": call in H, the character in L. Returns DRV_OK,
 * DRV_BUSY or DRV_NONE in L. IX and IY are kept; IY is the system
 * variables' address for the call, as for any NextZXOS call. */
static uint8_t drv_rst8(uint16_t call_c) __naked __z88dk_fastcall
{
    (void)call_c;
__asm
    push hl                     ; h = the call
    ld e,l                      ; e = the character
    ld b,h                      ; b = the call
    ld d,#1                     ; d = the handle NextBASIC and CP/M use
    ld c,#0x50                  ; c = the driver id P
    push ix
    push iy
    ld iy,#0x5C3A
    rst 8
    defb 0x92
    pop iy
    pop ix
    pop hl
    jr c,drv_fail
    ld a,h
    cp a,#0xF7
    jr nz,drv_ok                ; 0xFB: the byte is sent
    ld a,b
    or a,c
    jr nz,drv_ok                ; ready
drv_busy:
    ld l,#1
    ret
drv_ok:
    ld l,#0
    ret
drv_fail:
    or a,a
    jr nz,drv_busy              ; an error from the driver
    ld l,#2                     ; no driver with this id
    ret
__endasm;
}

/* The interrupt skips the keyboard and the spool while the call runs
 * (key_noscan, as for the file calls). */
uint8_t drv_call(uint8_t call, uint8_t c)
{
    uint8_t held = key_noscan, r;
    key_noscan = 1;
    r = drv_rst8(((uint16_t)call << 8) | c);
    key_noscan = held;
    return r;
}

/* 0x8890 for one byte: the status, then the byte when the printer is
 * ready. 1 when sent. */
static uint8_t drv_byte(uint8_t c)
{
    if (drv_call(0xF7, 0) != DRV_OK)
        return 0;
    return drv_call(0xFB, c) == DRV_OK;
}

/* 0x882C: the byte into the spool ring (0 when it is full) or to the
 * driver (0 when it is busy). */
uint8_t prt_send(uint8_t c)
{
    uint16_t w;
    if (!(fl38 & 8))
        return drv_byte(c);
    w = spool_wr;
    if (((w + 1) & RING_MASK) == spool_rd)
        return 0;
    pg_wr(SPOOL_PAGE, w, c);
    intrinsic_di();
    spool_wr = (w + 1) & RING_MASK;
    intrinsic_ei();
    return 1;
}

/* The ring empty, from the interrupt (0x966A). */
void spool_reset(void)
{
    spool_rd = spool_wr = 0;
}

/* 0x6991, the ring part: the ring empty. */
void spool_empty(void)
{
    intrinsic_di();
    spool_reset();
    intrinsic_ei();
}

/* 0x9717: up to five bytes from the ring to the driver; stops for this
 * frame when the printer is busy. Called by the interrupt with interrupts
 * off and key_noscan clear. */
void spool_feed(void)
{
    uint8_t n = 5;
    uint16_t r = spool_rd;
    while (n-- && r != spool_wr) {
        if (!drv_byte(pg_rd(SPOOL_PAGE, r)))
            break;
        r = (r + 1) & RING_MASK;
        spool_rd = r;
    }
}
