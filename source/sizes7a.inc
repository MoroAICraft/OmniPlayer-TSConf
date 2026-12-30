; Five cells ending at HL (column 42). Keep the fast 16-bit path
; for small files. Use the directory's DWORD in RAM, no I/O.
size7a:
    push hl
    ld hl,(current+7)
    ld a,h
    or a
    jr nz,.mega
    ld a,l
    cp 16
    jr nc,.mega
    cp 1
    jr nz,.kilo
    ld a,d
    cp #86
    jr c,.bytes
    jr nz,.kilo
    ld a,e
    cp #a0
    jr nc,.kilo
.bytes:
    pop ix
    jp full_size.digit
.kilo:
    ld e,d
    ld d,l
    srl d
    rr e
    srl d
    rr e
    jr nc,.kput
    inc de
.kput:
    pop hl
    ld a,'K'
    jr .suffix
.mega:
    ; From 100 MiB use integral M. The largest possible result is 4096M.
    ld a,h
    cp 6
    jr c,.tenth
    jr nz,.whole
    ld a,l
    cp #40
    jr nc,.whole
.tenth:
    ; Exact rounding of (10 * bytes) / 2^20. No 32-bit overflow below
    ; 100 MiB. Keep all bits until the final shift.
    push bc
    ex de,hl
    add hl,hl
    rl e
    rl d
    push de
    push hl
    add hl,hl
    rl e
    rl d
    add hl,hl
    rl e
    rl d
    pop bc
    add hl,bc
    pop bc
    ex de,hl
    adc hl,bc
    pop bc
    call .round
    ld a,h
    cp 3
    jr nz,.fraction
    ld a,l
    cp 232
    jr c,.fraction
    ld de,100
    jr .putm
.fraction:
    ld de,-10
    ld b,-1
.div10:
    inc b
    add hl,de
    jr c,.div10
    ld a,l
    add a,'0'+10
    pop hl
    ld e,b
    ld d,0
    dec l
    dec l
    ld b,a
    ld a,'.'
    call put
    ld a,b
    call put
    ld a,'M'
    call put
    dec l
    dec l
    dec l
    dec l
    jp decimal
.whole:
    call .round
    ex de,hl
.putm:
    pop hl
    ld a,'M'
.suffix:
    call put
    dec l
    dec l
    jp decimal
.round:
    ld b,4
.shift:
    srl h
    rr l
    djnz .shift
    ret nc
    inc hl
    ret
