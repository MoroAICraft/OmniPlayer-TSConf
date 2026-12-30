; Only dual AY captures made exclusively of A0 writes and one #62 per
; 50 Hz frame qualify. The 32-bit sample total must agree EXACTLY with
; 882 * count. No rewriting the SD data, compressed data or command bytes.
; e5 is restored from its immutable image every time a new song is opened.
vgm_capture12:
    ld hl,(#7650)              ; Rate == 50, all 32 bits
    ld de,50
    or a
    sbc hl,de
    ret nz
    ld hl,(#7652)
    ld a,h
    or l
    ret nz
    ld a,(#76a3)              ; AY clock bit 30
    bit 6,a
    ret z
    ld hl,(#7660)              ; data offset + #34
    ld de,#cc
    or a
    sbc hl,de
    ret nz
    ld hl,(#7662)
    ld a,h
    or l
    ret nz
    ld hl,(#7644)
    ld (vgm_rem12),hl
    ld de,(#7646)
    ld (vgm_rem12+2),de
    ld a,h
    or l
    or d
    or e
    ret z
    ld hl,(#45e5)              ; e5 uncompressed stream size
    ld de,(#45e7)
    ld a,d
    or a
    ret nz
    ld a,e
    or h
    or l
    ret z
    ld a,e
    cp 24
    ret nc
    ld a,h
    and #3f
    ld d,a
    or l
    jr nz,.partial
    ld d,#40
.partial:
    ld a,d
    add a,#80
    ld d,a
    ld a,e
    ld e,l
    ld (vgm_end12),de
    ld e,a
    dec hl
    ld a,h
    and l
    inc a
    jr nz,.borrowed
    dec e
.borrowed:
    ld a,e
    add hl,hl
    rla
    add hl,hl
    rla
    inc a
    ld c,a
    ld a,(#44bd)
    cp c
    ret c
    ld a,(rt_pg2)
    push af
    push ix
    ld ix,#45e9
    ld a,(ix)
    rst #20
    ld hl,#8100
    ld b,0
.loop:
    bit 6,h
    jr nz,.page
    ld a,c
    dec a
    jr nz,.command
    ld de,(vgm_end12)
    ld a,l
    sub e
    ld a,h
    sbc a,d
    jr nc,.done
.command:
    ld a,(hl)
    inc hl
    cp #a0
    jr z,.write
    cp #62
    jp z,.wait
    cp #66
    jr nz,.done
    ld a,b
    cp 3
    jr nz,.done
    ld hl,(vgm_rem12)
    ld de,(vgm_rem12+2)
    ld a,d
    or e
    or h
    or l
    jr nz,.done
    ld hl,882
    ld (#5115),hl
.done:
    pop ix
    pop af
    jp rt_map2
.page:
    dec c
    jr z,.done
    inc ix
    ld a,(ix)
    rst #20
    res 6,h
    jp .loop
.write:
    bit 6,h
    jr z,.reg
    dec c
    jr z,.done
    inc ix
    ld a,(ix)
    rst #20
    res 6,h
.reg:
    ld a,(hl)
    inc hl
    inc hl
    bit 7,a
    jr nz,.two
    set 0,b
    jr .valid
.two:
    set 1,b
.valid:
    and #7f
    cp 16                     ; R14-15 may occur in reset tails, e5 ignores them
    jp c,.loop
    jr .done
.wait:
    push hl
    ld hl,(vgm_rem12)
    ld de,882
    or a
    sbc hl,de
    ld (vgm_rem12),hl
    jr nc,.next
    ld hl,(vgm_rem12+2)
    ld a,h
    or l
    jr z,.underflow
    dec hl
    ld (vgm_rem12+2),hl
.next:
    pop hl
    jp .loop
.underflow:
    pop hl
    jr .done
vgm_end12: dw 0
vgm_rem12: dd 0

; Match the selected chip list exactly. Other AY variants and mixed
; clock lists retain their engine descriptions and original outputs.
vgm_chips12:
    ld hl,source6
    ld de,.dual
    call .match
    jr z,.pair
    ld hl,source6
    ld de,.single
    call .match
    ld hl,source6
    ret nz
    ld hl,.ym1
    ld de,.ay1
    jr .choose
.pair:
    ld hl,.ym2
    ld de,.ay2
.choose:
    ld a,(#76a4)
    cp #10
    ret z
    or a
    ex de,hl
    ret z
    ld hl,source6
    ret
.match:
    ld a,(de)
    cp (hl)
    ret nz
    inc hl
    inc de
    or a
    jr nz,.match
    ret
.single: db "AY8910",0
.dual: db "Dual-AY8910",0
.ym1: db "1 x YM2149 (3 ch)",0
.ym2: db "2 x YM2149 (6 ch)",0
.ay1: db "1 x AY-3-8910 (3 ch)",0
.ay2: db "2 x AY-3-8910 (6 ch)",0

; Native e5's AY and TurboSound routes are separate from the YM2203
; mask. Gate volumes without replaying R13, using the same two selectors
; as the music writer. A combined YM2203 path owns the shared SSGs.
vgm_pause_ay12:
    ld a,(#4205)
    bit 2,a
    ret nz
    and 3
    ret z
    ld hl,vgm_levels8
    ld bc,#fffd
    ld a,#fa
    call vgm_ym9.chip
    ld a,(#4205)
    bit 1,a
    ret z
    ld a,#fb
    jp vgm_ym9.chip
