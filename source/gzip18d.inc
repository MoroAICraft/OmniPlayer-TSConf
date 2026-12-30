; Overlay #16, pre8. The input is already staged by catalog4 and bank6.
; Only change the per-load decoder selector. Keep kind4, the directory
; entry, the playlist and the original filename untouched. The next
; load_track resets fmt4 even after cancel or a failed inflate.
gzip18d:
    ld a,(fmt4)
    cp 35
    jp nz,home8
    ld a,(host6+6)                 ; first input page, not the last sector
    call map8
    ld hl,(#c000)
    ld de,#8b1f
    or a
    sbc hl,de
    jp nz,home8                    ; preserve the TS-18c raw VGM path
    ld a,(#c002)
    cp 8                           ; DEFLATE
    jr nz,.bad
    ld a,(#c003)
    and #e0                        ; reserved flags
    jr nz,.bad
    ; A .vgm may have passed the larger raw staging limit. Enforce
    ; the original VGZ input limit before pool18c or the inflater.
    ld hl,(current+7)
    ld de,16
    or a
    sbc hl,de
    jr nc,.bad
    ld a,36                        ; same rt_rows, Info and busy UI as VGZ
    ld (fmt4),a
    jp home8
.bad:
    call home8                     ; restore #21 on every exit
    inc a                          ; NZ -> open8 returns to failed4
    ret
gzip18d_end:
