; Only search the directory containing the verified track. No global
; search and no reuse of an old bank after changing cards or folders.
parent6: dd 0
bank6:
    xor a
    ld (host6+8),a
    ld hl,0
    ld (host6+3),hl
    ld (host6+5),a
    ld a,(stage4)
    inc a
    ld (host6+7),a
    ld a,(fmt4)
    cp 37
    jr z,.choose
    cp 39
    ret nz
.choose:
    ld a,(right)
    or a
    jr z,.folder
    call pl_bank
    ld a,(cursor)
    call pl_path
    call resolve
    jp nz,bad_song
    ld hl,(current-8)
    ld de,(lastlba)
    or a
    sbc hl,de
    jp nz,bad_song
    ld hl,(current-6)
    ld de,(lastlba+2)
    or a
    sbc hl,de
    jp nz,bad_song
    ld hl,(current-4)
    push ix
    pop de
    or a
    sbc hl,de
    jp nz,bad_song
    jr .select
.folder:
    call fs_here
    ld (parent6),hl
    ld (parent6+2),de
.select:
    ld a,(fmt4)
    cp 37
    jr nz,.mbm
    call sibling6
    jr z,.got
    call header6
    ret nz
    jr .got
.mbm:
    call header6
    jr z,.got
    call sibling6
    ret nz
.got:
    ld l,(ix+28)
    ld h,(ix+29)
    ld (host6+3),hl
    ld a,(ix+31)
    or a
    jp nz,bad_song
    ld a,(ix+30)
    cp 16
    jp nc,bad_song
    ld (host6+5),a
    ld e,a
    or h
    or l
    jp z,bad_song
    ld a,h
    or l
    jr nz,.size
    dec e
.size:
    dec hl
    ld l,h
    ld h,e
    srl h
    rr l
    inc hl
    ld (sectors4),hl
    call fs_cluster
    call start_cluster
    ld a,(host6+7)
    ld (host6+8),a
    ld de,0
.next:
    call check_cancel
    push de
    call nextsector
    jp c,bad_song
    pop de
    ld a,d
    or e
    jr nz,.ready
    ld hl,host6+7
    ld a,(scratch5)
    add a,68
    cp (hl)
    jp c,bad_song
    jp z,bad_song
    ld a,(hl)
    inc (hl)
    ld bc,#13af
    out (c),a
    ld de,#c000
.ready:
    ld hl,blk
    ld bc,512
    ldir
    ld hl,(sectors4)
    dec hl
    ld (sectors4),hl
    ld a,h
    or l
    jr nz,.next
    ret
header6:
    ld bc,#13af
    ld a,(host6+6)
    out (c),a
    ld hl,#c114
    ld de,.mwk
    ld a,(fmt4)
    cp 37
    jr z,.build
    ld hl,#c140
    ld de,.mbk
.build:
    push de
    ld de,fs_name
    ld b,8
.name:
    ld a,(hl)
    inc hl
    or a
    jr z,.pad
    cp ' '
    jr z,.pad
    cp 'a'
    jr c,.next
    cp 'z'+1
    jr nc,.next
    sub 32
.next:
    ld (de),a
    inc de
    djnz .name
    jr .ext
.pad:
    ld a,32
.fill:
    ld (de),a
    inc de
    djnz .fill
.ext:
    pop hl
    ld bc,3
    ldir
    call origin6
    ld bc,fs_name
    call fs_find
    ret nz
    bit 4,(ix+11)
    ret
.mwk: db "MWK"
.mbk: db "MBK"
origin6:
    ld hl,(parent6)
    ld de,(parent6+2)
    ret
sibling6:
    call origin6
    call start_cluster
    xor a
    ld (lfnpart),a
    ld hl,0
    ld (fs_limit),hl
.sector:
    ld hl,(fs_limit)
    dec hl
    ld (fs_limit),hl
    ld a,h
    or l
    jp z,io_error
    call check_cancel
    call nextsector
    jp c,invalid_gpl
    ld ix,blk
.row:
    ld a,(ix+0)
    or a
    jp z,invalid_gpl
    cp #e5
    jr z,.skip
    ld a,(ix+11)
    cp 15
    jr nz,.short
    call lfn
    jr .next
.short:
    and 24
    jr nz,.skip
    call get_name
    ld a,(current+9)
    ld hl,namelen
    cp (hl)
    jr nz,.skip
    dec a
    ld b,a
    ld de,selected_name
    ld hl,namebuf
.match:
    push hl
    ld l,(hl)
    ld h,high fold
    ld c,(hl)
    ld a,(de)
    ld l,a
    ld a,(hl)
    cp c
    pop hl
    jr nz,.skip
    inc hl
    inc de
    djnz .match
    ld a,(hl)
    or #20
    cp 'k'
    ret z
.skip:
    xor a
    ld (lfnpart),a
.next:
    ld bc,32
    add ix,bc
    ld a,ixh
    cp high (blk+512)
    jr c,.row
    jr .sector

nodec7: db "MP3 requires NeoGS with a compatible decoder.",0
bad7: db "Invalid or unsupported track.",0
read7: db "Read error.",0
orders13: db "S3M has no playable orders.",0
pattern13: db "Missing S3M pattern data.",0
voices13: db "S3M uses over 24 PCM channels.",0
sample13: db "S3M sample exceeds file.",0
mtcread17b: db "MTC read error",0
