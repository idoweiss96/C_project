; t15_err_imm_range.as - ERROR: immediate value out of 12-bit range
; 2048 is too large (max is 2047 = 0x7FF)
        mov #2048, r0
        stop
