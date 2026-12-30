; state+79..509 in md_events (ends at +516). Bytes 69..78 belong
; to the 64-bit time integrator. Never cap or change its tempo map.
; A secondary nonzero event can be a redundant copy only when both
; 32-bit ticks are in 0..65535 AND their low words and all tempo
; bytes match. No high-word truncation. Longer maps still integrate.
; Search backwards so the last tempo at an equal tick is effective.
dup_count18l:
    ld hl,0
    ld a,(hl)
    cp 86
    ret
dup_save18l:
    ld hl,(dup_ticks18l+1)
    inc hl
    inc hl
    ld a,(hl)
    inc hl
    or (hl)
    jr nz,dup_tail18l
    call dup_count18l
    jr nc,.full
    inc (hl)
    call dup_addr18l
    ex de,hl
    ld hl,(dup_ticks18l+1)
    ld bc,2
    ldir
    ld hl,(dup_tempo18l+1)
    ld c,3
    ldir
    jr dup_tail18l
.full:
    ld (hl),#ff
dup_tail18l:
    jp 0
dup_addr18l:
    ; HL=count field. Return HL=base + 1 + 5*A.
    ex de,hl
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,de
    ld e,a
    ld d,0
    add hl,de
    inc hl
    ret
dup_match18l:
    ld a,d
    or e
    jr nz,dup_bad18l
    call dup_count18l
    or a
    jr z,dup_bad18l
    cp 87
    jr nc,dup_bad18l
    ld b,a
    dec a
    call dup_addr18l
dup_next18l:
    push hl
    ld c,2
dup_ticks18l:
    ld de,0
.byte:
    ld a,(de)
    cp (hl)
    jr nz,dup_older18l
    inc de
    inc hl
    dec c
    jr nz,.byte
    ld c,3
dup_tempo18l:
    ld de,0
.match:
    ld a,(de)
    cp (hl)
    jr nz,.conflict
    inc de
    inc hl
    dec c
    jr nz,.match
    pop hl
    ret
.conflict:
    pop hl
    jr dup_bad18l
dup_older18l:
    pop hl
    ld de,-5
    add hl,de
    djnz dup_next18l
dup_bad18l:
    jp 0
