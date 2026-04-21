; bug3_test.as - two second-pass errors, should report BOTH
; Bug 3: once err_flag=1, parse_ln suppresses subsequent errors
         mov #2048, r0
         .data 2048
         stop
