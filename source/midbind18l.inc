; A=C3 and HL=.point. Redirect the two timestamp-test exits only.
; The original 210 initial-tempo comparison remains in place.
bind_dups18l:
    ld (dup_tail18l+1),hl
    ld hl,dup_save18l
    ld de,dup_match18l
    ld a,(rt_slot)
    cp 12
    jr z,.wave
    ld (#5536+7),hl
    ld (#5cb9+19),de
    ld hl,#5512
    ld de,#5560
    jr .join
.wave:
    ld (#57b5+7),hl
    ld (#4960+19),de
    ld hl,#5791
    ld de,#57df
.join:
    ld (dup_bad18l+1),de
    ld (dup_ticks18l+1),hl
    ld de,#30e
    add hl,de
    ld (dup_tempo18l+1),hl
    ld de,71
    add hl,de
    ld (dup_count18l+1),hl
    xor a
    ld (hl),a
    ld a,#c3
    ret
