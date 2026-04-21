; ==============================================
; macro_tricks.as - Pre-assembler stress test
; ==============================================

; 1. Macro with reserved word name (Error)
mcro mov
    prn #1
mcroend

; 2. Macro defined but never called (VALID)
mcro LONELY
    add r1, r2
mcroend

; 3. Extraneous text on macro definition/end (Errors)
mcro BAD_MACRO extra
    sub r1, r2
mcroend extra

; 4. Forward macro call - pre-assembler is 2-pass so this WORKS
MAIN:    CALL_LATER
         stop

mcro CALL_LATER
    inc r1
mcroend
