; Keep #02 entry points fixed for CDPlay and the 3 player bridges.
; Only DN goes through one attribute conversion per string or fill.
rawprint18:
    ld a,(de)
    or a
    ret z
    call m,display_alias
    ld (hl),a
    set 7,l
    ld (hl),c
    res 7,l
    inc l
    inc de
    djnz rawprint18
    ret
rawput18:
    ld (hl),a
    set 7,l
    ld (hl),c
    res 7,l
    inc l
    ret
rawfill18:
    ld (hl),a
    set 7,l
    ld (hl),c
    res 7,l
    inc l
    djnz rawfill18
    ret
dn_put18:
    push bc
    call adapt18
    call rawput18
    jr release18
dn_fill18:
    push bc
    call adapt18
    call rawfill18
    jr release18
adapt18:
    push af
    call ink_map18
    pop af
    ret
wipe_dn18:
    xor a
    ld (layer18),a
    ld hl,#4000
    ld de,#4001
    ld bc,#23ff
    ld (hl),a
    ldir
    ret
    ; After drawing Playing, before the first AY or YM wait. Keep
    ; the PS/2 FIFO intact and use the standard single-Stop exit.
start_key18o:
    ld a,(fmt4)
    cp 12
    jr z,.sample
    cp 25
    ret nz
.sample:
    call key.matrix18o
    cp 'X'
    ret nz
    pop hl
    jp stop_fx5a
    assert $ <= #997b
    ds #997b-$,0
print:
    ld b,90
print_n:
    jr rawprint18
    push bc
    call ink_map18
    call rawprint18
release18:
    ex (sp),hl
    ld c,l
    pop hl
    ret
    ds #998e-$,0
put:
    jr rawput18
    jr dn_put18
    ds #9996-$,0
fill:
    jr rawfill18
    jr dn_fill18
    ds #99a0-$,0
wipe:
    jp wipe_dn18
; Only the error dialog for an unavailable AY part may accept [ ].
bad_key18p:
    ld a,(host6+9)
    cp err_beep18p
    jp nz,readkey
    jp key_part18p
    assert $ <= #99ae
    ds #99ae-$,0
