@ $62D4 start
@ $62D4 org
c $62D4 [sys] Service table slot: start-up entry (RANDOMIZE USR 25300): 0x6629
@ $62D4 label=SV_START
c $62D7 [sys] Service table slot: main menu: 0x6FD9
@ $62D7 label=SV_MENU
c $62DA [print] Jump-table slot: JP 0x8890, the printer output routine. The RUN loader reads its target from 0x62DB (line 150); RUNP pokes JP 0x5CCB over the first three bytes of 0x8890 itself (line 160)
@ $62DA label=PRN_VECTOR
c $62DD [sys] Service table slot: HL as five decimal digits at DE, leading zeros blanked: 0x66CD
@ $62DD label=SV_NUM5
c $62E0 [sys] Service table slot: HL as four decimal digits at DE: 0x66CA
@ $62E0 label=SV_NUM4
c $62E3 [sys] Service table slot: line input: 0x6743
@ $62E3 label=SV_INPUT
c $62E6 [sys] Service table slot: 0x6724
c $62E9 [sys] Service table slot: length of the 128-byte line at HL without trailing spaces, in C; Z when blank: 0x6716
@ $62E9 label=SV_LINELEN
c $62EC [sys] Service table slot: print the 0xFF-terminated string at HL: 0x7D72
@ $62EC label=SV_PRSTR
c $62EF [sys] Service table slot: border colour 1: 0x68B5
@ $62EF label=SV_BORDER1
c $62F2 [sys] Service table slot: border colour 2: 0x68BB
@ $62F2 label=SV_BORDER2
c $62F5 [sys] Service table slot: blank screen row L: 0x68A6
@ $62F5 label=SV_CLRROW
c $62F8 [sys] Service table slot: 0x66A6
c $62FB [sys] Service table slot: 0x6991
c $62FE [sys] Service table slot: page in the text bank selected by 0x64C5: 0x6D14
@ $62FE label=SV_PAGEIN
c $6301 [sys] Service table slot: DE+1 in text-bank space: 0x6CC6
@ $6301 label=SV_INCDE
c $6304 [sys] Service table slot: HL+1 in text-bank space: 0x6CEC
@ $6304 label=SV_INCHL
c $6307 [sys] Service table slot: HL-1 in text-bank space: 0x6CD1
@ $6307 label=SV_DECHL
c $630A [sys] Service table slot: map a text address to bank and 0xC000 address: 0x6CF7
@ $630A label=SV_MAP
c $630D [sys] Service table slot: map a paged address back to a text address: 0x6D32
@ $630D label=SV_UNMAP
c $6310 [sys] Service table slot: recompute the text sizes: 0x6E36
@ $6310 label=SV_STATS
c $6313 [sys] Service table slot: count lines and words in a range: 0x6F3A
@ $6313 label=SV_COUNT
c $6316 [sys] Service table slot: move bank text up: 0x6D69
@ $6316 label=SV_MOVEUP
c $6319 [sys] Service table slot: move bank text down: 0x6DCB
@ $6319 label=SV_MOVEDN
c $631C [sys] Service table slot: copy bank text to memory: 0x6F83
@ $631C label=SV_FROMBANK
c $631F [sys] Service table slot: copy memory to bank text: 0x6F9F
@ $631F label=SV_TOBANK
c $6322 [sys] Service table slot: print a string at a position given inline: 0x7D62
@ $6322 label=SV_PRAT
c $6325 [sys] Service table slot: 0x7D36
c $6328 [sys] Service table slot: 0x70EB
c $632B [sys] Service table slot: print one character, codes from 0xA0 with the 0xD900 glyphs: 0x7D7C
@ $632B label=SV_PRCH
c $632E [sys] Service table slot: print HL in decimal: 0x8197
@ $632E label=SV_PRNUM
c $6331 [sys] Service table slot: clear the text: 0x7DAB
@ $6331 label=SV_CLEARTEXT
c $6334 [sys] Service table slot: 0x80E3
c $6337 [sys] Service table slot: 0x7FE7
c $633A [sys] Service table slot: 0x7C92
c $633D [sys] Service table slot: write the PLUS3DOS header fields of file 0x0F: 0x7BE4
@ $633D label=SV_SETHEAD
c $6340 [sys] Service table slot: blank the header and footer lines 0xE600-0xE6FF: 0x6FCB
@ $6340 label=SV_CLRHF
c $6343 [sys] Service table slot: 0x7E40
c $6346 [sys] Service table slot: 0x7DF9
c $6349 [sys] Service table slot: 0x7E60
c $634C [sys] Service table slot: 0x6A97
c $634F [sys] Service table slot: wait for a key: 0x68C0
@ $634F label=SV_WAITKEY
c $6352 [sys] Service table slot: take a key if one is ready (carry set): 0x68CA
@ $6352 label=SV_GETKEY
c $6355 [sys] Service table slot: set up IM 2 and the key queue: 0x68DA
@ $6355 label=SV_IM2
c $6358 [sys] Service table slot: set the key repeat delay and rate: 0x690B
@ $6358 label=SV_REPEAT
c $635B [sys] Service table slot: PRINT AT L,H: 0x6912
@ $635B label=SV_AT
c $635E [sys] Service table slot: INK from colour slot A: 0x6927
@ $635E label=SV_INK
c $6361 [sys] Service table slot: PAPER from colour slot A: 0x6940
@ $6361 label=SV_PAPER
c $6364 [sys] Service table slot: 0x6958
c $6367 [sys] Service table slot: 0x695F
c $636A [sys] Service table slot: open a file for reading: 0x69A0
@ $636A label=SV_OPEN
c $636D [sys] Service table slot: close file 0x0F: 0x6A79
@ $636D label=SV_CLOSE
c $6370 [sys] Service table slot: open a file for writing: 0x6A83
@ $6370 label=SV_CREATE
c $6373 [sys] Service table slot: clear the screen: 0x6980
@ $6373 label=SV_CLS
c $6376 [sys] Service table slot: print position as column, row: 0x6703
@ $6376 label=SV_POSN
c $6379 [sys] Service table slot: set colour slot A to B: 0x691A
@ $6379 label=SV_SETCOL
c $637C [sys] Service table slot: read the next file byte: 0x69FA
@ $637C label=SV_GETBYTE
c $637F [sys] Service table slot: read a whole file to HL in bank C: 0x6A9D
@ $637F label=SV_READ
c $6382 [sys] Service table slot: empty the key queue: 0x68F3
@ $6382 label=SV_KEYQ
c $6385 [sys] Service table slot: catalogue: 0x6AD8
@ $6385 label=SV_CAT
b $6388 [edit] Cursor column in the line, 0-127
@ $6388 label=CURCOL
b $6389 [edit] Cursor row in the edit window (0 = first text row)
@ $6389 label=CURROW
b $638A [edit] Work byte of the word-wrap and insert code
b $638B [buffer] Document line number of the first window row; incremented when a line leaves the window at the top (0xA608), decremented when one comes back (0xA6CB)
@ $638B label=TOPLINE
b $638D [buffer] Number of lines in the after-gap text, below the window
@ $638D label=LINESBELOW
b $638F [display] Character drawn as the cursor; the normal shape is the setting at 0x63FC, 0x8F while a typed word is about to wrap (0xB767), 0x9F in the second character set (0xCA61)
@ $638F label=CURSORCH
b $6390 [display] Row countdown used by the 64-column row drawer 0xA84F for the help rows (taken from 0x64C3)
b $6391 [data] Scratch: saved column / search width (find), work byte of several editor commands
@ $6391 label=ED_TMP
b $6392 [data] Word-wrap state after the cursor reached the right margin: 0 last char was a space, 1 inside a word, 2 second space after punctuation allowed, 3 last char punctuation (set at 0xB77D)
@ $6392 label=WRAP_STATE
b $6393 [data] The character typed while a wrap is pending (0xB7CE)
@ $6393 label=WRAP_CHAR
b $6394 [data] Spaces left over on a compressed line (0xC2CC): width minus text length, used by rejustify
@ $6394 label=JUST_SPARE
b $6395 [display] First line column shown in 64-column mode (0xA7F1 keeps the cursor inside columns PAN64 to PAN64+63)
@ $6395 label=PAN64
b $6396 [display] First line column shown in 32-column mode (0xA5BE keeps the cursor inside columns PAN32 to PAN32+31)
@ $6396 label=PAN32
b $6397 [edit] Left margin column
@ $6397 label=LMARGIN
b $6398 [edit] Right margin column + 1 (a typed character at this column starts word wrap, 0xB74E)
@ $6398 label=RMARGIN
b $6399 [edit] Tab stops: up to 20 column bytes, 0xFF for an unused slot, 0xFE ends the list (read by the ruler builder 0xAAB0); 0x66A6 copies them to 0x64A7 as the defaults that save Tasword keeps
@ $6399 label=TABS
b $63AD [help] First help row shown in the help area, 0-30 in steps of 6 (TRUE VIDEO 0xA946 back, INV VIDEO 0xA955 on)
@ $63AD label=HELPOFS
b $63AE [display] Page-break display: bit 0 on (toggled by EXT SYM B, 0xA934); 0xFF while the full help page shows
@ $63AE label=PGBRK
b $63AF [buffer] Text address of the gap start: the before-gap text is 0x63F6 up to GAPLO
@ $63AF label=GAPLO
b $63B1 [buffer] Text address of the gap end: the after-gap text runs from GAPHI+1 to 0x64A5
@ $63B1 label=GAPHI
b $63B3 [display] When 1-4, the ruler row shows the prompt at 0xCD48, 0xCEE1, 0xCF05 or 0xCF29 (0xAACD)
@ $63B3 label=RULERMSG
b $63B4 [buffer] Characters in the bank text (before-gap plus after-gap), set by 0x6E36; the main menu shows TEXTCHARS - TEXTLINES as chars
@ $63B4 label=TEXTCHARS
b $63B6 [buffer] Set by 0x6E36: 0x64A5+1 when the text is all before the gap, else the after-gap start
b $63B8 [buffer] Free bytes in the text area, shown by the main menu as "chars free"
@ $63B8 label=TEXTFREE
b $63BA [buffer] Word count of the text outside the window: words of a line are added when it leaves the window (0xA5EA) and taken off when it comes in (0xA66B)
@ $63BA label=WORDS
b $63BC [buffer] Line count (0x00 terminators) of the bank text
@ $63BC label=TEXTLINES
b $63D1 [display] Cursor blink counter: 0xC7C6 takes 10 off per main-loop pass and toggles the cursor when it goes below zero
@ $63D1 label=BLINK
b $63D3 [display] The 8 screen bytes under the cursor while the cursor shows (0xA7E8 saves, 0xA7DF puts back)
@ $63D3 label=CURSAVE
b $63E5 [data] Bank address of the block start marker 0xF0 (found by 0xBCC5); 0x63E7 the end marker 0xF1
@ $63E5 label=BLK_START
b $63E9 [data] Rejustify work: window address of the line being filled (0x63EB: its fill pointer)
@ $63E9 label=JUST_LINE
b $63F2 [data] Current drive: 1 = A, 2 = B, 0x0D = M (RAM disc); the letter shown is this + 0x40. Default 1
@ $63F2 label=DRIVE
b $63F3 [data] File option in progress: 0 load, 1 merge, 2 data merge file, 3 data merge read, 0xFF view; also 0 print, 2 print with merge (0x6FEE/0x6FEA)
@ $63F3 label=FILEOP
b $63F4 [custom] Text lines on a page (customise L "No. text lines on page"). Default 50
@ $63F4 label=PAGE_LINES
b $63F5 [custom] Left print margin (print option list 0x8B97). Default 0
@ $63F5 label=PRT_LMARGIN
b $63F6 [buffer] Text address of the first text byte (copied from 0x63F8 by Clear text, 0x7DB1)
@ $63F6 label=TEXTSTART
b $63F8 [buffer] Text area start: RAM-disc size x 512 + 0x0801, set at start-up (0x666A)
@ $63F8 label=TEXTBASE
b $63FC [custom] Cursor shape: the character code drawn as the cursor (customise P); values below 0x20 become 0x8C (0x9991). Default 0x8C
@ $63FC label=CURSOR_CH
b $63FD [custom] Border colour 1 (customise P), set by 0x68B5. Default 7
@ $63FD label=BORDER1
b $63FE [custom] Border colour 2 (customise P), set by 0x68BB during disc and print work. Default 7
@ $63FE label=BORDER2
b $63FF [custom] Paper colour (customise P), colour slot 0 at start-up (0xB33E). Default 7
@ $63FF label=PAPER
b $6400 [custom] Pen colour 1 (customise P), colour slot 1. Default 0
@ $6400 label=PEN1
b $6401 [custom] Pen colour 2 (customise P), colour slot 2. Default 4
@ $6401 label=PEN2
b $6402 [custom] Print line spacing (print option list). Default 1
@ $6402 label=LINE_SPACING
b $6404 [custom] Default left margin, 0-based; entered 1-based and stored minus 1, at most 0x7E (0x99A8). Default 0
@ $6404 label=DEF_LMARGIN
b $6405 [custom] Default right margin: above the left margin and at most 0x80 (0x99BE). Default 64
@ $6405 label=DEF_RMARGIN
b $6406 [custom] Page layout (customise L), one byte each: 0x6406 top page no. to header, 0x6407 header to text, 0x6408 text to footer, 0x6409 footer to bottom page no. Defaults 2, 3, 3, 2
@ $6406 label=LAYOUT
b $640A [custom] Start page number (print option list). Default 1
@ $640A label=START_PAGE
b $640C [custom] Number of copies (print option list). Default 1
@ $640C label=COPIES
b $640E [custom] Data merge character (customise P). Default 0x26 '&'
@ $640E label=MERGE_CH
b $640F [file] File name buffer: length byte, then the name from 0x6410, ended by 0xFF (0x7989). Shared with the undelete store: 0xFF here means 0x6410-0x648F holds the last line deleted with EXT DELETE, so a file name prompt loses it
@ $640F label=NAMEBUF
b $644F [file] Rename: the old name, copied from 0x640F (0x7087)
@ $644F label=FNAME_OLD
b $6490 [file] Last name loaded or saved (length byte, then name), recalled with TRUE VIDEO in the name prompt (0x7954) and shown as "TRUE VID saves as:"
@ $6490 label=LAST_FNAME
b $64A0 [custom] File print character (customise P): a text whose first character is this is a list of files to print. Default 0x24 '$'
@ $64A0 label=FILEPRINT_CH
b $64A3 [block] 0xF0 when a block start marker line is in the text (also set by load on a 0xF0 byte, 0x7B67); 0x64A4 is 0xF1 for the end marker
@ $64A3 label=BLKMARKS
b $64A4 [data] Set to 0xF1 when a loaded file holds a 0xF1 byte (0x7B6F)
@ $64A4 label=LOAD_F1
b $64A5 [buffer] Text address of the last text byte: 0xFFFE in the image; start-up sets it below a loaded tasprint.bin (0xB2EF)
@ $64A5 label=TEXTEND
b $64A7 [custom] Saved tab stops: up to 20 column numbers, 0xFF after the last; copied from the working set 0x6399 by save Tasword (0x66AC). Default every 10 columns from 9
@ $64A7 label=TABS_SAVED
b $64BB [custom] Saved copies of the flag system variables: 0x64BB-0x64BC = 0x5C0B-0x5C0C, 0x64BD = 0x5C38, 0x64BE-0x64BF = 0x5C76-0x5C77; put back at start-up (0x6633) and saved before BASIC or save Tasword (0x66B7). Defaults 0x20, 0x08, 0x00, 0x02, 0x00
@ $64BB label=SAVED_FLAGS
b $64C0 [display] Text rows in the edit window: 22 with the help area off, 15 with it on
@ $64C0 label=WINROWS
b $64C1 [display] Address of the first text row of the window: 0x9800 with the help area off, 0x9B80 with it on
@ $64C1 label=WINTOP
b $64C3 [display] Screen rows above the text rows: 0, or 7 (six help rows and the bar from 0xCDD5)
@ $64C3 label=HELPROWS
b $64C5 [buffer] Text bank selector 0-3 for the bank table 0x6D2D; 4 when no text bank is paged
@ $64C5 label=BANKSEL
b $64C6 [data] Line width between the margins: (0x6398)-(0x6397), set at 0xAC13
@ $64C6 label=WIDTH
b $64C7 [custom] Spaces after full stops, 1 or 2 (0x99EF). Default 1
@ $64C7 label=FULLSTOP_SP
b $64C8 [custom] RAM disc size in 512-byte sectors: 0, or 8 to 120 (0x9A06). Default 0
@ $64C8 label=RAMDISC
b $64C9 [file] Copy of the 8 PLUS3DOS header bytes of the open file (0x69C9): type, length, param1, param2
@ $64C9 label=DOSHDR
b $64D1 [custom] Baud rate index 0-7 into the list 50-9600 (0x9AF7). Default 7 (9600)
@ $64D1 label=BAUD_IX
b $64D2 [custom] Baud rate constant from the table 0x9B0E (0x9B08). Default 0x000B
@ $64D2 label=BAUD_CONST
b $64D4 [custom] Number of stop bits (customise C). Default 2
@ $64D4 label=STOP_BITS
t $64D5 [data] Letter pairs for two-way settings: "NY" (0x64D5), "PS" (0x64D7), "MS", "CS", "TB", "SP"
@ $64D5 label=YN_CHARS
t $64E1 [file] "tasprint.bin", 0xFF-ended: optional printer driver read at start-up (0xB2DD)
@ $64E1 label=FN_TASPRINT
t $64EE [file] "TC4.BIN", 0xFF-ended: Tas-Spell's resident part, read at start-up (0xB307)
@ $64EE label=FN_TC4
b $64F6 [data] Answer pairs for the find prompts: 0x64F6/0x64F7 W/P, 0x64F8/0x64F9 S/A; 0x64D5/0x64D6 hold N/Y
@ $64F6 label=FIND_KEYS
b $64FA [data] Find answers: 0x64FA word/part, 0x64FB ignore case, 0x64FC selective/all
@ $64FA label=FIND_ANS
b $64FD [data] Search string: length byte then up to 63 characters (upper-cased at 0xAEED when case is ignored)
@ $64FD label=FIND_STR
b $653D [data] Replacement string: length byte then the characters (length 0 = find only)
@ $653D label=REPL_STR
b $657D [data] Find: bank address reached in the text after the gap; 0x657F/0x6581 bank address and line of the paragraph start kept for reformatting after a replace
@ $657D label=FIND_PTR
b $6583 [data] Bit 0: auto-insert mode (EXT SS+O, 0xB5AB)
@ $6583 label=AUTO_INS
b $6585 [data] Block command: 0 move (EXT M), 1 copy (EXT C), 2 copy and keep markers (EXT O)
@ $6585 label=BLK_MODE
b $6587 [data] 128-byte line work buffer: compressed line for justify (0xC269), centre (0xC1DA)
@ $6587 label=LINE_BUF
c $6619 [file] JP 0x6A35: the file byte writer as a jump
@ $6619 label=BYTE_OUT_V
b $661C [sys] Where 0x6629 continues: 0x664F for a cold start (set by 0x66A6 before save Tasword), 0x6675 for a return from BASIC (set at 0x667E)
@ $661C label=RESTART_V
b $6625 [file] Index into the 512-byte file buffer at 0x9800 (0x0200 = buffer empty, read next on the next byte)
@ $6625 label=FBUF_IX
b $6627 [sys] BASIC's T_ADDR (0x5C74), saved at start and put back before the return to BASIC
@ $6627 label=SAVED_TADDR
c $6629 [sys] DOS: Entry (RANDOMIZE USR 25300): DOS_SET_DRIVE to drive 0x63F2, saves T_ADDR, restores the flag system variables from 0x64BB-0x64BF, then JP (0x661C)
@ $6629 label=START
b $6631 [sys] Data, inside START
c $6633 [sys] Routine, inside START
c $664F [sys] DOS: Cold start: DOS_SET_1346 (cache D=0 E=4 sectors, RAM disc from sector 4, L = 0x64C8 sectors); text base 0x63F8 = 0x64C8 x 512 + 0x0801; CALL 0xA400 (TC1 start-up) then the menu loop
@ $664F label=COLD_START
b $665C [sys] Data, inside COLD_START
c $665E [sys] Routine, inside COLD_START
c $6672 [sys] Main loop: 0xA403 (re-enter the editor), 0x68DA (IM 2 on), border, main menu 0x62D7. Menu result A: 0 = into BASIC (IM 1, DF_SZ 2, save flags 0x66B7, T_ADDR back, ERR_NR 0xFF, RST 8 / 0xFF "OK"), 1 = back to the text (0x6672), 2 = menu again (0x6678)
@ $6672 label=MENU_LOOP
c $66A6 [sys] Before save Tasword: restart vector 0x661C = 0x664F, tab stops 0x6399 -> 0x64A7 (20 bytes), then 0x66B7
@ $66A6 label=SET_COLD
c $66B7 [sys] Copies the flag system variables 0x5C0B-0x5C0C, 0x5C38 and 0x5C76-0x5C77 into 0x64BB-0x64BF
@ $66B7 label=SAVE_FLAGS
c $66CA [display] Writes HL as four decimal digits at DE, then blanks leading zeros
@ $66CA label=NUM4
c $66CD [display] Writes HL as five decimal digits at DE, then blanks leading zeros
@ $66CD label=NUM5
c $66F7 [display] Routine, inside NUM5
c $6703 [display] Routine, inside NUM5
c $6716 [edit] Length of the 128-byte line at HL without trailing spaces, in C; Z when the line is all spaces
@ $6716 label=LINELEN
c $6724 [menu] ROM: Prints the prompt cursor with RST 0x10: 0x8C, 0x8F with CAPS LOCK (0x5C6A bit 3), 0x9E in graphics mode (0x5C41 bit 1), 0x9F with the second character set (0x5C0B bit 4); then backspace
@ $6724 label=PROMPT_CURSOR
c $673E [menu] Routine, inside PROMPT_CURSOR
c $6743 [menu] ROM: One-line text input at screen position HL into DE, max A chars, B already there; ends on any key in the 0-ended list at (0x63CC), returns it in A and the length in C. DELETE, cursor left/right; GRAPH cancels and SYMBOL SHIFT S toggles the second character set (codes below 0x6E get + 0x80); digits only when 0x5C38 bit 4 is set (ROM 0x2D1B); flashing cursor by the countdown 0x63D1
@ $6743 label=LINE_INPUT
c $6876 [menu] Routine, inside LINE_INPUT
c $6895 [menu] Reprints B characters from DE with 0x7D7C and returns the print position
@ $6895 label=REPRINT
c $68A6 [menu] ROM: Clears screen row L with 32 spaces (RST 0x10)
@ $68A6 label=CLEAR_ROW
c $68B5 [display] HW: OUT (0xFE) with the border colour 0x63FD
@ $68B5 label=BORDERA
c $68BB [display] HW: OUT (0xFE) with the border colour 0x63FE
@ $68BB label=BORDERB
c $68C0 [key] Waits for a key from GETKEY; clears MODE bit 0 (extend mode) after it
@ $68C0 label=WAITKEY
c $68CA [key] Takes the key in LAST_K 0x5C08 when FLAGS bit 5 says one is new; carry set with the code in A
@ $68CA label=GETKEY
c $68DA [key] HW: builds the IM 2 vector table 0x9500-0x9600 (all 0x97, I = 0x95, so every interrupt goes to 0x9797) and selects IM 2; then empties the key queue
@ $68DA label=SETIM2
c $68F3 [key] Empties the key queue (pointer 0x97BA back to 0x979A)
@ $68F3 label=KEYQCLR
c $6902 [key] HW: IM 1, I = 0x3F (for BASIC)
@ $6902 label=SETIM1
c $690B [key] Key repeat: H to REPDEL, L to REPPER (0x5C09-0x5C0A)
@ $690B label=SETREPEAT
c $6912 [display] ROM: PRINT AT L,H through RST 0x10
@ $6912 label=PRAT
c $691A [display] Sets colour slot A (table 0x6923) to B
@ $691A label=SETCOLOUR
b $6923 [display] Colour slots: pen colour 1, pen colour 2, paper colour, and a fourth slot; start-up fills them from the settings 0x63FF-0x6401 (0xB33E)
@ $6923 label=COLOURS
c $6927 [display] Sets the INK of ATTR_P and ATTR_T (0x5C8D, 0x5C8F) from colour slot A
@ $6927 label=SETINK
c $6935 [display] Routine, inside SETINK
c $6940 [display] Sets the PAPER of ATTR_P and ATTR_T from colour slot A
@ $6940 label=SETPAPER
c $6958 [menu] Sets COORDS (0x5C7D) to (E, L) for the next DRAW
@ $6958 label=PLOT_AT
c $695F [menu] ROM: Draws a line by (E, L) signed from COORDS with the ROM's DRAW-LINE 0x24BA (menu boxes)
@ $695F label=DRAW_LINE
c $6980 [menu] ROM: CLS (0x0D6B) with DF_SZ 2, opens channel 2 (0x1601), DF_SZ 1
@ $6980 label=CLS
c $6991 [sys] Sets 0x5C76 bit 3 and empties the print spool (read and write pointers 0x9793/0x9795 = 0xC000)
@ $6991 label=SPOOL_RESET
c $69A0 [dos] DOS: DOS_OPEN file 15 for reading (open action 1: with header; error if missing), the 0xFF-ended name at HL; 0x64C9 = 0xFF; buffer empty; DOS_REF_HEAD and, if the file has a header, copies 8 header bytes to 0x64C9 (bank 7 paged for the copy). Carry = open; A = file type
@ $69A0 label=FOPEN_READ
b $69AE [dos] Data, inside FOPEN_READ
c $69B0 [dos] Routine, inside FOPEN_READ
c $69E0 [dos] DOS: DOS_REF_HEAD for file 15; HL = the header data (IX)
@ $69E0 label=REF_HEAD
b $69E5 [dos] Data, inside REF_HEAD
c $69E7 [dos] Routine, inside REF_HEAD
c $69EB [file] "Wrong file type" and close (0x6A6F)
@ $69EB label=WRONG_TYPE
c $69FA [file] DOS: Next byte of file 15 in A through the 512-byte buffer 0x9800 (DOS_READ 512 bytes into 0x9800, bank 0); a short last read puts 0x1A after the data. Z when the byte is 0x1A
@ $69FA label=FGETC
b $6A11 [file] Data, inside FGETC
c $6A13 [file] Routine, inside FGETC
c $6A35 [file] DOS: Puts A into the 512-byte buffer 0x9800; writes it with DOS_WRITE (file 15) when full or when A is 0x1A
@ $6A35 label=FPUTC
b $6A5D [file] Data, inside FPUTC
c $6A5F [file] Routine, inside FPUTC
c $6A6F [dos] DOS: DOS_ABANDON file 15
@ $6A6F label=FABANDON
b $6A75 [dos] Data, inside FABANDON
c $6A77 [dos] Routine, inside FABANDON
c $6A79 [dos] DOS: DOS_CLOSE file 15; on an error DOS_ABANDON
@ $6A79 label=FCLOSE
b $6A7E [dos] Data, inside FCLOSE
c $6A80 [dos] Routine, inside FCLOSE
c $6A83 [dos] DOS: DOS_OPEN file 15 for writing: open action 3 (an old file of that name becomes .BAK), create action 1 (with a header); buffer empty
@ $6A83 label=FOPEN_WRITE
b $6A8D [dos] Data, inside FOPEN_WRITE
c $6A8F [dos] Routine, inside FOPEN_WRITE
c $6A97 [dos] DOS: DOS_DELETE the name at HL
@ $6A97 label=FDELETE
b $6A9A [dos] Data, inside FDELETE
c $6A9C [dos] Routine, inside FDELETE
c $6A9D [dos] DOS: DOS_READ file 15: (0x64CA) bytes (the header length) to HL in bank C
@ $6A9D label=FREAD_ALL
b $6AA6 [dos] Data, inside FREAD_ALL
c $6AA8 [dos] Routine, inside FREAD_ALL
c $6AAC [dos] DOS: Writes a file from a descriptor at DE (type, length, load address): sets the header (0x7BE4), then DOS_WRITE length bytes from HL, bank 0
@ $6AAC label=FWRITE_HDR
b $6ACC [dos] Data, inside FWRITE_HDR
c $6ACE [dos] Routine, inside FWRITE_HDR
c $6AD2 [dos] DOS: DOS_RENAME HL (old) to DE (new)
@ $6AD2 label=FRENAME
b $6AD5 [dos] Data, inside FRENAME
c $6AD7 [dos] Routine, inside FRENAME
c $6AD8 [file] DOS: ROM: Disc catalogue unless suppressed (0x5C0C bit 6): DOS_CATALOG of "*.*" (0x6BE0) into 0x9800 (64 names), names printed 8.3 three to a row with RST 0x10; scrolls the screen's top third itself when full (0x6B53, after "scroll?" through ROM message 0x0CF9); then DOS_FREE_SPACE and "K bytes free  Drive X"
@ $6AD8 label=CATALOGUE
b $6B06 [file] Data, inside CATALOGUE
c $6B08 [file] Routine, inside CATALOGUE
b $6B92 [file] Data, inside CATALOGUE
c $6B94 [file] Routine, inside CATALOGUE
c $6BA9 [menu] HW: Moves A bytes per pixel line for 8 pixel lines (catalogue scroll, writes the ULA screen)
@ $6BA9 label=SCROLL_PIX
c $6BBF [file] ROM: Prints a catalogue name: 8 characters, ".", 3 characters, 4 spaces
@ $6BBF label=PRINT_83
c $6BD9 [file] Routine, inside PRINT_83
t $6BE0 [file] "*.*" and the "K bytes free" texts of the catalogue
@ $6BE0 label=CAT_PATTERN
c $6C16 [sys] DOS: call the +3DOS routine whose address follows the CALL (2 bytes). Pages in RAM bank 7 and ROM 2 through port 0x7FFD (BANKM 0x5B5C), runs the routine with 0x6C4F as its return address; A and HL pass through
@ $6C16 label=DOSCALL
c $6C4F [sys] HW: return path of DOSCALL. Puts back the 0x7FFD paging. On an error (carry clear) other than 0x17/0x19, selects ROM 0 through port 0x1FFD (BANK678 0x5B67), prints the +3 ROM's error message (table at 0x2705 in ROM 0, bit-7 terminated) and "Press any key ...", waits for a key, then reselects ROM 3
@ $6C4F label=DOSRET
c $6CBC [sys] Prints the bit-7-terminated string at HL with RST 0x10
@ $6CBC label=PRBIT7
c $6CC6 [buffer] DE+1 in text-bank space: from 0xFFFF it moves to the next bank of the table and DE becomes 0xC000
@ $6CC6 label=INCDE
c $6CD1 [buffer] HL-1 in text-bank space: below 0xC000 it moves to the previous bank (0xFFFF); carry set when there is none
@ $6CD1 label=DECHL
c $6CEC [buffer] HL+1 in text-bank space, as INCDE
@ $6CEC label=INCHL
c $6CF7 [buffer] HW: maps text address HL (0x0000-0xFFFF) to a paged address: bits 15-14 pick the bank (0x64C5, table 0x6D2D: banks 1, 3, 4, 6), HL becomes 0xC000 + the low 14 bits; pages the bank in with interrupts held off
@ $6CF7 label=TXTMAP
c $6D14 [buffer] HW: writes the bank table entry for 0x64C5 to port 0x7FFD and BANKM 0x5B5C
@ $6D14 label=PAGEBANK
b $6D2D [buffer] Port 0x7FFD values for the four text banks: 0x11 (bank 1), 0x13 (bank 3), 0x14 (bank 4), 0x16 (bank 6); bit 4 keeps ROM 3 (48 BASIC) selected
@ $6D2D label=BANKTAB
c $6D32 [buffer] Turns the paged address HL back into a text address (bank 0x64C5 in bits 15-14) and sets 0x64C5 to 4
@ $6D32 label=TXTUNMAP
c $6D48 [buffer] Next text bank (0x64C5+1, wraps at 4) and pages it in
@ $6D48 label=NEXTBANK
c $6D55 [buffer] Previous text bank; carry clear when already at bank 0
@ $6D55 label=PREVBANK
c $6D69 [buffer] Moves BC bytes of bank text from HL to DE, lowest byte first, through the bounce buffer 0x9500-0x95FF in 256-byte steps; then rebuilds the IM 2 table (0x68DA), which shares that buffer
@ $6D69 label=MOVEUP
c $6DCB [buffer] As MOVEUP, highest byte first, through 0x95FF downwards
@ $6DCB label=MOVEDN
c $6E36 [buffer] Recomputes TEXTCHARS 0x63B4, TEXTFREE 0x63B8 and the before- and after-gap sizes 0x63E1 and 0x63E3 from the gap pointers; with an empty after-gap part it recounts the lines back from the gap
@ $6E36 label=STATS
c $6ED6 [buffer] Recounts TEXTLINES and WORDS over the whole bank text with 0x6F3A, and sets TOPLINE and LINESBELOW
@ $6ED6 label=RECOUNT
c $6F3A [buffer] ROM: counts lines (0x00 bytes, into IX) and words (into BC) in bank text from HL to DE. A word starts at a letter (A-Z, a-z), a digit (ROM 0x2D1B NUMERIC) or a byte 0xA0 and up, after any other byte
@ $6F3A label=COUNTRANGE
c $6F83 [buffer] Copies BC bytes of bank text at text address HL to DE (normal memory)
@ $6F83 label=FROMBANK
c $6F9F [buffer] Copies BC bytes from HL (normal memory) to bank text at text address DE; a byte 0xF1 clears bit 2 of 0x5C38
@ $6F9F label=TOBANK
c $6FCB [edit] Fills the header and footer lines 0xE600-0xE6FF with spaces
@ $6FCB label=CLRHF
c $6FEA [menu] Main menu D (print with data merge): 0x63F3 = 2, then PRINT 0x7271
@ $6FEA label=MENU_DMERGE
c $6FEE [menu] Main menu P (print text file): 0x63F3 = 0, then PRINT 0x7271
@ $6FEE label=MENU_PRINT
c $6FF5 [menu] Routine, inside MENU_PRINT
c $6FF8 [menu] Routine, inside MENU_PRINT
c $6FFC [menu] Routine, inside MENU_PRINT
c $7004 [menu] Menu R: A = 1 (back to the text)
@ $7004 label=MENU_RETURN
c $7007 [menu] Menu B: A = 0 (into BASIC)
@ $7007 label=MENU_BASIC
c $7009 [menu] DOS: Menu K: "Please insert the Tas-Spell disc...", opens "A:tasspell.bin" (0x937A), reads it to 0x9C00 (bank 0), closes, JP 0x9C00; "Tas-spell not found" and retry or EDIT
@ $7009 label=MENU_SPELL
c $703C [file] Starts a file option: CLS, border 2, catalogue (0x6AD8); on a catalogue error, border 1 and the menu
@ $703C label=FILE_SCREEN
c $704B [file] DOS: Menu N: old name (prompt 4) to 0x644F, new name (prompt 5) to 0x640F, DOS_RENAME (0x6AD2); then "Press EDIT to return to menu / ENTER to re-specify"
@ $704B label=MENU_RENAME
b $7060 [file] Data, inside MENU_RENAME
c $7064 [file] Routine, inside MENU_RENAME
b $7067 [file] Data, inside MENU_RENAME
c $706B [file] Routine, inside MENU_RENAME
b $706E [file] Data, inside MENU_RENAME
c $7072 [file] Routine, inside MENU_RENAME
b $7075 [file] Data, inside MENU_RENAME
c $7079 [file] Routine, inside MENU_RENAME
b $7097 [file] Data, inside MENU_RENAME
c $709B [file] Routine, inside MENU_RENAME
b $70C4 [file] Data, inside MENU_RENAME
c $70C8 [file] Routine, inside MENU_RENAME
b $70CB [file] Data, inside MENU_RENAME
c $70CF [file] Routine, inside MENU_RENAME
b $70D2 [file] Data, inside MENU_RENAME
c $70D6 [file] Routine, inside MENU_RENAME
b $70D9 [file] Data, inside MENU_RENAME
c $70DD [file] Routine, inside MENU_RENAME
c $70EB [file] Routine, inside MENU_RENAME
b $70F6 [file] Data, inside MENU_RENAME
c $70FA [file] Routine, inside MENU_RENAME
b $70FD [file] Data, inside MENU_RENAME
c $7101 [file] Routine, inside MENU_RENAME
b $7104 [file] Data, inside MENU_RENAME
c $7108 [file] Routine, inside MENU_RENAME
c $7109 [print] Draws the print options screen: frame (0x7E40), the option list 0x8B97 with current values (0x7DF9), and the key hints ENTER for defaults, INV VID to start again, TRUE VID to print, EDIT to return to menu
@ $7109 label=PROPTS_SHOW
b $712A [print] Data, inside PROPTS_SHOW
c $712E [print] Routine, inside PROPTS_SHOW
b $714C [print] Data, inside PROPTS_SHOW
c $7150 [print] Routine, inside PROPTS_SHOW
b $7163 [print] Data, inside PROPTS_SHOW
c $7167 [print] Routine, inside PROPTS_SHOW
b $717A [print] Data, inside PROPTS_SHOW
c $717E [print] Routine, inside PROPTS_SHOW
c $718E [print] Asks each print option in turn: start line 0x63BE (default 1), finish line +1 0x63C2 (default last), copies 0x640C, line spacing 0x6402 (numbers via 0x7813); flag bits of 0x5C77 via 0x7E60: bit 0 continuous/single (single forces bit 1), bit 1 FF at page breaks, bit 2 header, bit 3 footer, bit 4 page numbers; if page numbers: bit 5 top/bottom, bit 6 middle/sides, start page 0x640A; left print margin 0x63F5; bit 7 FF after printing. ENTER keeps a value; TRUE VID, INV VID or EDIT leave with that key's code
@ $718E label=PROPTS_EDIT
c $7271 [print] Print entry (menu P and D): returns if the text is empty (0x63B4); shows and edits the options (0x7109, 0x718E; 5 = INV VID starts again, 7 = EDIT quits); D goes to the merge file prompt 0x79A5; if the text's first byte is the file print character 0x64A0 ('$') prints a list of files (0x72A2); else prints the text, 0x7406
@ $7271 label=PRINT
c $72A2 [print] Print list ('$' first line): only for text under 0x0900 bytes and under 256 lines (else returns); line count - 1 into 0x64A1 (number of names); copies the whole text to the merge buffer 0x9C00 (0x8310); saves the gap-buffer pointers on the stack; 0x63F3 = 3; then for each name 1..0x64A1: copy to 0xA300 (0x7880), show, open (0x69A0), load as the text (0x7A42), print all of it once (0x7406) with page numbers running on (0x63C4), single-sheet wait (0x7827); EDIT (bit 3 of 0x5C76) stops
@ $72A2 label=PRINTLIST
b $7317 [print] Data, inside PRINTLIST
c $731B [print] Routine, inside PRINTLIST
c $737C [print] End of the print list: restores the gap-buffer pointers and counters from the stack, copies the list text back from 0x9C00 into the text banks (LDIR, 0x6F9F), recounts (0x6E36)
@ $737C label=PRINTLIST_END
c $73CA [print] HW: reads the text byte at virtual address HL, stepping over the window gap (0x63AF -> 0x63B1+1); Z at the end of the text (0x64A5+1); pages the text bank (0x6CF7/0x6D32)
@ $73CA label=TEXT_GETBYTE
c $73FB [print] Sends A pairs of CR LF (0x7D00); none when A = 0
@ $73FB label=PRN_NEWLINES
c $7406 [print] Prints the text from line 0x63BE to 0x63C2-1, 0x640C copies: finds the start line (0x7D0A), sends the initialisation sequence (control code 0xFE through 0x8100); per page: page number at top (0x8297, then 0x6406+1 newlines), header (0x7CBE), lines (0x7CF1) until 0x63F4 lines or a forced break (0x63E0); if bit 1 of 0x5C77 is clear there are no page breaks; page end: pad to the page length, footer (0x7CCB), page number at bottom (0x6409+1 newlines, 0x8297), CR LF, FF (0x7807), next page number 0x63C4, single-sheet wait (0x7827); at the end the same footer, FF if bit 7 of 0x5C77, next copy; flushes the output buffer (0x816D)
@ $7406 label=PRINT_TEXT
b $7451 [print] Data, inside PRINT_TEXT
c $7455 [print] Routine, inside PRINT_TEXT
c $7544 [print] Routine, inside PRINT_TEXT
c $7553 [menu] ROM: Main menu: CLS, boxes drawn with the ROM's DRAW (0x7560), title, the 13 options, the counts (chars 0x63B4-0x63BC, lines 0x63BC, words 0x63BA, chars free 0x63B8) and the drive; then a key: SYMBOL SHIFT A/B/M changes the drive (0x8798), a letter picks an option (0x7755); with menu confirmation (0x5C76 bit 1) the option flashes until ENTER, DELETE picks again. Returns B = option index
@ $7553 label=MENU
b $755E [menu] Data, inside MENU
c $7562 [menu] Routine, inside MENU
b $7630 [menu] Data, inside MENU
c $7634 [menu] Routine, inside MENU
b $7671 [menu] Data, inside MENU
c $7675 [menu] Routine, inside MENU
b $7693 [menu] Data, inside MENU
c $7697 [menu] Routine, inside MENU
c $76ED [menu] Routine, inside MENU
b $76F0 [menu] Data, inside MENU
c $76F4 [menu] Routine, inside MENU
c $76F5 [menu] Routine, inside MENU
b $76F8 [menu] Data, inside MENU
c $76FC [menu] Routine, inside MENU
c $76FD [menu] Routine, inside MENU
b $7700 [menu] Data, inside MENU
c $7704 [menu] Routine, inside MENU
c $7705 [menu] Routine, inside MENU
b $7708 [menu] Data, inside MENU
c $770C [menu] Routine, inside MENU
c $770D [menu] Routine, inside MENU
b $7710 [menu] Data, inside MENU
c $7714 [menu] Routine, inside MENU
c $7715 [menu] Routine, inside MENU
b $7718 [menu] Data, inside MENU
c $771C [menu] Routine, inside MENU
c $771D [menu] Routine, inside MENU
b $7720 [menu] Data, inside MENU
c $7724 [menu] Routine, inside MENU
c $7725 [menu] Routine, inside MENU
b $7728 [menu] Data, inside MENU
c $772C [menu] Routine, inside MENU
c $772D [menu] Routine, inside MENU
b $7730 [menu] Data, inside MENU
c $7734 [menu] Routine, inside MENU
c $7735 [menu] Routine, inside MENU
b $7738 [menu] Data, inside MENU
c $773C [menu] Routine, inside MENU
c $773D [menu] Routine, inside MENU
b $7740 [menu] Data, inside MENU
c $7744 [menu] Routine, inside MENU
c $7745 [menu] Routine, inside MENU
b $7748 [menu] Data, inside MENU
c $774C [menu] Routine, inside MENU
c $774D [menu] Routine, inside MENU
b $7750 [menu] Data, inside MENU
c $7754 [menu] Routine, inside MENU
c $7755 [menu] Matches the key (upper case) with the last letter of each option text (P D S L M V E N R K C T B), highlights it and returns its index in B
@ $7755 label=MENU_MATCH
c $7807 [print] Sends form feed 0x0C through the control-code table (0x8108)
@ $7807 label=PRN_FF
c $7809 [print] Sends the byte in A through the control-code table (0x8108), keeping BC, DE, HL
@ $7809 label=PRN_CODE
c $7813 [print] Number prompt for one print option at position HL (0x7D36); TRUE VID, INV VID and EDIT drop the caller's return address; Z when nothing was typed
@ $7813 label=PROPT_NUMBER
c $7827 [print] Single-sheet pause: if bit 0 of 0x5C77 is set and output is not suppressed (0x84FA), flushes the buffer (0x816D) and waits for a key after 'replace paper - press any key when ready' (0x8945)
@ $7827 label=PRN_SHEETWAIT
b $783A [print] Data, inside PRN_SHEETWAIT
c $783E [print] Routine, inside PRN_SHEETWAIT
c $7844 [merge] Reads a decimal number from the text at virtual address DE (ROM 0x2D1B NUMERIC) into HL; DE after it
@ $7844 label=NUM_FROMTEXT
c $7869 [merge] Reads a decimal number from plain memory at DE (ROM 0x2D1B NUMERIC) into HL
@ $7869 label=NUM_FROMBUF
c $7880 [print] Copies name B of the print list (the B-th zero-ended line of the copy at 0x9C00, after the '$' line) to 0xA300, 0xFF-ended; HL = 0xA300
@ $7880 label=PRINTLIST_NAME
c $789B [print] ROM: prints the 0xFF-ended string at HL and a CR (RST 0x10)
@ $789B label=PRINT_NAMELINE
c $78A8 [file] DOS: Menu S: name prompt (0x7919, mode 0), DOS_OPEN for writing (0x6A83), writes the text (0x7C13), closes
@ $78A8 label=MENU_SAVE
b $78BD [file] Data, inside MENU_SAVE
c $78C1 [file] Routine, inside MENU_SAVE
b $78C4 [file] Data, inside MENU_SAVE
c $78C8 [file] Routine, inside MENU_SAVE
b $78D1 [file] Data, inside MENU_SAVE
c $78D5 [file] Routine, inside MENU_SAVE
b $78DE [file] Data, inside MENU_SAVE
c $78E2 [file] Routine, inside MENU_SAVE
b $78E5 [file] Data, inside MENU_SAVE
c $78E9 [file] Routine, inside MENU_SAVE
c $790D [file] Border 1 and A = 2 (menu again)
@ $790D label=FILE_DONE
b $7913 [file] End keys of the name prompt: 0x04 TRUE VIDEO, 0xE2 SYMBOL SHIFT A, '*' SYMBOL SHIFT B, 0x07 EDIT, 0x0D ENTER (0x7914 leaves out TRUE VIDEO)
@ $7913 label=NAME_KEYS
c $7919 [file] File name prompt: line input (0x6743) to 0x6410 with the end keys at 0x7913 (TRUE VIDEO = last name 0x6490, SYMBOL SHIFT A / B (*) = drive, EDIT = menu, ENTER); the length goes in 0x640F and 0xFF after the name
@ $7919 label=NAME_PROMPT
c $7980 [file] Routine, inside NAME_PROMPT
b $79A3 [file] Data, inside NAME_PROMPT
c $79A5 [file] DOS: Menu L, M, V and the data merge file (0x63F3 picks the prompt): name, open (0x69A0); a file with another type than 4 or none is "Wrong file type"; view goes to 0x7F12, data merge to 0x8317; load clears the text (0x7DAB) and the header lines (0x6FCB); reads (0x7A97); keeps the name in 0x6490; recomputes the counts and, for a file with no header, counts lines and words (0x6ED6)
@ $79A5 label=MENU_LOAD
b $79BA [file] Data, inside MENU_LOAD
c $79BE [file] Routine, inside MENU_LOAD
b $79C1 [file] Data, inside MENU_LOAD
c $79C5 [file] Routine, inside MENU_LOAD
b $79C8 [file] Data, inside MENU_LOAD
c $79CC [file] Routine, inside MENU_LOAD
b $7A1B [file] Data, inside MENU_LOAD
c $7A1F [file] Routine, inside MENU_LOAD
b $7A22 [file] Data, inside MENU_LOAD
c $7A26 [file] Routine, inside MENU_LOAD
b $7A29 [file] Data, inside MENU_LOAD
c $7A2D [file] Routine, inside MENU_LOAD
b $7A30 [file] Data, inside MENU_LOAD
c $7A34 [file] Routine, inside MENU_LOAD
c $7A42 [file] After a file is opened for load/merge/view/data merge/print list: type must be 4 (or the open's Z case) else 'Wrong file type'; dispatches on 0x63F3: 0xFF view (0x7F12), 1 merge (0x7A67), 2 data merge (0x8317), others load into a cleared text (0x7DAB)
@ $7A42 label=FILE_OPENED
c $7A97 [file] Reads a text file into the gap. With a Tasword header and its header/footer flag set: first two 128-character lines plus CR LF into 0xE600 and 0xE680 (merge skips them). With a header the text goes below the after-gap part at 0x63B1 + 1 - length ("File too big" if that meets 0x63AF) and the header's lines and words are added to the counts; without one it is read upward from 0x63AF and moved up with 0x6DCB
@ $7A97 label=READ_TEXT
c $7B59 [file] Byte loop of 0x7A97: 0x1A ends; CR ends a line (stored as 0x00) and the byte after it (LF) is dropped; TAB becomes spaces to the next multiple of 8; 0xF0/0xF1 set 0x64A3/0x64A4; any other byte is stored as it is; "File too big" (0x7BCD) when the text area is full
@ $7B59 label=READ_BYTES
c $7BCD [file] "File too big", "Press any key ...", close
@ $7BCD label=TOO_BIG
c $7BE4 [dos] HW: Writes the open file's PLUS3DOS header data through DOS_REF_HEAD with bank 7 paged: type A', length HL, param1 DE, param2 BC, then the extra byte A
@ $7BE4 label=SET_HEADER
c $7C13 [file] Writes the text file: header type 4, length 0x63B4 (text bytes including the line ends), param1 0x63BC (lines), param2 0x63BA (words), extra byte 1 when the header line 0xE600 or footer line 0xE680 is not blank; then those two lines as 128 characters + CR LF each; then the text before the gap (0x63F6-0x63AF) and after it (0x63B1+1 to 0x64A5), each 0x00 written as CR LF; then 0x1A
@ $7C13 label=WRITE_TEXT
c $7C92 [file] Writes the bank text from HL to DE (virtual addresses), 0x00 as CR LF
@ $7C92 label=WRITE_RANGE
c $7CBE [print] Prints the header line 0xE600 (0x7CD5), then 0x6407+1 newlines
@ $7CBE label=PRN_HEADER
c $7CCB [print] Sends 0x6408+1 newlines, then the footer line 0xE680 (0x7CD5)
@ $7CCB label=PRN_FOOTER
c $7CD5 [print] Prints a 128-byte header or footer line at HL: its length without trailing spaces (0x6716), left print margin (0x8288), each byte through 0x8100; nothing if blank
@ $7CD5 label=PRN_HFLINE
c $7CF1 [print] Prints the line at 0x63C0 (0x81AC) and moves 0x63C0 to the next line (0x73CA)
@ $7CF1 label=PRN_LINE_NEXT
c $7D00 [print] Sends CR (0x0D) and LF (0x0A), each through the control-code table (0x7809)
@ $7D00 label=PRN_CRLF
c $7D0A [print] Sets 0x63C0 to the virtual address of line 0x63BE: counts 0x00 line ends from 0x63F6, stepping over the window gap (0x73CA); NC if the text ends first
@ $7D0A label=PRN_FINDSTART
c $7D36 [print] Routine, inside PRN_FINDSTART
b $7D5D [print] Data, inside PRN_FINDSTART
c $7D62 [display] Prints a string; the CALL is followed by the PRINT AT position word and the string address
@ $7D62 label=PRSTRAT
c $7D72 [display] ROM: prints the 0xFF-terminated string at HL with 0x7D7C
@ $7D72 label=PRSTR
c $7D7C [display] ROM: prints A with RST 0x10 below 0xA0; from 0xA0 copies the 8x8 glyph at 0xD900 + (A-0x80)x8 into the ROM's character buffer (MEMBOT 0x5C84 used as the address) and advances the print position with ROM 0x0B03, 0x0A3D, 0x0ADC
@ $7D7C label=PRCHAR
c $7DAB [data] Empties the text: cursor to the left margin, 0x63F6 = 0x63AF = 0x63F8, 0x63B1 = 0x64A5, counts and line numbers 0, 0x00 before the text start and after the end, then 0x6E36
@ $7DAB label=CLEAR_TEXT
c $7DF9 [menu] Prints an option list (0x8B97, 0x9F0B, 0xA14E, 0xA32C): each entry is text, 0xFF, kind (0 none; 1 flag: address, mask, letter if clear, letter if set; 2 number: address), until 0xFE; each value in brackets
@ $7DF9 label=OPTION_LIST
c $7E40 [menu] Routine, inside OPTION_LIST
c $7E55 [menu] Routine, inside OPTION_LIST
c $7E60 [print] ROM: Y/N style option at row L: waits for one of the two letters in B/C (or ENTER keeps the value), prints it (RST 0x10) and sets or clears the bit mask A in (DE); TRUE VID, INV VID, EDIT return to the caller's caller
@ $7E60 label=PROPT_TOGGLE
c $7EB3 [menu] Waits for ENTER; EDIT returns to the caller's caller
@ $7EB3 label=WAIT_ENTER
c $7EC2 [custom] DOS: Menu C: asks for the Tasword disc, loads TC3.BIN (type 3) to 0x9800 (0x7ED0), CALL 0x9800
@ $7EC2 label=MENU_CUSTOM
c $7ED0 [custom] DOS: Opens "A:TC3.BIN" (0x8778), checks type 3, reads it to 0x9800 bank 0; "Disc in A is not a TASWORD program disc" if missing
@ $7ED0 label=LOAD_TC3
b $7ED3 [custom] Data, inside LOAD_TC3
c $7ED7 [custom] Routine, inside LOAD_TC3
c $7F12 [file] Menu V: lists the file 64 characters a line in the text window's bottom line, scrolling it up (0xA409, 0xA406); TAB to 8, characters past 64 dropped; SPACE pauses, EDIT quits
@ $7F12 label=VIEW_FILE
b $7F18 [file] Data, inside VIEW_FILE
c $7F1C [file] Routine, inside VIEW_FILE
b $7F1F [file] Data, inside VIEW_FILE
c $7F23 [file] Routine, inside VIEW_FILE
b $7F2C [file] Data, inside VIEW_FILE
c $7F30 [file] Routine, inside VIEW_FILE
b $7F5F [file] Data, inside VIEW_FILE
c $7F63 [file] Routine, inside VIEW_FILE
b $7F72 [file] Data, inside VIEW_FILE
c $7F76 [file] Routine, inside VIEW_FILE
b $7F9C [file] Data, inside VIEW_FILE
c $7FA0 [file] Routine, inside VIEW_FILE
c $7FB3 [file] Routine, inside VIEW_FILE
c $7FE7 [print] Parses a typed control sequence: comma-separated items, each a decimal 0-255, "text", ESC (27) or BS (8); at most 32 bytes; table must end below 0xEFCE; errors 1-6 from the table at 0x8D7D (too many codes, double comma, invalid symbol, improper string, numeric error, no room)
@ $7FE7 label=CTL_PARSE
c $80B1 [print] Routine, inside CTL_PARSE
c $80E3 [print] Looks up character A in the control-code table at 0xE700 (count byte, then records: character, length, bytes); carry and HL at the record when found
@ $80E3 label=CTL_LOOKUP
c $8100 [print] Prints a text character: codes below 0x1F become a space; others go to 0x8108
@ $8100 label=PRN_CHAR
c $8108 [print] Sends a character through the control-code table: a defined character sends its sequence (length 0 sends nothing); others are sent as they are (0x813F)
@ $8108 label=PRN_XLATE
c $811D [print] Sends one byte to the printer, retrying while busy: stops when printing is abandoned (bit 3 of 0x5C76); without spooling (bit 3 of 0x5C38 clear) runs the keyboard interrupt body 0x9602 itself; EDIT abandons; 0x882C
@ $811D label=PRN_OUTBYTE
c $813F [print] Puts a byte in the 500-byte output buffer 0xA1FA (count 0x8195), flushing it first when full (0x816D); nothing while merge output is suppressed (0x84FA)
@ $813F label=PRN_BUFFER
c $816D [print] Sends the output buffer 0xA1FA, 0x8195 bytes, through 0x811D; empties it
@ $816D label=PRN_FLUSH
b $8195 [print] Number of bytes in the output buffer 0xA1FA
@ $8195 label=PRN_BUFCOUNT
c $8197 [print] ROM: prints HL as a decimal number without leading spaces (0x66CD into 0x63ED, RST 0x10)
@ $8197 label=PRINT_NUM
c $81AC [print] Prints one text line from virtual address DE: an empty line only gives the line spacing; else the left print margin (0x8288), then each byte: 0x1F (page break) sets 0x63E0 and prints a space; in data merge (0x63F3 = 2) the merge character 0x640E starts a code: &"prompt" (0x8469), &number (0x84FC), && condition (0x853B), &letter field (0x844C: field lines after the first start a new printer line indented to the same column); others via 0x8100; ends with the line spacing (0x826C). With tasprint loaded (bit 0 of 0x5C38) also looks for 0xF5 in the line and sets bit 7 of 0x5C0B
@ $81AC label=PRN_LINE
c $826C [print] End of a printed line: 0x6402 (line spacing) CR LF pairs; with bit 7 of 0x5C0B toggles bit 1 of 0x5C38; flushes the output buffer
@ $826C label=PRN_LINE_END
c $8288 [print] Sends 0x63F5 spaces (left print margin); 0x828C sends L spaces
@ $8288 label=PRN_LMARGIN
c $828C [print] Routine, inside PRN_LMARGIN
c $8297 [print] Prints the page number 0x63C4 after the left print margin: middle (bit 6 of 0x5C77 clear) as '- n -' centred between the margins 0x6397 and 0x6398; sides: even pages at the left margin, odd pages ending at the right margin
@ $8297 label=PRN_PAGENUM
b $82FA [print] Data, inside PRN_PAGENUM
c $82FC [print] Sends B characters from HL, leaving out spaces
@ $82FC label=PRN_DIGITS
c $8306 [print] Sends A spaces
@ $8306 label=PRN_SPACES
c $8310 [merge] Returns the record buffer: HL = 0x9C00, DE = 0x9FE7 (its end)
@ $8310 label=MERGE_BUF
c $8317 [merge] Data merge after the merge file is opened: clears the 25 counter words at 0x9FE8, fills the six 80-byte answer slots 0xA01A-0xA1F9 with 0xFF; asks All or Selected (keys in 0x64F8, 'A'/'S'; bit 0 of 0x6403 = all)
@ $8317 label=MERGE_START
b $8331 [merge] Data, inside MERGE_START
c $8335 [merge] Routine, inside MERGE_START
b $8338 [merge] Data, inside MERGE_START
c $833C [merge] Routine, inside MERGE_START
b $833F [merge] Data, inside MERGE_START
c $8343 [merge] Routine, inside MERGE_START
b $8346 [merge] Data, inside MERGE_START
c $834A [merge] Routine, inside MERGE_START
b $834D [merge] Data, inside MERGE_START
c $8351 [merge] Routine, inside MERGE_START
c $8371 [merge] Reads one record from the merge file (0x69FA) into 0x9C00: a CR LF or '|' ends a field line (stored as 0x00), a blank line or end of file ends the record (end of file sets bit 7 of 0x6403), 0xFF after; a record over 999 bytes gives 'the data merge file is not readable'. Selected mode shows the record (up to 18 lines) and asks Print or Skip (keys 0x64DF 'S'/'P'); prints the text for it (0x7406); single-sheet wait; next record until the last; closes the file (0x6A79)
@ $8371 label=MERGE_RECORD
b $83E1 [merge] Data, inside MERGE_RECORD
c $83E5 [merge] Routine, inside MERGE_RECORD
b $83E8 [merge] Data, inside MERGE_RECORD
c $83EC [merge] Routine, inside MERGE_RECORD
b $83EF [merge] Data, inside MERGE_RECORD
c $83F3 [merge] Routine, inside MERGE_RECORD
b $843B [merge] Data, inside MERGE_RECORD
c $843F [merge] Routine, inside MERGE_RECORD
b $8442 [merge] Data, inside MERGE_RECORD
c $8446 [merge] Routine, inside MERGE_RECORD
c $844C [merge] Finds field letter A in the record: the merge character 0x640E then the letter; HL after them; carry if absent
@ $844C label=MERGE_FIELD
c $8469 [merge] &"prompt": shows the prompt text up to the closing quote, the answer given for the same prompt in the last record (one of six 80-byte slots at 0xA01A, counter 0x84F8), takes a line of up to 0x4F characters (0x6743, into 0x640F), keeps it in the slot and prints it; EDIT abandons printing
@ $8469 label=MERGE_PROMPT
b $84F8 [merge] 0x84F8 prompt number in this record; 0x84F9 &number counter number in this record; 0x84FA 1 = output suppressed by a false && condition; 0x84FB comparison of the condition ('=', '<', '>', 1 = '<>')
@ $84F8 label=MERGE_VARS
c $84FC [merge] &number: the n-th &number of the record prints its number plus a count kept at 0x9FE8+2n, which goes up by one each time (records numbered from the given value)
@ $84FC label=MERGE_NUMBER
c $853B [merge] &&: '&&' followed by a space or line end ends the condition (output on); '&&' + field letter: output off if the field is absent; with '=', '<', '>' or '<>' and a value after it, compares the field with the value, as numbers when both are numeric (0x85E6) else as text (0x8624); output on (0x84FA = 0) when true, off when false
@ $853B label=MERGE_IF
c $85B3 [merge] Reads the comparison of an && condition into 0x84FB: '=', '>', '<' or '<>' (stored as 1); carry if none
@ $85B3 label=MERGE_IF_OP
c $85D7 [merge] Routine, inside MERGE_IF_OP
c $85E0 [merge] Routine, inside MERGE_IF_OP
c $85E6 [merge] Numeric comparison of an && condition (0x7844, 0x7869) by 0x84FB; carry when false
@ $85E6 label=MERGE_IF_NUM
c $8624 [merge] Text comparison of the field at HL with the text at DE, byte by byte; B = '=', '<' or '>' as the result
@ $8624 label=MERGE_IF_STR
c $8654 [print] HW: reads the text byte at virtual address DE (pages the bank, 0x6CF7/0x6D32)
@ $8654 label=TEXT_PEEK
c $865E [file] DOS: Menu T: checks the Tasword disc (0x7ED0, which loads TC3 at 0x9800), empties the spool, 0x66A6, then writes TC1.BIN, TC2.BIN, TASTABLE.BIN and TC3.BIN from their memory (descriptors in 0x873D) and the BASIC program as RUN (length E_LINE-PROG, vars offset, autostart 11)
@ $865E label=MENU_SAVETW
b $8669 [file] Data, inside MENU_SAVETW
c $866D [file] Routine, inside MENU_SAVETW
b $8675 [file] Data, inside MENU_SAVETW
c $8679 [file] Routine, inside MENU_SAVETW
b $867C [file] Data, inside MENU_SAVETW
c $8680 [file] Routine, inside MENU_SAVETW
b $8683 [file] Data, inside MENU_SAVETW
c $8687 [file] Routine, inside MENU_SAVETW
b $869F [file] Data, inside MENU_SAVETW
c $86A3 [file] Routine, inside MENU_SAVETW
b $873D [file] File table of save Tasword: name (0xFF-ended), then type, length, load address: A:TC1.BIN 0x2C00 at 0xA400, A:TC2.BIN 0x352C at 0x62D4, A:TASTABLE.BIN 0x3000 at 0xD000, A:TC3.BIN 0x0C00 at 0x9800, A:RUN (program)
@ $873D label=TW_FILES
c $8798 [file] DOS: SYMBOL SHIFT A, B (*) or M (.) picks drive A, B or M: DOS_SET_DRIVE and 0x63F2
@ $8798 label=DRIVE_KEY
b $87B6 [file] Data, inside DRIVE_KEY
c $87B8 [file] Routine, inside DRIVE_KEY
c $87C3 [file] Routine, inside DRIVE_KEY
b $87C6 [file] Data, inside DRIVE_KEY
c $87CA [file] Routine, inside DRIVE_KEY
c $87CB [file] DOS: Menu E: name prompt (mode 2), DOS_DELETE (0x6A97)
@ $87CB label=MENU_ERASE
b $87E4 [file] Data, inside MENU_ERASE
c $87E8 [file] Routine, inside MENU_ERASE
b $87EB [file] Data, inside MENU_ERASE
c $87EF [file] Routine, inside MENU_ERASE
b $87F2 [file] Data, inside MENU_ERASE
c $87F6 [file] Routine, inside MENU_ERASE
b $8805 [file] Data, inside MENU_ERASE
c $8809 [file] Routine, inside MENU_ERASE
c $882C [print] HW: sends byte A: with spooling on (bit 3 of 0x5C38) puts it in the spool ring in bank 7 at 0x9795 (port 0x7FFD), NC when the ring is full; with tasprint loaded (bit 0 of 0x5C38) pages bank 6 and calls 0xC000 with the byte in E; else 0x8890
@ $882C label=PRN_SEND
c $8890 [print] HW: printer output of byte A, NC when busy. Parallel: up to 10 polls of BUSY (bit 0 of port 0x0FFD), data to 0x0FFD, strobe pulse on bit 4 of port 0x1FFD (set then clear, other bits from BANK678 0x5B67). Serial (bit 2 of 0x5C76): AY register 14 via 0xFFFD/0xBFFD, waits for CTS (bit 6 clear), then a start bit, 8 data bits and 0x64D4 stop bits on bit 3, each bit timed by a delay loop of 0x64D2-2
@ $8890 label=PRN_PORT
b $890B [print] Data, inside PRN_PORT
t $8945 [print] 'replace paper - press any key when ready'
@ $8945 label=MSG_PAPER
b $8B97 [print] Print option list for 0x7DF9: each entry is a prompt (0xFF-ended), then 0 (no value), 2 + variable address (number), or 1 + variable address + bit mask + the two letters for clear/set; 0xFE ends it
@ $8B97 label=PROPTS_LIST
c $9602 [key] HW: IM 2 interrupt handler (reached through JP 0x9602 at 0x9797). Re-entry guard 0x9792 bit 0. Saves all registers, FRAMES 0x5C78 +1; scans the keyboard with the +3 ROM 3 routine 0x386E (KEYBOARD 0x02BF, then the disc motor time-out) either through RST 0x28 when ROM 0/1 is paged or with a CALL; on ROM 2 (DOS) paged it skips the scan. A new key goes into the queue 0x979A (EXTEND 0x0E toggles MODE bit 0, GRAPH 0x0F toggles MODE bit 1, CAPS LOCK 0x06 or 0x1A toggles FLAGS2 bit 3, all three still queued); the oldest queued key is put back into LAST_K. SYMBOL SHIFT with BREAK empties the print spool. Then sends up to 5 spooled bytes from bank 7 (0x9793 read, 0x9795 write, ring 0xC000-0xDAFF) to the printer through 0x8890, stopping when it is busy
@ $9602 label=IM2INT
c $9717 [print] HW: background print spooler, in the interrupt: up to 5 bytes per interrupt from the ring in bank 7 0xC000-0xDAFF (read 0x9793, write 0x9795, port 0x7FFD) to 0x8890; stops for this interrupt when the printer is busy
@ $9717 label=SPOOLER
b $976C [print] Data, inside SPOOLER
b $9792 [key] Bit 0: the interrupt handler is running
b $9793 [print] Print spool read pointer in bank 7 (0xC000-0xDAFF)
@ $9793 label=SPOOLRD
b $9795 [print] Print spool write pointer in bank 7
@ $9795 label=SPOOLWR
c $9797 [key] JP 0x9602: every IM 2 vector (0x9797) lands here
@ $9797 label=IM2VEC
b $979A [key] Key queue (up to 32 codes, 0x979A-0x97B9); 0x97BA holds the next free address
@ $979A label=KEYQ
t $97C0 [display] Status line text, 64 characters, copied from 0xCCF0 by 0xB36A: line at 0x97C5, column at 0x97CC, R/J at 0x97D5, W/W at 0x97DD, Insert at 0x97E8, Pg/Bk at 0x97F2
@ $97C0 label=STATUSBUF
b $9800 [display] Edit window: 24 rows of 128 bytes (0x9800 + row x 128). Text rows start at WINTOP 0x64C1; row 22 (0xA300) is the ruler, row 23 (0xA380) the status line. Help rows hold 64 characters in the first half of the row. The same memory is the 512-byte file buffer 0x9800-0x99FF while a file is read or written, and TC3 (customise) is loaded over it
@ $9800 label=WINDOW
c $980F [custom] Customise L: the page layout list (0x9F0B): 0x6406, 0x6407, 0x63F4, 0x6408, 0x6409
@ $980F label=CUST_LAYOUT
b $981D [custom] Data, inside CUST_LAYOUT
c $9821 [custom] Routine, inside CUST_LAYOUT
c $9844 [print] Customise L: page layout numbers: 0x6406 top page no. to header, 0x6407 header to text, 0x63F4 text lines on page, 0x6408 text to footer, 0x6409 footer to bottom page no. (each via 0x9C33)
@ $9844 label=CUST_LAYOUT_2
c $986E [custom] Customise I: printer initialisation sequence, kept as translation 0xFE (0x9B66)
@ $986E label=CUST_INIT
b $9879 [custom] Data, inside CUST_INIT
c $987D [custom] Routine, inside CUST_INIT
c $9887 [custom] Customise T: character translations: a character, or SYMBOL SHIFT Q / W / E for line feed (0x0A), carriage return (0x0D), form feed (0x0C), then its code sequence (0x9B66)
@ $9887 label=CUST_TRANS
b $9892 [custom] Data, inside CUST_TRANS
c $9896 [custom] Routine, inside CUST_TRANS
b $989E [custom] Data, inside CUST_TRANS
c $98A2 [custom] Routine, inside CUST_TRANS
b $98A5 [custom] Data, inside CUST_TRANS
c $98A9 [custom] Routine, inside CUST_TRANS
b $98AC [custom] Data, inside CUST_TRANS
c $98B0 [custom] Routine, inside CUST_TRANS
b $98F9 [custom] Data, inside CUST_TRANS
c $98FE [custom] Customise P: the change program list (0xA14E) and the values' checks (0x9953)
@ $98FE label=CUST_PROGRAM
c $9953 [custom] Routine, inside CUST_PROGRAM
c $9A71 [custom] Customise C: serial or parallel (0x5C76 bit 2), stop bits 0x64D4 and the baud rate 0x64D1/0x64D2 for serial
@ $9A71 label=CUST_PRINTER
b $9A85 [custom] Data, inside CUST_PRINTER
c $9A89 [custom] Routine, inside CUST_PRINTER
b $9AA7 [custom] Data, inside CUST_PRINTER
c $9AAB [custom] Routine, inside CUST_PRINTER
b $9AC5 [custom] Data, inside CUST_PRINTER
c $9AC9 [custom] Routine, inside CUST_PRINTER
b $9B0D [custom] Data, inside CUST_PRINTER
b $9B0E [custom] Baud rate constants for 50, 75, 300, 600, 1200, 2400, 4800, 9600
@ $9B0E label=BAUD_TABLE
c $9B1E [custom] Routine, inside BAUD_TABLE
c $9B38 [print] Customise C: parallel or serial (bit 2 of 0x5C76, keys 'P'/'S' at 0x64D7); stop bits 0x64D4 when serial
@ $9B38 label=CUST_PRINTER_2
c $9B56 [print] Routine, inside CUST_PRINTER_2
c $9B66 [custom] Enters the code sequence for translation character A (0x9DB7 parses numbers, commas and quoted text) and stores it in the translation table at 0xE700 (count byte, then character, length, codes)
@ $9B66 label=EDIT_SEQ
b $9B88 [custom] Data, inside EDIT_SEQ
c $9B8C [custom] Routine, inside EDIT_SEQ
b $9B95 [custom] Data, inside EDIT_SEQ
c $9B99 [custom] Routine, inside EDIT_SEQ
b $9BCF [custom] Data, inside EDIT_SEQ
c $9BD3 [custom] Routine, inside EDIT_SEQ
c $9C33 [custom] Asks for one number of an option list (0x6325) into (DE); INV VIDEO, TRUE VIDEO and EDIT leave the list
@ $9C33 label=CUST_NUMBER
c $9C54 [custom] ROM: Draws the customise menu (boxes with the ROM's DRAW) and returns the option key
@ $9C54 label=CUST_MENU
b $9CA7 [custom] Data, inside CUST_MENU
c $9CAB [custom] Routine, inside CUST_MENU
b $9CC7 [custom] Data, inside CUST_MENU
c $9CCB [custom] Routine, inside CUST_MENU
b $9CEC [custom] Data, inside CUST_MENU
c $9CF0 [custom] Routine, inside CUST_MENU
c $9D38 [custom] Routine, inside CUST_MENU
b $9D3B [custom] Data, inside CUST_MENU
c $9D3F [custom] Routine, inside CUST_MENU
c $9D40 [custom] Routine, inside CUST_MENU
b $9D43 [custom] Data, inside CUST_MENU
c $9D47 [custom] Routine, inside CUST_MENU
b $9D4A [custom] Data, inside CUST_MENU
c $9D4E [custom] Routine, inside CUST_MENU
c $9D4F [custom] Routine, inside CUST_MENU
b $9D52 [custom] Data, inside CUST_MENU
c $9D56 [custom] Routine, inside CUST_MENU
b $9D59 [custom] Data, inside CUST_MENU
c $9D5D [custom] Routine, inside CUST_MENU
c $9D5E [custom] Routine, inside CUST_MENU
b $9D61 [custom] Data, inside CUST_MENU
c $9D65 [custom] Routine, inside CUST_MENU
c $9D66 [custom] Routine, inside CUST_MENU
b $9D69 [custom] Data, inside CUST_MENU
c $9D6D [custom] Routine, inside CUST_MENU
c $9D6E [custom] Routine, inside CUST_MENU
c $9DA0 [custom] Routine, inside CUST_MENU
b $9DA3 [custom] Data, inside CUST_MENU
c $9DA7 [custom] Routine, inside CUST_MENU
c $9DA8 [custom] Routine, inside CUST_MENU
c $9DB7 [custom] Parses a typed code sequence into bytes: numbers, quoted text, commas; errors "Too many codes entered (Max=32)", "Double comma detected", "Invalid symbol", "Improper string expression", "Error in numeric value"
@ $9DB7 label=PARSE_SEQ
c $9E26 [custom] Routine, inside PARSE_SEQ
b $9E36 [custom] Customise key table: key, routine (L 0x980F, I 0x986E, T 0x9887, P 0x98FE, C 0x9A71)
@ $9E36 label=CUST_KEYS
c $A400 [edit] TC1 entry: start-up of the editor (0xA466)
@ $A400 label=TC1_START
c $A403 [edit] TC1 entry: back to the text from the main menu (0xA45A)
@ $A403 label=TC1_RETURN
c $A406 [edit] Routine, inside TC1_RETURN
c $A409 [edit] Routine, inside TC1_RETURN
c $A40C [display] ROM: address of the 8x8 glyph for the cursor character 0x638F: ROM 3 font 0x3C00 + code x 8 below 0x80, 0xD500 + code x 8 from 0x80 (the TASTABLE glyphs 0xD900-0xDCFF)
@ $A40C label=GLYPH8
c $A423 [display] Screen address (in DE) of the cursor cell: row 0x6389 + 0x64C3, column 0x6388 less the pan; halved in 64-column mode
@ $A423 label=CURADDR
c $A42B [display] Routine, inside CURADDR
c $A45A [edit] Back from the main menu: status template, help area, fill the window, main loop
@ $A45A label=EDRETURN
c $A466 [edit] Editor start: 0xB2DD (load tasprint.bin and TC4.BIN, set up), IM 2, help area when 0x64C3 is set, fill the window, main loop 0xC851
@ $A466 label=EDSTART
c $A479 [help] EXT 3: with help unlocked (bit 0 of 0x5C76), copies the six help rows shown into the first six window rows, so they can be edited
@ $A479 label=HELPGET
c $A48E [help] HL = 0xDD00 + HELPOFS x 64, the first help row shown
@ $A48E label=HELPADDR
c $A49E [help] EXT 4: with help unlocked and the help area on, copies the first six window rows back into the help text
@ $A49E label=HELPPUT
c $A4BF [display] Clears MODE bit 0 (extend mode off), then as EXTFLASH
@ $A4BF label=EXTOFF
c $A4C3 [display] HW: EXTEND key: sets bit 7 (FLASH) of the 32 attributes of screen row 23 (0x5AE0-0x5AFF) while MODE bit 0 (extend mode) is set, else clears it: the status line flashes in extend mode
@ $A4C3 label=EXTFLASH
c $A4DE [display] Routine, inside EXTFLASH
c $A4E4 [display] Draws the whole screen in 32-column mode: help rows in 64-column form (0xA84F), the text rows and the ruler from the window with 0xA568 (columns PAN32 to PAN32+31), the status row in 64-column form
@ $A4E4 label=DRAW32
c $A568 [display] HW: draws window characters at HL to the screen at DE, 8x8 each: ROM 3 font 0x3C00 for 0x20-0x7F, 0xD800 + code x 8 for 0x00-0x1F, 0xD500 + code x 8 for 0x80-0xFF. Self-modified: screen third (0xA58A), stop column (0xA5AD), stop address (0xA5B4)
@ $A568 label=ROW32
c $A5BE [display] New PAN32 so that the cursor column is in view: unchanged when it is, else the cursor column, or cursor column - 31
@ $A5BE label=PANFIT32
c $A5D2 [display] EXT SYM C: toggles bit 3 of 0x5C0C (set: 64-column display, clear: 32-column), REPPER 2
@ $A5D2 label=WINSIZE
c $A5DF [buffer] PUSHROW for the first text row (WINTOP)
@ $A5DF label=PUSHTOP
c $A5E2 [buffer] Moves the window row at HL into the before-gap text: adds its words to WORDS, copies its LINELEN bytes to GAPLO, writes 0x00, GAPLO +1 past it, TOPLINE +1
@ $A5E2 label=PUSHROW
c $A610 [buffer] PULLROW for the last window row, 21 (0xA280)
@ $A610 label=PULLBOTTOM
c $A613 [buffer] Fills the window row at HL with spaces and, when LINESBELOW is not 0, moves the next after-gap line (up to 128 characters) into it; GAPHI moves past it, LINESBELOW -1, its words come off WORDS
@ $A613 label=PULLROW
c $A66F [buffer] PUSHROWDN for the last window row (0xA280)
@ $A66F label=PUSHBOTTOM
c $A672 [buffer] Moves the window row at HL into the after-gap text below GAPHI (GAPHI moves down past it, 0x00 after it); a byte 0xF0 sets bit 2 of 0x5C38; LINESBELOW +1; a blank row with no text below is dropped
@ $A672 label=PUSHROWDN
c $A6C4 [buffer] PULLROWUP for the first text row (WINTOP)
@ $A6C4 label=PULLTOP
c $A6C7 [buffer] TOPLINE -1, fills the window row at HL with spaces and moves the last before-gap line into it (GAPLO moves back past it); its words come off WORDS
@ $A6C7 label=PULLROWUP
c $A70D [buffer] ROM: counts the words in the 128-byte line at HL, into BC (same rule as 0x6F3A, ROM 0x2D1B NUMERIC)
@ $A70D label=LINEWORDS
c $A753 [buffer] Fills the window from the bank text, with the gap at the cursor line: blanks the window (0xACA3), pulls after-gap lines into the cursor row and the rows below (0xA613), then before-gap lines into the rows above, bottom up (0xA6C7). The cursor row is first limited to TOPLINE near the text start
@ $A753 label=FILLWIN
c $A7A4 [buffer] Pushes every window row back into the bank text: the cursor row and those below into the after-gap text from the bottom up (0xA672), the rows above into the before-gap text (0xA5E2). The gap then sits at the cursor line. Used before the main menu, the help page, find and block work
@ $A7A4 label=FLUSHWIN
c $A7D7 [buffer] Routine, inside FLUSHWIN
c $A7DF [display] HW: copies 8 bytes from HL to the screen cell at DE (one byte per pixel line)
c $A7E8 [display] HW: copies the 8 bytes of the screen cell at DE to HL
c $A7F1 [display] New PAN64 so that the cursor column is in view: unchanged when it is, else the cursor column, or cursor column - 63
@ $A7F1 label=PANFIT64
c $A805 [display] Builds the status line and ruler (0xA9F2), then draws the whole screen in the current mode
@ $A805 label=REDRAW
c $A808 [display] Routine, inside REDRAW
c $A84F [display] HW: draws pairs of window characters as one screen byte each, with the 4x8 font at 0xD000 (code x 8; each glyph byte holds its 4 dots in the low half): first character's byte shifted left 4 plus the second's. Self-modified: screen third (0xA872), stop column (0xA8C5)
@ $A84F label=ROW64
c $A8F5 [display] HW: with the page-break display on, draws a dotted pixel line (0xAA) under every window row whose document line is a multiple of PAGELEN 0x63F4
@ $A8F5 label=PGBRKDRAW
c $A934 [display] EXT SYM B: toggles the page-break display (0x63AE bit 0)
@ $A934 label=PGBRKTOG
c $A93C [display] Routine, inside PGBRKTOG
c $A946 [help] TRUE VIDEO: help area six rows back (HELPOFS -6)
@ $A946 label=HELPBACK
c $A955 [help] INV VIDEO: help area six rows on, up to row 30
@ $A955 label=HELPFWD
c $A965 [help] Copies six help rows of 64 characters from 0xA48E to the first window rows
@ $A965 label=HELPFILL
c $A96D [help] Copies A rows of 64 bytes from HL to DE, stepping DE by 128 (window rows)
@ $A96D label=COPYROWS
c $A97B [help] Help area off: WINTOP 0x9800, HELPROWS 0, WINROWS 22, and seven more text rows pulled in below
@ $A97B label=HELPOFF
c $A99C [help] Help area on: the bottom seven text rows go back to the after-gap text (when the text fits), WINTOP 0x9B80, HELPROWS 7, WINROWS 15, help rows and the bar row 0xCDD5 copied in
@ $A99C label=HELPON
c $A9D3 [help] Routine, inside HELPON
c $A9E3 [help] Routine, inside HELPON
c $A9F2 [display] Builds the status line at 0x97C0 (line number, column, R/J from 0x5C0C bit 4, W/W from 0x5C0B bit 2, Insert from 0x5C0C bit 5 or "aut" from 0x6583 bit 0, Pg/Bk from 0x63AE) and the ruler in row 22 (0xA300): 0x5F outside the margins, 0x02 at the margins and tab stops, 0x01 between; a prompt from 0x63B3, "GRAPH" when MODE bit 1 is set. Copies the status line into row 23 at the current pan; with CAPS LOCK on, letters are made capitals (0xBC00)
@ $A9F2 label=STATUSLINE
c $AB60 [edit] SS+D (0xCD): cursor right to the next tab stop (0xAB73) or the right margin; at the line end runs end of text 0xACB8
@ $AB60 label=K_TAB
c $AB73 [edit] Carry when the cursor column is not a tab stop in 0x6399 (Z at the left margin or a stop)
@ $AB73 label=TAB_AT
c $AB89 [edit] EXT + (EXT SS+K, 0xAA): puts the cursor column into the first free (0xFF) slot of the tab table 0x6399
@ $AB89 label=K_TABSET
c $AB9F [edit] EXT - (EXT SS+J, 0xAE): frees the tab slot holding the cursor column
@ $AB9F label=K_TABCLR
c $ABB5 [edit] EXT ^ (EXT SS+H, 0xD8): clears every tab stop (all slots 0xFF)
@ $ABB5 label=K_TABNONE
c $ABC1 [edit] EXT = (EXT SS+L, 0xAB): copies the default tabs 0x64A7 (20 bytes) to 0x6399
@ $ABC1 label=K_TABRESET
c $ABCD [edit] EXT T (0xA5): cursor left to the start of the previous word (0xA93C steps left inside the margins)
@ $ABCD label=K_WORDL
c $ABEF [format] EXT ) (EXT SS+9, 0xCF): right margin = cursor column + 1, if right of the left margin; recomputes the width 0x64C6
@ $ABEF label=K_RMARGIN
c $AC02 [format] EXT ( (EXT SS+8, 0xA9): left margin = cursor column, if left of the right margin
@ $AC02 label=K_LMARGIN
c $AC13 [format] 0x64C6 = right margin - left margin
@ $AC13 label=SET_WIDTH
b $AC1F [format] Data, inside SET_WIDTH
c $AC32 [edit] Moves the cursor up to the first line of its paragraph (paragraphs are separated by blank lines, 0xC7A8)
@ $AC32 label=PARA_START
c $AC49 [edit] Routine, inside PARA_START
c $AC4C [edit] EXT left (EXT CS+5, 0x1D): cursor to the left margin
@ $AC4C label=K_LINESTART
c $AC53 [edit] Carry when the cursor column is at or right of the right margin; else A = column - left margin
@ $AC53 label=IN_MARGINS
c $AC56 [edit] Routine, inside IN_MARGINS
c $AC64 [edit] EXT 5 (0x15): inserts a line at the cursor and copies the footer line 0xE680 into it
@ $AC64 label=K_GETFOOT
c $AC69 [edit] EXT 6 (0x16): inserts a line at the cursor and copies the header line 0xE600 into it
@ $AC69 label=K_GETHEAD
c $AC87 [edit] EXT 8 (0x02): copies the cursor line (128 bytes) to the footer line 0xE680 and deletes it from the text
@ $AC87 label=K_PUTFOOT
c $AC8C [edit] EXT 7 (0x17): copies the cursor line to the header line 0xE600 and deletes it from the text
@ $AC8C label=K_PUTHEAD
c $ACA3 [buffer] Fills the WINROWS text rows from WINTOP with spaces
@ $ACA3 label=BLANKWIN
c $ACB8 [edit] EXT down (EXT CS+6, 0x1E): moves all text after the gap to before it (block move 0x6316), rebuilds the window so its last row is the last line, cursor to the end of the last text line
@ $ACB8 label=K_TEXTEND
c $AD3D [edit] Routine, inside K_TEXTEND
c $AD40 [edit] EXT X (0xB9): "CLEAR TEXT FILE / Are you sure?" prompt (0xCD6A-0xCDB2); Y clears the text (0x6331 = 0x7DAB) and the window
@ $AD40 label=K_CLEAR
b $AD49 [edit] Data, inside K_CLEAR
c $AD4D [edit] Routine, inside K_CLEAR
b $AD50 [edit] Data, inside K_CLEAR
c $AD54 [edit] Routine, inside K_CLEAR
b $AD57 [edit] Data, inside K_CLEAR
c $AD5B [edit] Routine, inside K_CLEAR
b $AD5E [edit] Data, inside K_CLEAR
c $AD62 [edit] Routine, inside K_CLEAR
c $AD76 [edit] Copies BC bytes from HL to the window at 0x9800+DE (used to put banner messages in row 23)
@ $AD76 label=WIN_PUT
c $AD80 [format] EXT SS+W (0xB6): toggles bit 2 of 0x5C0B (set = word wrap off)
@ $AD80 label=K_WRAP
c $AD88 [edit] EXT G (0xBD): window moves up one window height (flush 0xA7A4, rebuild 0xA753); TOP OF FILE at line 0
@ $AD88 label=K_FASTUP
c $ADAE [edit] EXT F (0xBC): window moves down one window height
@ $ADAE label=K_FASTDN
c $ADCA [edit] Sets bit 7 of 0x5C0B: the main loop redraws the status line
@ $ADCA label=REDRAW_ALL
c $ADCF [edit] Waits for a key (0x634F) upper-cased (0xBC00) until it is B or C, EDIT (0x07) or ENTER (carry)
@ $ADCF label=ASK_KEY
c $ADE4 [edit] Prompts for a string with the line editor 0x62E3 (0x6743), showing the current value; returns its length in B
@ $ADE4 label=ASK_TEXT
c $ADFF [find] EXT R (0xBA): FIND / FIND AND REPLACE: asks the search string (0x64FD, up to the line width or 63), Ignore case? Y/N, word or part W/P, the replacement (0x653D, ENTER = find only), Selective or All S/A, then runs 0xAF05
@ $ADFF label=K_FIND
b $AE16 [find] Data, inside K_FIND
c $AE1A [find] Routine, inside K_FIND
b $AE1D [find] Data, inside K_FIND
c $AE21 [find] Routine, inside K_FIND
b $AE47 [find] Data, inside K_FIND
c $AE4B [find] Routine, inside K_FIND
b $AE68 [find] Data, inside K_FIND
c $AE6C [find] Routine, inside K_FIND
b $AE93 [find] Data, inside K_FIND
c $AE97 [find] Routine, inside K_FIND
b $AEB9 [find] Data, inside K_FIND
c $AEBD [find] Routine, inside K_FIND
b $AF02 [find] Data, inside K_FIND
c $AF05 [find] Flushes the window, finds the next match (0xAF91) and shows its line at window row (0x64C0)-7; for replace: All replaces without asking, Selective asks REPLACE? (Y/N) EDIT to quit (0x63B3=2); Y replaces (0xB17B), N finds on; at the end reformats the last changed paragraph (0xB12C)
@ $AF05 label=FIND_RUN
c $AF79 [find] EXT N (0xA6): finds the next match of the last search string from the cursor (0xAF91)
@ $AF79 label=K_FINDNEXT
c $AF91 [find] Search loop over the text after the gap, line by line: scans for the first character, compares the rest (case: a text letter may be the pattern + 0x20 when bit 0 of 0x5C0C is set), only matches that fit between the margins, word mode needs space/0/punctuation (0xB7B1) either side; on a hit moves the gap to the match line (0x6316) and sets the cursor column; carry = not found
@ $AF91 label=FIND_NEXT
c $B12C [find] After replacing: moves the gap back to the saved paragraph start (0x657F/0x6581, block move 0x6319) and rejustifies the paragraph (0xC428)
@ $B12C label=FIND_REFORM
c $B17B [find] Replaces the match: checks room (FILE FULL at 0xB2D7), splits the line at the match into the text before it, the replacement on a line of its own (after left-margin spaces) and the rest, carrying trailing punctuation; flags the paragraph for reformatting (bit 1 of 0x5C0C)
@ $B17B label=FIND_REPL
c $B2DD [find] Routine, inside FIND_REPL
c $B36A [find] Routine, inside FIND_REPL
c $B37C [edit] EXT W (0xB3): when TC4 is loaded (bit 6 of 0x5C38), goes to the start of the word at the cursor and calls Tas-Spell's TC4 at 0xF000 with HL = the word; shows WORD FOUND (0xCCBE) or WORD NOT FOUND (0xCCD7)
@ $B37C label=K_CHKWORD
c $B39D [edit] EXT P (0xAD): "Type in page number" (0xCFB4); line = (page-1) * (0x63F4) + 1, then as goto line
@ $B39D label=K_GOTOPAGE
b $B3AA [edit] Data, inside K_GOTOPAGE
c $B3AE [edit] Routine, inside K_GOTOPAGE
c $B3CD [edit] EXT L (0xC0): "Type in line number" (0xCF9D); lines 1-8 go to the top of the text; else flushes the window and copies the text between the gap halves byte by byte, counting 0x00 line ends, until the line is the first after the gap; window rebuilt with it in the middle row; NO LINE FOUND (0xCBF5) past the end
@ $B3CD label=K_GOTOLINE
b $B3DA [edit] Data, inside K_GOTOLINE
c $B3DE [edit] Routine, inside K_GOTOLINE
c $B42C [edit] HW: goto line backwards: copies bytes from the before-gap half to the after-gap half, switching banks itself with OUT (0x7FFD) for source and destination on every byte
@ $B42C label=GOTO_BACK
c $B4F1 [edit] HW: goto line forwards: the same copy from after the gap to before it, OUT (0x7FFD) per byte
@ $B4F1 label=GOTO_FWD
c $B58C [edit] EXT SS+M (0xDD): the character at the cursor to lower case (A-Z only), cursor right
@ $B58C label=K_LOWER
c $B59B [edit] EXT SS+N (0xDE): the character at the cursor to upper case (0xBC00), cursor right
@ $B59B label=K_UPPER
c $B5AB [format] EXT SS+O (0xDF): toggles auto insert (bit 0 of 0x6583) and turns insert (bit 5 of 0x5C0C) off
@ $B5AB label=K_AUTOINS
c $B5B9 [edit] Reads the character at the right margin - 1 of the cursor line (Z = space)
@ $B5B9 label=LAST_CHAR
c $B5CC [edit] A printable key: without auto insert, overtypes (0xB733); with auto insert, inserts the character at the cursor, shifting the line right, and carries an overflowing word into the following lines (0xC53C, 0xC428)
@ $B5CC label=TYPE_CHAR
c $B71E [edit] Column of the 0xFF sentinel in the cursor line (carry if found); used by the auto insert path
@ $B71E label=FIND_FF
c $B733 [edit] Writes the character at the cursor (clearing a block marker it overwrites, 0xC39F), handles a pending wrap (0xB7C6), redraws the line, cursor right; at the right margin runs the word wrap 0xB75E; at column 128 moves to the next line
@ $B733 label=OVERTYPE
c $B758 [edit] Cursor to the left margin of the next line (0xCB7D)
@ $B758 label=NEXT_LINE
c $B75E [format] Cursor reached the right margin: if word wrap is on (bit 2 of 0x5C0B clear) sets the wrap pending bit 3 of 0x5C0B, cursor shape 0x8F, state 0x6392 from the last character (space 0, punctuation 3, other 1); moves to the next line; in insert mode (bit 5 of 0x5C0C) inserts a new line there first
@ $B75E label=WRAP_ARM
c $B795 [edit] ENTER (0x0D): auto insert: new line inserted below; insert mode: inserts a line; else cursor to the left margin of the next line
@ $B795 label=K_ENTER
c $B7B1 [format] Z if A is one of : - ; ? . , ! (word-wrap and find word boundaries)
@ $B7B1 label=IS_PUNCT
c $B7C6 [format] The key after a pending wrap: a space ends it (state 3 allows one more space); any other character pulls the partial word from the end of the previous line down to the cursor line (0xC100) when state is 1, right-justifies the previous line (0xBFF8), then types the character
@ $B7C6 label=WRAP_DO
c $B811 [format] Ends a pending wrap: cursor shape back to (0x63FC), clears bit 3 of 0x5C0B
@ $B811 label=WRAP_END
c $B81C [edit] NC if the gap (0x63B1-0x63AF) can take the whole window back: at least 0xB17 bytes, or the sum of the window lines' lengths + 1 each
@ $B81C label=ROOM
c $B862 [edit] Runs ROOM and shows FILE FULL (0xCC02) when there is not; every editing command calls it first
@ $B862 label=NEED_ROOM
c $B86B [edit] Routine, inside NEED_ROOM
c $B8BD [edit] Routine, inside NEED_ROOM
c $B914 [edit] Routine, inside NEED_ROOM
c $B978 [edit] Routine, inside NEED_ROOM
c $B9D5 [edit] Routine, inside NEED_ROOM
c $BA11 [edit] Routine, inside NEED_ROOM
c $BA20 [edit] Routine, inside NEED_ROOM
c $BA2F [edit] Routine, inside NEED_ROOM
c $BA67 [edit] Routine, inside NEED_ROOM
c $BA76 [edit] Routine, inside NEED_ROOM
c $BA85 [edit] Routine, inside NEED_ROOM
c $BA91 [edit] Routine, inside NEED_ROOM
c $BA9E [edit] Routine, inside NEED_ROOM
c $BAB9 [edit] Routine, inside NEED_ROOM
c $BAD4 [edit] Routine, inside NEED_ROOM
c $BB23 [edit] Routine, inside NEED_ROOM
c $BB7D [edit] Routine, inside NEED_ROOM
c $BC00 [edit] ROM: makes A a capital when ROM 0x2C94 ALPHA says it is a letter
@ $BC00 label=UPCASE
c $BC07 [edit] EXT Q (0xB2): cursor up to the first line of its page ((line) mod (0x63F4))
@ $BC07 label=K_PAGESTART
c $BC20 [edit] EXT E (0xB4): DELETE PARAGRAPH: CONFIRM? (Y/N) (0x63B3=3); Y deletes the lines from the paragraph start to the blank line after it, that blank line too
@ $BC20 label=K_DELPARA
c $BC64 [edit] EXT A (0xE3): cursor down to the first line of the next page
@ $BC64 label=K_NEXTPAGE
c $BC76 [edit] A = cursor document line mod page length (0x63F4); cursor to the left margin
@ $BC76 label=PAGE_POS
c $BC90 [block] EXT V (0xE1): inserts a line below the cursor holding the block end marker 0xF1 in column 0 (one only, 0x64A4)
@ $BC90 label=K_MARKEND
c $BCA0 [block] EXT B (0xC4): inserts a line at the cursor holding the block start marker 0xF0 in column 0 (one only, 0x64A3)
@ $BCA0 label=K_MARKSTART
c $BCC5 [block] Finds both markers in the text after the gap (bit 2 of 0x5C38 set) or before it; bank addresses to 0x63E5/0x63E7; carry if either is missing
@ $BCC5 label=BLK_FIND
c $BD05 [edit] Searches BC bytes of bank text from HL for byte A across 16K bank boundaries (CPIR per bank)
@ $BD05 label=BANK_CPIR
c $BD42 [block] EXT S (0xE5): asks a filename (0xCF63) and saves the lines between the markers as a type-4 text file: header with its line and word counts (0x633D), text (0x633A), 0x1A, close
@ $BD42 label=K_SAVEBLK
b $BD5D [block] Data, inside K_SAVEBLK
c $BD61 [block] Routine, inside K_SAVEBLK
c $BDC3 [block] EXT D (0xE4): DELETE BLOCK - CONFIRM? (Y/N) (0x63B3=4); Y removes the block and its markers (0xBDFE)
@ $BDC3 label=K_DELBLK
c $BDFE [block] Removes the marked lines from the gap buffer (block move over them) and clears both marker flags; adjusts word and line counts
@ $BDFE label=BLK_REMOVE
c $BE5C [block] Counts lines (DE) and words (BC) between the markers (0x6313 = 0x6F3A)
@ $BE5C label=BLK_COUNT
c $BE7D [block] EXT O (0xBE): copy the block above the cursor line and keep the markers on the original
@ $BE7D label=K_COPYKEEP
c $BE81 [block] EXT C (0xE0): copy the block above the cursor line; the original's marker lines are removed
@ $BE81 label=K_COPY
c $BE85 [block] EXT M (0xA7): move the block to above the cursor line: copies it into the text after the gap (0x6319), then removes the original (0xBDF8)
@ $BE85 label=K_MOVE
c $BF45 [block] HW: move with too little free room: blocks up to 0x1800 bytes go through the screen bitmap 0x4000-0x57FF (attributes 0x5800-0x5AFF set to 0 first), are removed, then copied back after the gap; bigger, or a copy, shows BLOCK TOO BIG (0xCBFA)
@ $BF45 label=BLK_VIASCREEN
c $BFB9 [block] Routine, inside BLK_VIASCREEN
c $BFD5 [edit] EXT Z (0xB8): if 0x640F is 0xFF, inserts a line at the cursor and copies the deleted line 0x6410 into it
@ $BFD5 label=K_UNDELETE
c $BFF8 [format] Right-justifies the line above the cursor (0xC313) when right justify is on (bit 4 of 0x5C0C clear)
@ $BFF8 label=JUSTIFY_PREV
c $C000 [format] Routine, inside JUSTIFY_PREV
c $C014 [edit] HL = window address of the cursor: (0x64C1) + row*128 + column; A = the character, Z if a space
@ $C014 label=CUR_ADDR
c $C02F [edit] Cursor to the left margin of row 0, top line 0
@ $C02F label=HOME
c $C03F [format] EXT SS+I (0xBF): toggles insert mode, bit 5 of 0x5C0C
@ $C03F label=K_INSERT
c $C047 [edit] EXT Y (0xC1): cursor right past the rest of the word and the spaces after it
@ $C047 label=K_WORDR
c $C06D [edit] Routine, inside K_WORDR
c $C078 [edit] SS+A (0xE2, tested in the main loop 0xC879): cursor off, flushes the window, recounts (0x6310) and returns to the main menu
@ $C078 label=K_MENU
c $C087 [help] EDIT: all text back into the banks, then 24 rows of 64 help characters from 0xDD00 (first page) or 0xE000 (second page) over the window, the line 0xCF4B in row 23, drawn in 64 columns; EDIT switches pages, ENTER goes back to the text
@ $C087 label=HELPPAGE
c $C100 [format] Moves the partial word at the end of the line above (back to its last space) down to the left margin of the cursor line, spaces where it was; cursor after it
@ $C100 label=WRAP_WORD
c $C13F [format] SS+E (0xC8): moves the text from the cursor to the right margin one place right when the last column is a space, a space at the cursor
@ $C13F label=K_RIGHT_TXT
c $C171 [edit] Redraws the cursor's line on screen (0xBAD4, row + help rows 0x64C3)
@ $C171 label=DRAW_CURLINE
c $C17F [format] SS+Q (0xC7): moves the text from the left margin to the cursor one place left when the left margin column is a space
@ $C17F label=K_LEFT_TXT
c $C1A5 [format] SS+W (0xC9): centres the text of the cursor line between the margins (odd spare space goes to the left), then cursor to the next line
@ $C1A5 label=K_CENTRE
c $C20E [edit] DELETE (CS+0, 0x0C): cursor left (to the previous line end at column 0), then deletes under it
@ $C20E label=K_DELLEFT
c $C216 [edit] SS+Y (0xC6): deletes the character under the cursor: the rest of the line up to the right margin (or column 127 past it) moves left, space at the end
@ $C216 label=K_DELUNDER
c $C225 [edit] Clears bit 6 of 0x5C0B (full window redraw request); CAPS LOCK (0x06) runs only this, the interrupt toggles caps
@ $C225 label=NO_FULLDRAW
c $C22A [edit] Routine, inside NO_FULLDRAW
c $C269 [format] Copies the line between the margins to 0x6587 with each run of spaces cut to one (two after a full stop when 0x64C7 = 2); unless bit 7 of 0x5C0C, leading spaces become 0xFE first so they survive; C = length, 0x6394 = spare spaces
@ $C269 label=COMPRESS
c $C2D2 [format] Compresses the cursor line (0xC269) and writes it back left-aligned
@ $C2D2 label=UNJUSTIFY
c $C2EA [format] Writes C bytes of the work line to the window line, then pads the margin width with spaces; 0xFE bytes go back to spaces (0xC308)
@ $C2EA label=PUT_LINE
c $C308 [format] Routine, inside PUT_LINE
c $C313 [format] EXT K (0xB1): right-justifies the cursor line: compresses it, then spreads the spare spaces over the word gaps, the remainder to some of the gaps (0xC330)
@ $C313 label=K_REJLINE
c $C330 [format] Justify core: counts word gaps, gives each gap (spare / gaps) extra spaces and the remainder to a run of gaps from the middle out; 0xFE are written as spaces
@ $C330 label=SPREAD
c $C39F [block] If A is 0xF0 or 0xF1, clears the marker flag 0x64A3 or 0x64A4
@ $C39F label=MARK_GONE
c $C3B0 [edit] EXT DELETE (EXT CS+0, 0x18): keeps the line in 0x6410 (0x640F=0xFF) for undelete, deletes it from the window (0xC3E9), redraws the rows below
@ $C3B0 label=K_DELLINE
c $C3D0 [edit] Redraws the window rows from the cursor row to the bottom
@ $C3D0 label=DRAW_BELOW
c $C3E9 [edit] Deletes the cursor's window row: rows below move up (LDIR to 0xA280) and the next line after the gap is pulled into the bottom row (0xA610)
@ $C3E9 label=DEL_WINLINE
c $C416 [format] EXT J (0xB0): rejustifies the paragraph from the cursor line (0xC428)
@ $C416 label=K_REJPARA
c $C423 [edit] Sets bit 6 of 0x5C0B: the main loop redraws the whole window
@ $C423 label=FULLDRAW
c $C428 [format] Reflows a paragraph down to its blank line: each line is compressed, words from the start of the next line are pulled up while they fit the width, emptied lines are deleted, then the line is justified (0xC781) or left as is; the last line is not justified (0xC79B)
@ $C428 label=REJUST_PARA
c $C4C5 [edit] Makes a blank row at the cursor: checks room (FILE FULL), pushes the bottom row out after the gap (0xA66F), moves the rows down (LDDR)
@ $C4C5 label=INS_WINLINE
c $C510 [edit] SS+I (0xAC): inserts a blank line at the cursor
@ $C510 label=K_INSLINE
c $C51A [edit] Inserts a blank line at the cursor (0xC4C5) and puts the cursor at the left margin
@ $C51A label=INS_BLANK
c $C532 [edit] SS+U (0xC5): splits the line at the cursor (0xC53C)
@ $C532 label=K_SPLIT
c $C53C [edit] Inserts a line below and moves the text from the cursor to the right margin onto it at the left margin (leading spaces dropped)
@ $C53C label=SPLIT
c $C583 [edit] EXT up (EXT CS+7, 0x1F): moves all text before the gap to after it (0x6319), gap to the text start, cursor home, window rebuilt
@ $C583 label=K_TEXTSTART
c $C5D2 [edit] EXT right (EXT CS+8, 0x00): cursor to the column after the last character of the line, within the margins
@ $C5D2 label=K_LINEEND
c $C5F7 [format] EXT H (0xBB): hard rejustify: reflows the paragraph into the current margins whatever the margins of its lines were (margins set to 0-128 while lines are joined, the saved margins 0x63CF/0x63D0 applied to each output line)
@ $C5F7 label=K_HARDREJ
c $C73A [format] Routine, inside K_HARDREJ
c $C781 [format] Writes the work line back justified (0xC330) when right justify is on (bit 4 of 0x5C0C clear) and spare spaces remain, else left-aligned (0xC79B)
@ $C781 label=JUST_OUT
c $C79B [format] Routine, inside JUST_OUT
c $C7A8 [edit] Z when the cursor line is spaces between the margins
@ $C7A8 label=LINE_BLANK
c $C7C6 [display] Cursor blink: every time 0x63D1 runs out, saves the cell (0xA7E8) and draws the cursor glyph (8x8 in 32-column mode; in 64-column mode the 4-dot glyph from 0xD000 put into the left or right half of the cell), or puts the cell back
@ $C7C6 label=BLINKCUR
c $C7D9 [display] Routine, inside BLINKCUR
c $C7E6 [display] Routine, inside BLINKCUR
c $C851 [edit] Editor main loop: blink the cursor until a key comes (0x6352); SYM A (0xE2) goes to the main menu; otherwise the key goes to 0xC8FB, then the row or the whole screen is redrawn
@ $C851 label=MAINLOOP
c $C8DC [edit] Routine, inside MAINLOOP
c $C8F2 [format] EXT U (0xC2): unjustifies the cursor line (0xC2D2), cursor to its end
@ $C8F2 label=K_UNJUST
c $C8FB [edit] Key dispatcher: second character set mode (bit 4 of 0x5C0B) goes to 0xCA6D; EXT CS+3 (0x1B) types byte 0x1F, EXT CS+4 (0x1C) types 0xF5; 0x20-0x9F type (in GRAPH mode, MODE bit 1, the byte 0x80-0x9F is typed and GRAPH ends); GRAPH (0x0F) toggles the help page of printer codes; other keys looked up in the table 0xC967 (3 bytes each: key, address; 0xFF ends) and jumped to; any key but SS+S ends a pending wrap (0xB811)
@ $C8FB label=KEY_DISPATCH
c $C95B [edit] Cursor right inside the margins, to the next line at the right margin
@ $C95B label=CUR_RIGHT_WRAP
b $C967 [edit] Editor key table: key code, routine address; ends 0xFF at 0xCA47
@ $C967 label=KEY_TABLE
c $CA49 [help] EXT 1: help area on or off
@ $CA49 label=HELPTOG
c $CA57 [edit] SS+S (0xC3): second character set: the next key 0x20-0x6D types byte key+0x80 (0xA0-0xED); help area shows its table (0x63AD=0x1E)
@ $CA57 label=K_CHARSET2
c $CA6D [edit] Second character set key: types A+0x80, ENTER cancels; mode ends
@ $CA6D label=CHARSET2_KEY
c $CA97 [edit] GRAPH (0x0F): shows the printer control help page (0x63AD=0x18) while GRAPH mode is on, the previous help page (0x63CE) after
@ $CA97 label=K_GRAPH
c $CAAF [format] EXT _ (EXT SS+0, 0xD0): margins back to the customised defaults 0x6404/0x6405
@ $CAAF label=K_CLRMARGINS
c $CABB [edit] Moves window rows 1-21 up one row (LDIR)
@ $CABB label=WIN_UP
c $CACE [edit] Moves window rows 0-20 down one row (LDDR)
@ $CACE label=WIN_DOWN
c $CAE3 [edit] SS+G (0xCB): scroll up one line (0xCAEA)
@ $CAE3 label=K_SCROLLUP
c $CAEA [edit] TOP OF FILE at line 0; else pushes the bottom row after the gap (0xA66F), moves rows down, pulls the line before the gap into row 0 (0xA6C4), scrolls the screen (0xBA91); cursor stays on its text line
@ $CAEA label=SCROLL_UP
c $CB22 [edit] SS+F (0xCC): scroll down one line (0xCB29)
@ $CB22 label=K_SCROLLDN
c $CB29 [edit] Pushes row 0 before the gap (0xA5DF), moves rows up, pulls the next line after the gap into the bottom row (0xA610), scrolls the screen (0xBA85)
@ $CB29 label=SCROLL_DN
c $CB4D [edit] Carry when the gap is smaller than a window line's length + 2 (FILE FULL)
@ $CB4D label=GAP_FREE
c $CB59 [edit] Routine, inside GAP_FREE
c $CB63 [buffer] Carry set when BC bytes do not fit in the gap (GAPHI - GAPLO)
@ $CB63 label=GAPFITS
c $CB6F [edit] Cursor right (CS+8, 0x09) up to column 127, then to the left margin of the next line
@ $CB6F label=K_RIGHT
c $CB88 [edit] Cursor down (CS+6, 0x0A); scrolls at the bottom row, or 4 rows before it unless bit 5 of 0x5C0B (screen-edge scroll setting)
@ $CB88 label=K_DOWN
c $CBB3 [edit] Cursor left (CS+5, 0x08); at column 0 to the right margin of the line above
@ $CBB3 label=K_LEFT
c $CBCC [edit] Cursor up (CS+7, 0x0B); scrolls at row 0, or 4 rows before it unless bit 5 of 0x5C0B
@ $CBCC label=K_UP
c $CBF5 [edit] NO LINE FOUND banner (0xCCA5)
@ $CBF5 label=ERR_NOLINE
c $CBFA [block] BLOCK TOO BIG banner (0xCC8C)
@ $CBFA label=ERR_BLKBIG
c $CC02 [edit] FILE FULL banner (0xCC5A)
@ $CC02 label=ERR_FULL
c $CC07 [edit] TOP OF FILE banner (0xCC73)
@ $CC07 label=ERR_TOP
c $CC0A [edit] Shows a 25-byte banner in window row 23 (0xA300) at the current pan offset, redraws, clears the key queue (0x6382), sets bit 7 of 0x5C38 to restore the status line on the next key; carry
@ $CC0A label=ERR_SHOW
b $CC5A [edit] Banner messages, 25 bytes each, in the inverse 4-pixel glyphs: code = letter - 'A' + 6, 0x8F = blank: FILE FULL 0xCC5A, TOP OF FILE 0xCC73, BLOCK TOO BIG 0xCC8C, NO LINE FOUND 0xCCA5, WORD FOUND 0xCCBE, WORD NOT FOUND 0xCCD7
@ $CC5A label=BANNERS
t $CCF0 [display] Status line template (64 characters), copied to 0x97C0
@ $CCF0 label=STATUSTPL
t $CD30 [display] "on ", "off", "aut": the status line values
t $CDD5 [help] The bar row under the help area (64 characters)
@ $CDD5 label=HELPBAR
t $CE15 [find] Find prompts: FIND / FIND AND REPLACE, Type word to be replaced/found:, Ignore case? (, ) Y/N, Find word or part word (, ) W/P, With (just ENTER for find only):, Selective or All? (, ) S/A, REPLACE? (Y/N) EDIT to quit; 0xFF-terminated
@ $CE15 label=FIND_TEXT
t $CF4B [help] Line shown in row 23 of the full help page
b $D000 [display] 4x8 font for the 64-column display, 8 bytes per code 0x00-0xFF, the 4 dots in the low half of each byte
@ $D000 label=FONT4
b $D800 [display] 8x8 glyphs for codes 0x00-0x1F in 32-column mode (0x01 and 0x02 are the ruler marks)
@ $D800 label=CTRLGLYPHS
b $D900 [display] 8x8 glyphs for codes 0x80-0xFF (32-column display, menus, the cursor)
@ $D900 label=GLYPHS8
t $DD00 [help] Help text: 36 rows of 64 characters (0xDD00-0xE5FF); the help area shows six rows from HELPOFS, the full help page 24 rows from 0xDD00 or 0xE000. 0xEC and 0xED are the SYMBOL SHIFT and EXTEND key glyphs, 0xE8-0xEB the arrow keys
@ $DD00 label=HELPTEXT
t $E600 [edit] Header line, 128 characters
@ $E600 label=HEADERLINE
t $E680 [edit] Footer line, 128 characters
@ $E680 label=FOOTERLINE
b $E700 [print] Control-code table: count, then records (character, length, bytes). Defaults: 0xFE (initialisation) empty; 0x60 -> '#'; GRAPH codes 0x80-0x8F to Epson sequences: 0x8E/0x81 SO/DC4 enlarged, 0x8D/0x82 SI/DC2 condensed, 0x8C/0x83 ESC - 1/0 underline, 0x8B/0x84 ESC 4/5 italics, 0x8A/0x85 ESC E/F emphasised, 0x89/0x86 ESC G/H double strike, 0x88/0x87 ESC M/P elite, 0x8F/0x80 ESC p 1/0 proportional. CR, LF and FF are sent through it too
@ $E700 label=CTL_TABLE
