    ; Only the S3M invocation uses these scratch patches.
    ; measure7 creates a new copy for every track, including every MOD.
install12d:
    ld a,#c3
    ld (#9cb3),a
    ld (#9b67),a
    ld hl,clock12d
    ld (#9cb4),hl
    ld hl,cell12d
    ld (#9b68),hl
    jp quantum13
; Bit 5 means note/instrument, bit 6 volume, bit 7 effect/parameter.
fields12d: db 0,2,1,3,2,4,3,5
    assert high fields12d == high (fields12d+7)
; Same token bound, reserved page check and payload bound as #9b67
; and #a2a6. No dereference of an effect before the second check.
cell12d:
    ld a,ixh
    cp #ff
    jp z,#9dd0
    ld hl,(#9e2a)
    ld a,ixl
    sub l
    ld a,ixh
    sbc a,h
    jp nc,#9dd0
    ld a,(ix+0)
    inc ix
    or a
    jp z,#9b84
    ld c,a
    rlca
    rlca
    rlca
    and 7
    add a,low fields12d
    ld l,a
    ld h,high fields12d
    ld e,(hl)
    ld d,0
    add ix,de
    ld hl,(#9e2a)
    ld a,l
    sub ixl
    ld a,h
    sbc a,ixh
    jp c,#9d73
    bit 7,c
    jr z,cell12d
    ld a,c
    and 31
    ld (#9e3e),a
    ld b,(ix-2)
    jp #9bb6
; C = 1 + row delay. Keep 24 fraction bits (HL:A). The low byte
; avoids drift on long songs without an extra division on each row.
clock12d:
    ld hl,(#9e42)
    ld de,(#9e40)
.repeat:
    ld a,(#9e31)
    ld b,a
    ld a,(fine13)
.tick:
    ; The scanner sets this immediate whenever it changes BPM.
    add a,0
    adc hl,de
    jr nc,.next
    push hl
    ld hl,(#9e44)
    inc hl
    ld (#9e44),hl
    pop hl
.next:
    djnz .tick
    ld (fine13),a
    dec c
    jr nz,.repeat
    ld (#9e42),hl
    jp #9cd2
