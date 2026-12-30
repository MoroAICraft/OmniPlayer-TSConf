; The AY preflight shares the mutually exclusive PSG preflight flag.
; For this layout only, resolve #91fe to 32. BC:DE still goes
; through the VM's original unsigned file and block bounds checks.
ay_mirror12 equ pair_frames
ay_addr12:
    ld a,d
    cp #91
    jr nz,.old
    ld a,e
    cp #fe
    jr nz,.old
    ld de,32
    ld b,h
    ld c,l
    jp #6632
.old:
    jp #6609
