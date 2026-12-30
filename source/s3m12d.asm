    org #5569
    include "s3mabi.inc"
; Only the S3M upload in the mutable copy of e0. The stock code sets
; the address and memory mode, saves the length and computes DE:HL.
; Yamaha YMF278B Application Manual, Wave Table 06H (Memory Data):
; successive data writes require 28 master clocks. Even at 28 MHz
; our shortest spacing is 43 Z80 T (at 14 MHz 3.07 us). Check BUSY
; on entry, register changes, chunk boundaries and the final duplicate.
    call point12d
    pop bc
    call #1309
    ld a,6
    out (#c2),a
    call #1309
    bit 2,(ix+31)
    jp nz,word12d
    ld a,(#6d1a)
    or a
    jp nz,average12d

; Paragraph-aligned input. Neither an 8-byte block nor its remaining
; 0..7 bytes can cross the end of a 16K page. BC counts full blocks.
    ld c,(ix+16)
    ld b,(ix+17)
    ld a,c
    and 7
    push af
    dup 3
    srl b
    rr c
    edup
    ld a,b
    or c
    jr z,tail12d
group12d:
    ld a,c
    and 31
    call z,#1309
    bit 6,h
    call nz,refill12d
    dup 8
    ld d,(hl)
    inc hl
    ld a,d
    xor #80
    nop
    nop
    out (#c3),a
    edup
    dec bc
    ld a,b
    or c
    jr nz,group12d
tail12d:
    pop af
    or a
    jr z,dup12d
    ld b,a
    bit 6,h
    call nz,refill12d
.rem:
    ld d,(hl)
    inc hl
    ld a,d
    xor #80
    out (#c3),a
    djnz .rem
dup12d:
    call #1309
    ld a,d
    xor #80
    out (#c3),a
    jp #5696
; Long mono PCM. Last group can have only one byte.
average12d:
    and 3
    cp 2
    jr z,.quad
.pair:
    bit 6,h
    call nz,refill12d
    ld d,(hl)
    inc hl
    ld a,b
    cp 1
    jr nz,.two
    ld a,c
    cp 1
    jr nz,.two
    ld a,(#6d1a)
    bit 7,a
    jr nz,.send
.two:
    ld a,(hl)
    inc hl
    add a,d
    rra
    ld d,a
.send:
    ld a,d
    xor #80
    out (#c3),a
    djnz .pair
    dec c
    jr nz,.pair
    jr dup12d
.quad:
    call #6ead
    ld a,d
    xor #80
    out (#c3),a
    djnz .quad
    dec c
    jr nz,.quad
    jr dup12d
word12d:
    bit 6,h
    call nz,refill12d
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,d
    xor #80
    out (#c3),a
    dup 7
    nop
    edup
    ld a,e
    out (#c3),a
    djnz word12d
    dec c
    jr nz,word12d
    call #1309
    ld a,d
    xor #80
    out (#c3),a
    call #1309
    ld a,e
    out (#c3),a
    jp #5696
; Type 0 means no instrument. Like the input validator, ignore stale
; lengths (and C2SPD=0) in these slots. Only edit the private header.
select12d:
    call #6bd7
    ld a,(ix+0)
    or a
    ret nz
    ld (ix+16),a
    ld (ix+17),a
    ld (ix+31),a
    ld (ix+28),a
    ret
    assert $ <= #5696
    ds #5696-$,0
