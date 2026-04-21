; ==============================================
; valid_test.as - Testing all valid instructions,
; addressing modes, and edge cases.
; ==============================================

.entry MAIN
.entry LOOP
.extern EXT_VAR

; Macro definition before usage
mcro DO_MATH
    add r1, r2
    sub r3, r4
mcroend

MAIN:     mov    r3 , LENGTH
          lea    STR, r1
LOOP:     jmp    L1

          ; Using the macro
          DO_MATH

L1:       prn    #-5
          cmp    r1, EXT_VAR
          bne    LOOP

          ; Multiple spaces
          inc                r5

END:      stop

; Data and String directives
LENGTH:   .data  6, -9, 15  ,  100 , -200
STR:      .string "Valid String!"

; Empty lines and comments below
