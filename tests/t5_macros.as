; t5_macros.as - macro expansion
mcro INIT
        mov #0, r0
        mov #0, r1
mcroend

mcro HALT
        stop
mcroend

        INIT
        add #1, r0
        HALT
