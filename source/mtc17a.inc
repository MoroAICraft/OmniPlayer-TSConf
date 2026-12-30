; TS-17a. Only selected MTC combinations on page #1B.
; Interrupts remain disarmed until the file and first core have been
; mapped. Show the current phase synchronously and keep one blink clock
; across both PT3 scans, native FM loading and metadata collection.
m17_status:
    xor a
    ld (busy_mode),a
    ld (busy_wait),a
    ld hl,0
    ld (busy_second),hl
    ld a,14
    ld (busy_colour),a
    jp busy_paint

; Length is the sum of each decoded row's delay, including changes
; made by commands on B and C. A zero delay wraps after 256 ticks.
; Retain the M175 pattern parser, command budget, per-channel range
; checks and first-loop marker. No tone synthesis on this scratch pass.
; Playback always reloads a pristine core and executes every tick.
m17_measure:
    ld a,#c3
    ld (#85cb),a                ; PD_RES
    ld hl,m17_reset
    ld (#85cc),hl
    ld (#8935),a                ; pattern pointer fetch
    ld hl,m17_pattern
    ld (#8936),hl
    ld (#8991),a                ; PL2
    ld hl,m17_channels
    ld (#8992),hl
    ld hl,0
    ld (m15_ticks),hl
    call busy_arm
.loop:
    ld a,1
    ld (#8b53),a                ; VARS1+DelyCnt
    call #8003
    jp nz,rt_abort
    call #8006
    bit 7,a
    jp nz,busy_stop
    ld a,(#8b53)
    ld e,a
    ld d,0
    or a
    jr nz,.add
    inc d
.add:
    ld hl,(m15_ticks)
    add hl,de
    jp c,rt_abort
    ld (m15_ticks),hl
    call rt_poll5
    jr .loop

; The normal PT decoder uses SP as a fill pointer and a table cursor.
; Keep a real stack at all times on the interruptible measurement pass.
m17_reset:
    push bc
    push ix
    pop hl
    ld b,12
.reset:
    dec hl
    ld (hl),a
    djnz .reset
    pop bc
    jp #85dc
m17_pattern:
    call .pair
    push bc
    call .pair
    ld (iy+0),c
    ld (iy+1),b
    call .pair
    ld (iy+2),c
    ld (iy+3),b
    pop bc
    jp #8951
.pair:
    ld a,(hl)
    inc hl
    add a,e
    ld c,a
    ld a,(hl)
    inc hl
    adc a,d
    ld b,a
    ret
m17_channels:
    ld ix,#8ae9
    call #810e
    ld ix,#8b06
    call #810e
    ld ix,#8b23
    jp #810e

; Store 16 transposed cells per call instead of 1. The original loader
; checks the number of rows (1..256), supplies B000..BAFF and runs the
; cancellation hook at AAA7. Keep A520 for page allocation, boundary
; splits and failure propagation. No extra TS-Conf page is requested.
m17_cache:
    ld hl,#b000
.block:
    ld bc,m17_buffer
    ld de,(#bd0e)
.row:
    push hl
    dup 3
    ld a,(hl)
    ld (bc),a
    inc bc
    add hl,de
    edup
    dup 4
    ld a,(hl)
    ld (bc),a
    inc bc
    add hl,de
    cp 14
    call nc,m17_fx
    ld a,(hl)
    ld (bc),a
    inc bc
    add hl,de
    edup
    pop hl
    inc hl
    ld a,(#bd0e)
    cp l
    jr z,.flush
    ld a,l
    and 15
    jr nz,.row
.flush:
    push hl
    ld h,b
    ld l,c
    ld de,m17_buffer
    or a
    sbc hl,de
    ld b,h
    ld c,l
    ex de,hl
    call #a520
    pop hl
    ret c
    ld a,(#bd0e)
    cp l
    jr nz,.block
    ret
m17_buffer: ds 16*11,0
; A TFE cell has note, instrument, volume and four effect pairs.
; Look at every played cell as it is transposed. Fxx changes tempo,
; E6x can jump within a pattern. These always require the full walker.
m17_fx:
    cp 15
    jr z,.variable
    ret nc
    ld a,(hl)
    and #f0
    cp #60
    ret nz
.variable:
    ld a,1
    ld (m17_dynamic),a
    ret
m17_dynamic: db 0

; Enter after the original empty first tick is accounted for. Constant
; speed and no flow control: add descriptor row counts in order, even
; for repeated patterns. Preserve the 8191-row analysis limit and use
; the same engine reset and mapping restore on both paths.
m17_length:
    ld a,(m17_dynamic)
    or a
    jr nz,.full
    ld hl,(#a097)
    ld a,l
    or a
    jr z,.full
    cp h
    jr nz,.full
    ld a,(#a09c)
    or a
    jr nz,.full
    call #a4bc                  ; tfeMapMeta
    ld bc,(#a08e)              ; validated order count 1..256
    ld hl,#c213
    ld de,0
.order:
    ld a,(hl)
    push hl
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    ld a,h
    add a,#fa
    ld h,a
    inc hl
    inc hl
    inc hl
    ld a,(hl)
    ld l,a
    ld h,0
    or a
    jr nz,.add
    inc h
.add:
    add hl,de
    ex de,hl
    pop hl
    ld a,d
    cp #20
    jr nc,.full
    inc hl
    dec bc
    ld a,b
    or c
    jr nz,.order
    ld a,(#a097)
    ld hl,1
.multiply:
    add hl,de
    jr nc,.next
    inc bc
.next:
    dec a
    jr nz,.multiply
    ld (#7764),hl
    ld (#7766),bc
    jp #a8db                   ; mark valid, reset and restore
.full:
    ld hl,#2000
    jp #a813

; When the complete TFE child is one page and it is already visible,
; read in place. Preserve EOF, error, budget and cancel paths. A change
; of mapping falls back to the original 24-bit reader.
m17_byte:
    push hl
    ld a,(#9d98)
    or a
    jr nz,.fallback
    ld a,(#9e41)
    ld hl,#44
    cp (hl)
    jr nz,.fallback
    push de
    ld hl,(#9d96)
    ld de,(#9da2)
    or a
    sbc hl,de
    jr nc,.eof
    add hl,de
    set 6,h
    ld a,(hl)
    res 6,h
    inc hl
    ld (#9d96),hl
    pop de
    pop hl
    or a
    ret
.eof:
    pop de
.fallback:
    pop hl
    push bc
    push de
    push hl
    jp #9b2c
m17_end:
