    org #fda4
help_body:
    db "Up / Down",0,"Move by one item",0
    db "Left / Right",0,"Page up / down",0
    db "Home / End",0,"First / last item in panel",0
    db "Enter",0,"Open folder, playlist or track",0
    db "Tab",0,"Switch panel and keep both cursors",0
    db "Space",0,"Add on left, remove on right",0
    db "Backspace",0,"Clear playlist after confirmation",0
    db "S",0,"Save playlist here (SD1 only)",0
    db "F",0,"Find by name in the active panel",0
    db "Tab while searching",0,"English / Russian",0
    db "R",0,"Read the current directory again",0
    db "D",0,"Choose a drive",0
    db "O",0,"Options",0
    db "C",0,"Play an audio CD (IDE)",0
    db "Esc",0,"Cancel, stop or go up",0
    db "P during playback",0,"Pause or resume",0
    db "Left / Right in music",0,"Previous / next track",0
    db "[ / ] in .AY",0,"Previous / next song in the file",0,0

help_end18:
    assert $ <= #10000
