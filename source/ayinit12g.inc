 ; Slot 13 sets AF from the two register bytes. Some self-modifying
; loaders put their selector in LoReg (F) but test A for 2 at INIT.
; Correct only A, only when both routines in the loaded VM match.
ay_init12:
    ld (#53a3),hl
    ld a,h
    or a
    ret nz
    ld a,l
    cp 2
    ret nz
    ld de,(#782b)
    ld a,d
    cp 2
    ret nz
    dec e
    ret nz
    push hl
    ld a,(rt_pg2)
    push af
    ld a,(#7808)
    call rt_safe2
    call ay_match12
    pop af
    call rt_map2
    pop hl
    ret
