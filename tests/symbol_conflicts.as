; ==============================================
; symbol_conflicts.as - Breaking the Symbol Table
; ==============================================

; 1. Defining a label as both extern and entry (Error)
.extern SHARED_LBL
.entry  SHARED_LBL

; 2. Declaring entry for a label never defined (Error)
.entry GHOST_LABEL

; 3. Defining a label that is a reserved word (Error)
mov:     .data 5
r1:      inc r2
mcro:    stop

; 4. Redefining an extern label inside the file (Error)
.extern EXT_VAR
EXT_VAR: mov r1, r2

; 5. Using a label before defining it (VALID - Forward reference)
         jmp FORWARD
         prn #5
FORWARD: stop
