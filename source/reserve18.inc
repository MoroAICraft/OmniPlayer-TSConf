; TS-18 physical allocations in page #21. No mapping is left resident.
; Always use a window base + offset, never an address retained across a bank switch.
; #0000..07ff active font (text engine), #0800..16ff saved browser.
; #1700..17ff separation; #1800..37ff future renderer; #3800..3fff state.
font_page18      equ #21
font_bytes18     equ 256*8
info_rows18      equ 15
info_backup18    equ font_bytes18
info_bytes18     equ info_rows18*256
visual_bank18    equ font_page18
visual_first18   equ #1800
visual_state18   equ #3800
visual_limit18   equ #4000
    assert info_backup18 == #800
    assert info_backup18+info_bytes18+#100 <= visual_first18
    assert visual_first18+#2000 <= visual_state18
    assert visual_state18+#800 <= visual_limit18 && visual_limit18 <= #4000
    assert #c000+info_backup18+info_bytes18 <= #c000+visual_first18
