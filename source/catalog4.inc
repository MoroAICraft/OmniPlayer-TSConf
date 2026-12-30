;; Shared directory / playlist / launch classification. Return Z and A=index.
accept_media:
    ld a,(namelen)
    cp 4
    jr c,.track
    ld h,high namebuf
    ld l,a
    dec l
    call gpl_suffix
    ret z
.track:
accepted_track:
    ld a,(namelen)
    ld hl,namebuf
    jr classify
selected_type:
    ld a,(current+9)
    ld hl,selected_name
classify:
    cp 4
    jr c,.no
    ld c,a
    ld b,0
    add hl,bc
    dec hl
    call .fold
    ld e,a
    dec hl
    call .fold
    ld d,a
    dec hl
    call .fold
    cp '.'
    jr z,.two
    dec hl
    ld c,a
    ld a,(hl)
    cp '.'
    jr z,.find
    ; 4-letter XPSG and YPSG. Exact suffix, no other truncation.
    ld a,e
    cp 'g'
    jr nz,.no
    ld a,d
    cp 's'
    jr nz,.no
    ld a,c
    cp 'p'
    jr nz,.no
    call .fold
    cp 'x'
    jr z,.long
    cp 'y'
    jr nz,.no
.long:
    ld c,a
    ld de,'p'*256+'s'
    dec hl
    ld a,(hl)
    cp '.'
    jr nz,.no
    jr .find
.two:
    ld c,d
    ld d,e
    ld e,0
.find:
    ld hl,formats4
    ld b,43
.next:
    ld a,(hl)
    cp c
    jr nz,.first
    inc hl
    ld a,(hl)
    cp d
    jr nz,.second
    inc hl
    ld a,(hl)
    cp e
    jr z,.yes
    jr .last
.first:
    inc hl
.second:
    inc hl
.last:
    inc hl
    djnz .next
.no:
    ld a,1
    or a
    ret
.fold:
    ld a,(hl)
    cp 'A'
    ret c
    cp 'Z'+1
    ret nc
    add a,32
    ret
.yes:
    ld a,43
    sub b
    cp 20
    jr c,.old
    inc a
.old:
    cp a
    ret
formats4: db "pt3pt2ts",0,"ascstcstpsqtpt1gtrflspscftcay",0,"fxmfuraycsngsnd128sks"
    db "psgvtxxpsypsym",0,"fymvt2"
    db "saacoptfmtfctfdtfemtcvgmvgzmwmmfmmbm"
    db "midmods3mmp3"
    assert $-formats4 == 129

load_track:
    xor a
    ld (layout),a
    ld (part4),a
    ld (dual4),a
    call selected_type
    jp nz,bad_song
    ld (fmt4),a
    ld (kind4),a
    or a
    jr nz,load_engine
    ld hl,(current+5)
    ld de,#3e01
    or a
    sbc hl,de
    jr nc,.large
    ld a,(lastfmt4)
    or a
    jp nz,load_pt
    ld a,(savedlay4)
    ld (layout),a
    jp load_pt
.large:
    ld a,20
    ld (fmt4),a
load_engine:
    ld a,(fmt4)
    cp 41
    jr c,.staged
    cp 43
    jr nc,.drive
    ld hl,(current+7)
    ld a,h
    or a
    jr nz,.drive
    ld a,l
    cp 16
    jr c,.staged
.drive:
    call strip_busy
    ld a,(backup+pool-state)
    ld (host6+6),a
    dec a
    ld (stage4),a
    jp .loaded
.staged:
    ; Single-pass staging, end padding zeroed. No program writes to disk.
    ld hl,(current+7)
    ld a,(fmt4)
    cp 21
    jr c,.small
    call stage_limit18c
    jr .checked
.toobig: db "VGM >= 1520 KiB.",0
    ds #1bc-$,0
.checked:
    or a
    jr z,.small
    ld e,a
    ld hl,(current+5)
    ld a,h
    or l
    jr nz,.count
    dec e
    jr .count
.small:
    ld e,0
    ld a,h
    or l
    jp nz,bad_song
    ld hl,(current+5)
    ld a,h
    or a
    jr nz,.size
    ld a,l
    cp 16
    jp c,bad_song
.size:
.count:
    dec hl
    ld l,h
    ld h,e
    srl h
    rr l
    inc hl
    ld (sectors4),hl
    ld hl,(current+1)
    ld de,(current+3)
    call start_cluster
    ld a,(fmt4)
    cp 21
    ld a,#df
    jr c,.stage
    call strip_busy
    ld a,(fmt4)
    call stage_class8
    ld a,#d3
    jr c,.stage
    ; Stage in the inactive, invalidated 68-page directory arena.
    ld a,(backup+pool-state)
    ld (host6+6),a
    ld (scratch5),a
    ld a,#ff
    ld (backup+level-state),a
    xor a
    ld (backup+has_content-state),a
    ld a,(scratch5)
    dec a
.stage:
    ld (stage4),a
    call stage_begin7a
    ld de,0
.more:
    ld a,d
    or e
    jr nz,.read
    call stage_page18c
    ld bc,#13af
    out (c),a
    ld de,#c000
.read:
    call check_cancel
    call stage_read7a
    jp c,bad_song
    ld hl,(sectors4)
    dec hl
    ld (sectors4),hl
    ld a,h
    or l
    jr nz,.more
    ld hl,(current+5)
    ld a,h
    and 1
    or l
    jr z,.loaded
    ld a,h
    and 1
    ld h,a
    ex de,hl
    dec h
    dec h
    add hl,de
    xor a
.zero:
    ld (hl),a
    inc hl
    bit 0,h
    jr nz,.zero
    inc l
    dec l
    jr nz,.zero
.loaded:
    ld a,(fmt4)
    cp 21
    jr c,.ready
    ld a,(backup+pool-state)
    ld (scratch5),a
    ld a,#ff
    ld (backup+level-state),a
    xor a
    ld (backup+has_content-state),a
.ready:
    call prepare6
    ld a,(right)
    or a
    ld a,3
    jr z,.left
    ld a,47
.left:
    ld (busy_col),a
    call open8
    push af
    call clear_band
    pop af
    ret z
failed4:
    call quiet4
    call mute_one
    ld a,(cancel4)
    or a
    jp z,bad_song
    ld a,'X'
    ld (lastkey),a
    jp restore_browser
vt_limit5: db "VT2 needs one or two PSGs and a supported tick rate.",0
    ds #2e2-$,0
stage4: db 0
sectors4: dw 0
