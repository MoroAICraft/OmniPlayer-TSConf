; Private #D0 copy of the pinned e13.bin only. #4500 and #4521 are
; the data and register entries of the Spectrum OUT path, not CPC.
; Both boards use the guarded INIT shortcut. Only a dual PSG gets
; the alternate selector, register image and A-register correction.
ay_bind12:
    ld hl,rt_ay_out
    ld (#44e4),hl
    ld a,(ay_mirror12)
    or a
    jr z,.normal
    ld hl,ay_addr12
    ld (#6c87),hl
.normal:
    call ay_hook18b
    ret nz
    ld a,#cd
    ld (#40c3),a
    ld hl,ay_init12
    ld (#40c4),hl
    ld hl,ay_regs12
    ld b,16
.clear:
    ld (hl),0
    inc hl
    djnz .clear
    ld hl,#00ff
    ld (ay_other12),hl ; alternate latch and first selector
    assert ay_base12 == ay_other12+1
    ld a,#c3
    ld (#4521),a
    ld hl,ay_index12
    ld (#4522),hl
    ret
; The second bank uses a separate register image for VM readback.
ay_regs12: ds 16
ay_other12: db 0
ay_base12: db 0
ay_vol12: ds 3
