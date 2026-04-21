; ==============================================
; limits_and_edges.as - Testing 12-bit limits
; and 31-character label limits.
; ==============================================

; 1. 12-bit data limits (Range: -2048 to 2047)
VALID_MAX:   .data 2047
VALID_MIN:   .data -2048
VALID_ZERO:  .data 0

ERROR_MAX:   .data 2048
ERROR_MIN:   .data -2049

; 2. Label length limits (Max 31 characters)
EXACTLY_31_CHARACTERS_LONG_LBL1: mov r1, r2
THIS_LABEL_IS_EXACTLY_32_CHARS_X: .data 5

; 3. Extreme strings
EMPTY_STR:   .string ""
ONE_CHAR:    .string "a"

; 4. Extreme registers
          mov r7, r0
          add r8, r1

          stop
