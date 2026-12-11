/* The program's variables, in main memory so every bank reaches them.
 * Defaults are those of the original's settings block (disasm/tasword.skool). */
#include "tw.h"

uint8_t fl0b = 0x20;            /* word wrap on, screen edge scroll Y */
uint8_t fl0c = 0x08;            /* right justify on, insert off, wide display */
uint8_t fl38;
uint8_t fl76 = 0x02;            /* menu confirmation on */
uint8_t fl77;                   /* print options all off */
uint8_t del_keepcol;

uint8_t curcol, currow, edwork;
uint32_t topline, linesbelow;
uint8_t cursorch, edtmp, wrapstate, wrapchar, justspare;
uint8_t pan80, pan40;
uint8_t lmargin, rmargin;
uint8_t tabs[20];
uint8_t helpofs, pgbrk;
taddr_t gaplo, gaphi;
uint8_t rulermsg;
uint32_t textchars, textfree, words, textlines;
taddr_t aftstart;
uint8_t helpsave;
uint8_t hard_rm, hard_lm;
uint16_t just_line, just_fill;
uint32_t beforesize, aftersize;
uint8_t numbuf[8];
uint8_t fileop;
uint8_t tw_brw;
taddr_t textstart;
taddr_t textend;
uint8_t mark_f0, mark_f1;
taddr_t blk_s, blk_e;
uint8_t winrows = WINROWS_HELP;
uint8_t *wintop = (uint8_t *)(0x4000 + HELPROWS_ON * 128);
uint8_t helprows = HELPROWS_ON;
uint8_t width = 64;
uint8_t doshdr[8];
uint8_t autoins;
uint8_t helppage;
uint16_t hr_len;
uint8_t fnd_word = 'W';
uint8_t fnd_case = 'N';
uint8_t fnd_sel = 'S';
uint8_t fnd_pat[64];
uint8_t fnd_rep[64];

uint8_t set_pagelines = 50;
uint8_t set_cursor = 0x8C;
uint8_t set_border1 = 7;
uint8_t set_border2 = 7;
uint8_t set_paper = 7;
uint8_t set_pen1 = 0;
uint8_t set_pen2 = 4;
uint8_t set_lmargin = 0;
uint8_t set_rmargin = 80;
uint8_t set_tabs[20] = { 9, 19, 29, 39, 49, 59, 69, 79, 89, 99, 109, 119, 127,
                         0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE };
uint8_t set_fullstop = 1;
uint8_t set_gap[4] = { 2, 3, 3, 2 };
uint8_t set_prtlm;
uint8_t set_spacing = 1;
uint16_t set_startpg = 1;
uint16_t set_copies = 1;
uint8_t set_mergech = '&';
uint8_t set_filech = '$';

uint8_t status_tpl[64];
uint8_t statusbuf[64];
uint8_t onoff[9];
uint8_t graphmsg[15];
