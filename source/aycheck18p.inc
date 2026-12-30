    ; #BC only. The disk stack starts at #39F0. The sample meter
    ; uses #3B00 downwards. Neither stack crosses this interval.
pt2_list18p:
    ld b,a
    ld hl,#c083
    xor a
.max:
    cp (hl)
    jr nc,.step
    ld a,(hl)
.step:
    inc hl
    djnz .max
    ld c,a
    inc bc                      ; max order + 1, including 255 -> 256
    ld a,(hl)
    inc a
    jp nz,rt_abort
    inc hl
pt2_tail18p:
    res 7,h
    res 6,h                     ; offset just past FF
    ex de,hl
    ld hl,(#c063)
    or a
    sbc hl,de
    jp c,rt_abort               ; table overlaps the order list
    add hl,de
    ex de,hl
    ld h,b
    ld l,c
    add hl,hl
    add hl,bc
    add hl,hl                   ; 6 * (max pattern number + 1)
    add hl,de
    jp c,rt_abort
    ex de,hl
    ld hl,(rt_size)
    sbc hl,de
    jp c,rt_abort
    jp pt2_gate18j.ok

brackets18p:
    ; Preserve Song and the counter. Only the unavailable key is dim.
    call print
    ld a,(part4)
    dec a
    ld hl,#553e
    jr z,.dim
    inc a
    ld hl,parts4
    cp (hl)
    ret nz
    ld hl,#5540
.dim:
    ld a,(put+1)                ; zero displacement selects DN adapter
    or a
    ld c,8                      ; muted cyan in Dark and Blue
    jr nz,.key
    ld c,2                      ; plain graphite on the DN panel
.key:
    ld a,(hl)
    jp put
 ; One OUT site in a repeated digital driver. Only called for
 ; one complete block, with speaker mask and no possible PSG OUT.
 ; Reading the final directory terminator only replaced 8000..8005.
one18w:
    ld hl,(sniff18p.budget)
    sbc hl,bc                    ; input carry is clear
    ld a,h
    or l
    ret nz
    jp oneLoop18w
oneCode18w:
    ; XOR 18, OUT (FE),A, test bit 4, both JP (IX) paths and RET.
    db #ee,#18,#d3,#fe,#44,#4f,#cb,#67,#20,#09,#7a,#b3
    db #28,#09,#79,#4d,#1b,#dd,#e9,#4d,#0c,#dd,#e9,#c9
end_low18p:
    assert $ <= #3a90

    ; Above the private player stack at #3DFE, mapped only during calls
    ; through portal and within the common AY interpreter bank.
    include "release18u.inc"
oneLoop18w:
    ld hl,#8088
    ld de,oneCode18w
    ld b,end_low18p-oneCode18w
.more:
    ld a,(de)
    xor (hl)
    ret nz
    inc de
    inc hl
    djnz .more
    scf
    ret
end_one18w:
    assert $ <= #3b80
    ds api_beep_text-$,0
    jp beep_text18p
    assert $ == api_beep_key
    jp beep_key18p
beep_text18p:
    ; Error dialog, layer 0. No calls to the unmapped menu bank.
    ld hl,#500c
    ld de,.first
    call .line
    ld hl,#510c
    ld de,.second
    call .line
    ld a,(parts4)
    cp 2
    ret c
    ld hl,#520c
    ld de,.tips
    call .line
    ld a,(part4)
    dec a
    ld hl,#528c
    jr z,.dim
    inc a
    ld hl,parts4
    cp (hl)
    ret nz
    ld hl,#5297
.dim:
    ld (hl),#d7
    ret
.line:
    ld bc,#42df
    jp rawprint18
.first: db "Cannot play this track",0
.second: db "Beeper music is not supported.",0
.tips: db "[-Previous ]-Next",0
beep_key18p:
    call readkey
    ld e,a
    cp '['
    jr z,.prev
    cp ']'
    ret nz                       ; E preserves Esc across the bank switch
    call rt_next
    jr .tested
.prev:
    call rt_prev
.tested:
    ret nz
    xor a
    ld (host6+9),a
    ld hl,0
    ld (badcount),hl
    inc a
    ld (layer18),a              ; #BC needs the resident Info colours again
    xor a
    ret

; Examine only the selected ZXAYEMUL song, after normal pointer and FA
; handling, before the VM allocates its pages. No active playback cost.
; D1/D2 are disposable until rt_single clears both. No guest OUT/IRQ.
ay_checked18p:
    call rt_ay
    ld a,(rt_fa)
    or a
    ret nz
    ld hl,(rt_pos)
    push hl
    call sniff18p
    pop hl
    ld (rt_pos),hl
    ret nc
    ld a,err_beep18p
    ld (sq_missing),a
    jp rt_abort

; Only classify a complete, bounded block list. Uncertain input falls
; through to the existing loader. Two immediate OUT (#FE),A sites, a
; speaker-bit constant and no possible AY or indirect/block OUT in ANY
; block. Never infer beeper from silence, a title or a filename.
sniff18p:
    ld hl,(rt_title_ptr)
    ld a,h
    cp #c0
    jp c,.other
    res 7,h
    res 6,h
    inc hl
    inc hl
    ld bc,2
    call .fetch
    jp nz,.other
    ld hl,#8000
    call .relative
    jp c,.other
    ld bc,14
    call .fetch
    jp nz,.other
    ld hl,#800c
    call .relative
    jp c,.other
    ld de,2                      ; D = bit-4 evidence, E = sites needed
    ld (.evidence),de
    ld de,#8000
    ld (.budget),de
    ld a,32
    ld (.left),a
.block:
    ld bc,6
    call .fetch
    jp nz,.other
    ld hl,(#8000)
    ld a,h
    or l
    jp z,.last
    ld a,h
    ld h,l
    ld l,a
    ld bc,(#8002)
    ld a,b
    ld b,c
    ld c,a
    or b
    jp z,.other
    add hl,bc
    jr nc,.range
    ld a,h
    or l
    jp nz,.other
.range:
    ld hl,(.budget)
    or a
    sbc hl,bc
    jp c,.other
    ld (.budget),hl
    ld hl,(rt_pos)
    ld (.next),hl
    ld hl,#8004
    call .relative
    jp c,.other
    call .fetch
    jp nz,.other
    ld de,(.evidence)
    ld hl,#8000
.scan:
    ld a,l
    or a
    jr nz,.pair
    rst #08                      ; matrix Esc every 256 bytes
.pair:
    dec bc
    ld a,b
    or c
    jr z,.finish
    ld a,(hl)
    inc hl
    cp #ed
    jr z,.out
    cp #d3
    jr z,.direct
    cp #3e
    jr z,.mask
    cp #e6
    jr z,.mask
    cp #ee
    jr z,.mask
    cp #f6
    jr nz,.scan
.mask:
    ld a,(hl)
    and #f0
    cp #10
    jr nz,.scan
    ld d,1
    jr .scan
.out:
    ld a,(hl)
    and #c7
    cp #41
    jr z,.other
    ld a,(hl)
    and #e7
    cp #a3
    jr z,.other
    jr .scan
.direct:
    ld a,(hl)
    cp #fd
    jr z,.other
    cp #fe
    jr nz,.scan
    ld a,e
    or a
    jr z,.scan
    dec e
    jr .scan
.finish:
    ld (.evidence),de
    ld hl,.left
    dec (hl)
    jr z,.other
    ld hl,(.next)
    jp .block
.last:
    ld hl,(.evidence)
    ld a,h
    dec a
    or a
    ret nz
    ld a,l
    sub 1
    ret c                        ; at least two FE sites, as before
    ret nz                       ; no FE
    ld a,(.left)
    xor 31
    ret nz                       ; only one block
    ld bc,#8000-440
    jp one18w
.other:
    or a
    ret
.fetch:
    ld (rt_pos),hl
    ld h,b
    ld l,c
    ld de,#8000
    call rt_read
    or a
    sbc hl,bc
    ret
.relative:
    ; Big-endian signed displacement in the final field just read.
    ld d,(hl)
    inc hl
    ld e,(hl)
    ld a,d
    or e
    scf
    ret z
    ld hl,(rt_pos)
    dec hl
    dec hl
    add hl,de
    bit 7,d
    ret z
    ccf
    ret
.next: dw 0
.budget: dw 0
.evidence: dw 0
.left: db 0
end_beep18p:
    assert $ <= #4000
