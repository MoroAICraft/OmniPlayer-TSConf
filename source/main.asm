    include "reserve18.inc"
    org #8000
; TS-Conf, handler owns no guest OS state. Entry is identical for SPG and Hobeta.
entry:
    di
    ld sp,#7fff
    xor a
    ld bc,#2aaf
    out (c),a
    ld b,#10
    ld a,#23
    out (c),a
    ld b,#21
    ld a,#0e
    out (c),a

    xor a
    ld bc,#15af
    out (c),a
    ld b,#06
    out (c),a
    ld b,#20
    ld a,6
    out (c),a
    ; WC is still executing from its private high banks during SPG load.
    ; Descriptors end at #E5. Only after the jump to #8000 may we move
    ; the last 18 blocks out of the input buffer. DI, no stack access.
    jp cd8_cold
relocate5:
    ld a,#d4
.again:
    ld bc,#11af
    out (c),a
    add a,#14
    ld b,#13
    out (c),a
    ld hl,#4000
    ld de,#c000
    ld bc,#4000
    ldir
    sub #13
    cp #e6
    jr c,.again
after_relocate5:
    ; The second staging area is borrowed before the initial directory scan.
    ; No low or WC high banks in the SPG file. Once running, reserve 08..1B.
    ld a,#98
cd8_move:
.copy6:
    ld bc,#11af
    out (c),a
    sub #90
    ld b,#13
    out (c),a
    ld hl,#4000
    ld de,#c000
    ld bc,#4000
    ldir
    add a,#91
cd8_end_copy:
    cp #ac
    jr c,cd8_move.copy6
    ld bc,#11af
    ld a,#20
    out (c),a
    ld b,#13
    inc a
    out (c),a
    ld a,(font_id)
    call font_install
    ; Clear display and scratch (excluding stack).
    ld hl,#4000
    ld de,#4001
    ld bc,#39ff ; clear work RAM through #79ff, no stack or vector access
    xor a
    ld (hl),a
    ldir
    ld bc,#15af
    ld a,#14
    out (c),a
    ld hl,palette
    ld de,#4000
    ld bc,32
    ldir
    xor a
    ld bc,#15af
    out (c),a
    ld b,#07
    out (c),a
    ld b,#0f
    out (c),a
    ld b,5
.offset:
    out (c),a
    djnz .offset
    inc b
    ld a,#20
    out (c),a
    dec b
    ld a,#c3
    out (c),a
    ; IM2 frame only. Decoders with private IRQs install their own vectors.
    ld hl,#7c00
    ld de,#7c01
    ld bc,256
    ld (hl),#7d
    ldir
    ld a,#c9
    ld (#7d7d),a
    ld a,#7c
    ld i,a
    im 2
    xor a
    ld bc,#22af
    out (c),a
    inc b
    out (c),a
    inc b
    out (c),a
    ld b,#2a
    inc a
    out (c),a
    ld a,(cd8_solo)
    or a
    jp nz,cd8_start
    jp go
wait_frame:
    ei
    halt
    di
    ret

palette:
    dw #0000,#3006,#0cc7,#2004,#3a53,#4a95,#0ad6,#6318
    dw #016b,#1f18,#6318,#6302,#61a6,#4400,#1f18,#6318
    include "faces6.inc"
    include "sd.inc"
    include "index.inc"
    include "keys.inc"
    include "dnresident.inc"
    include "ui.inc"
    include "view.inc"
    include "errors.inc"
    include "music.inc"
    include "steps4a.inc"
;; The font bank is switched into window 0 for one bounded LDIR,
;; with SP in #20, code in #02 and IRQs disabled. Window 3 stays put.
strip_show:
    ld a,1
    ld (strip_used),a
    jr strip_copy
strip_restore:
    ld a,(strip_used)
    or a
    ret z
    xor a
    ld (strip_used),a
    ld hl,face_extra
    ld bc,62*8
strip_copy:
    push bc
    ld bc,#10af
    ld a,#21
    out (c),a
    pop bc
    ld de,194*8
    ldir
    ld bc,#10af
    ld a,#23
    out (c),a
    ret
strip_used: db 0
; TS-08. No IDE read before the TS status register says Standard IDE.
cd8_solo: db 0
cd8_io: db 0
cd8_check:
    ld bc,#00af
    in a,(c)
    and 7
    ret
cd8_start:
    ld sp,#7fff
    ld a,7
    ld bc,#13af
    out (c),a
    jp #e800
cd8_open:
    call cd8_check
    jp nz,panel_idle
    jp cd_entry18
    ; Retain low-byte table placement of 221 (incl. unused high bits in R6).
    ; Pin the tested TS-06 player and its tables, including high bytes.
    assert play_loop == #a4d0
    assert $ <= #ab4e
    ds #ab4e-$,0
    module core
    include "ptsplay.asm"
    endmodule
    assert (core.VT_ & 255) == #8d
    ; Same #21 page. Its first 2048 bytes end immediately before the backup.
    assert #c000+info_backup18 == #c800

stage_text7a: ds 24
face_extra: incbin "ui_font.bin",194*8
find_map: incbin "findmap.bin"
    assert $-find_map == 160*2

; HL = top cell in row 32, DE = text, C = colour. Each pair of tiles
; represents one ordinary glyph starting at scanline 1 of the top cell.
find_print:
    ld a,(de)
    or a
    ret z
    call find_put
    inc de
    jr find_print
find_put:
    push de
    push bc
    ex de,hl
    ld l,a
    ld h,0
    add hl,hl
    ld bc,find_map-2*32
    add hl,bc
    pop bc
    ld a,(hl)
    ld (de),a
    inc hl
    inc d
    ld a,(hl)
    ld (de),a
    ex de,hl
    set 7,l
    ld (hl),c
    dec h
    ld (hl),c
    res 7,l
    inc l
    pop de
    ret
; A is a non-ASCII display code. Codes 128..191 can share
; shapes with ASCII. Keep the actual names and their collation intact.
display_alias:
    cp 192
    ret nc
    push hl
    push de
    ld l,a
    ld h,0
    ld de,display_caps-128
    add hl,de
    ld a,(hl)
    pop de
    pop hl
    ret
display_caps: incbin "aliases.bin"
    assert $-display_caps == 64
; SPG maps the second static block directly to page 23.
; The standalone TS BIOS loads a contiguous stream from 8000.
    include "bridge4.inc"
stop_fx5a:
    ; A renderer (YM effects, AY guest) can sample Stop without readkey.
    ; Consume its Stop until key release, as for loading cancellation.
    ; Otherwise Esc is parsed again as Back/leave playlist in read_loop.
    ld a,'X'
    ld (lastkey),a
    jp stop_music
cd8_hint:
    call cd8_check
    ld hl,#624f
    ld de,cd8_name
    ld c,4
    jp nz,print
    ld c,#90
    ld a,'C'
    call put
    inc de
    ld c,7
    jp print
cd8_name: db "C-CD Play",0
need8mod: db "Need OPL4, NeoGS or GS 12/16 MHz.",0
noreply11: db "GS transfer failed.",0
lowmem11: db "Not enough GS RAM for this MOD.",0
stage_delay17:
    ld a,(fmt4)
    ; Standalone TFE (33) and MTC (34) need immediate feedback.
    ; 33,34 map to FE,FF. All other formats keep the 12-frame delay.
    sub 35
    cp #fe
    sbc a,a
    and 12
    ld (stage_delay7a),a
    ret nz
    jp stage_draw17
; Only held bits remain masked. Each bit rearms on its first release.
matrix_filter18n:
    in a,(#fe)
    ld b,a
    cpl
    and 0
matrix_block18n equ $-1
    ld (matrix_block18n),a
    or b
    ret
eof_code:
    assert $ <= #be00
    ds #be00-$,0
    ; Cold loader only. The reserved high workspace is disposable after entry.
    include "cdcold.inc"
    include "bridge8c.inc"
    assert $ <= #c000
    ds #c000-$,0
    disp 0
    db "OMNI03"
    ds 26
    include "catalog4.inc"
    include "find.inc"
help_body equ #fda4
    include "panels.inc"
    include "options.inc"
    include "store.inc"
    include "devices.inc"
    include "files.inc"
    include "write.inc"
    include "strip5a.inc"
    include "bank6.inc"
extra_end:
    assert $ <= #3e00
    ent

    ds #4000-extra_end,0
    org 0
    include "runtime.inc"
    assert $ <= #4000
    ds #4000-$,0

    IFDEF SEVEN
    org #a500
    include "gssize.inc"
    assert mode10 == #3a00
    include "host11.inc"
    include "pan12e.inc"
    assert $ <= #c000
    ENDIF
    IFDEF PLUS
    org 0
    ds #100,0
    include "extra8c.inc"
    assert $ <= #1300
    ds #1300-$,0
    include "gzip18d.inc"
    assert $ <= #1400
    ds #1400-$,0
    disp #d400
    include "locate9.inc"
    ent
    include "aylinks12g.inc"
    include "octinfo18a.inc"
    assert $ <= #2100
    ds #2100-$,0
    disp #a100
    ; Runtime bank is built separately in SEVEN.
mode10 equ #3a00
    include "scan10.inc"
    ent
    assert $ <= #2700
    ds #2700-$,0
    incbin "gsneo.bin"
    assert $ <= #3700
    ds #3700-$,0
    disp #7900
    include "wave12a.inc"
    ent
aux_end:
    assert $ <= #4000
    ds #4000-$,0
    ENDIF
