; forward_macro_test.as
; Tests that macro called BEFORE its definition works correctly.
; The pre-assembler does 2 passes (collect macros, then expand),
; so forward macro calls are fully supported.
         LATEMACRO
         stop

mcro LATEMACRO
    mov #42, r0
    prn r0
mcroend
