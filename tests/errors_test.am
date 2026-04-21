; ==============================================
; errors_test.as - Testing all error handling
; NOTE: Uses valid-format names to isolate each error category
; ==============================================

; 1. Invalid label names
1BADLABEL: mov r1, r2
BADCHARS^: .data 6

; 2. Duplicate labels
DUPLABEL: .data 1
DUPLABEL: .string "duplicate"

; 3. Invalid instructions
fakeinst r1, r2

; 4. Operand count errors
mov r1
add r1, r2, r3
stop r1

; 5. Invalid addressing modes
lea #5, r1
add #5, #6

; 6. Invalid registers (r8 treated as undefined label - 2nd pass error)
mov r8, r1

; 7. Invalid data/strings
.data 5, , 6
.data 5.5
.string "bad
.string bad"

; 8. Entry/Extern conflicts
.extern EXTLBL
.entry EXTLBL
.entry MISSING
