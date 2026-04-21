; ==============================================
; valid_test.as - Testing all valid instructions,
; addressing modes, and edge cases.
; NOTE: Labels/macros use letters+digits only (no underscore per spec)
; ==============================================

.entry MAIN
.entry LOOP
.extern EXTVAR

; Macro definition before usage
mcro DOMATH
    add r1, r2
    sub r3, r4
mcroend

MAIN:     mov    r3 , LENGTH
          lea    STR, r1
LOOP:     jmp    L1

          ; Using the macro
          DOMATH

L1:       prn    #-5
          cmp    r1, EXTVAR
          bne    LOOP

          ; Multiple spaces between opcode and operand
          inc                r5

END:      stop

; Data and String directives
LENGTH:   .data  6, -9, 15  ,  100 , -200
STR:      .string "Valid String!"

; Empty lines and comments below
