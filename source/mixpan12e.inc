;; Only the stereo image executes here. Four voices per DAC pair.
;; The interrupt keeps its own divider and read cursor in code.
;; DE' is the DAC write cursor and HL' is temporary interleaved audio.
;; The 32-sample block stays inside the original guard even at period 96.
panTmp12e equ #41a8   ; 64 bytes of the expired sample receiver
render:
    ld ix,voices
    ld a,#60
.group:
    exx
    ld d,a
    ld e,iyl
    exx
    push af
    ld a,4
.voice:
    push af
    exx
    ld hl,panTmp12e
    exx
    ld a,(ix+2)
    out (0),a
    ld a,(ix+4)
    ld iyh,a
    ld e,(ix+5)
    ld d,0
    ld l,(ix)
    ld h,(ix+1)
    ld a,(ix+13)
    ld c,a
    and 15
    or #50
    exx
    ld b,a
    exx
    ld a,c
    rrca
    rrca
    rrca
    rrca
    and 15
    or #50
    ld b,a
    ld a,(ix+3)
    ex af,af'
    pop af
    push af
    cp 1
    jp z,.last
    ex af,af'
    include "stereo12_0.inc"
    jp .advance
.last:
    ex af,af'
    include "stereo12_1.inc"
.advance:
    ld (ix+3),a
    call advance
    ld de,14
    add ix,de
    pop af
    dec a
    jp nz,.voice
    pop af
    inc a
.lastgroup:
    cp #62
    jp nz,.group
    ld a,iyl
    add a,32
