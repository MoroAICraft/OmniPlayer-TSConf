; #D1:8000 is the first MPEG header, after any leading ID3v2 tag.
identify8b:
    xor a
    ld hl,stat8
    ld de,stat8+1
    ld bc,statEnd8-stat8-1
    ld (hl),a
    ldir
    ld hl,pageFrames8
    ld de,pageFrames8+1
    ld bc,255
    ld (hl),a
    ldir
    ld hl,(io7_pos)
    ld de,300
    or a
    sbc hl,de
    ld (gap8),hl
    ld hl,(io7_pos+2)
    ld de,0
    sbc hl,de
    ld (gap8+2),hl
    ld a,(#8001)
    and #fe
    ld (spec8),a
    and #18
    ld de,57600                 ; 1152 samples per frame, 50 UI ticks/s
    ld b,0
    cp #18
    jr z,.rate
    ld de,28800                 ; MPEG2/2.5, 576 samples
    ld b,3
    or a
    jr nz,.rate
    ld b,6
.rate:
    ld (inc8),de
    ld a,(#8002)
    and 12
    rrca
    rrca
    add a,b
    ld (index8),a
    ld l,a
    ld h,0
    add hl,hl
    push hl
    ld de,rates8
    add hl,de
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (sr8),de
    pop hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,frameLens8
    add hl,de
    ld (row8),hl
    ld a,(#8003)
    rlca
    rlca
    and 3
    ld (mode8),a
    ld hl,#800d
    ld a,(index8)
    cp 3
    jr c,.mpeg1
    ld a,(mode8)
    cp 3
    jr z,.marker
.side17:
    ld hl,#8015
    jr .marker
.mpeg1:
    ld a,(mode8)
    cp 3
    jr z,.side17
    ld hl,#8024
.marker:
    ld de,.xing
    push hl
    call .match
    pop hl
    jr z,.vbr
    ld de,.info
    call .match
    jr z,.tag
    ld hl,#8024
    ld de,.vbri
    call .match
    jr nz,.plain
    ld a,1
    ld (variable8),a
    jr .plain
.vbr:
    ld a,1
    ld (variable8),a
.tag:
    ld a,1
    ld (skipTag8),a
    ret
.plain:
    ld a,(#8002)
    jp setRate8
.match:
    ld b,4
    jp header7.compare
.xing: db "Xing"
.info: db "Info"
.vbri: db "VBRI"
; #D0 guest only. Track data pages going into the GS ring.
detail8b:
    ld hl,read8b
    ld (#4a1a),hl
    ld hl,sentPage8
    ld (#47c2),hl
    ld a,1
    ld (poll8),a
    ld hl,info8buf
    ld (info7),hl
    jp makeInfo8
sentPage8:
    push hl
    ld hl,sent8
    inc (hl)
    pop hl
    jp #586e
