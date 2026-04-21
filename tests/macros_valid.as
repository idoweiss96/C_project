; ==============================================
; macros_valid.as - Valid macro features
; Tests: expansion, spacing around call, defined-but-not-called macro
; ==============================================

; Macro defined but never called - VALID, just not expanded
mcro LONELY
    add r1, r2
mcroend

; Normal macro used with spaces before/after call
mcro M1
    prn #1
    prn #2
mcroend

MAIN:     lea STR, r1

          M1

          stop

STR:      .string "MacroTest"
