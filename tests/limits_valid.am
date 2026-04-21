; limits_valid.as - valid boundary values (should PASS)
; 12-bit limits: -2048 and 2047 are valid
VALIDMAX:  .data 2047
VALIDMIN:  .data -2048
VALIDZERO: .data 0
; 31-char label (exactly at limit) - valid
EXACTLY31CHARACTERSLONGLABELNAM: mov r1, r2
; Empty string = 1 word (just null terminator) - valid
EMPTYSTR:  .string ""
ONECHAR:   .string "a"
; Edge registers r0 and r7 - valid
          mov r7, r0
          stop
