; t12_extern_used.as - extern label actually used in instruction
; Should create .ext file with the address where EXT is referenced
        .extern EXTVAL
        mov EXTVAL, r0
        stop
