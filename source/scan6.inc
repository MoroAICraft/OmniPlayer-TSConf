; No re-read of the volume. Share the immutable staged input.
measure6:
    ld a,(rt_format)
    cp 34
    jp z,mtc_length6
    cp 33
    jp z,tfe_length6
    cp 35
    jr c,.raw
    cp 37
    jp c,vgm_length6
.raw:
    ld hl,(rt_pg2)
    push hl
    call busy_arm
    call scan6
    call busy_stop
    pop hl
    call rt_map
    ld a,(rt_format)
    cp 37
    jp z,mwm_rate6
    cp 30
    ret c
    cp 32
    jr z,turbo_rate6
    ld a,(#68b3)
    cp 60
    jr nz,turbo_rate6
    ld (rt_rate),a
turbo_rate6:
    ld a,2
    ld (#661b),a
    ld a,#c9
    ld (#4d36),a
    ret
tfe_length6:
    ; The imported TFE cache reader validates tempo commands/effect loops,
    ; emits the DUR3 result on D0 and resets the replay. Use only a
    ; completed measurement. Do not start a second row scan.
    ld a,(#7768)
    cp 1
    jr nz,turbo_rate6
    ld hl,(#7764)
    ld de,(#7766)
    call length6
    jr turbo_rate6
turbo_tick6:
    ld hl,(rt_irqpages)
    call rt_map
    ld a,(rt_format)
    cp 32
    jr z,.tfd
    cp 33
    jr z,.tfe
    cp 31
    jr z,.tfc
    call #5628
    jr .restore
.tfe:
    call #6c08
    jr .restore
.tfd:
    call #544b
    jr .restore
.tfc:
    call #4d15
.restore:
    ld hl,(rt_runpages)
    call rt_map
    jp #400c
mtc_length6:
    ld hl,(#4c20)
    ld (rt_length),hl
    ld a,(#7497)
    or a
    ret z
    ld hl,200
    ld (rt_rate),hl
    ret
mwm_rate6:
    ld hl,(rt_length)
    ld a,(rt_hi)
    or h
    or l
    jr z,.native
    ld a,(#4fde)
    or a
    jr nz,.fifty
    ld a,60
    ld (rt_rate),a
.fifty:
    ; Preserve custom tempo commands. Presets use a TS tick, never two clocks.
    ld a,(#4fde)
    cp 2
    jr nc,.native
    ld hl,#01f6
    ld (#41da),hl
    ld a,#c9
    ld (#41dc),a
    ret
.native:
    ; Preserve original OPL4 timer polling on variable-clock songs.
    ; Avoid imposing a second, 50 Hz limiter. Expose clock source only.
    ld a,1
    ld (wave_timer6),a
    ld hl,0
    ld (wave_residue6),hl
    ret
wave_timer6: db 0
wave_residue6: dw 0
wave_clock6:
    ; Convert nominal YMF278B timer intervals to whole 50 Hz UI units.
    ; No output or delay comes from the UI accumulator.
    ld a,(#4fde)
    or a
    jr nz,.other
    ld a,208
    jr .count
.other:
    cp 1
    jr nz,.count
    ld a,248
.count:
    ld e,a
    ld d,0
    ld h,d
    ld l,e
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,de
    add hl,hl
    add hl,de
    ld de,(wave_residue6)
    add hl,de
    ld de,4704
    ld b,0
.loop:
    or a
    sbc hl,de
    jr c,.done
    inc b
    jr .loop
.done:
    add hl,de
    ld (wave_residue6),hl
    ld a,b
    add a,128
    ld (rt_batch),a
    ret
vgm_length6:
    call vgm_capture12
    ; The original wait interpreter consumes 44100 samples per second.
    ; 441 samples per 100 Hz tick with no hardware-timer polling.
    ld hl,rt_service
    ld (#5068),hl
    ld hl,441
    ld (#5070),hl
    ld hl,100
    ld (rt_rate),hl
    ld hl,(#7644)
    ld de,(#7646)
    ld a,d
    or e
    or h
    or l
    ret z
    ld bc,440
    add hl,bc
    jr nc,.divide
    inc de
.divide:
    ld (sample_count6),hl
    ld (sample_count6+2),de
    ld hl,0
    ld de,441
    ld b,32
.loop:
    push hl
    ld hl,sample_count6
    sla (hl)
    inc hl
    rl (hl)
    inc hl
    rl (hl)
    inc hl
    rl (hl)
    pop hl
    adc hl,hl
    or a
    sbc hl,de
    jr nc,.one
    add hl,de
    jr .next
.one:
    push hl
    ld hl,sample_count6
    inc (hl)
    pop hl
.next:
    djnz .loop
    ld hl,(sample_count6)
    ld de,(sample_count6+2)
    jp length6
sample_count6: dd 0
durKind: db 0
scan6:
    ld a,(rt_files5)
    call rt_map2
    ld a,(rt_format)
    cp 37
    jr nz,.fm
    ld bc,(rt_size)
    ld hl,#8000
    call mwScan
    ret c
    jp length6
.fm:
    ld hl,fmStateStart
    ld de,fmStateStart+1
    ld bc,fmStateEnd-fmStateStart-1
    xor a
    ld (hl),a
    ldir
    ld hl,(rt_size)
    ld (fmFileSize),hl
    ld a,(rt_files5)
    ld (fmPages),a
    inc a
    ld (fmPages+1),a
    ld a,(rt_format)
    cp 30
    jr z,.tfm
    cp 32
    jr z,.tfd
    ld a,(rt_files5+5)
    or a
    ret nz
    ld hl,#8000
    ld de,(rt_size)
    sbc hl,de
    ret c
    ld a,(rt_format)
    cp 31
    jr nz,.saa
    call fmTfc
    ret c
    ld a,(fmFlags)
    bit 6,a
    jr z,.publish
    ld a,60
    ld (rt_rate),a
    jr .publish
.saa:
    ld hl,sdStateStart
    ld de,sdStateStart+1
    ld bc,sdStateEnd-sdStateStart-1
    xor a
    ld (hl),a
    ldir
    call sdScan
    ret c
.publish:
    ld hl,(fmTicks)
    ld de,(fmTicks+2)
    jr length6
.tfm:
    ld a,7
    ld (fmHeader),a
    ld a,12
    jr .stream
.tfd:
    ld a,11
.stream:
    ld (durKind),a
.more:
    ld a,(rt_pg2)
    ld hl,m15_floor
    inc a
    cp (hl)
    ld bc,#4000
    jr c,.scan
    ret nz
    ld hl,(rt_size)
    ld a,h
    and #3f
    or l
    jr z,.scan
    ld a,h
    and #3f
    ld b,a
    ld c,l
.scan:
    ld hl,#8000
    call fmStreamScan
    ret c
    ld a,(fmDone)
    or a
    jr nz,.publish
    ld a,(rt_pg2)
    inc a
    ld hl,m15_floor
    cp (hl)
    ret nc
    call rt_map2
    jr .more
length6:
    ld a,d
    or a
    ret nz
    ld a,e
    cp 44
    ret nc
    ld (rt_hi),a
    ld (rt_length),hl
    ret
    include "readers6.inc"
