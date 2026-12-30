; Extend only the ephemeral program uploaded by the MP3 slot. The GS
; ROM and the contents of the SD card never change. An extra request
; reads a cached SCI_DECODE_TIME byte. Command 6 still reports HDAT.
gsPatch8:
    ld hl,gsEnd8-#4000
    ld (#4ab5),hl
    ld a,#cd
    ld (#4ada),a
    ld hl,sendMain8
    ld (#4adb),hl
    ld (#4ae9),a
    ld hl,sendExt8
    ld (#4aea),hl
    ld a,#c3
    ld (#51eb),a
    ld hl,gsCmd8
    ld (#51ec),hl
    ld (#520c),a
    ld hl,gsPause8
    ld (#520d),hl
    ret
sendMain8:
    ld hl,#4e8a
    ld de,#03f4
    ret
sendExt8:
    ld hl,gsExtra8
    ld de,gsEnd8-#43f4
.send:
    outi
    call #5a49
    dec de
    ld a,d
    or e
    jr nz,.send
    ld hl,#4000
    ret
gsExtra8:
    disp #43f4
gsCmd8:
    cp 8
    jp c,#4365                 ; original 0..7 dispatch
    jr nz,.limited
    ld a,#7f                   ; H is always >= 80h
    jr .save
.limited:
    sub #10
    jp c,#4386
    jp m,#4386
    or #80
.save:
    ld (gsLimit8),a
    out (#05),a
    ld a,(gsSec8)
    call #43d8
    ld a,(#43e0)
    or a
    ret nz
    ld a,(gsLimit8)
    ld (#40a7),a
    ; Command dispatch runs with IRQ disabled. Reply first, then sample
    ; the decoder for the next poll, preserving both ring pointers.
    in a,(#12)
    rrca
    ret nc
    push bc
    push hl
    push de
    ld l,4
    call #42e0
    ld a,e
    ld (gsSec8),a
    pop de
    pop hl
    pop bc
    ret
gsPause8:
    ld (#43e0),a
    or a
    ld a,(gsLimit8)
    jr z,.resume
    ld a,h
.resume:
    ld (#40a7),a
    ret
gsSec8: db 0
gsLimit8: db #7f
gsEnd8:
    ent
    assert gsEnd8 < #5000

; Limit only the handoff from the full GS ring to the decoder.
; A credit denotes a complete 256-byte data page, not another disk read.
grant8:
    ld a,(final8)
    cp 2
    jr z,.open
    or a
    jr z,.normal
    ld a,(credit8)
    ld hl,finalPage8
    cp (hl)
    jr z,.open
.normal:
    ld a,(age8)
    cp 80
    jr nc,.open
    ld a,(broken8)
    cp 2
    jr nc,.open
    ld a,(lead8)
    or a
    jp m,.go
    cp 21
    jr nc,.send
.go:
    ld a,(credit8)
    ld b,a
    ld a,(sent8)
    cp b
    jr z,.send
    ld l,b
    ld h,high pageFrames8
    ld a,(hl)
    ld (hl),0
    ld hl,lead8
    add a,(hl)
    ld (hl),a
    ld hl,credit8
    inc (hl)
    jr grant8
.send:
    ld a,(credit8)
    and #7f
    add a,#10
    ret
.open:
    ld a,2
    ld (final8),a
    ld a,8
    ret
sampleTime8:
    ld a,(poll8)
    dec a
    ld (poll8),a
    ret nz
    ld a,2
    ld (poll8),a
    push de
    call grant8
    out (#bb),a
    call #5a3f
    call #5a53
    in a,(#b3)
    ld (device8),a
    pop de
    ret

; Interpolate within the last decoder second using the guest tick.
; Once per second the decoder is authoritative, including byte wrap.
; Keep a bounded fallback when the counter is unavailable.
audioTime8:
    ld a,(device8)
    ld hl,previous8
    sub (hl)
    jr z,.same
    cp 128
    jr nc,.same
    cp 5
    jr c,.forward
    ld a,4
.forward:
    ld c,a
    add a,(hl)
    ld (hl),a
    ld a,(subsecond8)
    neg
    ld e,a
    ld a,c
    ld b,a
    ld a,e
.more:
    add a,50
    djnz .more
    ld e,a
    xor a
    ld (age8),a
    ld (subsecond8),a
    jr .limit
.same:
    ld a,(age8)
    cp 155
    jr nc,.fallback
    inc a
    ld (age8),a
    ld a,(subsecond8)
    add a,e
    cp 50
    jr c,.store
    ld a,49
.store:
    ld hl,subsecond8
    ld c,(hl)
    ld (hl),a
    sub c
    ld e,a
    jr .limit
.fallback:
    ld a,(subsecond8)
    add a,e
    cp 50
    jr c,.keep
    sub 50
    ld hl,previous8
    inc (hl)
.keep:
    ld (subsecond8),a
.limit:
    ; Only a structurally known end can bound the display. Never
    ; terminate the track by this value. End-of-play is driver-owned.
    ld a,(approx8)
    or a
    ret nz
    ld hl,(ticks)
    ld a,(tick_hi4)
    or h
    or l
    ret z
    ld bc,(played)
    or a
    sbc hl,bc
    ld a,(tick_hi4)
    ld b,a
    ld a,(play_hi4)
    ld c,a
    ld a,b
    sbc a,c
    jr c,.zero
    or h
    ret nz
    ld a,l
    cp e
    ret nc
    ld e,a
    ret
.zero:
    ld e,0
    ret
