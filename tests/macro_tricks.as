; ==============================================
; macro_tricks.as - Pre-assembler stress test
; NOTE: mcro with reserved word kills whole file immediately.
;   Each scenario should ideally be a separate file.
; ==============================================

; 1. Macro with reserved word name (Error - file rejected here)
mcro mov
    prn #1
mcroend

; Everything below is UNREACHABLE (pre-asm fails above)

; 2. Extra text on mcro line
mcro BADDEF extra
    sub r1, r2
mcroend extra

; 3. Forward macro call - pre-asm is 2-pass so this WORKS (see forward_macro_test.as)
MAIN:    CALLLATER
         stop

mcro CALLLATER
    inc r1
mcroend
