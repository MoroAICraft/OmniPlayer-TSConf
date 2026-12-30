    ; TS-12a OPL4 overlay, installed after relocating the period table.
    ; Only on MOD 6/8. Keep the driver's validation, RAM checks and
    ; cancel path. 900 memory lives per voice in #7500..#7507.
wave12a:
    ld (page12a),a
    ; A second partial loop can at most double the payload.
    ld a,c
    inc a
    add a,a
    add a,#20
    cp b
    jr c,.capacity
    jr z,.capacity
    ld b,32
    ld hl,#7510
    xor a
.clear:
    ld (hl),a
    inc hl
    djnz .clear
    jr .hooks
.capacity:
    ld a,#d3
    call #80
    ld hl,#a7c0
    ld de,#7510
    ld bc,32
    ldir
    ld a,#d1
    call #80
.hooks:
    xor a
    ld hl,#7540
    ld b,32
.flags:
    ld (hl),a
    inc hl
    djnz .flags
    ld hl,saveWave12a
    ld (#4940),hl
    ld a,#c3
    ld (#4d6d),a
    ld hl,newWave12a
    ld (#4d6e),hl
    ld a,#cd
    ld (#47f8),a
    ld hl,start12a
    ld (#47f9),hl
    ret

; Preserve the full instrument descriptors before modplayer clears its union.
saveWave12a:
    push bc
    push de
    push hl
    ld hl,#71b9
    ld de,orig12a
    ldir
    ; A reserved, explicitly zeroed PCM guard for out-of-range offsets.
    push ix
    ld ix,quiet12a
    ld d,#20
    ld hl,#05c0
    ld bc,64
    call #453e
    pop ix
    pop hl
    pop de
    pop bc
    jp #453e

; Direct reads from validated staging pages. Retain the legacy buffer
; path for recognized, padded and 15-instrument variants.
start12a:
    ld hl,#ffff
    ld a,(#6921)
    or a
    ret nz
    ld a,(#7835)
    or a
    ret nz
    ld a,#cd
    ld (#48fa),a
    ld hl,nextSample12a
    ld (#48fb),hl
    ld a,#c3
    ld (#48b6),a
    ld hl,upload12a
    ld (#48b7),hl
    ld a,(#71b2)
    ld b,a
    ld a,(#71b1)
    ld d,a
    ld e,0
    ld hl,1084
    xor a
.pattern:
    add hl,de
    adc a,0
    djnz .pattern
    add a,a
    add a,a
    ld b,a
    ld a,h
    rlca
    rlca
    and 3
    add a,b
    ld b,a
    ld a,(page12a)
    add a,b
    res 6,h
    set 7,h
map12a:
    ld (page12a),a
    jp #80
nextSample12a:
    ld hl,index12a
    inc (hl)
    ld bc,30
    ret
page12a: db 0
index12a: db 1
last12a: dw 0
mirror12a: dw 0
upload12a:
    jp first19e
    nop
.continue:
    add a,#10
    ld l,a
    ld h,#75
    ld a,(hl)
    or a
    jp z,.regular
    bit 4,(ix+24)
    jp nz,.regular
    ; A loop before an offset needs its initial portion duplicated.
    ; The unchanged wave descriptor still serves all ordinary notes.
    push bc
    ld h,a
    ld l,0
    ld d,(iy+3)
    ld e,(iy+4)
    or a
    sbc hl,de
    jp c,.basic
    jp z,.basic
    ld (mirror12a),hl
    ld hl,0
    ld b,(iy+5)
    ld c,(iy+6)
    or a
    sbc hl,bc
    ld (last12a),hl
    ld bc,(#4887)
    or a
    sbc hl,bc
    jr z,.loopvalid
    jp nc,.basic
.loopvalid:
    ld hl,(last12a)
    or a
    sbc hl,de
    jp c,.basic
    jp z,.basic
    ld bc,(mirror12a)
    push hl
    or a
    sbc hl,bc
    pop hl
    jr nc,.clamped
    ld (mirror12a),hl
.clamped:
    pop bc
    pop hl
    ; Save the stream position following the original instrument.
    ld a,(page12a)
    push hl
    ld bc,(#4887)
    call .relative
    ld (resume12a),hl
    ld (resumePage12a),a
    pop hl
    ld a,(page12a)
    push hl
    ld b,d
    ld c,e
    call .relative
    ld (prefix12a),hl
    ld (prefixPage12a),a
    pop hl
    ld bc,(last12a)
    call .copy
    ld a,(prefixPage12a)
    ld hl,(prefix12a)
    call map12a
    ld bc,(mirror12a)
    call .copy
    ; The pinned caller advances its 24-bit target by the stacked byte count.
    pop hl
    pop de
    pop bc
    push hl
    ld hl,(last12a)
    ld bc,(mirror12a)
    add hl,bc
    jr nc,.nohigh
    inc d
.nohigh:
    ld c,l
    ld b,h
    pop hl
    push bc
    push de
    push hl
    ld a,(index12a)
    add a,#40
    ld l,a
    ld h,#75
    ld (hl),1
    ld hl,(resume12a)
    ld a,(resumePage12a)
    call map12a
    ld d,0
    jp #48cb
.relative:
    res 7,h
    add hl,bc
    jr nc,.banks
    add a,4
.banks:
    bit 6,h
    jr nz,.bank
    bit 7,h
    jr z,.ok
.bank:
    push af
    ld a,h
    sub #40
    ld h,a
    pop af
    inc a
    jr .banks
.ok:
    set 7,h
    ret
.basic:
    pop bc
.regular:
    pop hl
    ld a,(#48bd)
    or a
    jr nz,.half
    call .fast
    jp #48cb
.half:
    bit 6,h
    call nz,.next
    ld a,b
    and #0f
    call z,#1309
    ld a,(hl)
    inc hl
    inc hl
    out (#c3),a
    djnz .half
    dec c
    jr nz,.half
    ld d,a
    jp #48cb
.copy:
    call mirror19e
    ld c,b
    ld b,a
.fast:
    bit 6,h
    call nz,.next
    ld a,b
    and #0f
    call z,#1309
    ld a,(hl)
    inc hl
    out (#c3),a
    djnz .fast
    dec c
    jr nz,.fast
    ld d,a
    ret
.next:
    call page19e
    ld a,(page12a)
    inc a
    jp map12a
resume12a: dw 0
resumePage12a: db 0
prefix12a: dw 0
prefixPage12a: db 0

; Called for a note, after turning the old key off and setting pitch.
; Use one spare RAM wave descriptor per lane. Never modify a shared
; instrument or copy PCM for an offset. A plain note restores the full wave.
newWave12a:
    ld a,(ix+3)
    cp 9
    jr nz,.plain
    ld h,#75
    ld l,(iy)
    ld a,(hl)
    or a
    jr nz,.offset
.plain:
    ld a,(iy+1)
    cp (iy+2)
    ret z
    ld (iy+2),a
    jp #4f05
.offset:
    ld d,a
    ld e,0
    bit 4,(iy+19)
    jr z,.full
    srl d
    rr e
.full:
    push ix
    push iy
    push de
    ld a,(iy+1)
    dec a
    cp 31
    jp nc,.mute
    call times12a
    ld de,orig12a
    add hl,de
    ld de,temp12a
    ld bc,12
    ldir
    pop de
    ; Start is 24-bit BE. End is one's complement, relative to start.
    ld hl,(temp12a+1)
    ld a,h
    ld h,l
    ld l,a
    add hl,de
    ld a,(temp12a)
    adc a,0
    ld (temp12a),a
    ld a,h
    ld (temp12a+1),a
    ld a,l
    ld (temp12a+2),a
    ld hl,(temp12a+5)
    ld a,h
    ld h,l
    ld l,a
    add hl,de
    jr c,.silent
    ld a,h
    ld (temp12a+5),a
    and l
    cp #ff
    jr z,.silent
    ld a,l
    ld (temp12a+6),a
    ld hl,(temp12a+3)
    ld a,h
    ld h,l
    ld l,a
    or a
    sbc hl,de
    jr nc,.loop
    ld a,(iy+1)
    add a,#40
    ld l,a
    ld h,#75
    ld a,(hl)
    cp 1
    jr nz,.tail
    ; Rotate the full loop and make its first byte the alias loop start.
    ld hl,(temp12a+5)
    ld a,h
    ld h,l
    ld l,a
    or a
    sbc hl,de
    ld a,(temp12a+3)
    ld d,a
    ld a,(temp12a+4)
    ld e,a
    add hl,de
    ld a,h
    ld (temp12a+5),a
    ld a,l
    ld (temp12a+6),a
.tail:
    ld hl,0
.loop:
    ld a,h
    ld (temp12a+3),a
    ld a,l
    ld (temp12a+4),a
    ld ix,temp12a
    jr .load
.mute:
    pop de
.silent:
    ld ix,silent12a
.load:
    ld a,(iy)
    add a,32
    call times12a
    ld d,#20
    ld bc,12
    call #453e
    pop iy
    pop ix
    ld (iy+2),0
    ld a,(iy)
    add a,33
    jp #4f05
times12a:
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    ret
; The alias may advance by more than one sample at high pitch.
silent12a: db #20,5,#c0,0,0,#ff,#c0,0,#f0,#ff,#0f,0
quiet12a: ds 64,0
temp12a: ds 12
orig12a: ds 31*12
; MOD 6/8 only. Keep the existing addresses, including newWave12a.
; PCM 06H only: 28 OPL4 clocks between data writes. Minimum 76 CPU T
; without WAIT. Poll BUSY at entry, each 16 bytes, page and mirror.
; Original #48cb handles the trailing duplicate and register change.
first19e:
    call #1309
    push hl
    ld a,(index12a)
    jp upload12a.continue
page19e:
    call #1309
    ld hl,#8000
    ret
mirror19e:
    call #1309
    ld a,c
    dec bc
    inc b
    ret
    assert $ <= #7f00
