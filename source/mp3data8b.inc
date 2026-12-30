; #0F only. 256 slots for MPEG frames ending in each 256-byte data page.
; Queue depth is 128 pages on the card + at most 16 pages in the host.
    assert $ == #3200
pageFrames8: ds 256
frameLens8: incbin "gptime.bin",#4c2,9*32
rates8: dw 44100,48000,32000,22050,24000,16000,11025,12000,8000
hzNames8: db "44.1",0,"48",0,"32",0,"22.05",0,"24",0,"16",0,"11.025",0,"12",0,"8",0
modes8: db "Stereo",0,"Joint Stereo",0,"Dual Channel",0,"Mono",0
bitrates8: db 0,32,40,48,56,64,80,96,112,128,160,192,224,0,64,0
           db 0,8,16,24,32,40,48,56,64,80,96,112,128,144,160,0
sep8: db " | ",0
suffix8: db " kHz | ",0
cbr8: db " kbps CBR",0
vbr8: db " kbps VBR",0
noavg8: db "VBR",0
stat8:
final8: db 0
finalPage8: db 0
sent8: db 0
credit8: db 0
lead8: db 0
origin8: db 0
gap8: dd 0
part8: db 0
header8: ds 4
pending8: db 0
broken8: db 0
mode8: db 0
spec8: db 0
sr8: dw 0
inc8: dw 0
index8: db 0
row8: dw 0
skipTag8: db 0
variable8: db 0
rate8b: dw 0
baseRate8: db 0
changed8: db 0
exact8: db 0
sumTick8: ds 3
partTick8: dw 0
blockEnd8: dw 0
frameCount8: ds 3
rateSum8: dd 0
poll8: db 0
device8: db 0
previous8: db 0
subsecond8: db 0
age8: db 0
statEnd8:
info8buf: ds 51
    assert $ <= #3555
