; Port file callbacks for decoders that can read more than 1 MiB.
; One 512 byte cache, file positions are byte offsets, LBA is never exposed.
io7_valid: db 0
io7_flag: db 0
io7_pos: dd 0
io7_idx: dd 0
io7_page: dw 0
io7_left: dw 0
io7_dest: dw 0
io7_result: dw 0
io7_wide:
    ld a,c
    cp #da
    jr z,.size
    cp #4a
    jr z,.seek
    cp #e5
    jr z,.tell
    cp #48
    jr z,.read
    jp local_service7
.size:
    ld hl,(rt_files5+3)
    ld a,(rt_files5+5)
    ld e,a
    ld a,(wide7)
    ld d,a
    xor a
    ret
.seek:
    ld (io7_pos),hl
    ld (io7_pos+2),de
    xor a
    ret
.tell:
    ld hl,(io7_pos)
    ld de,(io7_pos+2)
    xor a
    ret
.read:
    push bc
    ld (io7_dest),de
    ld b,h
    ld c,l
    call .size
    push de
    ld de,(io7_pos)
    or a
    sbc hl,de
    ex de,hl
    pop hl
    push de
    ld de,(io7_pos+2)
    sbc hl,de
    pop de
    jp c,.eof
    ld a,h
    or l
    jr nz,.all
    ld a,d
    or e
    jp z,.eof
    ex de,hl
    or a
    sbc hl,bc
    jr nc,.all
    add hl,bc
    ld b,h
    ld c,l
.all:
    ld hl,(io7_dest)
    bit 7,h
    jp z,rt_abort
    add hl,bc
    jr nc,.safe
    ld a,h
    or l
    jp nz,rt_abort
.safe:
    ld (io7_result),bc
    ld (io7_left),bc
.next:
    ld hl,(io7_left)
    ld a,h
    or l
    jp z,.done
    ld a,(io7_valid)
    or a
    jr z,.start
    ld hl,(io7_idx)
    ld de,(io7_pos)
    ld e,0
    res 0,d
    or a
    sbc hl,de
    ld a,h
    ld hl,(io7_idx+2)
    ld de,(io7_pos+2)
    sbc hl,de
    jr c,.forward
    or h
    or l
    jr z,.copy
.start:
    ld hl,0
    ld (io7_idx),hl
    ld (io7_idx+2),hl
    scf
    call io7_fetch
    ld a,1
    ld (io7_valid),a
    jr .next
.forward:
    ld hl,io7_idx+1
    inc (hl)
    inc (hl)
    jr nz,.fetch
    inc hl
    inc (hl)
    jr nz,.fetch
    inc hl
    inc (hl)
.fetch:
    or a
    call io7_fetch
    jr .next
.copy:
    ld hl,(io7_pos)
    ld a,h
    and 1
    ld h,a
    push hl
    ex de,hl
    ld hl,512
    or a
    sbc hl,de
    ld bc,(io7_left)
    sbc hl,bc
    jr nc,.limit
    add hl,bc
    ld b,h
    ld c,l
.limit:
    ld hl,(io7_left)
    or a
    sbc hl,bc
    ld (io7_left),hl
    ld hl,(io7_pos)
    add hl,bc
    ld (io7_pos),hl
    jr nc,.low
    ld hl,(io7_pos+2)
    inc hl
    ld (io7_pos+2),hl
.low:
    pop hl
    ld de,cache7
    add hl,de
    ld de,(io7_dest)
    ldir
    ld (io7_dest),de
    jp .next
.done:
    ld hl,(io7_result)
    pop bc
    xor a
    ret
.eof:
    pop bc
    ld hl,0
    ld a,#ff
    or a
    ret
io7_fetch:
    ld a,0
    adc a,0
    ld (io7_flag),a
    ld a,i
    di
    jp po,.disabled
    ld a,#fb
    jr .set
.disabled:
    xor a
.set:
    ld (.resume),a
    ld (io7_sp),sp
    ld sp,#39f0
    push ix
    push iy
    ld hl,(rt_pg2)
    ld (io7_page),hl
    ld a,#20
    ld bc,#11af
    out (c),a
    ld b,#12
    ld a,2
    out (c),a
    ; Keep IM2 for single-sector transfers using the browser's
    ; existing RET vector. No register or port operations inside the IRQ.
    ; A taken interrupt clears IFF2. Complete its accounting after the read.
    xor a
    ld (take7),a
    ld a,(.resume)
    or a
    jr z,.read
    ld a,(ready7)
    or a
    ld a,8
    jr nz,.vector
    ld a,i
    cp #0c
    jr nz,.read
.vector:
    ld (take7),a
    ld a,#7c
    ld i,a
    ei
.read:
    ld a,(io7_flag)
    or a
    call z,skip7
    ld a,(io7_flag)
    or a
    call disk7
    push af
    ld a,i
    di
    jp pe,.noirq
    ld a,(take7)
    cp #0c
    jr z,.deferred
    or a
    call nz,tick7
    jr .noirq
.deferred:
    ; The busy clock missed a frame inside disk7. Only account time.
    ; Painting and Esc stay with the next regular IRQ after page restore.
    ld hl,busy_wait
    ld a,(hl)
    or a
    jr z,.add
    cp 1
    jr z,.noirq
    dec (hl)
    jr .noirq
.add:
    ld hl,(busy_second)
    ld de,64
    add hl,de
    ld de,3125
    or a
    sbc hl,de
    jr nc,.colour
    add hl,de
    jr .saveclock
.colour:
    ld a,(busy_colour)
    xor 1
    ld (busy_colour),a
    ld a,#ff
    ld (busy_mode),a
.saveclock:
    ld (busy_second),hl
.noirq:
    ld a,(take7)
    or a
    jr z,.pages
    ld i,a
.pages:
    ld a,#d0
    ld bc,#11af
    out (c),a
    ld hl,(io7_page)
    call rt_map
    pop af
    pop iy
    pop ix
    ld sp,(io7_sp)
    jr c,.error
.resume:
    nop
    ret
.error:
    ld a,10
    jp fail7
io7_sp: dw 0
take7: db 0
