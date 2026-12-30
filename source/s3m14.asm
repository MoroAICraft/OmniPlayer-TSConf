    ; TS-14. Only the MoonSound tracker's second bank uses this old
    ; padding. The period table must be copied BEFORE anything uses
    ; the overlapping player's work area in the first bank.
    include "s3m14abi.inc"
    org #b200
install14:
    call #af91
    push af
    ld a,(rt_format)
    cp 42
    jr nz,.done
    ld hl,blob14
    ld de,#7900
    ld bc,#500
    ldir
.done:
    pop af
    ret
blob14:
    disp #7900
; Stock driver: #6ffb..#75fa wave headers, then 32 x 25-byte channels
; plus the 33rd (sink) step. Native extensions end at #7896.
; This copy is mutually exclusive with the 6/8-channel MOD code at #7900.
prepare14:
    ld a,(#c022)
    ld (maxIns14),a
    ld a,(preview14)
    ld (checkSilent14),a
    or a
    jr z,.ram
    call mapOrders14
    ld a,(preview14)
    or a
    jp z,no_order13
    ld hl,patternLabel14
    call label14
.ram:
    ; The YMF278B limit is an exclusive address in 64 KiB banks.
    ; Consider selective loading only if even the file itself nearly
    ; fills that memory. Never omit bounds checking, even on unused PCM.
    ld a,(ramlimit7)
    sub #20
    ld b,a
    ld a,(rt_files5+5)
    cp b
    jr c,.normal
    xor a
    ld hl,used14
    ld de,used14+1
    ld bc,127
    ld (hl),a
    ldir
    ld a,#c3
    ld (#6a7a),a
    ld hl,mark14
    ld (#6a7b),hl
    ld hl,sample14
    ld (#54cc),hl
.normal:
    xor a
    ld (#6d1c),a
    ret
; Token bits in A. The original, bounded reader advances over the
; two note fields, including across page boundaries. Let the original
; skip routine handle the volume and command columns.
mark14:
    bit 5,a
    jp z,#6a81
    ld e,a
    call #6bbe
    jp c,#6bb9
    call #6bbe
    jp c,#6bb9
    or a
    jr z,.none
    ld hl,#c022
    cp (hl)
    jp c,.store
    jp nz,#6bb9
.store:
    dec a
    ld h,high used14
    ld l,a
    ld (hl),1
.none:
    ld a,e
    jp #6a81
sample14:
    ld a,(#6d19)
    ld l,a
    ld h,high used14
    ld a,(hl)
    or a
    jp nz,select12d
    ; A private zero instrument retains numbering, even for two
    ; parapointers referencing the same descriptor.
    ld ix,empty14
    jp select12d

; Called at the prefix validator. Its original tables still occupy
; the original offsets. Rebuild only the later, writable player copy.
checkOrders14:
    ld a,(preview14)
    or a
    jp z,no_order13
    jp #65d8

; A zero pattern pointer is 64 empty rows. A nonzero address is
; always subject to the original length checks and full row scan.
pattern14:
    ld l,a
    ld a,h
    or l
    ld (packed14),a
    xor a
    add hl,hl
    jp #5b9c
seek14:
    ld a,(packed14)
    or a
    ret z
    ld a,(#6ffc)
    jp #5bc1
step14:
    ; Native clearing of all 32 cells precedes this hook.
    ld a,(packed14)
    or a
    ret z
    ld hl,(#436c)
    jp #5c30
packed14: db 0

; Enter only when the validator found more than 24 PCM lanes with
; events. Always retain all 32 logical tracker states, including
; effect memory and panning. A lane owns a chip slot only after an
; actual note, never just because the header enables its channel.
wide14:
    ld hl,wideLabel14
    call label14
    ld a,#ff
    ld (#5309),a           ; LD C,unassigned
    xor a
    ld (#531a),a           ; no INC C in the index initialiser
    ld a,#c3
    ld (#5b2e),a
    ld (#5d69),a
    ld (#5ec1),a
    ld (#5ecd),a
    ld (#5ee0),a
    ld (#5bf1),a
    ld hl,attack14
    ld (#5b2f),hl
    ld hl,pitch14
    ld (#5d6a),hl
    ld hl,level14
    ld (#5ec2),hl
    ld hl,wave14
    ld (#5ece),hl
    ld hl,key14
    ld (#5ee1),hl
    ld hl,age14
    ld (#5bf2),hl
    ; Prune disabled/unused lanes just as in the original player.
    jp #6ad9
label14:
    ld de,info14
    ld bc,24
    ldir
    ret
pitch14:
    ld a,(iy)
    cp 24
    ret nc
    jp #5d6c
level14:
    ld a,(iy)
    cp 24
    ret nc
    jp #5ec4
wave14:
    ld a,(iy)
    cp 24
    ret nc
    jp #5ed0
key14:
    ld a,(iy)
    cp 24
    ret nc
    jp #5ee3
; One age step per new row, not per interrupt. Saturate without wrap.
age14:
    ld hl,ages14
    ld b,24
.loop:
    res 7,(hl)
    bit 6,(hl)
    jr nz,.old
    inc (hl)
.old:
    inc hl
    djnz .loop
    ld a,(#6ffc)
    jp #5bf4

; S3M calls this point only for a valid new pitch (also delayed
; notes). A portamento, an empty cell and a note cut never take a slot.
attack14:
    ld (iy+5),a
    ld a,(iy+1)
    or a
    ret z
    ld a,(iy)
    cp 24
    jr c,.touch
    ; Prefer idle or silent slots. If saturated, protect the attacks
    ; of this row, then prefer older and quieter voices.
    push ix
    ld ix,owners14
    push bc
    ld b,24
    ld c,0
    ld e,0
.find:
    ld l,(ix+0)
    ld h,(ix+24)
    ld a,h
    or a
    jr z,.found
    ld a,l
    add a,6
    ld l,a
    jr nc,.level
    inc h
.level:
    ld a,(hl)
    or a
    jr z,.found
    ld d,a
    ld a,(ix+48)
    ; A voice just taken from another lane on this same row is
    ; protected, even when 32 equally loud notes arrive together.
    bit 7,a
    jr nz,.next
    or a
    jr z,.recent
    add a,a
    add a,66
    sub d
    jr .compare
.recent:
    ld a,65
    sub d
.compare:
    cp c
    jr c,.next
    ld c,a
    ld a,24
    sub b
    ld e,a
.next:
    inc ix
    djnz .find
    ld a,e
    jr .slot
.found:
    ld a,24
    sub b
.slot:
    pop bc
    pop ix
    ld (iy),a
    ld l,a
    ld h,high owners14
    ld e,(hl)
    push iy
    pop bc
    ld (hl),c
    ld a,l
    add a,24
    ld l,a
    ld d,(hl)
    ld (hl),b
    ld a,d
    or a
    jr z,.new
    ; Invalidate the previous owner before programming its slot.
    ld a,#ff
    ld (de),a
    ld a,(iy)
    add a,#68
    ld e,a
    ld d,0
    call #443e
    ld d,#80
.new:
    push de
    ; The new slot may contain a different instrument. Force the
    ; normal wave-number path and reset the physical level first.
    ld (iy+2),0
    xor a
    call #5eb7
    pop de
    ld a,(iy)
    jr .stamp
.touch:
    ld d,0
.stamp:
    add a,low ages14
    ld l,a
    ld h,high ages14
    ld (hl),d
    ld a,(iy+5)
    jp #5b31

fit14:
    ld a,(rt_files5+5)
    cp 16
    jr c,.done
    ld a,(rt_pg2)
    push af
    ld a,#0a
    call rt_map2
    call layout14
    pop af
    call rt_map2
.done:
    ld a,(#c020)
    ret
; The stock 2:1 converter rounds odd lengths up and transposes
; per instrument. Marked indices here are one-shot 8-bit PCM only.
short14:
    ld a,(iy)
    or a
    jp z,#6baa
    ld a,(ix+16)
    jp #6b40
; Nonsensical instrument numbers occasionally occur in real S3Ms.
; Do not index beyond the parapointer array. An omitted or invalid
; instrument leaves the previous instrument active.
guardIns14:
    ld a,(ix+1)
    or a
    ret z
    ld hl,maxIns14
    cp (hl)
    jp c,#57eb
    ret nz
    jp #57eb
maxIns14: db 0
emptyGap14:
    ld a,1
    ld (checkSilent14),a
    jp #6a9e
checkSilent14: db 0
count14:
    ld a,c
    or a
    jr nz,.count
    ld a,(checkSilent14)
    or a
    jp nz,#67d5
.count:
    ld a,c
    cp 25
    jp nc,wide14
    jp #6ad9
; TS-17. On entry HL points at this channel's optional pan byte.
; IX indexes the channel settings, DE and BC are live output cursors.
; The default table starts after both arrays of 16-bit parapointers.
pan17:
    ld a,(#c035)
    cp #fc
    jr nz,.fallback
    ; A short input cannot supply a default from the next memory area.
    ld a,(rt_files5+5)
    or a
    jr nz,.check
    push hl
    push de
    ld de,#c000
    or a
    sbc hl,de
    ld de,(rt_files5+3)
    or a
    sbc hl,de
    pop de
    pop hl
    jr nc,.fallback
.check:
    bit 5,(hl)
    jp nz,#53bf            ; explicit position, including literal zero
.fallback:
    ld a,(#c033)
    bit 7,a
    ld a,8
    ret z                  ; mono starts in the centre
    ld a,(ix+0)
    jp #53b7               ; stereo retains the normal left/right defaults
    assert $ <= #7c00
    ds #7c00-$,0
owners14: ds 48,0
ages14: ds 24,0
    ds #7c60-$,0
info14: db " ch | Instruments:",0
    ds #7c78-$,0
wideLabel14: db " ch | 24 voices | Ins:",0,0
patternLabel14: db " ch | Patterns | Ins:",0,0,0
empty14: ds 80,0
    assert $ <= #7d00
    ds #7d00-$,0
used14: ds 128,0
table14: dw 0
base14: ds 3
last14: ds 3
wrap14: db 0
size14: ds 3
choice14: dw 0
max14: dw 0
fitLabel14: db " ch | Fit 2:1 | Ins:",0,0,0,0
    ds #7e00-$,0
    ent
    assert $ <= #b800
    ds #b800-$,0

; Run before the time scanner. Files with just FF FF have no order
; list. Offer a sequential pattern preview in a private staged copy.
; Never infer an order from invalid indices or change a valid sequence.
orders14:
    xor a
    ld (preview14),a
    ld a,(prefs6+6)
    ld hl,prefs6+7
    cp (hl)
    ret z
    ld hl,rt_files5+5
    ld a,(hl)
    dec hl
    or (hl)
    cp 4
    jr nc,.size
    ld a,(rt_files5+5)
    or a
    ret z
.size:
    ld hl,(#c02c)
    ld de,#4353
    or a
    sbc hl,de
    ret nz
    ld hl,(#c02e)
    ld de,#4d52
    or a
    sbc hl,de
    ret nz
    ld hl,(#c020)
    dec hl
    dec hl
    ld a,h
    or l
    ret nz
    ld hl,(#c060)
    inc hl
    ld a,h
    or l
    ret nz
    ld hl,(#c024)
    ld a,h
    or a
    ret nz
    ld a,l
    dec a
    cp 100
    ret nc
    ld hl,(#c022)
    ld a,h
    or a
    ret nz
    ld a,l
    dec a
    cp 127
    ret nc
    ld a,(#c024)
    cp 3
    jr c,.fill
    ; Expand only into verified spare space before the first record.
    ; Include optional default panning when moving the tables.
    ld c,a
    ld a,(#c022)
    add a,c
    ld b,a
    ld l,a
    ld h,0
    add hl,hl
    ld a,(#c035)
    cp 252
    jr nz,.nopan
    ld de,32
    add hl,de
.nopan:
    push hl
    ld de,96
    add hl,de
    ld e,c
    ld d,0
    add hl,de
    push hl
    ld d,h
    ld e,l
    ld hl,#c062
.ptr:
    push bc
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld a,b
    or c
    jr z,.safe
    ld a,b
    or a
    jr nz,.safe
    push hl
    ld h,b
    ld l,c
    dup 4
    add hl,hl
    edup
    or a
    sbc hl,de
    pop hl
    jr c,.overlap
.safe:
    pop bc
    djnz .ptr
    pop hl
    ld de,#bfff
    add hl,de
    ex de,hl
    pop bc
    ld hl,#c061
    add hl,bc
    lddr
    ld a,(#c024)
    ld (#c020),a
.fill:
    ld a,(#c024)
    ld b,a
    ld hl,#c060
    xor a
.next:
    ld (hl),a
    inc hl
    inc a
    djnz .next
    ld (preview14),a
    ret
.overlap:
    pop bc
    pop hl
    pop hl
    ret

; Detect legacy writers whose low paragraph counter rolls over at
; 1 MiB. Never guess from a single pointer. Require unsigned mono
; PCM8, consecutive 16-byte aligned ranges, and exact EOF. No edits to
; the private headers until the whole sequence has passed validation.
nextIns14:
    ld hl,(table14)
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld (table14),hl
    ex de,hl
    dup 4
    add hl,hl
    edup
    ld de,#c000
    add hl,de
    push hl
    pop ix
    ret
firstIns14:
    ld hl,(#c020)
    ld de,#c060
    add hl,de
    ld (table14),hl
    ld a,(#c022)
    ld b,a
    ld iy,used14
    ret
layout14:
    ld a,(rt_files5+5)
    cp 32
    ret nc
    ld hl,(#c02a)
    dec hl
    dec hl
    ld a,h
    or l
    ret nz
    call firstIns14
    xor a
    ld (base14),a
    ld (base14+1),a
    ld (base14+2),a
    ld (wrap14),a
.walk:
    call nextIns14
    ld a,(ix)
    or a
    jp z,.more
    cp 1
    ret nz
    ld a,(ix+31)
    and #fe
    or (ix+13)
    or (ix+18)
    or (ix+19)
    or (ix+30)
    ret nz
    ld c,(ix+16)
    ld a,(ix+17)
    or c
    jr z,.more
    ld l,(ix+14)
    ld h,(ix+15)
    ld a,h
    or l
    ret z
    ld de,(base14)
    ld a,(base14+2)
    or e
    or d
    jr z,.first
    push hl
    or a
    sbc hl,de
    pop hl
    ret nz
.first:
    ld a,(base14+2)
    or a
    jr z,.shift
    ld a,(wrap14)
    or a
    jr nz,.shift
    ld a,b
    ld (wrap14),a
.shift:
    ld a,(base14+2)
    dup 4
    add hl,hl
    rla
    edup
    ld e,c
    ld d,(ix+17)
    add hl,de
    adc a,0
    cp 32
    ret nc
    ld (last14),hl
    ld (last14+2),a
    ld de,15
    add hl,de
    adc a,0
    dup 4
    srl a
    rr h
    rr l
    edup
    ld (base14),hl
    ld (base14+2),a
.more:
    dec b
    jp nz,.walk
    ld hl,(last14)
    ld de,(rt_files5+3)
    or a
    sbc hl,de
    ret nz
    ld a,(last14+2)
    ld hl,rt_files5+5
    cp (hl)
    ret nz
    ld a,(wrap14)
    or a
    jr z,.capacity
    call firstIns14
.patch:
    call nextIns14
    ld a,(wrap14)
    cp b
    jr c,.next
    ld a,(ix)
    or a
    jr z,.next
    ld a,(ix+16)
    or (ix+17)
    jr z,.next
    ld (ix+13),1
.next:
    djnz .patch
.capacity:
    ; Only at 1 MiB, and only if all referenced PCM won't fit.
    ; Leave smaller boards on the standard red RAM warning path.
    ld a,(ramlimit7)
    cp #30
    ret nz
    call firstIns14
    ld hl,#600
    ld (size14),hl
    xor a
    ld (size14+2),a
.sum:
    call nextIns14
    ld a,(iy)
    and (ix)
    jr z,.skip
    ld e,(ix+16)
    ld d,(ix+17)
    ld hl,(size14)
    ld a,(size14+2)
    add hl,de
    adc a,0
    ld de,2
    add hl,de
    adc a,0
    ld (size14),hl
    ld (size14+2),a
.skip:
    inc iy
    djnz .sum
.fit:
    ld a,(size14+2)
    cp 16
    ret c
    call firstIns14
    ld hl,0
    ld (max14),hl
    ld (choice14),hl
.find:
    call nextIns14
    ld a,(iy)
    cp 1
    jr nz,.skip2
    ld a,(ix)
    cp 1
    jr nz,.skip2
    ld a,(ix+31)
    or a
    jr nz,.skip2
    ld e,(ix+16)
    ld d,(ix+17)
    ld a,d
    cp 16
    jr c,.skip2
    ld hl,(max14)
    or a
    sbc hl,de
    jr nc,.skip2
    ld (max14),de
    ld (choice14),iy
.skip2:
    inc iy
    djnz .find
    ld hl,(choice14)
    ld a,h
    or l
    ret z
    ld (hl),2
    ld h,0
    ld de,#6c92
    add hl,de
    ld (hl),1
    ld hl,fitLabel14
    call label14
    ld de,(max14)
    srl d
    rr e
    ld hl,(size14)
    ld a,(size14+2)
    or a
    sbc hl,de
    sbc a,0
    ld (size14),hl
    ld (size14+2),a
    jr .fit
    assert $ <= #c000
