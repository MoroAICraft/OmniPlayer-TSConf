;; Avoid disabling IRQ around the two SP-as-data idioms of the resident
;; fast core. Keep a conventional stack even for a run of pattern changes.
rt_no_sp5:
    ld a,#c3
    ld (#85f0),a
    ld (#c5f0),a
    ld (#8983),a
    ld (#c983),a
    ld hl,rt_clear_first5
    ld (#85f1),hl
    ld hl,rt_clear_second5
    ld (#c5f1),hl
    ld hl,rt_pattern_first5
    ld (#8984),hl
    ld hl,rt_pattern_second5
    ld (#c984),hl
    ret
rt_clear_first5:
    call rt_clear12
    jp #8605
rt_clear_second5:
    call rt_clear12
    jp #c605
rt_clear12:
    ld h,a
    ld l,a
    ld (ix-1),a
    ld (ix-2),a
    ld (ix-3),a
    ld (ix-4),a
    ld (ix-5),a
    ld (ix-6),a
    ld (ix-7),a
    ld (ix-8),a
    ld (ix-9),a
    ld (ix-10),a
    ld (ix-11),a
    ld (ix-12),a
    ret
rt_pattern_first5:
    call rt_pattern5
    ld (#8b6f),bc
    ld (#8b71),hl
    ld bc,(rt_first_pattern5)
    jp #899d
rt_pattern_second5:
    call rt_pattern5
    ld (#cb6f),bc
    ld (#cb71),hl
    ld bc,(rt_first_pattern5)
    jp #c99d
rt_pattern5:
    push ix
    push hl
    pop ix
    ld l,(ix+0)
    ld h,(ix+1)
    add hl,de
    ld b,h
    ld c,l
    ld l,(ix+2)
    ld h,(ix+3)
    add hl,de
    ld (rt_first_pattern5),bc
    ld b,h
    ld c,l
    ld l,(ix+4)
    ld h,(ix+5)
    add hl,de
    pop ix
    ret
rt_first_pattern5: dw 0
