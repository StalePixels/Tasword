/* Bank prt: printing (prt.c), data merge (merge.c), customise I, T and C
 * (pcust.c). */
#ifndef PRT_H
#define PRT_H

#include <stdint.h>

/* The printing screens are blocks from column OL of the 80-column screen
 * of menus; the original's rows 19-22 of prompts are rows 24-27. */
#define OL 24

/* The original's print buffers in the edit window memory (0x9800), at the
 * same places in WIN. */
#define PLLIST   (WIN + 0x400)          /* 0x9C00: the print list's copy */
#define MREC     (WIN + 0x400)          /* 0x9C00: a merge record ... */
#define MREC_END (WIN + 0x7E7)          /* 0x9FE7: ... up to here */
#define MCOUNT   ((uint16_t *)(WIN + 0x7E8))    /* 0x9FE8: &number counts */
#define MANS     (WIN + 0x81A)          /* 0xA01A: six answers of 80 */
#define OBUF     (WIN + 0x9FA)          /* 0xA1FA: the output buffer, 500 */
#define PLNAME   (WIN + 0xB00)          /* 0xA300: a print list name */

extern uint16_t p_page;
extern uint8_t p_brk;
extern uint8_t m_quiet;

/* prt.c */
void ob_put(uint8_t c);                 /* 0x813F */
void ob_flush(void);                    /* 0x816D */
void ob_drop(void);                     /* 0x8588 */
void sheet_wait(void);                  /* 0x7827 */
void out_text(uint8_t c);               /* 0x8100 */
void out_tab(uint8_t c);                /* 0x8108 */
void out_spaces(uint8_t n);             /* 0x828C */
void out_lmargin(void);                 /* 0x8288 */
void out_nospace(const uint8_t *d, uint8_t n);  /* 0x82FC */
void end_line(void);                    /* 0x826C */
void num5(uint16_t n, uint8_t *d);      /* 0x66CD */
const uint8_t *tab_find(uint8_t c);     /* 0x80E3 */
uint8_t print_text(void);               /* 0x7406 */
void prt_title(void);                   /* 0x70EB */
void opt_lines(uint8_t n, uint8_t r, uint8_t c0, uint8_t c1);  /* 0x7E40 */
uint8_t opt_flag(uint8_t r, uint8_t *v, uint8_t mask, uint8_t clr, uint8_t set);
uint8_t opt_num(uint8_t r, uint32_t *n, uint8_t digits, uint8_t *typed);

/* merge.c */
taddr_t print_line(taddr_t a);          /* 0x81AC */
uint8_t merge_start(void);              /* 0x8317 */

/* pcust.c */
uint8_t *prt_table(void);               /* TASTABLE 0xE700 */
#define TABLE_SIZE 0x08CE               /* up to 0xEFCE */
#define TABLE_ROOM 0x08F0               /* with room for a record past it */

#endif
