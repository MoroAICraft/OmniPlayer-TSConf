;; Validate ZXAYEMUL relative fields before reusing the 221 interpreter.
;; Multi-song data and titles can extend beyond the first 16 KiB.
rt_ay:
    ld a,#e0
    call rt_map3
    ld hl,rt_sign
    ld de,#c000
    ld b,8
.sig:
    ld a,(de)
    cp (hl)
    jp nz,rt_abort
    inc hl
    inc de
    djnz .sig
    ld a,(#c010)
    inc a
    jp z,rt_abort
    ld (rt_parts),a
    ld a,(rt_part)
    or a
    jr nz,.have
    ld a,(#c011)
    inc a
.have:
    ld hl,rt_parts
    cp (hl)
    jr c,.select
    jp nz,rt_abort
.select:
    or a
    jp z,rt_abort
    ld (rt_part),a
    dec a
    ld (#c011),a
    ld e,a
    ld d,0
    ld hl,#c012
    call rt_rel
    add hl,de
    add hl,de
    add hl,de
    add hl,de
    ld (rt_title_ptr),hl
    inc hl
    inc hl
    ld a,(rt_parts)
    cp 2
    jp nc,ay_multi12
    call rt_rel
    ld (rt_head),hl
    ld a,h
    cp #ff
    jp nc,rt_abort
    ld de,4
    add hl,de
    call rt_word
    ld (rt_ayticks),bc
    ld hl,(rt_head)
    ld de,10
    add hl,de
    call rt_rel
    call rt_word
    ld (rt_sp),bc
    call rt_word
    ld (rt_init),bc
    call rt_word
    ld (rt_play),bc
    ld hl,(rt_init)
    ld de,(rt_play)
    or a
    sbc hl,de
    jr nz,.normal
    ld hl,(rt_head)
    ld de,12
    add hl,de
    call rt_rel
    call rt_word
    ld (rt_dest),bc
    ld a,b
    cp #40
    jr c,.normal
    cp #80
    jr nc,.normal
    call rt_word
    ld (rt_span),bc
    push hl
    inc hl
    inc hl
    call rt_word
    pop hl
    ld a,b
    or c
    jr nz,.normal
    call rt_rel
    res 7,h
    res 6,h
    ld (rt_source),hl
    ld de,(rt_span)
    add hl,de
    jp c,rt_abort
    ld bc,(rt_size)
    or a
    sbc hl,bc
    jr c,.fits
    jp nz,rt_abort
.fits:
    ld hl,(rt_dest)
    add hl,de
    jr nc,.candidate
    ld a,h
    or l
    jp nz,rt_abort
.candidate:
    dec hl
    ld (rt_last),hl
    ld a,h
    cp #fe
    jp nc,rt_fa_setup
.normal:
    ld a,#d2
    call rt_map3
    ret
rt_word:
    ld a,h
    cp #c0
    jp c,rt_abort
    ld a,h
    and l
    inc a
    jp z,rt_abort
    push hl
    res 7,h
    res 6,h
    inc hl
    ld bc,(rt_size)
    or a
    sbc hl,bc
    pop hl
    jp nc,rt_abort
    ld b,(hl)
    inc hl
    ld c,(hl)
    inc hl
    ret
rt_rel:
    push hl
    call rt_word
    pop hl
    add hl,bc
    ld a,h
    cp #c0
    jp c,rt_abort
    ret
rt_sign: db "ZXAYEMUL"
rt_head: dw 0
rt_source: dw 0
rt_span: dw 0
rt_dest: dw 0
rt_last: dw 0
rt_init: dw 0
rt_play: dw 0
rt_sp: dw 0
rt_ayticks: dw 0
rt_fa: db 0
rt_fa_done: db 0
rt_fa_stack: dw 0
rt_fa_setup:
    ; Single contiguous high image with a self-clocked play routine.
    ; The exact recipe and every sample are checked by the 221 helper.
    ld hl,(rt_head)
    ld de,8
    add hl,de
    call rt_word
    push bc
    ld a,#c9
    call rt_map3
    ld hl,#c000
    ld de,#4000
    ld bc,#4000
    ldir
    pop bc
    ld (#700f),bc
    ld hl,#d5d4
    ld (#7000),hl
    ld hl,#d7d6
    ld (#7002),hl
    ld a,#d0
    ld (#7004),a
    ld hl,(rt_dest)
    ld (#7007),hl
    ld hl,(rt_last)
    ld (#7009),hl
    ld hl,(rt_init)
    ld (#700b),hl
    ld hl,(rt_play)
    ld (#700d),hl
    ld hl,(rt_sp)
    ld (#7011),hl
    ld a,#d1
    ld (#004a),a
    ld a,#d2
    ld (#0050),a
    ld a,#d8
    ld (rt_alloc),a
    ld hl,(rt_source)
    ld (rt_pos),hl
    ld a,#d5
    call rt_map2
    ld hl,#8000
    ld de,(rt_dest)
    or a
    sbc hl,de
    res 6,d
    set 7,d
    push hl
    call rt_read
    pop de
    jp nz,rt_abort
    ld hl,(rt_span)
    or a
    sbc hl,de
    jp c,rt_abort
    push hl
    ld hl,#d7d6
    call rt_map
    pop hl
    ld de,#8000
    call rt_read
    jp nz,rt_abort
    ld hl,rt_poll
    ld (#59e6),hl
    call #5800
    or a
    jr z,.ready
    cp 4
    jr nz,.fallback
    ld a,1
    ld (rt_cancel),a
    jp rt_abort
.fallback:
    ; A valid ZXAY with a different synthesis path still uses the VM.
    ld a,#d4
    ld (rt_alloc),a
    ld hl,#d2d1
    call rt_map
    ret
.ready:
    ld a,(#6f02)
    or a
    jp nz,rt_abort
    ld hl,(#6f00)
    ld (rt_length),hl
    ld a,1
    ld (rt_fa),a
    xor a
    ld (rt_fa_done),a
    ld hl,rt_fa_gate
    ld (#4834),hl
    ld hl,rt_fa_finish
    ld (#5222),hl
    ; Replace the NedoOS screen task by a 116 T-state pad.
    ld hl,rt_pad
    ld (#40dc),hl
    ld a,l
    ld (#5315),a
    ld a,h
    ld (#531a),a
    ret
rt_poll:
    ld a,#fe
    in a,(#fe)
    rra
    jr c,.ok
    ld a,#f7
    in a,(#fe)
    cpl
    and 1
    ret
.ok:
    xor a
    ret
rt_cancel: db 0
rt_batch: db 0
rt_matrix: db 0
rt_pad:
    ; Preserve the original 116 T-state job slot. No other register
    ; besides AF can be used here. Return promptly on ZX matrix keys.
    xor a
    in a,(#fe)
    cpl
    and #1f
    ld (rt_matrix),a
    ld a,0
    ds 15,0
    jp #481d
rt_fa_gate:
    ; Finish the whole block before servicing the screen. The PS/2 queue
    ; is consumed no later than the fourth block, without polling every byte.
    ld a,(rt_batch)
    inc a
    ld (rt_batch),a
    cp 4
    jr nc,rt_fa_yield
    ld a,(rt_matrix)
    or a
    jp nz,rt_fa_yield
    jp #5000
rt_fa_tick:
    xor a
    ld (rt_batch),a
    ld (rt_fa_stack),sp
    ld bc,#20af
    ld a,5
    out (c),a
    ld a,(rt_fa_done)
    or a
    jp z,#5300
    ld sp,(rt_fa_saved)
    pop iy
    pop ix
    pop hl
    pop de
    pop bc
    pop af
    ex af,af'
    exx
    pop hl
    pop de
    pop bc
    pop af
    jp #5000
rt_fa_yield:
    ld sp,#38fc
    push af
    push bc
    push de
    push hl
    exx
    ex af,af'
    push af
    push bc
    push de
    push hl
    push ix
    push iy
    ld (rt_fa_saved),sp
    ld a,1
    ld (rt_fa_done),a
    or a
    jr rt_fa_return
rt_fa_finish:
    xor a
rt_fa_return:
    ld sp,(rt_fa_stack)
    ld bc,#20af
    ld a,6
    out (c),a
    ret
rt_fa_saved: dw 0
; Slot 13 saves AF/BC/DE/HL and the source byte in D at #44DE.
; Do not forward arbitrary Z80 ports. Accept the speaker bit only, with
; a black border, and never inject it into the CPC path or the AY mapper.
rt_ay_out:
    ld a,c
    cp #fe
    jp nz,#70a5
    ld a,(#470b)
    or a
    jp nz,#70a5
    ld a,d
    and #10
    out (#fe),a
    jp #4525
