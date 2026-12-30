; The 221 gzip decoder owns #0200..#34ff and restores the whole interval.
; Temporary, disjoint page #1c. No clobber of the browser, runtime or IM2.
zip_in6:
    di
    ld hl,busy_labels+24
    ld de,zlabels6
    ld bc,24
    ldir
    ld a,(busy_x)
    ld (zcol6),a
    ld a,(busy_break)
    ld (zbreak6),a
    ld a,14
    ld (zcolour6),a
    ld a,12
    ld (zdelay6),a
    xor a
    ld (zcopy6),a
    ld hl,rt_slots5
    ld de,zslots6
    ld bc,108
    ldir
    ld a,(rt_files5)
    ld (zpage6),a
    xor a
    ld (zhalf6),a
    ld hl,(rt_files5+3)
    ld (zleft6),hl
    ld a,(rt_files5+5)
    ld (zleft6+2),a
    ld bc,#11af
    ld a,#1c
    out (c),a
    ld hl,0
    ld de,#4000
    ld bc,#4000
    ldir
    ld hl,zrequest6
    ld (#4006),hl
    ld hl,zsafe2
    ld (#4021),hl
    ld hl,zsafe3
    ld (#4029),hl
    ld bc,#11af
    ld a,#d0
    out (c),a
    ld b,#10
    ld a,#1c
    out (c),a
    ld a,#36
    ld i,a
    ei
    jp #577d
    ds #3600-$,0
    ds 257,#37
    ds #3737-$,0
    push af
    push bc
    ld a,#fe
    in a,(#fe)
    rra
    jr c,.done
    ld a,#f7
    in a,(#fe)
    rra
    jp nc,zcancel6
.done:
    push hl
    push de
    call zui6
    pop de
    pop hl
    pop bc
    pop af
    ei
    ret
zpage6: db 0
zhalf6: db 0
zleft6: ds 3
zslots6: ds 108
zrequest6:
    ld a,c
    cp #fc
    jr z,.alloc
    cp #48
    jr z,.read
    cp #45
    jr z,.ok
    cp #fd
    jr z,.ok
    cp #f2
    jp nz,zbad6
.ok:
    xor a
    ret
.alloc:
    push hl
    push bc
    ld hl,zslots6
    ld b,108
.loop:
    ld a,(hl)
    or a
    jr nz,.found
    inc hl
    djnz .loop
    pop bc
    pop hl
    or 1
    ret
.found:
    ld e,a
    ld (hl),0
    pop bc
    pop hl
    xor a
    ret
.read:
    ld a,d
    cp #15
    jp nz,zbad6
    ld a,e
    or a
    jp nz,zbad6
    push bc
    ld hl,(zleft6)
    ld a,(zleft6+2)
    ld bc,#2000
    or a
    sbc hl,bc
    sbc a,0
    jr c,.end
    ld (zleft6),hl
    ld (zleft6+2),a
    jr .copy
.end:
    add hl,bc
    ld a,h
    or l
    jr z,zbad6
    ld b,h
    ld c,l
    ld hl,0
    ld (zleft6),hl
.copy:
    ld a,1
    ld (zcopy6),a
    push bc
    ld a,(zpage6)
    ld bc,#11af
    out (c),a
    pop bc
    ld a,(zhalf6)
    xor #20
    ld (zhalf6),a
    ld hl,zpage6
    jr nz,.first
    inc (hl)
.first:
    xor #60
    ld h,a
    ld l,0
    push bc
    ldir
    ld bc,#11af
    ld a,#d0
    out (c),a
    xor a
    ld (zcopy6),a
    pop hl
    pop bc
    xor a
    ret
zcancel6:
    ld a,1
    jr zfail6
zbad6:
    xor a
zfail6:
    di
    ld e,a
    ld bc,#11af
    ld a,#d0
    out (c),a
    dec b
    ld a,#1b
    out (c),a
    ld a,e
    ld (rt_cancel),a
    ; Workspace 7D70..7F30 belongs to DEFLATE until the normal return.
    ; Playback has not started yet and these vectors are not callable.
    xor a
    ld (live6),a
    jp rt_abort
zip_out6:
    di
    ld bc,#11af
    ld a,#1b
    out (c),a
    ld a,(zbreak6)
    ld (busy_break+#4000),a
    ld hl,zslots6
    ld de,rt_slots5+#4000
    ld bc,108
    ldir
    ld hl,#3a00
    ld de,#7a00
    ld bc,#600
    ldir
    ld hl,(rt_pg2)
    ld (rt_pg2+#4000),hl
    ld a,l
    ld (#404a),a
    ld a,h
    ld (#4050),a
    ld a,#d0
    ld bc,#11af
    out (c),a
    dec b
    ld a,#1b
    out (c),a
    ld a,#0c
    ld i,a
    ei
    jp #7d94
; While the inflater owns #0200..#34ff keep its keys, label and state
; in the small high-memory island. Never page during a sector copy.
zlabels6: ds 24
zcol6: db 0
zcolour6: db 14
zcopy6: db 0
zdelay6: db 12
zbreak6: db 0
zui6:
    ld bc,#bff7
    ld d,16
.key:
    in a,(c)
    or a
    jr z,.timer
    cp #ff
    jr z,.timer
    cp #f0
    jr nz,.code
    ld (zbreak6),a
    jr .again
.code:
    ld e,a
    ld a,(zbreak6)
    or a
    jr nz,.release
    ld a,e
    cp #76
    jp z,zcancel6
.release:
    xor a
    ld (zbreak6),a
.again:
    dec d
    jr nz,.key
.timer:
    ld a,(zcopy6)
    or a
    ret nz
    ld hl,zdelay6
    dec (hl)
    ret nz
    ld (hl),49
    ld hl,zlabels6
; D0 may contain the calling stack.
    ld bc,#11af
    ld a,#20
    out (c),a
    ld a,(zcol6)
    ld e,a
    ld d,#60
    ld bc,12
    ldir
    ld a,(zcol6)
    ld e,a
    inc d
    ld c,12
    ldir
    ld a,(zcol6)
    or #80
    ld l,a
    ld h,#60
    ld a,(zcolour6)
    ld b,12
.loop:
    ld (hl),a
    inc h
    ld (hl),a
    dec h
    inc l
    djnz .loop
    xor 1
    ld (zcolour6),a
    ld bc,#11af
    ld a,#d0
    out (c),a
    ret
; At the exact end of a full 32K chunk #5023 restores the logical
; write cursor. #45bd may look one byte past the page vector before the
; next allocation. Keep the existing mapping on this sentinel only.
zsafe2:
    push af
    or a
    jr nz,.check
    ld a,h
    and #3f
    or l
    jp nz,zbad6
    ld a,(#44bd)
    add a,#ea
    cp e
    jp nz,zbad6
    ld a,d
    adc a,0
    cp #45
    jr z,.ok
    cp #46
    jp nz,zbad6
.ok:
    pop af
    ret
.check:
    call zvalid6
    pop af
    jp rt_map2
zsafe3:
    push af
    call zvalid6
    pop af
    jp rt_map3
zvalid6:
    cp #d1
    ret z
    cp #d2
    ret z
    cp #d3
    ret z
    push hl
    push bc
    ld b,a
    ld a,(#44bd)
    or a
    jp z,zbad6
    cp 109
    jp nc,zbad6
    ld c,a
    ld a,b
    ld b,0
    ld hl,#45e9
    cpir
    pop bc
    pop hl
    jp nz,zbad6
    ret
; Shared by VGM and VGZ. Must remain above the inflate workspace.
 ; Restore the end of a freshly filled buffer after the e5 load callback.
 ; At an exact page boundary, the next page has not been allocated yet.
 ; Keep the current page and represent its end by #C000 like the reader.
 ; All actual mappings still go through the checked seek and RST #20.
vgm_restore12:
    ld a,h
    and #3f
    or l
    jp nz,#45a5
    ld a,h
    or a
    jr nz,.back
    ld a,d
    or e
    jp z,#45a5
    dec de
.back:
    dec hl
    call #45a5
    inc hl
    ld (#454f),hl
    ret
    assert $ < #39e0
