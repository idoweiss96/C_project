; limits_data_err.as - data out of 12-bit range (error in second pass)
; 2048 > 2047 (max), -2049 < -2048 (min)
; First pass accepts these (no range check), second pass rejects them
ERRMAX:  .data 2048
ERRMIN:  .data -2049
         stop
