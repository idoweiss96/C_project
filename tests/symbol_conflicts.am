; ==============================================
; symbol_conflicts.as - Breaking the Symbol Table
; NOTE: Removed "mcro: stop" - pre-asm mistakes it for macro definition.
;   Reserved-word labels are caught by first pass, not pre-assembler.
;   Use separate file to test reserved-word labels.
; ==============================================

; 1. Label as both extern and entry (Error)
.extern SHAREDLBL
.entry  SHAREDLBL

; 2. Entry for label never defined (Error - caught at end of first pass)
.entry GHOSTLABEL

; 3. Redefining an extern label inside the file (Error)
.extern EXTVAR
EXTVAR: mov r1, r2

; 4. Using a label before defining it (VALID - forward reference)
         jmp FORWARD
         prn #5
FORWARD: stop
