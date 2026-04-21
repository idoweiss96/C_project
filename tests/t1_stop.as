; t1_stop.as - simplest possible program: just stop
; Expected: 1 code word at 0100, 0 data words
; stop: opcode=15, funct=0 -> 0xF00
MAIN:   stop
