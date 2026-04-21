#include <stdio.h>
#include "pre_assembler.h"
#include "first_pass.h"
#include "second_pass.h"
#include "symbol_table.h"

/* main entry point for the whole assembler proccess */
int main(int argc, char *argv[])
{
    int i;
    int res;
    int any_error = 0;

    /* make sure we got some files in the command line */
    if (argc < 2)
    {
        printf("Usage: assembler <file1.as> [file2.as ...]\n");
        return 1;
    }

    for (i = 1; i < argc; i++)
    {
        /* clean the symbol table for each new file */
        reset_sym_tab();

        /* phase 1: expand macros and create .am file */
        res = start_pre_asm(argv[i]);
        if (res != 0)
        {
            printf("%s: pre-assembler failed to run\n", argv[i]);
            pre_asm_cleanup();
            free_syms();
            any_error = 1;
            continue;
        }

        /* phase 2: first pass to find symbols and data */
        res = first_step(argv[i]);
        pre_asm_cleanup(); /* macro list no longer needed after first pass */
        if (res != 0)
        {
            printf("%s: something went wrong in first pass\n", argv[i]);
            free_syms();
            any_error = 1;
            continue;
        }

        /* phase 3: second pass to build the actual binary */
        res = second_step(argv[i]);
        if (res != 0)
        {
            printf("%s: second pass error\n", argv[i]);
            free_syms();
            any_error = 1;
            continue;
        }

        /* if we reached here, everything is ok */
        printf("%s: assembled successfully (.ob, .ent, .ext)\n", argv[i]);

        /* done with this file, clear symbols from memory */
        free_syms();
    }

    return any_error ? 1 : 0;
}