; t6_relative.as - relative addressing mode (%)
; jmp %LOOP: at address 100, LOOP at 100
; operand word at 101, distance = 100-(100+1) = -1 -> 0xFFF
LOOP:   inc r0
        jmp %LOOP
        stop
