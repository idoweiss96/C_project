; ==============================================
; limits_and_edges.as - Testing 12-bit limits
; and 31-character label limits.
; NOTE: Underscore not allowed in labels (spec: letters+digits only)
; ==============================================

; 1. 12-bit data limits (valid: -2048 to 2047)
VALIDMAX:  .data 2047
VALIDMIN:  .data -2048
VALIDZERO: .data 0

; Out of range - error detected in second pass
ERRORMAX:  .data 2048
ERRORMIN:  .data -2049

; 2. Label length limits (Max 31 characters)
EXACTLY31CHARACTERSLONGLABELNAM: mov r1, r2
THISLABELHASEXACTLYTHIRTYTWOCHAR: .data 5

; 3. Extreme strings
EMPTYSTR:  .string ""
ONECHAR:   .string "a"

; 4. Extreme registers
          mov r7, r0
          add r8, r1

          stop
