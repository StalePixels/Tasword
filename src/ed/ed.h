/* The editor bank (TC1 of the original). Every routine here runs with bank
 * ed mapped at 0xC000; the names follow the original's labels. Routines that
 * return the original's carry flag return 1 for carry. */
#ifndef ED_H
#define ED_H

#include <stdint.h>
#include "../tw.h"

void *ed_main(void);

/* ed.c */
uint8_t *cur_addr(void);                /* 0xC014 */
uint8_t in_margins(void);               /* 0xAC53: 1 when outside */
uint8_t in_margins_a(uint8_t col);      /* 0xAC56 */
extern uint8_t im_a;                    /* A after in_margins: col - lmargin */
void k_linestart(void);                 /* 0xAC4C */
uint8_t line_blank(void);               /* 0xC7A8: 1 when blank (Z) */
uint8_t need_room(void);                /* 0xB862 */
uint8_t room(void);                     /* 0xB81C */
uint8_t gapfits(uint32_t n);            /* 0xCB63 */
uint8_t k_right(void);                  /* 0xCB6F */
uint8_t cb7d(void);
uint8_t k_down(void);                   /* 0xCB88 */
uint8_t k_left(void);                   /* 0xCBB3 */
uint8_t k_up(void);                     /* 0xCBCC */
uint8_t scroll_up(void);                /* 0xCAEA */
uint8_t scroll_dn(void);                /* 0xCB29 */
void no_fulldraw(void);                 /* 0xC225 */
void fulldraw(void);                    /* 0xC423 */
void keep_ext(void);                    /* 0xADCA */
void extoff(void);                      /* 0xA4BF */
void draw_curline(void);                /* 0xC171 */
void draw_below(void);                  /* 0xC3D0 */
void del_winline(void);                 /* 0xC3E9 */
uint8_t ins_winline(void);              /* 0xC4C5 */
uint8_t ins_blank(void);                /* 0xC51A */
uint8_t split(void);                    /* 0xC53C */
void next_line(void);                   /* 0xB758 */
void wrap_end(void);                    /* 0xB811 */
uint8_t k_wordl(void);                  /* 0xABCD */
void k_lineend(void);                   /* 0xC5D2 */
void k_textend(void);                   /* 0xACB8 */
uint8_t k_textstart(void);              /* 0xC583 */
void mark_gone(uint8_t c);              /* 0xC39F */
uint8_t a93c(void);
uint8_t err_full(void);
uint8_t err_top(void);
void set_width(void);                   /* 0xAC13 */
void k_clrmargins(void);                /* 0xCAAF */
void k_tabreset(void);                  /* 0xABC1 */
void helpfill(void);                    /* 0xA965 */
void a9d3(void);
void a9e3(void);
void b36a(void);
void dispatch(uint8_t k);               /* 0xC8FB */
uint8_t ask_key(uint8_t b, uint8_t c, uint8_t *k);  /* 0xADCF */

/* fmt.c */
void overtype(uint8_t c);               /* 0xB733 */
void type_char(uint8_t c);              /* 0xB5CC */
void wrap_arm(uint8_t c);               /* 0xB75E */
uint8_t is_punct(uint8_t c);            /* 0xB7B1 */
void k_enter(void);                     /* 0xB795 */
uint8_t compress(uint8_t *p);           /* 0xC269: returns the length (C) */
extern uint8_t *cmp_end;                /* HL after compress */
void unjustify(void);                   /* 0xC2D2 */
void k_rejline(void);                   /* 0xC313 */
uint8_t rejust_para(void);              /* 0xC428 */
void k_rejpara(void);                   /* 0xC416 */
void k_hardrej(void);                   /* 0xC5F7 */
void justify_prev(void);                /* 0xBFF8 */
void k_right_txt(void);                 /* 0xC13F */
void k_left_txt(void);                  /* 0xC17F */
void k_centre(void);                    /* 0xC1A5 */
void k_delleft(void);                   /* 0xC20E */
void k_delunder(void);                  /* 0xC216 */
void k_lower(void);                     /* 0xB58C */
void k_upper(void);                     /* 0xB59B */
void k_unjust(void);                    /* 0xC8F2 */

/* blk.c */
uint8_t bank_cpir(taddr_t *a, uint32_t *n, uint8_t v);  /* 0xBD05 */
void k_markend(void);                   /* 0xBC90 */
void k_markstart(void);                 /* 0xBCA0 */
void k_delblk(void);                    /* 0xBDC3 */
void k_saveblk(void);                   /* 0xBD42 */
void k_move(void);                      /* 0xBE85 */
void k_copy(void);                      /* 0xBE81 */
void k_copykeep(void);                  /* 0xBE7D */

/* find.c */
void k_find(void);                      /* 0xADFF */
void k_findnext(void);                  /* 0xAF79 */

#endif
