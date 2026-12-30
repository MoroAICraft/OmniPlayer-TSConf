 ; Only the MoonSound sample loader uses this check. Read/restore the
 ; first byte at the base and at successive powers of two. Test for both
 ; missing memory and address aliases. Do not send wave commands in FM mode.
ram7:
    ld a,#22
    ld (ramlimit7),a
.more:
    ld d,#20
    ld ix,ramorig7
    call readram7
    ld a,(ramlimit7)
    ld d,a
    ld ix,ramalt7
    call readram7
    ld d,#20
    ld ix,test1_7
    call writeram7
    ld a,(ramlimit7)
    ld d,a
    ld ix,test2_7
    call writeram7
    ld a,(ramlimit7)
    ld d,a
    ld ix,seen2_7
    call readram7
    ld d,#20
    ld ix,seen1_7
    call readram7
    ld a,(ramlimit7)
    ld d,a
    ld ix,ramalt7
    call writeram7
    ld d,#20
    ld ix,ramorig7
    call writeram7
    ld a,(seen1_7)
    cp #a5
    jr z,.other
    cp #5a
    jr nz,.absent
    ; A mirror of base. Prove that base is writable.
    ld d,#20
    ld ix,test1_7
    call writeram7
    ld d,#20
    ld ix,seen1_7
    call readram7
    ld d,#20
    ld ix,ramorig7
    call writeram7
    ld a,(seen1_7)
    cp #a5
    jr z,.ok
.absent:
    ld a,12
    ld (err7),a
    jp init_failure7
.other:
    ld a,(seen2_7)
    cp #5a
    jr nz,.ok
    ld a,(ramlimit7)
    sub #20
    add a,a
    add a,#20
    ld (ramlimit7),a
    cp #40
    jp c,.more
.ok:
    ld hl,limit_mod7
    ld (#4891),hl
    ld hl,limit_s3m7
    ld (#5542),hl
    ret
readram7:
    ld hl,0
    ld bc,1
    jp #450f
writeram7:
    ld hl,0
    ld bc,1
    jp #453e
ramorig7: db 0
ramalt7: db 0
test1_7: db #a5
test2_7: db #5a
seen1_7: db 0
seen2_7: db 0
ramlimit7: db 0
; Entry D:HL is the YMF278B address. MOD writes one guard byte.
limit_mod7:
    push bc
    jr upload7
limit_s3m7:
    push bc
    ld c,(ix+16)
    ld b,(ix+17)
    bit 2,(ix+31)
    jr z,upload7
    ; 16-bit mono uses two bytes per frame and two guard bytes.
    ; Check the last address (start + 2*length + 1) before writing.
    push hl
    ld a,d
    and #3f
    cp #20
    jr c,upload7.limit
    add hl,bc
    adc a,0
    scf
    adc hl,bc
    adc a,0
    jr upload7.check
upload7:
    push hl
    ld a,d
    and #3f
    cp #20
    jr c,.limit
    add hl,bc
    adc a,0
.check:
    ld hl,ramlimit7
    cp (hl)
    jr nc,.limit
    pop hl
    pop bc
    jp #4500
.limit:
    di
    ld sp,#3dfc          ; unwind to rt_enter.invoke
    ld a,12
    ld (err7),a
    jp init_failure7
