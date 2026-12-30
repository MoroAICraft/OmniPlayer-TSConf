; Link: this relocates to 4000, then resolves the stored short components
; against the newly mounted FAT, never a remembered physical sector.
    include "libend.inc"
    org #8000
    di
    ld sp,#7fff
    ld bc,#2aaf
    xor a
    out (c),a
    ld b,#11
    ld a,#20
    out (c),a
    ld hl,reloc
    ld de,#4000
    ld bc,2560-(reloc-#8000)
    ldir
    jp #4000
    ds #8020-$,0
reloc:
    disp #4000
    ld bc,#13af
    ld a,#23
    out (c),a
    call check_record
    call mount
    ld a,(link_path+8)
    or a
    jr nz,.nested
    call fs_root
    jr .player
.nested:
    dec a
    cp 31
    jp nc,io_error
    inc a
    ld (depth),a
    ld bc,link_path+9
    call fs_root
.open:
    push bc
    call fs_find
    jp nz,io_error
    bit 4,(ix+11)
    jp z,io_error
    call fs_cluster
    pop bc
    push hl
    ld hl,11
    add hl,bc
    ld b,h
    ld c,l
    pop hl
    ld a,(depth)
    dec a
    ld (depth),a
    jr nz,.open
.player:
    ld bc,filename
    call fs_find
    jp nz,io_error
    bit 4,(ix+11)
    jp nz,io_error
    call fs_cluster
    call start_cluster
    call sector
    ld de,blk
    ld hl,signature03
    ld b,44
    call compare
    jp nz,io_error
    ld hl,blk+256
    ld de,descriptor
    ld b,4
    call compare
    jp nz,io_error
    ld a,(blk+261)
    cp 35
    jp nz,io_error
    ld a,(blk+260)
    cp 31
    jp nz,io_error
    inc a
    ld (pages),a
    call sector
    ld de,#8000
    ld b,32
    call copy
    ld a,(pages)
    ld b,a
    ld de,#c000
    call copy
    ld hl,#c000
    ld de,magic
    ld b,6
    call compare
    jp nz,io_error
    ld a,#bc
.library:
    push af
    ld bc,#13af
    out (c),a
    ld de,#c000
    ld b,32
    call copy
    pop af
    inc a
    cp #d0
    jr nz,.test
    ld a,#d4
.test:
    cp #ac
    jp z,#8000
    cp libend5
    jr c,.library
    ld a,#98
    jr .library
copy:
    push de
    push bc
    call sector
    pop bc
    pop de
    push bc
    ld hl,blk
    ld bc,512
    ldir
    pop bc
    djnz copy
    ret
sector:
    call nextsector
    jp c,io_error
    ret
signature03:
    db "OmniPlayer TS-07 / MoroAICraft"
    ds 32-($-signature03),0
    db "SpectrumProg"
descriptor: db 0,31,2,0
magic: db "OMNI03"
depth: db 0
pages: db 0
filename: db "OMNI    SPG"
disk_id: db 0
bootid equ #6f20
lastlba: dd 0
pathptr equ pathstack
check_alias:
lfn: ret
ide_read:
ide_mount:
io_error:
    di
    call release_sd
    ld bc,#00af
    xor a
    out (c),a
    ld b,1
    ld a,#20
    out (c),a
    ld hl,#5800
    ld de,#5801
    ld bc,767
    ld (hl),0
    ldir
    ld hl,#59ac
    ld b,9
.fill:
    ld (hl),#57
    inc hl
    djnz .fill
    ld hl,errart
    ld de,#48ac
    ld b,8
.print:
    push bc
    push de
    ld bc,9
    ldir
    pop de
    inc d
    pop bc
    djnz .print
.lock:
    jr .lock
errart: incbin "errart.bin"
    include "reader.inc"
check_record:
    ld hl,link_path
    ld de,link_id
    ld b,8
    call compare
    jp nz,io_error
    ld hl,link_path
    ld de,#ffff
    ld bc,510
.loop:
    ld a,(hl)
    xor d
    ld d,a
    push bc
    ld b,8
.bit:
    sla e
    rl d
    jr nc,.skip
    ld a,d
    xor #10
    ld d,a
    ld a,e
    xor #21
    ld e,a
.skip:
    djnz .bit
    pop bc
    inc hl
    dec bc
    ld a,b
    or c
    jr nz,.loop
    ld hl,(link_path+510)
    or a
    sbc hl,de
    ret z
    jp io_error
link_id: db "OPLINK07"
    assert $ <= #47e0
    ds #47e0-$,0
link_path:
    ent
