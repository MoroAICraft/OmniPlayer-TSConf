; Called only between keyboard iterations. No font slots change during music.
; The lower part of page 21 always contains the active typeface.
face equ #c000
font_install:
    di
    add a,a
    add a,a
    add a,a
    add a,a
    ld h,a
    ld l,0
    ld bc,#10af
    ld a,#1a
    out (c),a
    ld b,#13
    ld a,font_page18
    out (c),a
    ld de,#c000
    ld bc,font_bytes18
    ldir
    ; A standalone CD has no browser strips or sound-engine banks.
    ld a,(cd8_solo)
    or a
    jr z,.normal
    ld a,#23
    ld bc,#10af
    out (c),a
    ret
.normal:
    push hl
    ld de,find_map
    ld bc,320
    ldir
    ; Counter slots and aliases identical in the three faces.
    ld de,160
    add hl,de
    push hl
    ld bc,#13af
    ld a,#0f
    out (c),a
    ld de,#c000+busy_labels
    ld bc,48
    ldir
    pop hl
    push hl
    ld bc,#13af
    ld a,#bc
    out (c),a
    ld de,#c000+busy_labels
    ld bc,48
    ldir
    pop hl
    ld bc,#13af
    ld a,#1b
    out (c),a
    ld de,#c000+busy_labels
    ld bc,48
    ldir
    ld de,stage_text7a
    ld bc,24
    ldir
    ld de,strip_words
    ld bc,256
    ldir
    pop hl
    ld de,-496
    add hl,de
    ld de,face_extra
    ld bc,496
    ldir
    ld bc,#13af
    ld a,font_page18
    out (c),a
    ld b,#10
    ld a,#23
    out (c),a
    xor a
    ld (strip_used),a
    ret
strip_words: ds 256
; Browser-only, built from scratch on each strip_name. All 32 path
; titles are below the scratch space. Page #20 IM2 starts at #7C00.
strip_upper equ #7800
strip_lower equ strip_upper+194
    assert titles+32*32 <= strip_upper && strip_lower+256 <= #7a00
    include "sizes7a.inc"
    include "stage7a.inc"
strip_line: ds 86*2

font_caption: db "Font",0
font_tip: db "Preview the font in all windows. Save to keep it.",0
; A reserved hole, not part of the strings. Keep following symbols stable.
layer18: db 0
; Sample the arrow row only on the return to the browser. The #ef row
; is used here for Down/Up/Next. A new PS/2 make always takes priority.
matrix_arm18n:
    ld a,#ef
    in a,(#fe)
    cpl
    ld (matrix_block18n),a
    ret
resident_spare18:
    assert $ <= #84f3
    ds #84f3-$,0
op_original: db "Original",0
op_tech: db "Technical",0
op_soft: db "Soft ",0

