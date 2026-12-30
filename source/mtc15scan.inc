; TS player overlay #1b only. Offsets in this parser are always relative
; to the staged file. Reject overflow before mapping or touching a child.
; Unrecognised combinations go back to the existing MTC reader.
m15_kind: db 0
m15_count: db 0
m15_mirror: db 0
m15_next: dw 0
m15_fp: dw 0,0
m15_pt: dw 0,0,0,0
m15_banks: dw 0,0
m15_stop: db 0
m15_orig: dw 0
m15_end: dw 0
m15_floor: db 0
m15_idx: db 0
m15_len: dw 0
m15_get:
    ; HL = file offset, DE = requested span. Cursor returns in IX.
    push hl
    add hl,de
    jp c,m15_fallback
    ld de,(rt_size)
    or a
    sbc hl,de
    jr c,.ok
    jp nz,m15_fallback
.ok:
    pop hl
    ld a,h
    rlca
    rlca
    and 3
    ld b,a
    ld a,(prefs6+6)
    add a,b
    call rt_map2
    inc a
    call rt_map3
    ld a,h
    and #3f
    or #80
    ld h,a
    push hl
    pop ix
    ret
m15_tag:
    ; Big endian chunk length. DE = unpadded body, HL = first byte,
    ; BC = aligned successor. The caller also checks the parent limit.
    push hl
    ld de,8
    call m15_get
    ld a,(ix+4)
    or (ix+5)
    jp nz,m15_fallback
    ld d,(ix+6)
    ld e,(ix+7)
    pop hl
    ld bc,8
    add hl,bc
    push hl
    add hl,de
    jp c,m15_fallback
    bit 0,l
    jr z,.even
    inc hl
    ld a,h
    or l
    jp z,m15_fallback
.even:
    ld b,h
    ld c,l
    pop hl
    ret
m15_fallback:
    ld sp,(m15_orig)
    xor a
    ld (m15_kind),a
m15_return:
    ld hl,#d2d1
    call rt_map
    ld a,(rt_slot)
    ret
select15:
    xor a
    ld (m15_kind),a
    ld (m15_count),a
    ld (m15_mirror),a
    ld a,(prefs6+7)
    ld (m15_floor),a
    ld a,(rt_format)
    cp 34
    ld a,(rt_slot)
    ret nz
    ld a,(rt_files5+5)
    or a
    jr nz,m15_return
    ld (m15_orig),sp
    ld hl,0
    call m15_tag
    ld a,(ix)
    cp 'M'
    jr nz,m15_fallback
    ld a,(ix+1)
    cp 'T'
    jr nz,m15_fallback
    ld a,(ix+2)
    cp 'C'
    jr nz,m15_fallback
    ld a,(ix+3)
    cp '1'
    jr nz,m15_fallback
    ld hl,(rt_size)
    or a
    sbc hl,de
    ld de,8
    sbc hl,de
    jr nz,m15_fallback
    ld bc,8
.top:
    ld hl,(rt_size)
    or a
    sbc hl,bc
    jp c,m15_fallback
    jp z,.done
    ld h,b
    ld l,c
    call m15_tag
    ld a,(ix)
    cp 'T'
    jr nz,.top
    ld a,(ix+1)
    cp 'R'
    jr nz,.top
    ld a,(ix+2)
    cp 'C'
    jr nz,.top
    ld a,(ix+3)
    cp 'K'
    jr nz,.top
    ld (m15_next),bc
    push hl
    add hl,de
    ld (m15_end),hl
    pop bc
    xor a
    ld (m15_idx),a
.sub:
    ld hl,(m15_end)
    or a
    sbc hl,bc
    jp c,m15_fallback
    jr z,.next
    ld h,b
    ld l,c
    call m15_tag
    ld a,(ix)
    cp 'D'
    jr nz,.sub
    ld a,(ix+1)
    cp 'A'
    jr nz,.sub
    ld a,(ix+2)
    cp 'T'
    jr nz,.sub
    ld a,(ix+3)
    cp 'A'
    jr nz,.sub
    ld a,(m15_idx)
    or a
    jp nz,m15_fallback
    inc a
    ld (m15_idx),a
    push bc
    call m15_component
    pop bc
    jr .sub
.next:
    ld a,(m15_idx)
    or a
    jp z,m15_fallback
    ld bc,(m15_next)
    jp .top
.done:
    ld a,(m15_count)
    cp 2
    jp nz,m15_fallback
    ld a,(m15_kind)
    or a
    jp z,m15_fallback
    ; A conventional TFC + PT3 pair uses the original synchronized path.
    cp 31
    jr nz,.mixed
    ld a,(m15_mirror)
    or a
    jp z,m15_fallback
.mixed:
    ld a,(m15_kind)
    ld (rt_format),a
    sub 31
    add a,'c'
    ld (rt_ext+2),a
    ld hl,'f'*256+'t'
    ld (rt_ext),hl
    ld a,#14
    ld (rt_slot),a
    ld a,1
    ld (rt_dual),a
    jp m15_return

m15_component:
    push hl,de
    ld hl,40
    or a
    sbc hl,de
    jp nc,m15_fallback
    pop de,hl
    push hl,de
    ld de,8
    call m15_get
    pop de,hl
    ld a,(ix)
    cp 'T'
    jr nz,.pt
    ld a,(m15_kind)
    or a
    jp nz,m15_fallback
    ld a,(ix+1)
    cp 'F'
    jp nz,m15_fallback
    ld a,(ix+2)
    cp 'M'
    jp nz,m15_fallback
    ld (m15_fp),hl
    ld (m15_fp+2),de
    ld a,(ix+3)
    cp 'D'
    ld b,32
    jr z,.found
    cp 'c'
    ld b,31
    jr z,.compiled
    cp 'f'
    jp nz,m15_fallback
    ld a,(ix+4)
    cp 'm'
    jp nz,m15_fallback
    ld a,(ix+5)
    cp 't'
    jp nz,m15_fallback
    ld b,33
    jr .found
.compiled:
    ld a,(ix+4)
    cp 'o'
    jp nz,m15_fallback
    ld a,(ix+5)
    cp 'm'
    jp nz,m15_fallback
.found:
    ld a,b
    ld (m15_kind),a
    ret
.pt:
    cp 'P'
    jr z,.pro
    cp 'V'
    jp nz,m15_fallback
    ld a,(ix+1)
    cp 'o'
    jp nz,m15_fallback
    jr .size
.pro:
    ld a,(ix+1)
    cp 'r'
    jp nz,m15_fallback
.size:
    push hl
    ld hl,202
    or a
    sbc hl,de
    jp nc,m15_fallback
    ld hl,#3ff9
    or a
    sbc hl,de
    jp c,m15_fallback
    pop hl
    push hl,de
    ld de,105
    call m15_get
    pop de,hl
    ld a,(m15_count)
    or a
    jr nz,.second
    ld (m15_pt),hl
    ld (m15_pt+2),de
    inc a
    ld (m15_count),a
    ld a,(ix+98)
    cp 32
    ret z
    or a
    jp z,m15_fallback
    cp 86
    jp nc,m15_fallback
    ld b,a
    ld a,(ix)
    cp 'P'
    jp nz,m15_fallback
    ld a,(ix+13)
    cp '7'
    jp c,m15_fallback
    cp '9'+1
    jp nc,m15_fallback
    ld a,b
    ld (m15_mirror),a
    jr .store
.second:
    cp 1
    jp nz,m15_fallback
    ld a,(ix+98)
    cp 32
    jp nz,m15_fallback
.store:
    ld (m15_pt+4),hl
    ld (m15_pt+6),de
    ld a,2
    ld (m15_count),a
    ret
