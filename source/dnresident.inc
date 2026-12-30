;; UI only. Compact consecutive strings in both UI banks. As with labelat,
;; return the end position in HL and the last attribute in C.
    macro labelrow18 X,Y,COLOR,STRING
    db COLOR
    dw STRING,#4000+256*Y+X
    endm
    macro label18 X,Y,COLOR,STRING
    call label_one18
    labelrow18 X,Y,COLOR,STRING
    endm
;; The three UI gates skip the adapter entirely on Dark/Blue. In DN
;; map once per run and give the caller its original C, A and flags back.
