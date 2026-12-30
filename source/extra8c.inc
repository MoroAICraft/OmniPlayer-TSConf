; #16 overlay, UI stack and #02 resident. Fixed vectors called by bridge8c.
    jp pre8
    jp describe8
    jp post8
    jp stage_pt8
; Small PT3 was already loaded and padded in #22. During this copy
; code and stack stay in the low two windows. Never reread the SD card.
stage_pt8:
    ld bc,#12af
    ld a,#e0
    out (c),a
    ld hl,#c000
    ld de,#8000
    ld bc,#4000
    ldir
    ld bc,#12af
    ld a,2
    out (c),a
    jp home8
map8:
    push bc
    ld bc,#13af
    out (c),a
    pop bc
    ret
home8:
    ld a,#21
    call map8
    xor a
    ret
pre8:
    ld a,#bc
    call map8
    xor a
    ld (#c000+pair_frames),a
    ld (#c000+pair_frames+1),a
    ld (#c000+pair_frames+2),a
    ld (#c000+pair_pt),a
    ld (alco_len+2),a
    ld hl,0
    ld (alco_len),hl
    ld a,(fmt4)
    cp 20
    jp z,alco_check
    cp 21
    jp z,pair_scan
    call headers8
    call ay_links12
    jp gzip18d
post8:
    ld hl,(alco_len)
    ld a,(alco_len+2)
    or h
    or l
    jr z,home8
    ld (ticks),hl
    ld a,(alco_len+2)
    ld (tick_hi4),a
    jp home8
alco_len: ds 3
    include "alco8c.inc"
    include "scan8c.inc"
    include "info8c.inc"
