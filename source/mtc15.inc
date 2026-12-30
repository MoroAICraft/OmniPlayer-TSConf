; MTC with two PT3 parts and an embedded 50-Hz TFC, TFD or TFE.
; Reuse the standalone FM engine and two immutable, verified PT3 cores.
; Each working page is reserved from the ordinary per-song page list.
m15_page:
    call rt_page5
    jp nz,rt_abort
    ld a,e
    ret
; select15 accepts mixed tracks only below 64 KiB. File 1 can still
; have a 24-bit cursor from the preceding song. Seek all three bytes
; on every component change, including the final FM rewind.
m15_seek:
    ld b,1
    ld de,0
    jp rt_seek5
m15_read:
    ; Source is an offset in the original staged file, always handle 1.
    ld b,1
    ld de,#c000
    push hl
    call rt_read5
    pop de
    jr nz,.failed
    or a
    sbc hl,de
    ret z
.failed:
    ld a,24
    ld (rt_error),a
    jp rt_abort
prepare15:
    call pool18c
    ld a,(m15_kind)
    or a
    ret z
    call m17_status
    ld hl,0
    ld (m15_len),hl

    ld a,(prefs6+7)
    ld (m15_stop),a
    ld hl,(m15_fp)
    call m15_seek
    ld hl,(m15_fp+2)
    ld (m15_end),hl
.fm:
    call m15_page
    ld hl,m15_stop
    cp (hl)
    jp nz,rt_abort
    inc (hl)
    call rt_map3
    ld hl,(m15_end)
    ld de,#4000
    or a
    sbc hl,de
    jr c,.last
    ld (m15_end),hl
    push hl
    ex de,hl
    call m15_read
    pop hl
    ld a,h
    or l
    jr nz,.fm
    jr .fm_done
.last:
    add hl,de
    call m15_read
.fm_done:
    ld a,(m15_stop)
    ld (m15_floor),a
    xor a
    ld (m15_idx),a

    ld ix,m15_pt
    ld iy,m15_banks
    call m15_make
    ld a,1
    ld (m15_idx),a
    ld ix,m15_pt+4
    ld iy,m15_banks+2
    call m15_make
    ; A new file descriptor points to the aligned FM stream; the raw
    ; MTC, filename and browser's folder entry have not been touched.
    ld a,(prefs6+7)
    ld (rt_files5),a
    ld hl,(m15_fp+2)
    ld (rt_files5+3),hl
    ld (rt_size),hl
    ld hl,0
    call m15_seek
    ld hl,#d2d1
    call rt_map
    ld a,(m15_kind)
    cp 33
    ret nz
    ; D1 is our private copy. #4000 will copy it to the TFE engine page.
    ld a,#c3
    ld (#a4ea),a
    ld hl,m17_cache
    ld (#a4eb),hl
    ld (#a810),a
    ld hl,m17_length
    ld (#a811),hl
    xor a
    ld (m17_dynamic),a
    ld hl,(m15_fp+2)
    ld de,#4001
    or a
    sbc hl,de
    ret nc
    ld a,#c3
    ld (#9b29),a
    ld hl,m17_byte
    ld (#9b2a),hl
    ret
m15_make:
    call m15_page
    ld (iy+1),a
    call rt_map3
    ld l,(ix+0)
    ld h,(ix+1)
    call m15_seek
    ld l,(ix+2)
    ld h,(ix+3)
    push hl
    call m15_read
    pop de
    ld hl,#c000
    add hl,de
    ld (m15_end),hl
    ld a,(m15_mirror)
    or a
    jr z,.normal
    ld a,32
    ld (#c062),a
    ld a,(m15_idx)
    or a
    jr z,.normal
    ; AlCo orders are offsets in triples. Mirror the second chip only.
    ld a,(m15_mirror)
    dec a
    ld c,a
    add a,a
    add a,c
    ld c,a
    ld a,(#c065)
    or a
    jp z,rt_abort
    ld b,a
    ld l,a
    ld h,0
    ld de,#c0ca
    add hl,de
    ld de,(m15_end)
    or a
    sbc hl,de
    jr z,.mirror
    jp nc,rt_abort
.mirror:
    ld hl,#c0c9
.order:
    ld a,c
    sub (hl)
    jp c,rt_abort
    ld (hl),a
    inc hl
    djnz .order
.normal:
    call m15_page
    ld (iy),a
    call rt_map3
    ld a,#1a
    call rt_map2
    ld hl,#b000
    ld de,#c000
    ld bc,3492
    ldir
    ld l,(iy)
    ld h,(iy+1)
    ld (m15_work),hl
    call rt_map
    call m15_init
    ; Scan on each independent core with all original range checks.
    call m17_measure
    ld hl,(m15_ticks)
    ld de,(m15_len)
    or a
    sbc hl,de
    jr c,.keep
    add hl,de
    ld (m15_len),hl
.keep:
    ; Restore a fresh core, including self-modified state.
    ld a,(m15_work)
    call rt_map3
    ld a,#1a
    call rt_map2
    ld hl,#b000
    ld de,#c000
    ld bc,3492
    ldir
    ld hl,(m15_work)
    call rt_map
m15_init:
    ld de,(m15_end)
    call #8000
    jp nz,rt_abort
    ; A PT3 channel may be enabled before the first sample selection.
    ; Initialise a silent one-line sample after the data, in reserved
    ; RAM. Keep all bounds checks. Only the new private cores use it.
    ld de,(m15_end)
    ld (#8af8),de
    ld (#8b15),de
    ld (#8b32),de
    ld hl,m15_blank
    ld bc,6
    ldir
    ld (#8168),de
    ret
m15_blank: db 0,1,1,#90,0,0
m15_work: dw 0
m15_ticks: dw 0
m15_show:
    call describe6
    ld a,(m15_kind)
    or a
    ret z
    ld hl,(rt_rate)
    ld de,50
    or a
    sbc hl,de
    jp nz,rt_abort
    ; Use one tempo for all three streams. Do not cut off a longer
    ; PT3 part. Engine end is handled by the regular duration counter.
    ld a,(rt_hi)
    or a
    jr nz,.title
    ld hl,(rt_length)
    ld de,(m15_len)
    or a
    sbc hl,de
    jr nc,.title
    ld (rt_length),de
.title:
    ld hl,twelve6
    ld (chip6),hl
    ld hl,mixed6
    ld (out6),hl
    ld a,(m15_kind)
    sub 31
    ld hl,m15_label
    ld bc,21
.select:
    or a
    jr z,.found
    add hl,bc
    dec a
    jr .select
.found:
    ld (rt_desc),hl
    ret
m15_label:
    db "MTC / TFC + PT3 AlCo",0
    db "MTC / TFD + 2 PT3",0,0,0,0
    db "MTC / TFE + 2 PT3",0
    assert $-m15_label == 21*2+18

play15:
    ld a,(m15_kind)
    or a
    jp z,turbo_tick6
    call turbo_tick6
    push af
    ld hl,(m15_banks)
    call rt_map
    ld a,#fb
    call m15_play
    ld hl,(m15_banks+2)
    call rt_map
    ld a,#fa
    call m15_play
    ld hl,(rt_runpages)
    call rt_map
    call m15_restore
    pop af
    ret
m15_play:
    push af
    call #8003
    jp nz,rt_abort
    call #8006
    pop af
    ld bc,#fffd
    out (c),a
    xor a
.out:
    out (c),a
    ld b,#bf
    ld e,(hl)
    out (c),e
    ld b,#ff
    inc hl
    inc a
    cp 13
    jr c,.out
    bit 7,(hl)
    ret nz
    out (c),a
    ld b,#bf
    ld e,(hl)
    out (c),e
    ret
m15_restore:
    ld a,(#7dd0)
    or #f0
    ld bc,#fffd
    out (c),a
    ret
pause15:
    call #654a
    jr m15_quiet
stop15:
    call m15_quiet
    jp #4009
m15_quiet:
    ld a,(m15_kind)
    or a
    ret z
    ld a,#fb
    call .one
    ld a,#fa
    call .one
    jr m15_restore
.one:
    ld bc,#fffd
    out (c),a
    ld e,0
    ld a,8
.reg:
    out (c),a
    ld b,#bf
    out (c),e
    ld b,#ff
    inc a
    cp 11
    jr c,.reg
    ret
