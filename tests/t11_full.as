; t11_full.as - comprehensive test with many instruction types
        .extern EXTVAR

        .entry START

START:  mov #-1, r2
        cmp r2, r2
        lea DATA, r1
        clr r0
        not r1
        inc r2
        dec r2
        red r0
        prn r1
        jsr SUBRTN
        rts
SUBRTN: mov r0, r1
        jmp START
        stop

DATA:   .data 5, -3, 0
STR:    .string "abc"
