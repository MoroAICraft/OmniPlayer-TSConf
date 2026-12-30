; Only entered through #02. The extension leaves #23 and the font mapped.
aux8:
    ld bc,#10af
    ld a,#16
    jp portal.select
open8:
    ld hl,#100
    call aux8
    ret nz
    call open4
    ret nz
    ld hl,#106
    jp aux8
info8:
    call portal
    ld hl,#103
    jp aux8
err_stream8: db "Invalid or unsupported PSG stream.",0
err_tfe8: db "Unsupported or damaged TFE module.",0
err_fm8: db "YM2203 timer test failed. Check TurboSound FM.",0
err_mem8: db "TFE needs more working memory.",0
msg7: dw miss7,nogs7,nodec7,bad7,read7,kind7,ramerr7,err_stream8,err_tfe8,err_fm8,err_mem8,need8mod,noreply11,lowmem11
      dw orders13,pattern13,voices13,sample13,mtcread17b  ; error 20..24
      dw load_engine.toobig  ; error 25
kind7: db "Unsupported stream type.",0
ramerr7: db "Insufficient MoonSound RAM.",0
miss7: db "No MIDI device for this output.",0
nogs7: db "GS or NeoGS required.",0
alco_short8:
    ld a,20
    ld (fmt4),a
    ld hl,#109
    call aux8
    jp load_engine.ready

; Use the inactive browser arena for large linear PSG files only.
; The TS-05 packed readers still own the original 20-page window.
stage_class8:
    cp 21
    jr nz,.other
    ld a,(current+7)
    cp 5
    ret
.other:
    cp 28
    ret
