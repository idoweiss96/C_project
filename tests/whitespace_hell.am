; ==============================================
; whitespace_hell.as - Stress testing the parser
; ==============================================

; 1. Valid weird spacing
         add      r1   ,   r2
LBL1:    .data    1  ,2 , 3    ,    4

; 2. Missing commas (Errors)
         sub r1 r2
         .data 5 6 7

; 3. Multiple consecutive commas (Errors)
         mov r1,,r2
         .data 1, , 2

; 4. Comma at beginning or end (Errors)
         add ,r1, r2
         add r1, r2,
         .data ,5, 6
         .data 5, 6,

; 5. Extraneous text after valid instruction (Errors)
         stop right now
         rts r1 extra text
         .string "hello" world
