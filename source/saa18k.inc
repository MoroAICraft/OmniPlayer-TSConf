; SAA/COP only. e6.bin pinned by build.py. Keep the existing port callback.
; The first reset clears stale levels. Stop and pause attenuate both nibbles
; of each level register independently, without changing the saved frame.
saa_bind18k:
    ld hl,saa_reset18k
    ld (#463a),hl
    ld hl,saa_leave18k
    ld (#41a8),hl
    ld a,#c3
    ld (#41a7),a
    ld hl,saa_gate18r
    ld (#49e4),hl
    ld hl,saa6
    ret

saa_leave18k:
    ld a,(#401f)
    or a
    jr nz,saa_reset18k
    call saa_down18r
    call saa_off18k
    ; Let the output settle before the clock stops. Active exit only.
    ; A finite wait at 14 MHz, independent of the interrupt controller.
    push bc
    ld bc,54000
.settle:
    dec bc
    ld a,b
    or c
    jr nz,.settle
    pop bc
    ret
saa_reset18k:
    push de
    ld d,5
.clear:
    xor a
    call #4832
    dec d
    jp p,.clear
    pop de
saa_off18k:
    ld d,#1c
    ld a,2
    jp #4832

; Replaces just the R28 write in the pause toggle at #49E3.
; Resume opens the gate at zero volume, then returns to the saved level.
saa_gate18r:
    push bc
    push de
    push hl
    push af
    or a
    jr nz,.open
    call saa_down18r
    xor a
    ld d,#1c
    call #4832
    jr .done
.open:
    call #4832
    ld e,14
    ld c,-1
    call saa_pass18r
.done:
    pop af
    pop hl
    pop de
    pop bc
    ret

saa_down18r:
    ld e,1
    ld c,1
saa_pass18r:
    ld hl,#45a3
    ld d,0
.step:
    ld a,(hl)
    and 15
    sub e
    jr nc,.low
    xor a
.low:
    ld b,a
    ld a,(hl)
    rrca
    rrca
    rrca
    rrca
    and 15
    sub e
    jr nc,.high
    xor a
.high:
    rlca
    rlca
    rlca
    rlca
    or b
    call #4832
    inc hl
    inc d
    ld a,d
    cp 6
    jr c,.step
    ld b,156
.wait:
    djnz .wait
    ld a,e
    add a,c
    ld e,a
    and #f0
    jr z,saa_pass18r
    ret
saa_end18r:
    assert $ <= #300
