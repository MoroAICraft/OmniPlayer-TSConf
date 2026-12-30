; S saves a GPL v1 in the browser's current directory. Never overwrite.
save_list:
    ld sp,#7fff
    ld a,(right)
    ld (prior_panel),a
    call to_left
    ld a,(pl_count)
    or a
    ld de,no_tracks
    jp z,panel_notice
    call check_volume
    call w_can_save16
    ld a,(dir_level)
    or a
    jr z,.ok
    ld e,a
    ld d,0
    ld hl,dir_access-1
    add hl,de
    bit 0,(hl)
    jp nz,write_ro
.ok:
    ld de,save_prompt
    call confirm
    jp nz,return_prior
    call w_beg
    call prepare_gpl
    ld hl,2086
    ld (w_size),hl
    ld a,5
    ld (w_n),a
    call fs_here
    ld bc,gpl_name
    call new_file
    xor a
    ld (want_id),a
    ld a,1
    ld (find_saved),a
    jp saved_reload19
find_saved: db 0
select_saved:
    ld a,(find_saved)
    or a
    ret z
    xor a
    ld (find_saved),a
    ld hl,(firstfile)
.loop:
    ld a,h
    or l
    ret z
    dec hl
    push hl
    call fetch
    ld hl,(w_directory)
    ld de,(current-8)
    or a
    sbc hl,de
    jr nz,.next
    ld hl,(w_directory+2)
    ld de,(current-6)
    or a
    sbc hl,de
    jr nz,.next
    ld hl,(w_offset)
    ld de,blk-dir_copy
    add hl,de
    ld de,(current-4)
    or a
    sbc hl,de
    jr nz,.next
    pop hl
    jp set_cursor
.next:
    pop hl
    jr .loop
save_prompt: db "Save PLAYLIST.GPL here? Existing files are safe.",0
no_tracks: db "The playlist is empty. Add tracks with Space.",0
gpl_name: db "PLAYLISTGPL"
prior_panel: db 0
return_prior:
    ld a,(prior_panel)
    or a
    call nz,to_right
    jp redraw_pair
prepare_gpl:
    call pl_bank
    ld hl,1
    ld (plbuf),hl
    ld a,(pl_count)
    ld (plbuf+2),a
    ld a,(pl_cursor)
    ld (plbuf+3),a
    ld a,(pl_top)
    ld (plbuf+4),a
    ld a,(prior_panel)
    xor 1
    ld (plbuf+5),a
    ld a,(pl_count)
    call pl_path
    ex de,hl
    ld hl,plbuf+2560
    or a
    sbc hl,de
    ld b,h
    ld c,l
    dec bc
    ld h,d
    ld l,e
    ld (hl),0
    inc de
    ldir
    ; Transfer via fixed RAM, independent of the current bank.
    ld hl,plbuf
    ld b,5
.loop:
    push bc
    push hl
    ld de,blk
    ld bc,512
    ldir
    call other_bank
    ld hl,blk
    pop de
    ld bc,512
    ldir
    ex de,hl
    pop bc
    dec b
    ret z
    push bc
    call pl_bank
    pop bc
    jr .loop

; Two self-contained generations of prefs and the working GPL. Commit
; the first sector of an inactive slot last. Do not repair unknown data.
cfg_name: db "OMNITS  CFG"
cfg_tag: db "OMNITS03"
cfg_max: db 5,2,2,1,1,1,1,1,5,2
cfg_loaded: db 0
cfg_bad: db 0
cfg_both: db 0
cfg_valid: db 0
cfg_which: db 0
cfg_seq: db 0
cfg_target: dw 0
cfg_lba: ds 40
cfg_place: dd 0
cfg_dir: db "OMNI       "
cfg_flags: db 0
cfg_inside: db 0
cfg_header equ #c826
cfg2 equ #ca00
cfg_temp equ #d400
cfg_locate:
    xor a
    ld (cfg_inside),a
    call fs_root
    ld bc,cfg_dir
    call fs_find
    jr nz,.root
    ld a,(ix+11)
    ld (cfg_flags),a
    and #10
    jr z,.root
    ld a,1
    ld (cfg_inside),a
    call fs_cluster
    jr .find
.root:
    call fs_root
.find:
    ld (cfg_place),hl
    ld (cfg_place+2),de
    ld bc,cfg_name
    jp fs_find
read_config:
    ld a,(cfg_loaded)
    or a
    ret nz
    ld a,(disk_id)
    or a
    ret nz
    inc a
    ld (cfg_loaded),a
    call other_bank
    call cfg_locate
    ret nz
    call parse_config
    jr nz,.bad
    ld hl,cfg_header+9
    ld de,settings
    ld bc,10
    ldir
    ; A reserved CRC-covered byte following the 10 legacy fields.
    ld a,(hl)
    cp 3
    jr c,.type
    ld a,2
.type:
    ld (font_id),a
    call remember_settings
    call load_gpl
    jr nz,.bad
    ld a,(cfg_both)
    or a
    ret nz
.bad:
    ld a,1
    ld (cfg_bad),a
    ret
parse_config:
    ld a,(ix+11)
    and #1e
    ret nz
    ld de,5120
    call check_size
    ret nz
    call fs_cluster
    call start_cluster
    ld iy,cfg_lba
    ld de,staging
    ld b,10
.read:
    push bc
    push de
    call nextsector
    pop de
    pop bc
    jp c,invalid_gpl
    push bc
    ld hl,blk
    ld bc,512
    ldir
    push de
    push iy
    pop de
    ld hl,lastlba
    ld bc,4
    ldir
    push de
    pop iy
    pop de
    pop bc
    djnz .read
    ; Fail on repeated sectors, including a cyclic chain.
    ld ix,cfg_lba
    ld c,9
.unique:
    ld b,c
    push ix
    pop hl
    ld de,4
    add hl,de
.inner:
    push bc
    push hl
    push ix
    pop de
    ld b,4
    call compare
    pop hl
    pop bc
    jp z,invalid_gpl
    ld de,4
    add hl,de
    djnz .inner
    add ix,de
    dec c
    jr nz,.unique
    xor a
    ld (cfg_valid),a
    ld (cfg_both),a
    ld hl,staging
    call check_record
    jr nz,.second
    ld a,1
    ld (cfg_valid),a
.second:
    ld hl,cfg2
    call check_record
    jr nz,.one
    ld a,(cfg_valid)
    or a
    jr z,.two
    ld (cfg_both),a
    ld a,(cfg_header+8)
    inc a
    ld hl,cfg_header+2560+8
    cp (hl)
    jr nz,.one
.two:
    ld hl,cfg2
    ld de,staging
    ld bc,2560
    ldir
    ld a,1
    jr .chosen
.one:
    ld a,(cfg_valid)
    or a
    jp z,invalid_gpl
    xor a
.chosen:
    ld (cfg_which),a
    ld a,(cfg_header+8)
    ld (cfg_seq),a
    xor a
    ret
check_record:
    push hl
    ld de,2086
    add hl,de
    ld de,cfg_tag
    ld b,8
    call compare
    jr nz,.fail
    inc hl
    ld a,(hl)
    cp 2
    jr z,.fail
    ld de,cfg_max
    ld b,10
.pref:
    ld a,(de)
    cp (hl)
    jr c,.fail
    inc hl
    inc de
    djnz .pref
    dec hl
    dec hl
    ld a,(hl)
    cp 2
    jr c,.fail
    pop hl
    call crc_record
    ld a,(hl)
    cp e
    ret nz
    inc hl
    ld a,(hl)
    cp d
    ret
.fail:
    pop hl
    jp invalid_gpl
crc_record:
    ld de,#ffff
    ld bc,2558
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
    ret
session_exit:
    ld sp,#7fff
    ld a,(pl_dirty)
    ld hl,prefs_dirty
    or (hl)
    jp z,panel_idle
    jr save_prompt_cfg
save_config:
    ld hl,settings
    ld de,opened_options
    ld b,11
    call compare
    jp z,redraw_pair
    ld a,(prefs_dirty)
    or a
    jp z,redraw_pair
save_prompt_cfg:
    ld sp,#7fff
    ld a,(disk_id)
    or a
    ld de,cfg_sd_only
    jp nz,panel_notice
    call w_can_save16
    ld a,(cfg_bad)
    or a
    ld de,cfg_guard
    jp nz,panel_notice
    ld a,(right)
    ld (prior_panel),a
    call to_left
    call check_volume
    call verify_volume
    call cfg_locate
    ld a,(cfg_inside)
    or a
    jr z,.root
    ld a,(cfg_flags)
    bit 0,a
    jp nz,write_ro
.root:
    ld a,(cfg_inside)
    or a
    ld de,ask_cfg_root
    jr z,.ask
    ld de,ask_cfg
.ask:
    call confirm
    jp nz,return_prior
    call w_beg
    call other_bank
    call cfg_locate
    jr nz,.fresh
    bit 0,(ix+11)
    jp nz,write_ro
    call parse_config
    jp nz,write_exists
    ld a,(cfg_both)
    or a
    jp z,write_exists
    ld hl,cfg_lba
    ld a,(cfg_which)
    or a
    jr nz,.target
    ld hl,cfg_lba+20
.target:
    ld (cfg_target),hl
    call stage_cfg
    ld b,4
    ld hl,(cfg_target)
    ld de,4
    add hl,de
    ld de,staging+512
.next:
    push bc
    push de
    push hl
    call write_cfg_sector
    pop hl
    pop de
    pop bc
    inc d
    inc d
    push de
    ld de,4
    add hl,de
    pop de
    djnz .next
    ld hl,(cfg_target)
    ld de,staging
    call write_cfg_sector
    call write_done
    jr .saved
.fresh:
    xor a
    ld (cfg_seq),a
    call stage_cfg
    ld hl,staging
    ld de,cfg2
    ld bc,2560
    ldir
    ld hl,5120
    ld (w_size),hl
    ld a,10
    ld (w_n),a
    ld hl,(cfg_place)
    ld de,(cfg_place+2)
    ld bc,cfg_name
    call new_file
.saved:
    call remember_settings
    xor a
    ld (prefs_dirty),a
    ld (pl_dirty),a
    jp return_prior
write_cfg_sector:
    ld b,d
    ld c,e
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    push de
    ld e,(hl)
    inc hl
    ld d,(hl)
    pop hl
    jp write_one
stage_cfg:
    call prepare_gpl
    ld hl,cfg_tag
    ld de,cfg_header
    ld bc,8
    ldir
    ld a,(cfg_seq)
    inc a
    ld (de),a
    inc de
    ld hl,settings
    ld bc,11
    ldir
    ld hl,staging
    call crc_record
    ld (hl),e
    inc hl
    ld (hl),d
    ret
ask_cfg: db "Save options and playlist to /OMNI/OMNITS.CFG?",0
ask_cfg_root: db "Save options and playlist to /OMNITS.CFG on SD1?",0
cfg_guard: db "Stored session is invalid. File kept. Changes in RAM.",0
cfg_sd_only: db "Settings are in memory. Return to SD1 to save.",0
    include "install.inc"
