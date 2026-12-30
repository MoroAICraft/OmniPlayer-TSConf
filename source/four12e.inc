;; Eligible preloaded 4-channel GS files may opt into the panner.
;; Reject unsupported layouts before invoking the wider row walker.
width12e:
    call detect10
    jr nz,.four
    ; Decode the validated width selector. The 4ch gate stays at #0d22.
    ld (wideKey18a),a     ; keep the same instruction timing on the GS path
    cp 0
    ld a,8
    jr nz,.yes
    ld a,6
.yes:
    or a
    ret
    ds #0d22-$,0
.four:
    ld a,(rt_slot)
    cp 11
    jp nz,width13a
    ld hl,(rt_files5+3)
    ld a,(rt_files5+5)
    cp 15                   ; leave room for the bank and loop guards
    jr nc,.no
    or a
    jr nz,.sig
    ld de,1084+1024
    or a
    sbc hl,de
    jr c,.no
.sig:
    ld hl,modtypes10
    ld b,6
.test:
    push bc
    push hl
    ld de,#c438
    ld b,4
.cmp:
    ld a,(de)
    cp (hl)
    jr nz,.miss
    inc de
    inc hl
    djnz .cmp
    ld a,(hl)
    pop hl
    pop bc
    cp 9
    ret nc                  ; 10CH..24CH from the native OPL4 table only
    cp 4
    jr nz,.no
    ; Exclude sizes unsupported by this RAM mixer.
    ld ix,#c014
    ld de,30
    ld b,31
.sample:
    bit 7,(ix+22)
    jr nz,.no
    add ix,de
    djnz .sample
    jr .quick
.miss:
    pop hl
    pop bc
    ld de,7
    add hl,de
    djnz .test
.no:
    xor a
    ret
; A negative here is conclusive. A hit is rechecked in actual playback
; order by scan10. Reject indices outside the preloaded arena.
.quick:
    ld a,(#c3b6)
    dec a
    cp 128
    jr nc,.no
    inc a
    ld b,a
    ld hl,#c3b8
    xor a
.max:
    cp (hl)
    jr nc,.next
    ld a,(hl)
.next:
    inc hl
    djnz .max
    cp 128
    jr nc,.no
    inc a
    ld c,a
    ld de,4
    ld hl,#c43e
.fx:
    ld a,(hl)
    and 15
    cp 8
    jr z,.hit
    cp 14
    jr z,.extended
.step:
    add hl,de
    jr c,.wrap
.continue:
    djnz .fx
    dec c
    jr nz,.fx
    xor a
    ret
.extended:
    inc hl
    ld a,(hl)
    dec hl
    and #f0
    cp #80
    jr nz,.step
.hit:
    ld a,4
    or a
    ret
.wrap:
    ld a,(rt_pg3)
    inc a
    ld h,a
    ld a,(prefs6+7)
    cp h
    jr z,.no
    ld a,h
    ld h,#c0
    call rt_map3
    jr .continue
checkPan12e:
    ld a,(mode10)
    cp 4
    jr nz,.wide
    ld a,(pan12e)
    or a
    jr z,.ordinary
    call .length
    ret nz
.ordinary:
    xor a
    ld (mode10),a
    ld (pan12e),a
    ret
.wide:
    call .length
    ret nz
    ld a,9
    jp fail7
.length:
    ld hl,(length10)
    ld a,(length10+2)
    or h
    or l
    ret
; Keep the old firmware path for ordinary files or insufficient RAM.
stock12e:
    xor a
    ld (mode10),a
    ld (pan12e),a
    call header7
    jp load7
