; Browser overlay #23. Keep the 5/16 * 64 KiB limits of other readers.
; Only raw VGM gets the full 68+3+4+20 pages listed by pool6.
; Input A = format, HL = high half of byte size. Return A = size >> 16.
stage_limit18c:
    cp 35
    jr z,.vgm
    ld b,5
    call stage_class8
    jr c,.normal
    ld b,16
.normal:
    ld a,h
    or a
    jp nz,bad_song
    ld a,l
    cp b
    ret c
    jp bad_song
.vgm:
    ld a,h
    or a
    jr nz,.large
    ld a,l
    cp 23
    ret c
    jr nz,.large
    ; A file ending exactly at #17c000 would require a 96th bank
    ; for e5's final zero-length probe. Reserve that request as well.
    ld a,(current+6)
    cp #c0
    ld a,l
    ret c
.large:
    ld a,25
    ld (host6+9),a
    jp bad_song

; stage4 remains a linear cursor for bank6. Only the OUT uses the actual
; bank. The idle arena has already been invalidated. Never touch the live
; directory, sort workspace, #1c (inflate), #20..#23 or #e8..#f9.
stage_page18c:
    ld hl,stage4
    inc (hl)
    ld a,(fmt4)
    cp 35
    ld a,(hl)
    ret nz
    ld hl,scratch5
    sub (hl)
    cp 68
    jr nc,.extra
    add a,(hl)
    ret
.extra:
    cp 71
    jr nc,.high
    sub 68-#1d
    ret
.high:
    cp 75
    jr nc,.last
    add a,#fa-71
    ret
.last:
    cp 95
    jp nc,bad_song
    add a,#d4-75
    ret
