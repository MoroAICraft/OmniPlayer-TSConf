; Validate only PT2 and STC before the legacy engine sees staged data.
; Keep both paths below the #39f0 disk stack and above the private FA stack.
pt2_gate18j:
    ld a,(rt_format)
    cp 1
    jr z,.map
    cp 4
    ret nz
.map:
    push af
    ld b,a
    ld a,(rt_pg3)
    push af
    ld a,#e0
    call rt_map3
    ld hl,(#c001)
    ld de,(rt_size)
    dec b
    jr z,.pt2
; STC positions pointer must be nonzero and strictly within the file.
; This rejects the two-block CODE tape with 13 00 00 03 at the start.
    ld a,h
    or l
    jr z,.bad
    sbc hl,de
    jr c,.ok
.bad:
    jp rt_abort
.pt2:
    ; The order count at byte 1 must describe a nonempty in-file list.
    ld a,l
    or a
    jr z,.bad
    ld h,0
    ld bc,132
    add hl,bc
    sbc hl,de
    jr c,.list
    jr nz,.bad
.list:
    jp pt2_list18p
.ok:
    pop af
    call rt_map3
    pop af
    ret
