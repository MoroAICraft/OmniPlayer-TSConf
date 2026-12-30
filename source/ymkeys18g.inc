; Only the verified 6537-byte SID renderer. Read one PS/2 scan in
; addition to the matrix, including during pause. Unchanged key paths
; spend 65 T here, replacing five 13-T iterations in each delay loop.
ym_bind18g:
    ld hl,ym_key18g
    ld (#c65d),hl
    ld a,23
    ld (#c684),a
    ld a,20
    ld (#c68d),a
    ld a,26
    ld (#c696),a
    dec a
    ld (#c6a1),a
    jp ym_bind_tail18g
ym_key18g:
    ld bc,#dff7
    ld a,#f0
    out (c),a
    ld b,#bf
    in a,(c)
    cp #76
    jp nz,#c6ae
    jp ym_latch18g
