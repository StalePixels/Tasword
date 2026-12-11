; TWCAP.DRV: a NextZXOS printer driver (id "P") for the Tasword tests only.
; It prints nothing: every byte sent with call $fb goes into the 8K ZX RAM
; page that .install gives it, where a test's Lua reads it. Never shipped.
;
; Build (test/twcap/Makefile): z88dk-z80asm -b, the whole .DRV file in one
; source. The format is in tbblue/src/asm/dot_commands/install.asm.
;
; The page, as the driver maps it at 0xE000 (MMU7) for each call:
;   0x0000  "TWCAP", 0          the marker a test looks for
;   0x0006  word                bytes received by call $fb
;   0x0008  byte                status call period: every Nth $f7 call says
;                               busy (0: never busy)
;   0x0009  byte                status calls since the last busy answer
;   0x000A  word                $f7 calls
;   0x000C  word                busy answers
;   0x1000  the last 4096 bytes received: byte n is at 0x1000 + (n AND
;           0x0FFF). The byte is stored before the count goes up, so a test
;           that reads the count between two instructions never reads a
;           byte that is not there yet.
;
; The 512-byte driver uses relative jumps only, so it needs no relocation.
; Calls: $f7 (output status: BC = $ffff ready, $0000 busy) and $fb (output
; the character in E). Others return carry set with A = 0.

BUSY_EVERY  equ     4

            defm    "NDRV"
            defb    'P'             ; the printer class, no IM1 entry
            defb    0               ; relocations
            defb    0               ; DivMMC pages
            defb    1               ; ZX RAM pages

drv:
            ld      d,b             ; D = call id (the handle is not used)
            ld      a,b
            cp      0xFB
            jr      z,go
            cp      0xF7
            jr      z,go
            xor     a
            scf
            ret
go:
            ld      bc,0x243B
            ld      a,0x57
            out     (c),a
            inc     b
            in      a,(c)
            ld      h,a             ; H = MMU7 to put back
patch:
            ld      a,0             ; the page; .install writes it here
            out     (c),a
            ld      a,d
            cp      0xF7
            jr      z,status
            push    hl
            ld      hl,(0xE006)
            push    hl
            ld      a,h
            and     0x0F
            ld      h,a
            ld      bc,0xF000
            add     hl,bc
            ld      (hl),e
            pop     hl
            inc     hl
            ld      (0xE006),hl
            pop     hl
            ld      e,0xFF
            jr      back
status:
            push    hl
            ld      hl,(0xE00A)
            inc     hl
            ld      (0xE00A),hl
            pop     hl
            ld      e,0xFF
            ld      a,(0xE008)
            or      a
            jr      z,back
            ld      a,(0xE009)
            inc     a
            ld      (0xE009),a
            ld      d,a
            ld      a,(0xE008)
            cp      d
            jr      nz,back
            xor     a
            ld      (0xE009),a
            ld      e,a
            push    hl
            ld      hl,(0xE00C)
            inc     hl
            ld      (0xE00C),hl
            pop     hl
back:
            ld      bc,0x243B
            ld      a,0x57
            out     (c),a
            inc     b
            ld      a,h
            out     (c),a
            ld      b,e
            ld      c,e
            and     a
            ret
drv_end:
            defs    512 - (drv_end - drv)

; The one ZX RAM page: one patch, the preloaded header, the patch offset.
            defb    1
            defw    pre_end - pre
pre:
            defm    "TWCAP"
            defb    0
            defw    0
            defb    BUSY_EVERY
            defb    0
pre_end:
            defw    patch + 1 - drv
