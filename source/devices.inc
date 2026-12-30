; Standard TS-Conf wiring only. Leave both IDE channels untouched until
; explicit confirmation. #10/#11 are the low and high data bytes.
disk_id: db 0
drv_choice: db 0
probing: db 0
device_label:
    ld de,sdlabel
    ld a,(disk_id)
    or a
    jr z,.show
    ld de,ide1
    dec a
    jr z,.show
    ld de,ide2
.show:
    ld hl,#4202
    ld c,9
    call print
    ld hl,#4202
    ld b,4
caption_ink:
    ld de,counter_codes-32
.loop:
    ld a,(hl)
    cp 32
    jr c,.next
    cp 128
    jr nc,.next
    push hl
    ld l,a
    ld h,0
    add hl,de
    ld a,(hl)
    pop hl
    ld (hl),a
.next:
    inc l
    djnz .loop
    ret
counter_codes: incbin "counter.bin"
root_label:
    ld de,rootlabel
    ld a,(disk_id)
    or a
    jr z,.show
    ld de,root1
    dec a
    jr z,.show
    ld de,root2
.show:
    ld hl,#4303
    ld c,11
    jp print
drive_letter:
    ld a,(disk_id)
    or a
    ld a,'M'
    ret z
    ld a,(disk_id)
    dec a
    ld a,'E'
    ret z
    ld a,'I'
    ret
ide1: db "IDE1",0
ide2: db "IDE2",0
root1: db " E:/",0
root2: db " I:/",0
drive_menu:
    ld sp,#7fff
    call cd8_check
    ld (ide_blocked),a
    ld a,(disk_id)
    ld (drv_choice),a
    ld hl,#4a0f
    ld d,15
    ld b,60
    call erase_rect
    ld hl,#4a0f
    ld bc,#3c0b
    ld de,#0d01
    call box
    labelat 18,10,9,drive_title
    labelat 20,18,5,drive_explain
    ld a,(ide_blocked)
    or a
    jr z,.standard
    labelat 20,18,12,drive_blocked
    labelat 20,19,5,drive_sd
    jr .ready
.standard:
    labelat 20,19,5,drive_note
.ready:
    labelat 20,22,#90,k_enter
    labelat 25,22,7,k_open
    labelat 55,22,#90,k_back
    labelat 58,22,7,q_cancel
.draw:
    ld hl,#4d14
    ld de,drive_text
    ld b,3
.row:
    push bc
    push hl
    ld a,3
    sub b
    ld b,a
    ld a,(drv_choice)
    cp b
    ld c,7
    jr z,.mark
    ld a,(ide_blocked)
    or a
    jr z,.show
    ld c,5
    jr .show
.mark:
    ld c,#8f
.show:
    call print
    inc de
    pop hl
    inc h
    pop bc
    djnz .row
.key:
    call wait_frame
    call readkey
    cp 'X'
    jp z,redraw_pair
    cp 'E'
    jr z,.select
    ld b,a
    ld a,(ide_blocked)
    or a
    jr nz,.key
    ld a,b
    cp 'D'
    jr z,.down
    cp 'U'
    jr nz,.key
    ld a,(drv_choice)
    or a
    jr nz,.up
    ld a,3
.up:
    dec a
    jr .save
.down:
    ld a,(drv_choice)
    inc a
    cp 3
    jr c,.save
    xor a
.save:
    ld (drv_choice),a
    jr .draw
.select:
    ld a,(drv_choice)
    or a
    jr z,.probe
    ld a,(ide_blocked)
    or a
    jp nz,redraw_pair
    ld de,ide_confirm
    call confirm
    jp nz,redraw_pair
.probe:
    ld hl,block_mode
    ld de,saved_mount
    ld bc,mount_end-block_mode
    ldir
    ld hl,bootid
    ld bc,90
    ldir
    ld hl,pathstack
    ld bc,4
    ldir
    ld a,(disk_id)
    ld (de),a
    ld a,1
    ld (probing),a
    ld a,(drv_choice)
    ld (disk_id),a
    call mount
    xor a
    ld (probing),a
    jp go
probe_failed:
    ld sp,#7fff
    xor a
    ld (probing),a
    ld hl,saved_mount
    ld de,block_mode
    ld bc,mount_end-block_mode
    ldir
    ld de,bootid
    ld bc,90
    ldir
    ld de,pathstack
    ld bc,4
    ldir
    ld a,(hl)
    ld (disk_id),a
    ld hl,#ffff
    ld (cached),hl
    ld (cached+2),hl
    ld de,drive_missing
    jp panel_notice
saved_mount: ds mount_end-block_mode+95
drive_title: db " Drives ",0
drive_text:
    db " M   SD1         Z-Controller     FAT32 ",0
    db " E   IDE Master  HDD / CF         FAT32 ",0
    db " I   IDE Slave   HDD / CF         FAT32 ",0
drive_explain: db "IDE is read only. Save playlists on SD1.",0
drive_note: db "With VDAC or an unknown interface use SD1.",0
ide_confirm: db "Standard IDE without VDAC? Y to open read only.",0
drive_missing: db "No accessible FAT32 partition on this drive.",0
ide_select:
    ld a,(disk_id)
    dec a
    ld a,#e0
    jr z,.master
    ld a,#f0
.master:
    or b
    out (#d0),a
    nop
    nop
    nop
    nop
    ret
ide_mount:
    ld b,0
    call ide_select
    call ata_idle
    xor a
    out (#50),a
    out (#70),a
    out (#90),a
    out (#b0),a
    ld a,#ec
    out (#f0),a
    call ata_drq
    ld hl,blk
    call ata_data
    ld a,(blk+99)
    bit 1,a
    jp z,io_error
    jp mount_ready
ata_idle:
    ld bc,0
.loop:
    in a,(#f0)
    cp 255
    jp z,io_error
    and #c8
    cp #40
    ret z
    dec bc
    ld a,b
    or c
    jr nz,.loop
    jp io_error
ata_drq:
    ld bc,0
.loop:
    in a,(#f0)
    bit 7,a
    jr nz,.retry
    bit 0,a
    jp nz,io_error
    bit 5,a
    jp nz,io_error
    bit 3,a
    ret nz
.retry:
    dec bc
    ld a,b
    or c
    jr nz,.loop
    jp io_error
ide_read:
    ld a,d
    cp 16
    jp nc,io_error
    ld b,d
    call ide_select
    call ata_idle
    ld a,1
    out (#50),a
    ld a,l
    out (#70),a
    ld a,h
    out (#90),a
    ld a,e
    out (#b0),a
    ld a,#20
    out (#f0),a
    call ata_drq
    ld hl,(sbuf)
ata_data:
    ld b,0
.word:
    in a,(#10)
    ld (hl),a
    inc hl
    in a,(#11)
    ld (hl),a
    inc hl
    djnz .word
    jp ata_idle
ide_blocked: db 0
drive_blocked: db "IDE disabled for VDAC or an unknown interface.      ",0
drive_sd: db "Use SD1 to open music and playlists.",0
