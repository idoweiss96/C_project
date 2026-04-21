#ifndef PRE_ASSEMBLER_H
#define PRE_ASSEMBLER_H

int  start_pre_asm(const char *fname);
int  pre_asm_is_macro(const char *name);
void pre_asm_cleanup(void);

#endif