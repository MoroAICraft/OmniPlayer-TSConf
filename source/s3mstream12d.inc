; S3M source cursor, used only while sending samples to MoonSound.
; prefs6+6..+7 is the validated read-only resident extent [first,end).
; Equal bounds select the original paged FAT stream instead.
point12d:
    ld a,(prefs6+6)
    push hl
    ld hl,prefs6+7
    cp (hl)
    pop hl
    jr z,.file
    ld a,d
    or a
    jp nz,#6d20
    ld a,e
    cp 16
    jp nc,#6d20
    add a,a
    add a,a
    ld b,a
    ld a,h
    rlca
    rlca
    and 3
    add a,b
    ld b,a
    ld a,(prefs6+6)
    add a,b
    res 6,h
    set 7,h
    jr map12d
.file:
    call #53c3
    ld hl,(#546e)
    ret
refill12d:
    ld a,(prefs6+6)
    ld hl,prefs6+7
    cp (hl)
    jp z,#5422
    ld a,(rt_pg2)
    inc a
    ld hl,#8000
map12d:
    push hl
    ld hl,prefs6+7
    cp (hl)
    pop hl
    jp nc,#6d20
    jp rt_map2

; A zero low word of C2SPD would never leave the normalisation loop
; in the stock 16-bit tuning divider. Unwind through the sample I/O
; failure path if this occurs on a non-empty PCM instrument.
tune12d:
    ld a,h
    or l
    jp z,#6d20
    jp #5d18
