; ==============================================
; errors_test.as - Testing all error handling
; ==============================================

; 1. Invalid label names
1BAD_LABEL: mov r1, r2
TOO_LONG_LABEL_NAME_EXCEEDING_MAX_LEN: .data 5
BAD^CHARS:  .data 6

; 2. Duplicate labels
DUP_LABEL: .data 1
DUP_LABEL: .string "duplicate"

; 3. Invalid instructions and directives
fake_inst r1, r2

; 4. Operand count errors
mov r1
add r1, r2, r3
stop r1

; 5. Invalid addressing modes
lea #5, r1
add #5, #6

; 6. Invalid registers
mov r8, r1
mov r-1, r2

; 7. Invalid data/strings
.data 5, , 6
.data 5.5
.string "bad
.string bad"

; 8. Entry/Extern conflicts
.extern EXT_LBL
.entry EXT_LBL
.entry MISSING
