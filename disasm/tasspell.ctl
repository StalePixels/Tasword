@ $9C00 start
@ $9C00 org
c $9C00 [spell] Entry, JP from Tasword's main menu (TC2 0x702D): JP 0x9C20
@ $9C00 label=TS_ENTRY
s $9C03 [spell] Unused
c $9C20 [spell] Start: copies the +3DOS gate 0xDDFD-0xDEBE to 0x5E88, falls through the name bytes at 0x9C2E (they run as harmless instructions), copies "USER.DCT" to 0x5F50, runs the program (0xAB16), then copies the exit stub 0x9C56 to 0x5DC0 and jumps there
@ $9C20 label=TS_START
t $9C2E [spell] Default user dictionary name, 0xFF-terminated; executed as instructions on the way to 0x9C37 (LD D,L ... RST 0x38)
@ $9C2E label=TS_USERDCT
c $9C37 [spell] Copies the name to 0x5F50
c $9C56 [spell] Exit stub, run at 0x5DC0 (relative jumps only, but JP NC,0x9C58 and the name addresses still point into TASSPELL): reloads A:TC1.BIN to 0xA400, A:TASTABLE.BIN to 0xD000, A:TC4.BIN to 0xF000 (TC2 0x636A open, 0x637F read, 0x636D close), copies the user dictionary name 0x5F50 to 0xFFF0 in TC4, returns A=2 to Tasword; when TC1 will not open, 0xB178 asks for the Tasword disc
@ $9C56 label=TS_EXITSTUB
t $9CAB [spell] File names "A:TC1.BIN", "A:TASTABLE.BIN", "A:TC4.BIN", 0xFF-terminated
c $9CCE [spell] Check text (menu T): walks Tasword's text from 0x63F6 (or after the gap at 0x63B1 when 0x63F6 = 0x63AF), takes each word (0xA139), looks it up in the main dictionary (0xA403), the session list (0xA802) and the open user dictionary (0xAACF), and lists each unknown word with its line and column, on screen a page at a time ("More Y/N ?") or on the printer; asks "Output to the printer" and "Single letter trapping" first
@ $9CCE label=TS_CHECKTEXT
b $A06D [spell] Data, inside TS_CHECKTEXT
c $A139 [spell] Next word from Tasword's text at virtual address ARG into the buffer ARG2: reads bytes through 0xA3EE, skips the gap 0x63AF-0x63B1, counts lines (byte 0 ends a line: 0xF414) and columns (0xF416), stops at 22 characters, returns the next address or 0xFFFF at the end of the text
@ $A139 label=TS_NEXTWORD
c $A390 [spell] 1 when the character is A-Z, a-z or an apostrophe
@ $A390 label=TS_ISWORDCH
c $A3EE [spell] Byte of Tasword's text at virtual address ARG: TC2 0x630A pages the bank (0x6CF7) and gives the 0xC000 address, then TC2 0x630D
@ $A3EE label=TS_TEXTBYTE
c $A403 [spell] Looks a word up in DICTION.ARY: single letters (A and I pass, others fail when single letter trapping is on); index entry 0xF41C + 108*first + 4*second (letters as 0-25; 'AA' is offset 0; an entry of -1 moves on to the next pair); seeks there (0xDDC0), decodes words (0xBAC9) and narrows by strncmp on 2, 3, ... letters, then strcmp; returns 1 when found
@ $A403 label=TS_LOOKUP
b $A561 [spell] Data, inside TS_LOOKUP
c $A565 [spell] Routine, inside TS_LOOKUP
b $A572 [spell] Data, inside TS_LOOKUP
c $A576 [spell] Routine, inside TS_LOOKUP
b $A5E0 [spell] Data, inside TS_LOOKUP
c $A5E4 [spell] Routine, inside TS_LOOKUP
b $A608 [spell] Data, inside TS_LOOKUP
c $A60C [spell] Routine, inside TS_LOOKUP
b $A70D [spell] Data, inside TS_LOOKUP
c $A711 [spell] Routine, inside TS_LOOKUP
b $A741 [spell] Data, inside TS_LOOKUP
c $A745 [spell] Routine, inside TS_LOOKUP
b $A756 [spell] Data, inside TS_LOOKUP
c $A75A [spell] Routine, inside TS_LOOKUP
b $A767 [spell] Data, inside TS_LOOKUP
c $A76B [spell] Routine, inside TS_LOOKUP
b $A800 [spell] Data, inside TS_LOOKUP
c $A802 [spell] After a dictionary hit: finds the word in the common-word cache at 0xEA2C and relinks it at the front of the list (link words), or takes over the last slot
@ $A802 label=TS_CACHEPUT
c $A920 [spell] 1 when the word is one of the 31 slots of the common-word cache (0xEA2E + 24*n, strcmp); checked before the dictionary
@ $A920 label=TS_CACHEHIT
c $A982 [spell] Prints an unknown word with its position to the printer (through 0xAA2F)
c $AA2F [spell] Printer output: calls Tasword's printer vector TC2 0x62DA
c $AAA8 [spell] Routine, inside $AA2F
c $AABE [spell] Routine, inside $AA2F
c $AACA [spell] Routine, inside $AA2F
c $AACF [spell] Looks a word up in the open user dictionary (file 5): rewinds to the saved position (0xBD78), reads 0-terminated words (0xBC19) and compares (strcmp 0xE400)
@ $AACF label=TS_USERLOOKUP
c $AB16 [spell] Main: asks for the dictionary disc, opens diction.inx and reads its 2916 bytes to 0xF41C (over TC4), closes it, opens diction.ary (handle in 0xECEC, kept open), then the menu loop: 0xADC5 draws it, a key goes through the switch at 0xAC20 (T, C, A, W, V, U), EDIT leaves
@ $AB16 label=TS_MAIN
c $ABF9 [spell] Routine, inside TS_MAIN
c $ABFF [spell] Routine, inside TS_MAIN
c $AC05 [spell] Routine, inside TS_MAIN
c $AC0B [spell] Routine, inside TS_MAIN
c $AC11 [spell] Routine, inside TS_MAIN
c $AC17 [spell] Routine, inside TS_MAIN
c $AC1D [spell] Routine, inside TS_MAIN
w $AC23 [spell] Switch table for the main menu: count, then (key, address) pairs, then the default
c $AC3F [spell] Main menu: closes the dictionary and returns
t $AC6A [spell] Messages of the start-up: dictionary disc, file names diction.inx and diction.ary, not-found prompts, Tasword disc prompt
c $AD93 [spell] Clears the screen (ROM 0x0DAF)
@ $AD93 label=TS_CLS
c $AD9D [spell] Prints a string at a screen position (0xDEEC, 0xE342)
@ $AD9D label=TS_PRINTAT
c $ADC5 [spell] Draws the Tas-Spell menu
@ $ADC5 label=TS_MENU
t $AE5F [spell] Menu text
c $AF34 [spell] Reads a typed word into a buffer (up to ARG2 characters), upper case; returns its length, or a code for EDIT
@ $AF34 label=TS_INPUT
c $B178 [spell] Asks for a Tasword disc in drive A ("The disc is not a TASWORD disc" at 0xB1B8)
b $B1B8 [spell] Data, inside $B178
c $B20A [spell] Closes the user dictionary (file 5, DOS_CLOSE)
@ $B20A label=TS_UCLOSE
b $B20F [spell] Data, inside TS_UCLOSE
c $B211 [spell] Routine, inside TS_UCLOSE
c $B21E [spell] Routine, inside TS_UCLOSE
b $B265 [spell] Data, inside TS_UCLOSE
c $B269 [spell] Routine, inside TS_UCLOSE
c $B3AA [spell] Routine, inside TS_UCLOSE
b $B3E9 [spell] Data, inside TS_UCLOSE
c $B3ED [spell] Routine, inside TS_UCLOSE
c $B421 [spell] Routine, inside TS_UCLOSE
b $B491 [spell] Data, inside TS_UCLOSE
t $B499 [spell] DICTION.ARY's ending and fragment strings (the same as TC4 0xF574)
@ $B499 label=TS_STRINGS
c $B664 [spell] View dictionary (menu V): finds the typed start word (0xA403) and lists the dictionary from there, page by page
@ $B664 label=TS_VIEW
b $B824 [spell] Data, inside TS_VIEW
c $B95C [spell] Routine, inside TS_VIEW
b $BA5A [spell] Data, inside TS_VIEW
c $BAA1 [spell] Routine, inside TS_VIEW
c $BAC9 [spell] Decodes the next DICTION.ARY record into the buffer ARG (front compression and fragments, as TC4 0xF746); returns the first letter, 0x1A at the end of the file
@ $BAC9 label=TS_DECODE
c $BC19 [spell] Reads one 0-terminated word from the user dictionary (file 5, DOS_BYTE_READ)
@ $BC19 label=TS_UREAD
c $BC89 [spell] Routine, inside TS_UREAD
c $BCA9 [spell] Routine, inside TS_UREAD
c $BCD5 [spell] Routine, inside TS_UREAD
w $BCF4 [spell] Switch table: count, (value, address) pairs, default
c $BD0C [spell] Code after the switch table
c $BD24 [spell] Routine, inside $BD0C
c $BD2E [spell] Opens the user dictionary named at 0x5F50 as file 5 (DOS_OPEN, C=3, D=0, E=1); 1 when it opened
@ $BD2E label=TS_UOPEN
b $BD3C [spell] Data, inside TS_UOPEN
c $BD3E [spell] Routine, inside TS_UOPEN
c $BD4B [spell] Writes a 0-terminated word to file 5 (DOS_BYTE_WRITE), terminator included
@ $BD4B label=TS_UWRITE
b $BD5C [spell] Data, inside TS_UWRITE
c $BD5E [spell] Routine, inside TS_UWRITE
c $BD66 [spell] Saves file 5's position (DOS_GET_POSITION) at 0x5F7D
@ $BD66 label=TS_UMARK
b $BD6B [spell] Data, inside TS_UMARK
c $BD6D [spell] Routine, inside TS_UMARK
c $BD78 [spell] Sets file 5 back to the position saved at 0x5F7D (DOS_SET_POSITION)
@ $BD78 label=TS_UREWIND
b $BD87 [spell] Data, inside TS_UREWIND
c $BD89 [spell] Routine, inside TS_UREWIND
c $BD8A [spell] Routine, inside TS_UREWIND
b $BE41 [spell] Data, inside TS_UREWIND
c $BE70 [spell] User dictionary (menu U): add, view, delete, change dictionary
@ $BE70 label=TS_USERMENU
c $BFC1 [spell] Routine, inside TS_USERMENU
c $BFD8 [spell] Routine, inside TS_USERMENU
c $BFEF [spell] Routine, inside TS_USERMENU
c $BFF8 [spell] Routine, inside TS_USERMENU
c $C001 [spell] Routine, inside TS_USERMENU
w $C007 [spell] Switch table for the user dictionary menu (A, C, D, V)
c $C01B [spell] Code after the switch table
b $C02E [spell] Data, inside $C01B
c $C0E3 [spell] Routine, inside $C01B
c $C10B [spell] Change dictionary: reads a name into 0x5F50, opens it, offers to create it
@ $C10B label=TS_UCHANGE
b $C224 [spell] Data, inside TS_UCHANGE
c $C2A5 [spell] Add a word: reads up to 26 words of the user dictionary into 0xEFE7 (23 bytes each); when there are 26, "Dictionary full"; otherwise puts the new word in alphabetical place and writes the file again
@ $C2A5 label=TS_UADD
b $C697 [spell] Data, inside TS_UADD
c $C750 [spell] Clears part of a screen line before a message
@ $C750 label=TS_CLRLINE
c $C76C [spell] Check word (menu C): looks the typed word up (0xA403); when it is not there, offers suggested spellings: 0xCE4A scans the dictionary near the word and 0xCCF9 shows the best as Close, Fair or Poor Match
@ $C76C label=TS_CHECKWORD
b $C89A [spell] Data, inside TS_CHECKWORD
c $C89E [spell] Routine, inside TS_CHECKWORD
b $C8AB [spell] Data, inside TS_CHECKWORD
c $C8AF [spell] Routine, inside TS_CHECKWORD
b $CA83 [spell] Data, inside TS_CHECKWORD
c $CA87 [spell] Routine, inside TS_CHECKWORD
b $CBD2 [spell] Data, inside TS_CHECKWORD
c $CCF9 [spell] Shows the suggestions in three columns by score (switch at 0xCD40: 0 Close, 1 Fair, 2 Poor)
@ $CCF9 label=TS_SHOWMATCH
c $CD1F [spell] Routine, inside TS_SHOWMATCH
c $CD2A [spell] Routine, inside TS_SHOWMATCH
c $CD35 [spell] Routine, inside TS_SHOWMATCH
w $CD43 [spell] Switch table: count, (value, address) pairs, default
c $CD53 [spell] Code after the switch table
b $CDA8 [spell] Data, inside $CD53
c $CE4A [spell] Suggestion scan: decodes words from the seek position; stops when the first letter (mode 1) or the first two (mode 2) no longer match; scores each word as |lenA-lenB| + (lenA-common) + (lenB-common), where common is the matching run from the front plus the matching run from the back, capped; keeps the 10 lowest scores and their words
@ $CE4A label=TS_SUGGEST
c $D21C [lib] abs()
c $D24E [spell] Anagrams (menu A): sorts the typed word's letters (0xD6C5), seeks by the index (0xF41C), decodes words (0xBAC9), sorts each one's letters and compares (strcmp); lists matches
@ $D24E label=TS_ANAGRAM
b $D41D [spell] Data, inside TS_ANAGRAM
c $D421 [spell] Routine, inside TS_ANAGRAM
b $D5C3 [spell] Data, inside TS_ANAGRAM
c $D6C5 [spell] Sorts the characters of a string (Shell sort, gap halving)
@ $D6C5 label=TS_SORTCH
c $D7C0 [spell] Wild characters (menu W): lists dictionary words that match a word with ? for each unknown character
@ $D7C0 label=TS_WILD
b $D87B [spell] Data, inside TS_WILD
c $D87F [spell] Routine, inside TS_WILD
b $D8CF [spell] Data, inside TS_WILD
c $D8D3 [spell] Routine, inside TS_WILD
b $D941 [spell] Data, inside TS_WILD
c $D945 [spell] Routine, inside TS_WILD
b $D988 [spell] Data, inside TS_WILD
c $D98C [spell] Routine, inside TS_WILD
b $DAC0 [spell] Data, inside TS_WILD
c $DAC4 [spell] Routine, inside TS_WILD
b $DC31 [spell] Data, inside TS_WILD
c $DD5C [lib] fopen through TC2 0x636A
@ $DD5C label=TS_FOPEN
c $DD86 [lib] fclose (TC2 0x636D)
@ $DD86 label=TS_FCLOSE
c $DD9F [lib] Routine, inside TS_FCLOSE
b $DDA9 [lib] Data, inside TS_FCLOSE
c $DDAB [lib] Routine, inside TS_FCLOSE
c $DDC0 [lib] fseek to a long position (DOS_SET_POSITION through 0x5E88)
@ $DDC0 label=TS_FSEEK
b $DDD5 [lib] Data, inside TS_FSEEK
c $DDD7 [lib] Routine, inside TS_FSEEK
b $DDE5 [lib] Data, inside TS_FSEEK
b $DDFD [spell] +3DOS call gate, copied to 0x5E88 at start-up (a copy of Tasword's 0x6C16, relocated: the DOS address follows the CALL; pages ROM 2 and bank 7, restores, reports errors with the ROM's messages)
@ $DDFD label=TS_GATE
c $DEBF [lib] fread (DOS_READ through 0x5E88)
@ $DEBF label=TS_FREAD
b $DEDC [lib] Data, inside TS_FREAD
c $DEDE [lib] Routine, inside TS_FREAD
c $DEEC [lib] Sets the print position (row, column) in 0xDF7F-0xDF81
@ $DEEC label=TS_AT
c $DEFD [lib] Routine, inside TS_AT
b $DF7F [lib] Data, inside TS_AT
c $E2EA [lib] Routine, inside TS_AT
b $E2FD [lib] Data, inside TS_AT
c $E30C [lib] Prints a string
@ $E30C label=TS_PUTS
c $E342 [lib] Routine, inside TS_PUTS
c $E375 [lib] Routine, inside TS_PUTS
c $E3EE [lib] Routine, inside TS_PUTS
c $E400 [lib] strcmp
c $E40B [lib] strncmp
c $E438 [lib] toupper
c $E44E [lib] Routine, inside $E438
c $E464 [lib] Routine, inside $E438
c $E465 [lib] C function frame set-up (saves IX, IY; DE = locals size)
b $E486 [lib] Data, inside $E465
c $E4D5 [lib] Routine, inside $E465
b $E4E3 [lib] Data, inside $E465
c $E4EA [lib] Routine, inside $E465
c $E4F7 [lib] Routine, inside $E465
c $E51A [lib] Routine, inside $E465
c $E542 [lib] Routine, inside $E465
c $E549 [lib] Routine, inside $E465
c $E54F [lib] Routine, inside $E465
c $E556 [lib] Routine, inside $E465
c $E568 [lib] Routine, inside $E465
c $E57A [lib] Routine, inside $E465
b $E588 [lib] Data, inside $E465
c $E5D2 [lib] Routine, inside $E465
c $E5DA [lib] Routine, inside $E465
b $E5EE [lib] Data, inside $E465
c $E5F7 [lib] Routine, inside $E465
c $E608 [lib] Routine, inside $E465
b $E61D [lib] Data, inside $E465
c $E6A1 [lib] Routine, inside $E465
b $E6C4 [lib] Data, inside $E465
c $E7F7 [lib] Routine, inside $E465
c $E802 [lib] Routine, inside $E465
c $E80E [lib] Routine, inside $E465
b $E817 [lib] Data, inside $E465
c $E87F [lib] Routine, inside $E465
b $E887 [lib] Data, inside $E465
c $E89F [lib] Routine, inside $E465
c $E8B7 [lib] Routine, inside $E465
b $E8D1 [lib] Data, inside $E465
c $E8DE [lib] Routine, inside $E465
b $E8E1 [lib] Data, inside $E465
c $E8E9 [lib] Routine, inside $E465
b $E8F6 [lib] Data, inside $E465
c $E8FE [lib] == (HL = 1 when HL = DE)
c $E90D [lib] != (HL = 1 when HL <> DE)
c $E91D [lib] Routine, inside $E90D
c $E91E [lib] Routine, inside $E90D
c $E938 [lib] Routine, inside $E90D
c $E939 [lib] Routine, inside $E90D
c $E952 [lib] Routine, inside $E90D
c $E95C [lib] Routine, inside $E90D
c $E965 [lib] switch: the CALL is followed by a count, (value, address) pairs and a default address; jumps, never returns to the table
@ $E965 label=TS_SWITCH
b $E98C [lib] Data, inside TS_SWITCH
c $E9A7 [lib] Waits for a key (LAST_K, FLAGS bit 5)
c $E9BD [lib] strcpy
c $E9D9 [lib] Routine, inside $E9BD
b $EA01 [lib] Data, inside $E9BD
b $EA2C [spell] Common-word cache: head pointer, then 31 slots of 24 bytes (link word, 22-byte word); seeded with THE, AND, OF, IN, AT ...
@ $EA2C label=TS_CACHE
w $ECF6 [spell] Pointers to the 8 ending strings (index h >> 5)
@ $ECF6 label=TS_ENDTAB
w $ED06 [spell] Pointers to the 128 fragments (index c AND 127)
@ $ED06 label=TS_FRAGTAB
b $EE06 [spell] Variables of the user dictionary code
b $EE13 [lib] Character class table (bit 0: letter)
c $F000 [check] TC4 entry (CALL from Tasword TC1 0xB38E): JP 0xF8B3
@ $F000 label=TC4_ENTRY
c $F003 [check] Checks one word: opens diction.ary, gets its length (0xF890), normalises the word (0xF28A), binary search: mid = (lo+hi)/2, seek, skip to the byte after the next 0 byte (0xF213: a record that starts afresh), decode (0xF746), strcmp; when the window holds no more sync points, a linear scan (0xF3D0); then closes; when not found, the user dictionary (0xF48B); 0 = found, -1 = not found or no file
@ $F003 label=TC4_CHECK
b $F059 [check] Data, inside TC4_CHECK
c $F05D [check] Routine, inside TC4_CHECK
b $F0A8 [check] Data, inside TC4_CHECK
c $F0AC [check] Routine, inside TC4_CHECK
t $F1DE [check] "diction.ary" and the not-found message
c $F213 [check] Reads bytes from file position ARG until a 0 byte, leaving the position after it
@ $F213 label=TC4_SYNC
b $F252 [check] Data, inside TC4_SYNC
c $F256 [check] Routine, inside TC4_SYNC
c $F28A [check] Copies the word: letters and apostrophes, upper case (up to 0x800 characters)
@ $F28A label=TC4_NORM
c $F3D0 [check] Linear scan from position ARG: decodes words until one is equal (0) or greater (-1)
@ $F3D0 label=TC4_SCAN
b $F449 [check] Data, inside TC4_SCAN
c $F44A [check] Reads one 0-terminated word from the user dictionary into 0xFEB4
@ $F44A label=TC4_UREAD
c $F48B [check] Looks the word up in the user dictionary named at 0xFFF0 (0xFF-terminated; 0xFF at 0xFFF0 means none): linear, word by word
@ $F48B label=TC4_USER
t $F54D [check] "User dictionary not found!", "Hit any key"
t $F574 [check] DICTION.ARY's ending strings (S ING LY ED D Y R) and its 127 fragments
@ $F574 label=TC4_STRINGS
c $F746 [check] Decodes one DICTION.ARY record into buffer ARG, which holds the previous word: header byte h keeps h AND 31 letters of the previous word; h >> 5 > 0 appends ending (0xFD58 table); h >> 5 = 0 appends fragments (0xFD68 table, index c AND 127) until a byte with bit 7 set; returns the length, 0 at the end of the file
@ $F746 label=TC4_DECODE
c $F890 [check] File length (DOS_GET_EOF) as a long
@ $F890 label=TC4_FLEN
b $F89B [check] Data, inside TC4_FLEN
c $F89D [check] Routine, inside TC4_FLEN
c $F8B3 [check] Copies the +3DOS gate 0xF979 to 0x5DC0, runs 0xF003; carry set when the word was found
@ $F8B3 label=TC4_START
c $F8C8 [lib] fopen: copies the name to 0x61A8 with 0xFF, TC2 0x636A; returns 15 or -1
@ $F8C8 label=TC4_FOPEN
c $F8F2 [lib] fclose (TC2 0x636D)
@ $F8F2 label=TC4_FCLOSE
c $F90B [lib] fseek (DOS_SET_POSITION)
@ $F90B label=TC4_FSEEK
b $F920 [lib] Data, inside TC4_FSEEK
c $F922 [lib] Routine, inside TC4_FSEEK
c $F930 [lib] fread (DOS_READ, bank 0)
@ $F930 label=TC4_FREAD
b $F94F [lib] Data, inside TC4_FREAD
c $F951 [lib] Routine, inside TC4_FREAD
t $F961 [check] Error text
b $F979 [check] +3DOS call gate, copied to 0x5DC0 at start-up (as 0xDDFD)
@ $F979 label=TC4_GATE
c $FA3B [lib] Long arithmetic and compares (accumulators 0xFEDD, 0xFEE5)
c $FA42 [lib] Routine, inside $FA3B
c $FA48 [lib] Routine, inside $FA3B
c $FA4F [lib] Routine, inside $FA3B
c $FA61 [lib] Routine, inside $FA3B
c $FA73 [lib] Routine, inside $FA3B
b $FA81 [lib] Data, inside $FA3B
c $FACB [lib] Routine, inside $FA3B
c $FAD3 [lib] Routine, inside $FA3B
b $FAE7 [lib] Data, inside $FA3B
c $FAF0 [lib] Routine, inside $FA3B
c $FB01 [lib] Routine, inside $FA3B
b $FB16 [lib] Data, inside $FA3B
c $FB24 [lib] Routine, inside $FA3B
c $FB45 [lib] Routine, inside $FA3B
c $FB50 [lib] Routine, inside $FA3B
c $FB5C [lib] Routine, inside $FA3B
b $FB65 [lib] Data, inside $FA3B
c $FB82 [lib] == (HL = 1 when HL = DE)
c $FB91 [lib] Routine, inside $FB82
c $FBA1 [lib] Routine, inside $FB82
c $FBA2 [lib] Routine, inside $FB82
c $FBBC [lib] Routine, inside $FB82
c $FBBD [lib] Routine, inside $FB82
c $FBD6 [lib] Routine, inside $FB82
b $FBDF [lib] Data, inside $FB82
c $FC06 [lib] AND
c $FC11 [lib] >> (logical)
c $FC26 [lib] toupper
c $FC3C [lib] puts
c $FC77 [lib] Routine, inside $FC3C
c $FC89 [lib] Waits for a key
c $FCAD [lib] strcmp
b $FCB8 [lib] Data, inside $FCAD
c $FCC1 [lib] Routine, inside $FCAD
c $FCE5 [lib] Routine, inside $FCAD
c $FCE6 [lib] C function frame set-up
b $FD07 [lib] Data, inside $FCE6
w $FD58 [check] Pointers to the 8 ending strings (index h >> 5)
@ $FD58 label=TC4_ENDTAB
w $FD68 [check] Pointers to the 128 fragments (index c AND 127; 0 is empty)
@ $FD68 label=TC4_FRAGTAB
b $FE68 [check] Variables: binary search bounds 0xFE78 (lo), 0xFE7C (hi), 0xFE80 (mid), 0xFE84, 0xFE88 (file length); word 0xFE8C; decoded word 0xFEE9
t $FFF0 [check] User dictionary name, 0xFF-terminated; Tas-Spell's exit stub writes it
@ $FFF0 label=TC4_UNAME
