; 221 provider runs from an independent, writable copy before the player starts.
duration7: dw 0
measure7:
    call pool6
    ld a,8
    call rt_map3
    ld a,#d3
    call rt_map2
    ld hl,#c000
    ld de,#8000
    ld bc,#4000
    call copy16_8
    ld a,#c9
    ld (#b5ad),a
    ld a,(rt_format)
    cp 42
    call z,install12d
    cp 43
    jr nz,.plain
    ld hl,tim4_start8
    ld (#a224),hl
.plain:
    ld a,#d3
    ld (#358e),a
    ld a,#d0
    ld (#358f),a
    ld a,#d2
    ld (#3590),a
    call rt_map3
    ld a,(rt_ext)
    ld (#632),a
    ld a,(rt_ext+1)
    ld (#636),a
    ld a,(rt_ext+2)
    ld (#635),a
    ld hl,rt_name
    ld (#638),hl
    call busy_arm
    call #bedc
    call busy_stop
    ld a,(#9e2f)
    or a
    jr z,.done
    ld hl,(#9e44)
    call measured13
.done:
    ld a,#d1
    jp rt_map2
