; ==============================================
; macros_test.as - Testing Macro edge cases
; ==============================================

; Macro with same name as instruction - rejected
mcro mov
    add r1, r2
mcroend

MAIN:     lea STR, r1

; Normal macro
mcro M1
    prn #1
    prn #2
mcroend

          ; Spacing before and after macro call
          M1

          stop

STR:      .string "Macro Test"
