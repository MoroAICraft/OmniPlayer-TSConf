 ; Read the initialized decoder copy at #D0. The e* input images are
; pinned by build.py. Only fields from the actual route are displayed.
board_info8:
    call format8
    ld a,(fmt4)
    cp 30
    jr c,.saa
    cp 34
    jr z,.mtc
    jr nc,.others
    ld hl,ymfm8
    call add8
    call tick8
    ld a,(fmt4)
    cp 30
    ret nz
    ld hl,tempo8
    jp add8
.saa:
    ld hl,saa8
    call add8
    jp tick8
.mtc:
    ld a,(dual4)
    or a
    ld hl,twelve8
    jr nz,.channels
    ld a,(#e68e)
    cp 4
    ld hl,double8
    jr z,.channels
    ld a,(#e676)
    cp 2
    ld hl,nine8
    jr c,.channels
    ld hl,twelve8
.channels:
    call add8
    call tick8
    ld hl,psg8
    call add8
    jp default8
.others:
    cp 37
    jp c,vgm8
    jr z,.wave
    cp 38
    ld hl,#f219
    jr z,.fm
    ld hl,#ef53
.fm:
    ; Copy the module's channel and PCM description through the last
    ; separator, then append the TS rate, including variable tempo.
    ld b,26
.next:
    ld a,(hl)
    cp 32
    jr c,.finish
    cp 127
    jr nc,.finish
    cp '|'
    jr nz,.char
    push hl
    inc hl
    inc hl
    ld a,(hl)
    pop hl
    cp 'T'
    jr z,.trim
    ld a,'|'
.char:
    call char8
    inc hl
    djnz .next
    jr .finish
.trim:
    dec ix
.finish:
    call tick8
    ld a,(fmt4)
    cp 39
    ret nz
    ld a,(host6+8)
    or a
    ret z
    ld hl,mbk8
    jp add8
.wave:
    ld hl,wave8
    call add8
    ld hl,#ff32
    ld b,8
    call limited8
.trimkit:
    ld a,(ix-1)
    cp 32
    jr nz,.bank
    dec ix
    jr .trimkit
.bank:
    ld a,(host6+8)
    or a
    jr z,.timer
    ld hl,mwk8
    call add8
.timer:
    ld a,(rate4)
    or a
    jp nz,tick8
    ld hl,opl8
    jp add8
vgm8:
    ; The VGM reader exposes the uncompressed header for VGM and VGZ.
    ld hl,#f634
    inc hl
    ld a,(hl)
    and 15
    add a,'0'
    call char8
    ld a,'.'
    call char8
    dec hl
    ld a,(hl)
    rrca
    rrca
    rrca
    rrca
    and 15
    add a,'0'
    call char8
    ld a,(hl)
    and 15
    add a,'0'
    call char8
    ld hl,(#f634)
    ld de,#101
    or a
    sbc hl,de
    jr c,.timer
    ld hl,(#f652)
    ld a,h
    or l
    jr nz,.timer
    ld hl,(#f650)
    ld a,h
    or l
    jr z,.timer
    push hl
    ld hl,record8
    call add8
    pop hl
    call number8
    ld hl,hz8
    call add8
.timer:
    call tick8
    ; A clock is meaningful only for a matching device in this header.
    ; Avoid treating music commands following the header as clock fields.
    ld hl,#f25d
    ld b,26
.chips:
    ld a,(hl)
    or a
    jr z,.single
    cp ','
    ret z
    inc hl
    djnz .chips
    ret
.single:
    ld hl,(#f634)
    ld de,#150
    or a
    sbc hl,de
    ret c
    ld hl,vgm_devices8
.match:
    ld a,(hl)
    or a
    ret z
    inc hl
    push af
    ld de,#f25d
    ld a,(de)
    cp 'D'
    jr nz,.next
    ld a,(#f261)
    cp '-'
    jr nz,.next
    ld de,#f262
.next:
    ld a,(hl)
    inc hl
    or a
    jr z,.yes
    ex de,hl
    cp (hl)
    inc hl
    ex de,hl
    jr z,.next
.skip:
    ld a,(hl)
    inc hl
    or a
    jr nz,.skip
    pop af
    jr .match
.yes:
    pop af
    ld e,a
    ld d,0
    ld hl,(#f660)
    ld bc,#30
    add hl,bc
    ret c
    or a
    sbc hl,de
    ret c
    ld a,h
    or l
    ret z
    ld hl,#f62c
    add hl,de
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    push hl
    ld hl,#f62e
    add hl,de
    ld e,(hl)
    inc hl
    ld a,(hl)
    and #3f
    ld d,a
    pop hl
    ld a,h
    or l
    or d
    or e
    ret z
    ld a,d
    cp 6
    ret nc
    push hl
    push de
    ld hl,clock_label8
    call add8
    pop de
    pop hl
    ; 32-bit exact decimal Hz. At most 24 subtractions for common clocks.
    ld iy,places8
    ld b,7
    ld c,0
.place:
    push bc
    ld b,'0'-1
.sub:
    inc b
    ld a,l
    sub (iy)
    ld l,a
    ld a,h
    sbc a,(iy+1)
    ld h,a
    ld a,e
    sbc a,(iy+2)
    ld e,a
    ld a,d
    sbc a,(iy+3)
    ld d,a
    jr nc,.sub
    ld a,l
    add a,(iy)
    ld l,a
    ld a,h
    adc a,(iy+1)
    ld h,a
    ld a,e
    adc a,(iy+2)
    ld e,a
    ld a,d
    adc a,(iy+3)
    ld d,a
    ld a,b
    pop bc
    cp '0'
    jr nz,.put
    bit 0,c
    jr z,.go
.put:
    call char8
    ld c,1
.go:
    inc iy
    inc iy
    inc iy
    inc iy
    djnz .place
    ld a,l
    add a,'0'
    call char8
    ld hl,hz8
    jp add8
clock_label8: db " | Clock:",0
places8: dd 10000000,1000000,100000,10000,1000,100,10
vgm_devices8:
    db #50,"YM3812",0,#54,"YM3526",0,#5c,"YMF262",0,#60,"YMF278",0
    db #74,"AY8910",0,#44,"YM2203",0,#48,"YM2608",0,#30,"YM2151",0
    db #2c,"YM2612",0,#0c,"SN76489",0,#10,"YM2413",0,#58,"Y8950",0,0
record8: db " | Record:",0
wave8: db "Wavekit:",0
opl8: db " | OPL4 timer (variable)",0
saa8: db "6 ch/1 SAA1099",0
ymfm8: db "6 FM ch/2 YM2203",0
tempo8: db " | T-50/60 Hz",0
nine8: db "9 ch/2 YM2203",0
twelve8: db "12 ch/2 YM2203",0
mbk8: db " | MBK",0
mwk8: db " | MWK",0
