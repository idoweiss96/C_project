; ==============================================
; macros_test.as - Testing Macro edge cases
; SPLIT into two sections:
;   Section A (this file) - tests mcro reserved-word rejection
;   Section B (macros_valid.as) - tests valid macro features
; ==============================================

; mcro with reserved word name - entire file rejected here
mcro mov
    add r1, r2
mcroend

; Everything below is unreachable (file already failed above)
MAIN:     lea STR, r1
mcro M1
    prn #1
    prn #2
mcroend
          M1
          stop
STR:      .string "MacroTest"
