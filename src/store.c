/* The text store: one text address space over the text pages, as the
 * original's banks 1, 3, 4 and 6 (0x6CC6-0x6F9F), and the access to the
 * program's other RAM pages.
 *
 * A dot command reaches a RAM page through MMU6 (0xC000) and MMU7 (0xE000):
 * DivMMC is over 0x0000-0x3FFF while it runs. Every routine here maps the
 * pages it needs for the access and puts back the pages that were there
 * before, so a bank's code can call it: the bank is not mapped until the
 * routine returns, so the code that runs with a page mapped is all in main
 * memory, and the caller's buffers are outside 0xC000-0xFFFF. While a page
 * is mapped the keyboard scan in the interrupt is held (key_noscan). */
#include <string.h>
#include <arch/zxn.h>
#include "tw.h"

/* a >> 13 for an address below 2MB, in 8-bit steps. */
#define PAGE(a)  text_page[((uint8_t)((a) >> 16) << 3) | ((uint8_t)((uint16_t)(a) >> 8) >> 5)]
#define OFS(a)   ((uint16_t)(a) & 0x1FFF)
#define WA       0xC000         /* the page in MMU6 */
#define WB       0xE000         /* the page in MMU7 */

static uint8_t old6, old7, old_noscan;

/* The keyboard scan is held while the page is mapped, and pmap_off puts
 * back what it was: a caller in a NextZXOS call's hold keeps it. */
void pmap_on(uint8_t page)
{
    old_noscan = key_noscan;
    key_noscan = 1;
    old6 = ZXN_READ_REG(0x56);
    old7 = ZXN_READ_REG(0x57);
    ZXN_WRITE_MMU6(page);
}

void pmap_off(void)
{
    ZXN_WRITE_MMU6(old6);
    ZXN_WRITE_MMU7(old7);
    key_noscan = old_noscan;
}

static void map1(uint8_t page)
{
    ZXN_WRITE_MMU7(page);
}

uint8_t pg_rd(uint8_t page, uint16_t ofs)
{
    uint8_t v;
    pmap_on(page);
    v = *(uint8_t *)(WA + ofs);
    pmap_off();
    return v;
}

void pg_wr(uint8_t page, uint16_t ofs, uint8_t v)
{
    pmap_on(page);
    *(uint8_t *)(WA + ofs) = v;
    pmap_off();
}

void pg_put(uint8_t page, uint16_t ofs, const void *src, uint16_t n)
{
    pmap_on(page);
    memcpy((void *)(WA + ofs), src, n);
    pmap_off();
}

void pg_get(uint8_t page, uint16_t ofs, void *dst, uint16_t n)
{
    pmap_on(page);
    memcpy(dst, (const void *)(WA + ofs), n);
    pmap_off();
}

uint8_t st_peek(taddr_t a)
{
    return pg_rd(PAGE(a), OFS(a));
}

void st_poke(taddr_t a, uint8_t v)
{
    pg_wr(PAGE(a), OFS(a), v);
}

/* 0x6F83: n bytes of text from src to dst. */
void st_frombank(taddr_t src, uint8_t *dst, uint16_t n)
{
    while (n) {
        uint16_t left = 0x2000 - OFS(src);
        uint16_t k = n < left ? n : left;
        pg_get(PAGE(src), OFS(src), dst, k);
        src += k;
        dst += k;
        n -= k;
    }
}

/* 0x6F9F: n bytes from src into the text at dst; a 0xF1 among them clears
 * bit 2 of 0x5C38 (the block markers are no longer both after the gap). */
void st_tobank(const uint8_t *src, taddr_t dst, uint16_t n)
{
    if (n && memchr(src, 0xF1, n))
        fl38 &= ~4;
    while (n) {
        uint16_t left = 0x2000 - OFS(dst);
        uint16_t k = n < left ? n : left;
        pg_put(PAGE(dst), OFS(dst), src, k);
        src += k;
        dst += k;
        n -= k;
    }
}

/* 0x6D69: n bytes from src to dst, lowest byte first. */
void st_moveup(taddr_t src, taddr_t dst, uint32_t n)
{
    while (n) {
        uint16_t rs = 0x2000 - OFS(src);
        uint16_t rd = 0x2000 - OFS(dst);
        uint16_t k = n < rs ? (uint16_t)n : rs;
        if (rd < k)
            k = rd;
        pmap_on(PAGE(src));
        map1(PAGE(dst));
        memcpy((void *)(WB + OFS(dst)), (void *)(WA + OFS(src)), k);
        pmap_off();
        src += k;
        dst += k;
        n -= k;
    }
}

static void lddr(uint8_t *dlast, const uint8_t *slast, uint16_t n)
{
    while (n--)
        *dlast-- = *slast--;
}

/* 0x6DCB: n bytes ending at srclast to the bytes ending at dstlast,
 * highest byte first. */
void st_movedn(taddr_t srclast, taddr_t dstlast, uint32_t n)
{
    while (n) {
        uint16_t rs = OFS(srclast) + 1;
        uint16_t rd = OFS(dstlast) + 1;
        uint16_t k = n < rs ? (uint16_t)n : rs;
        if (rd < k)
            k = rd;
        pmap_on(PAGE(srclast));
        map1(PAGE(dstlast));
        lddr((uint8_t *)(WB + OFS(dstlast)), (const uint8_t *)(WA + OFS(srclast)), k);
        pmap_off();
        srclast -= k;
        dstlast -= k;
        n -= k;
    }
}

/* The last byte v at or below a; the caller knows one is there. */
taddr_t st_findb(taddr_t a, uint8_t v)
{
    for (;;) {
        const uint8_t *p;
        uint16_t i = OFS(a);
        pmap_on(PAGE(a));
        p = (const uint8_t *)(WA + i);
        for (;;) {
            if (*p == v) {
                /* WORKAROUND(z88dk i32-minus-i16-byte2): the plain form is
                 * return a - (WA + i - (uint16_t)p); zsdcc drops byte 2 of a. */
                uint32_t back = (uint16_t)(WA + i - (uint16_t)p);
                pmap_off();
                return a - back;
            }
            if ((uint16_t)p == WA)
                break;
            --p;
        }
        pmap_off();
        a -= i + 1;
    }
}

/* The first byte v at or above a; the caller knows one is there. */
taddr_t st_findf(taddr_t a, uint8_t v)
{
    for (;;) {
        const uint8_t *p;
        uint16_t i = OFS(a);
        pmap_on(PAGE(a));
        p = (const uint8_t *)(WA + i);
        for (;;) {
            if (*p == v) {
                pmap_off();
                return a + ((uint16_t)p - WA - i);
            }
            if ((uint16_t)p == WA + 0x1FFF)
                break;
            ++p;
        }
        pmap_off();
        a += 0x2000 - i;
    }
}

/* The bytes up to and including the first v in the n bytes of text from a;
 * 0 when there is none. (The search of 0xBD05.) */
uint32_t st_cpir(taddr_t a, uint32_t n, uint8_t v)
{
    uint32_t done = 0;
    while (n) {
        uint16_t left = 0x2000 - OFS(a);
        uint16_t k = n < left ? (uint16_t)n : left;
        const uint8_t *s = (const uint8_t *)(WA + OFS(a)), *p;
        pmap_on(PAGE(a));
        p = memchr(s, v, k);
        pmap_off();
        if (p)
            return done + (uint16_t)(p - s) + 1;
        a += k;
        done += k;
        n -= k;
    }
    return 0;
}

/* n bytes of text from a into the block move buffer (page MOVE_PAGE), or,
 * with back set, from the buffer into the text at a. */
void st_buf(taddr_t a, uint16_t n, uint8_t back)
{
    uint16_t b = 0;
    while (n) {
        uint16_t left = 0x2000 - OFS(a);
        uint16_t k = n < left ? n : left;
        uint8_t *t = (uint8_t *)(WA + OFS(a)), *m = (uint8_t *)(WB + b);
        pmap_on(PAGE(a));
        map1(MOVE_PAGE);
        if (back)
            memcpy(t, m, k);
        else
            memcpy(m, t, k);
        pmap_off();
        a += k;
        b += k;
        n -= k;
    }
}
