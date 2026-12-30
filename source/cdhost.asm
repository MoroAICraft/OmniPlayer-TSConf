; Separate TS adapter. C000..E7FF only stages single-sector FAT32 updates.
; E800..FFFF stays mapped while #06 (CD) and #23 (FAT) alternate at 0000.
    org #e800
    include "cdlabels.inc"
    assert staging == #c000 && info_buf+512 <= #e800
    jp cd_enter
    jp cd_frame
    jp cd_clock
    jp cd_cls
    jp cd_xy
    jp cd_color
    jp cd_char
    jp cd_readkey
    jp cd_load
    jp cd_save
    jp cd_modes
    assert $ == #e821
    jp cd_io_failed
cd_enter:
    di
    call cd8_check
    jr nz,.unavailable
    call ps_init
    call cd_release
    ld hl,0
    ld (cd_time),hl
    xor a
    ld (cd_prev),a
    ld (cd_temp),a
    call cd_bank
    call #0100
    push af
    call cd_menu
    call cd_release
    pop af
    or a
    jr z,.return
    ld de,cd_warning
    call cd_notice
.return:
    ld a,(cd8_solo)
    or a
    jp nz,cd_bios
    xor a
    ld (lastkey),a
    call ps_init
    ld a,(disk_id)
    or a
    jr z,.verify
    call cd8_check
    jr z,.verify
    xor a
    ld (disk_id),a
    jp go
.verify:
    ; This also reselects an IDE disk after ATAPI has selected its neighbour.
    ld a,2
    ld (cd8_io),a
    call verify_volume
    xor a
    ld (cd8_io),a
    jp redraw_pair
.unavailable:
    ld a,(cd8_solo)
    or a
    jp z,redraw_pair
    call ps_init
    ld de,cd_blocked
    call cd_notice
    jp cd_bios
cd_notice:
    push de
    call wipe
    ld hl,#4d0c
    ld bc,#420b
    ld de,#0801
    call box
    pop de
    ld hl,#5010
    ld c,15
    call print
    ld hl,#5310
    ld de,cd_exittext
    ld c,9
    call print
    call cd_release
.wait:
    call wait_frame
    call cd_raw
    cp 27
    jr z,cd_release
    cp 'q'
    jr nz,.wait
cd_release:
    call wait_frame
    call cd_raw
    or a
    jr nz,cd_release
    ret
cd_warning: db "CD stop not confirmed. Check the drive.",0
cd_blocked: db "IDE unavailable. Check TS-Conf hardware / VDAC.",0
cd_exittext: db "Esc / Q   Continue",0
cd_bios:
    ; An SPG owns the machine. Re-enter boot ROM 0 from the stable 8000 window.
    jp cd8_bios
cd_bank:
    ld a,6
    jr cd_map
cd_menu:
    ld a,#23
cd_map:
    ld bc,#10af
    out (c),a
    ret
cd_time: dw 0
cd_frame:
    call wait_frame
    ld hl,(cd_time)
    inc hl
    ld (cd_time),hl
    ret
cd_clock:
    ld hl,(cd_time)
    ld de,0
    ret
cd_prev: db 0
cd_repeat: db 0
cd_modes:
    ld a,#fd
    in a,(#fe)
    cpl
    and 1
    ld e,a
    ld a,#fb
    in a,(#fe)
    cpl
    and 8
    or e
    ret
cd_readkey:
    call cd_raw
    ld hl,cd_prev
    cp (hl)
    jr nz,.new
    cp 248
    jr c,.none
    ld hl,cd_repeat
    dec (hl)
    jr nz,.none
    ld (hl),12
    ret
.new:
    ld (hl),a
    ld hl,cd_repeat
    ld (hl),17
    ret
.none:
    xor a
    ret
cd_raw:
    ; Distinguish digits from arrows, and letters D/E from Down/Enter.
    call pskey
    or a
    jr nz,.ps
    ld a,#fe
    in a,(#fe)
    bit 0,a
    jr z,.shift
    ld a,#7f
    in a,(#fe)
    bit 1,a
    jr nz,.matrix
    ld a,#df
    in a,(#fe)
    bit 2,a
    ld a,'<'
    ret z
    ld a,#df
    in a,(#fe)
    bit 3,a
    ld a,'>'
    ret z
.matrix:
    call letter
    cp 'E'
    jr z,.enter
    and #7f
    ret
.shift:
    ld a,#f7
    in a,(#fe)
    bit 0,a
    jr z,.esc
    bit 4,a
    jr z,.left
    ld a,#ef
    in a,(#fe)
    bit 0,a
    jr z,.back
    bit 4,a
    jr z,.down
    bit 3,a
    jr z,.up
    bit 2,a
    jr z,.right
    xor a
    ret
.ps:
    cp 'X'
    jr z,.esc
    cp 'B'
    jr z,.back
    cp 'E'
    jr z,.enter
    cp 'U'
    jr z,.up
    cp 'D'
    jr z,.down
    cp 'L'
    jr z,.left
    cp 'N'
    jr z,.right
    xor a
    ret
.esc:
    ld a,27
    ret
.back:
    ld a,8
    ret
.enter:
    ld a,13
    ret
.left:
    ld a,248
    ret
.down:
    ld a,249
    ret
.up:
    ld a,250
    ret
.right:
    ld a,251
    ret

; Map CDPlay's logical rows to the same 90x36 text surface as the browser.
cd_rows: db 1,2,5,6,8,10,11,12,13,14,15,16,17,18,19,21,22,24,25,26,28,29,30,31,33
cd_posxy: dw 0
cd_attr: db 7
cd_xy:
    ld a,e
    add a,5
    ld e,d
    ld d,0
    ld hl,cd_rows
    add hl,de
    ld h,(hl)
    set 6,h
    ld l,a
    ld (cd_posxy),hl
    ret
cd_color:
    ld c,15
    cp 7
    jr z,.save
    cp 103
    jr z,.save
    ld c,#8f
    cp 188
    jr z,.save
    ld c,#90
    cp 69
    jr z,.save
    ld c,11
    cp 70
    jr z,.save
    ld c,7
    cp 223
    jr z,.save
    ld c,9
.save:
    ld a,c
    ld (cd_attr),a
    ret
cd_char:
    push hl
    ld a,(cd_attr)
    ld c,a
    ld a,l
    cp 251
    jr nz,.fill
    ld a,'x'
.fill:
    cp 219
    jr nz,.draw
    xor a
    ld c,9
.draw:
    ld hl,(cd_posxy)
    call put
    ld (cd_posxy),hl
    pop de
    ret
cd_cls:
    call wipe
    ld hl,#4124
    ld de,cd_title
    ld c,9
    call print
    ld hl,#430c
    ld bc,#420b
    ld de,#1101
    call box
    ld hl,#480c
    ld c,11
    ld a,7
    call put
    ld b,64
    ld a,1
    call fill
    ld a,8
    call put
    ld hl,#560c
    ld bc,#420f
    ld de,#0501
    call box
    ld hl,#4310
    ld de,cd_disc
    ld c,11
    call print
    ld hl,#5610
    ld de,cd_playback
    ld c,15
    jp print
cd_title: db "CDPlay 1.5  TS-18e",0
cd_disc: db " Audio CD ",0
cd_playback: db " Playback ",0
; A CD flag has its own file. Never write the music playlist or the IDE channel.
; Temporarily preserve the browser mount even when browsing an IDE FAT disk.
cd_file: db "CDPLAY  CFG"
cd_tag: db "CDP1"
cd_want: db 0
cd_temp: db 0
cd_boot: ds 90
cd_result: db 0
cd_stash: ds mount_end-block_mode+95
cd_load:
    ld a,#ff
    jr cd_access
cd_save:
    or a
    ld a,#5a
    jr z,cd_access
    ld a,#a5
cd_access:
    ld (cd_want),a
    push ix
    push iy
    ld (cd_restore+1),sp
    call cd_menu
    ld hl,block_mode
    ld de,cd_stash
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
    xor a
    ld (disk_id),a
    inc a
    ld (cd8_io),a
    ld a,(de)
    or a
    jr nz,.mount
    ld a,(cd8_solo)
    or a
    jr z,.mounted
.mount:
    call mount
.mounted:
    call verify_volume
    ld a,(cd_want)
    cp 255
    jr nz,.check
    ld hl,bootid
    ld de,cd_boot
    ld bc,90
    ldir
    ld a,1
    ld (cd_temp),a
    jr .locate
.check:
    ld a,(cd_temp)
    or a
    jp z,cd_io_failed
    ld hl,bootid
    ld de,cd_boot
    ld b,90
    call compare
    jp nz,cd_io_failed
    call w_beg
.locate:
    call cfg_locate
    ld a,(cfg_inside)
    or a
    jr z,.find
    ld a,(cd_want)
    cp 255
    jr z,.find
    ld a,(cfg_flags)
    and 1
    jp nz,cd_io_failed
.find:
    ld hl,(cfg_place)
    ld de,(cfg_place+2)
    ld bc,cd_file
    call fs_find
    jr z,.exists
    ld a,(cd_want)
    cp 255
    jp z,cd_off
    ld hl,staging
    ld de,staging+1
    ld bc,511
    ld (hl),0
    ldir
    ld hl,cd_tag
    ld de,staging
    ld bc,5
    ldir
    ld hl,5
    ld (w_size),hl
    ld a,1
    ld (w_n),a
    ld hl,(cfg_place)
    ld de,(cfg_place+2)
    ld bc,cd_file
    call new_file
    jr cd_ok
.exists:
    ld a,(ix+11)
    and #1e
    jp nz,cd_io_failed
    ld a,(cd_want)
    cp 255
    jr z,.read
    bit 0,(ix+11)
    jp nz,cd_io_failed
.read:
    ld de,5
    call check_size
    jp nz,cd_io_failed
    call fs_cluster
    call start_cluster
    call nextsector
    jp c,cd_io_failed
    ld hl,blk
    ld de,cd_tag
    ld b,4
    call compare
    jp nz,cd_io_failed
    ld a,(blk+4)
    cp #5a
    jr z,.good
    cp #a5
    jr nz,cd_io_failed
.good:
    ld a,(cd_want)
    cp 255
    jr nz,.change
    ld a,(blk+4)
    cp #a5
    jr nz,cd_off
    jr cd_ok
.change:
    ld hl,(lastlba)
    ld de,(lastlba+2)
    push de
    push hl
    ld hl,blk
    ld de,staging
    ld bc,512
    ldir
    ld a,(cd_want)
    ld (staging+4),a
    pop hl
    pop de
    ld bc,staging
    call write_one
cd_ok:
    ld a,1
    jr cd_done
cd_off:
    xor a
    jr cd_done
cd_io_failed:
    ld a,(cd8_io)
    cp 2
    jr z,.different
    ld a,(writing)
    or a
    jr z,.read
    ld (lock_card),a
.read:
    call release_sd
    ld a,(cd_want)
    cp 255
    ld a,0
    jr nz,cd_done
    ld a,2
    jr cd_done
.different:
    xor a
    ld (cd8_io),a
    ld (disk_id),a
    call release_sd
    jp go
cd_done:
    ld (cd_result),a
    xor a
    ld (writing),a
    ld (name_lock),a
    ld (fsinfo_only),a
    ld (cd8_io),a
    ld hl,cd_stash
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
    call cd_bank
cd_restore:
    ld sp,0
    pop iy
    pop ix
    ld a,(cd_result)
    ret
cd_last:
    assert $ <= #ffff
