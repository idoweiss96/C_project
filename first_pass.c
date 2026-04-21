#include "first_pass.h"
#include "pre_assembler.h"
#include "symbol_table.h"
#include "constants.h"
#include "utils.h"
#include "types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int ic;
static int dc;
static int err_flag; /* used this instead of has_error */

/* swap extension to .am, finds last dot so "my.proj.as" → "my.proj.am" */
static void make_am_name(const char *base, char *buf, int max)
{
    const char *p;
    const char *last_dot = NULL;
    int len;

    if (!base || !buf || max < 5) return;

    for (p = base; *p; p++)
        if (*p == '.') last_dot = p;

    len = last_dot ? (int)(last_dot - base) : (int)(p - base);
    if (len >= max - 4) len = max - 5;

    strncpy(buf, base, (size_t)len);
    buf[len] = '\0';
    strcat(buf, ".am");
}

/* quick check for registers r0 to r7 */
static int is_reg(const char *tok)
{
    if (!tok || tok[0] != 'r') return 0;
    return tok[1] >= '0' && tok[1] <= '7' && tok[2] == '\0';
}

static int is_reserved_word(const char *name)
{
    static const char *ops[] = {
        "mov", "cmp", "add", "sub", "lea",
        "clr", "not", "inc", "dec", "jmp",
        "bne", "red", "prn", "jsr", "rts", "stop"
    };
    static const char *dirs[] = { ".data", ".string", ".entry", ".extern", "mcro", "mcroend" };
    int i;

    if (!name) return 0;

    for (i = 0; i < (int)(sizeof(ops) / sizeof(ops[0])); i++)
        if (strcmp(name, ops[i]) == 0) return 1;

    for (i = 0; i < (int)(sizeof(dirs) / sizeof(dirs[0])); i++)
        if (strcmp(name, dirs[i]) == 0) return 1;

    if (is_reg(name)) return 1;

    return pre_asm_is_macro(name);
}

static int is_valid_label_name(const char *name)
{
    int i;
    size_t len;

    if (!name || name[0] == '\0') return 0;
    len = strlen(name);
    if (len == 0 || len > MAX_LABEL_LEN) return 0;
    if (!((name[0] >= 'A' && name[0] <= 'Z') || (name[0] >= 'a' && name[0] <= 'z'))) return 0;

    for (i = 1; i < (int)len; i++)
    {
        if (!((name[i] >= 'A' && name[i] <= 'Z') ||
              (name[i] >= 'a' && name[i] <= 'z') ||
              (name[i] >= '0' && name[i] <= '9')))
            return 0;
    }

    return !is_reserved_word(name);
}

static int is_valid_num_token(const char *tok)
{
    const char *p;
    if (!tok || tok[0] == '\0') return 0;

    p = tok;
    if (*p == '+' || *p == '-') p++;
    if (*p < '0' || *p > '9') return 0;

    while (*p >= '0' && *p <= '9') p++;
    return *p == '\0';
}

static int parse_single_symbol_operand(const char *text, char *out, int out_sz)
{
    char ops_buf[1][64];
    int count = 0;

    if (!out || out_sz <= 1) return -1;
    if (parse_operand_tokens(text ? text : "", (char *)ops_buf, 1, 64, &count) != 0) return -1;
    if (count != 1) return -1;
    if (!is_valid_label_name(ops_buf[0])) return -1;

    strncpy(out, ops_buf[0], (size_t)(out_sz - 1));
    out[out_sz - 1] = '\0';
    return 0;
}

/* determine addressing mode from token (0=immediate,1=direct,2=relative,3=register) */
static int mode_from_tok(const char *tok, int allow_rel)
{
    if (!tok || tok[0] == '\0') return -1;
    if (tok[0] == '#') return 0;
    if (tok[0] == '%') return allow_rel ? 2 : -1; /* % only valid for jmp/bne/jsr */
    if (is_reg(tok)) return 3;
    return 1;
}

/* 1 if mode is a legal source mode for the given opcode */
static int valid_src_mode(const char *op, int mode)
{
    if (strcmp(op, "lea") == 0) return mode == 1; /* direct only */
    return (mode >= 0 && mode <= 3);              /* all others: any mode */
}

/* 1 if mode is a legal destination mode for the given opcode */
static int valid_dst_mode(const char *op, int mode)
{
    /* jmp/bne/jsr: only direct (1) or relative (2) per spec addressing-mode table */
    if (strcmp(op, "jmp") == 0 || strcmp(op, "bne") == 0 || strcmp(op, "jsr") == 0)
        return (mode == 1 || mode == 2);
    /* cmp and prn accept any destination mode including immediate */
    if (strcmp(op, "cmp") == 0 || strcmp(op, "prn") == 0)
        return (mode >= 0 && mode <= 3);
    /* all other instructions: destination cannot be immediate */
    return (mode >= 1 && mode <= 3);
}

/* check if operand takes extra word in memory */
static int needs_ext_word(const char *tok, int allow_rel)
{
    if (!tok || tok[0] == '\0') return 0;
    
    if (tok[0] == '#') return 1; /* immediate */
    if (tok[0] == '%' && allow_rel) return 1; /* relative % */

    return 1; /* registers, labels — all take an extra word per spec */
}

/* figure out how many words the whole instruction needs */
static int calc_inst_size(const char *op, const char *params)
{
    int needed_ops = 0;
    int total_words = 1; /* basic word for the command */
    char ops_buf[2][64];
    char *word;
    int parsed_ops = 0;
    int i;
    int rel_ok = 0;

    if (!op) return -1;

    if (strcmp(op, "mov") == 0 || strcmp(op, "cmp") == 0 ||
        strcmp(op, "add") == 0 || strcmp(op, "sub") == 0 ||
        strcmp(op, "lea") == 0)
    {
        needed_ops = 2;
    }
    else if (strcmp(op, "clr") == 0 || strcmp(op, "not") == 0 ||
             strcmp(op, "inc") == 0 || strcmp(op, "dec") == 0 ||
             strcmp(op, "jmp") == 0 || strcmp(op, "bne") == 0 ||
             strcmp(op, "jsr") == 0 || strcmp(op, "red") == 0 ||
             strcmp(op, "prn") == 0)
    {
        needed_ops = 1;
    }
    else if (strcmp(op, "rts") == 0 || strcmp(op, "stop") == 0)
    {
        needed_ops = 0;
    }
    else return -1; /* bad opcode */

    /* only jumps allow relative */
    if (strcmp(op, "jmp") == 0 || strcmp(op, "bne") == 0 || strcmp(op, "jsr") == 0)
        rel_ok = 1;

    if (needed_ops == 0)
    {
        const char *q = params ? params : "";
        while (*q == ' ' || *q == '\t') q++;
        if (*q != '\0' && *q != '\n' && *q != ';') return -1;
        return 1;
    }

    if (parse_operand_tokens(params ? params : "", (char *)ops_buf, 2, 64, &parsed_ops) != 0)
        return -1;

    if (parsed_ops != needed_ops) return -1;

    /* validate addressing modes per instruction spec */
    if (needed_ops == 2)
    {
        if (!valid_src_mode(op, mode_from_tok(ops_buf[0], rel_ok))) return -1;
        if (!valid_dst_mode(op, mode_from_tok(ops_buf[1], rel_ok))) return -1;
    }
    else if (needed_ops == 1)
    {
        if (!valid_dst_mode(op, mode_from_tok(ops_buf[0], rel_ok))) return -1;
    }

    for (i = 0; i < parsed_ops; i++)
    {
        word = ops_buf[i];
        if (word[0] == '#')
        {
            if (!is_valid_num_token(word + 1)) return -1;
        }
        else if (word[0] == '%')
        {
            if (word[1] == '\0') return -1;
        }
        total_words += needs_ext_word(word, rel_ok);
    }

    return total_words;
}

/* count elements in .data arrays */
static int count_data_words(char *ptr)
{
    int count = 0;
    if (parse_data_values(ptr, NULL, 0, &count) != 0) return -1;
    return count;
}

/* count chars in string to know size */
static int count_str_words(const char *ln)
{
    const char *p;
    int count = 0;

    if (!ln) return 0;

    p = ln;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '"') return -1;

    p++;
    while (*p && *p != '"')
    {
        count++;
        p++;
    }

    if (*p != '"') return -1; /* missing closing quote */
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '\0' && *p != '\n' && *p != ';') return -1; /* junk after string */

    return count + 1; /* plus one for null terminator \0 */
}

/* phase 1 main function */
int first_step(const char *fname)
{
    FILE *f;
    char am_file[256];
    char ln[MAX_LINE_LEN + 2];
    char word[MAX_LABEL_LEN + 2];
    char *p;
    int size;
    int line_num = 0;

    if (!fname) return -1;

    make_am_name(fname, am_file, (int)sizeof(am_file));
    f = fopen(am_file, "r");
    if (!f) return -1;

    ic = IC_INIT;
    dc = 0;
    err_flag = 0;

    while (fgets(ln, (int)sizeof(ln), f))
    {
        line_num++;

        if (strlen(ln) > 0 && ln[strlen(ln) - 1] != '\n' && !feof(f))
        {
            fprintf(stderr,"%s:%d: error: line too long\n", am_file, line_num);
            err_flag = 1;
            while (!feof(f) && fgetc(f) != '\n') ; /* drain rest of long line */
            continue;
        }
        strip_cr(ln);

        if (is_empty_line(ln) || is_comment_line(ln)) continue;

        p = skip_whitespace((char *)ln);
        if (*p == ':')
        {
            fprintf(stderr,"%s:%d: error: unexpected ':' at start of line\n", am_file, line_num);
            err_flag = 1;
            continue;
        }

        p = (char *)ln;
        if (!get_token(&p, word, (int)sizeof(word)))
        {
            if (*p != '\0' && *p != '\n' && *p != ';')
            {
                fprintf(stderr,"%s:%d: error: unexpected character '%c'\n", am_file, line_num, *p);
                err_flag = 1;
            }
            continue;
        }

        /* is this a label? */
        if (*p == ':')
        {
            char lbl[MAX_LABEL_LEN + 2];

            p++; /* skip the ':' */
            strncpy(lbl, word, (size_t)(MAX_LABEL_LEN + 1));
            lbl[MAX_LABEL_LEN + 1] = '\0';

            if (strlen(lbl) > 0)
            {
                if (!is_valid_label_name(lbl))
                {
                    fprintf(stderr,"%s:%d: error: invalid label name '%s'\n", am_file, line_num, lbl);
                    err_flag = 1;
                    continue;
                }

                if (!get_token(&p, word, (int)sizeof(word)))
                {
                    if (*p != '\0' && *p != '\n' && *p != ';')
                    {
                        fprintf(stderr,"%s:%d: error: unexpected character '%c' after label\n", am_file, line_num, *p);
                        err_flag = 1;
                        continue;
                    }
                    /* label alone on line */
                    if (symbol_add(lbl, ic, TYPE_CODE) != 0)
                    {
                        fprintf(stderr,"%s:%d: error: duplicate label '%s'\n", am_file, line_num, lbl);
                        err_flag = 1;
                    }
                    continue;
                }

                /* skip labels before entry/extern per spec */
                if (strcmp(word, ".entry") == 0 || strcmp(word, ".extern") == 0)
                {
                    if (strcmp(word, ".entry") == 0)
                    {
                        if (parse_single_symbol_operand(p, word, (int)sizeof(word)) != 0)
                        {
                            fprintf(stderr,"%s:%d: error: bad .entry operand\n", am_file, line_num);
                            err_flag = 1;
                        }
                        else if (symbol_mark_entry(word) != 0)
                        {
                            fprintf(stderr,"%s:%d: error: cannot mark '%s' as entry\n", am_file, line_num, word);
                            err_flag = 1;
                        }
                    }
                    else
                    {
                        if (parse_single_symbol_operand(p, word, (int)sizeof(word)) != 0)
                        {
                            fprintf(stderr,"%s:%d: error: bad .extern operand\n", am_file, line_num);
                            err_flag = 1;
                        }
                        else if (symbol_add(word, 0, TYPE_EXTERN) != 0)
                        {
                            /* spec p.20: duplicate .extern with same label is not an error */
                            if (!(symbol_exists(word) && (symbol_get_attr(word) & TYPE_EXTERN)))
                            {
                                fprintf(stderr,"%s:%d: error: duplicate symbol '%s'\n", am_file, line_num, word);
                                err_flag = 1;
                            }
                        }
                    }
                    continue;
                }

                if (strcmp(word, ".data") == 0 || strcmp(word, ".string") == 0)
                {
                    if (symbol_add(lbl, dc, TYPE_DATA) != 0)
                    {
                        fprintf(stderr,"%s:%d: error: duplicate label '%s'\n", am_file, line_num, lbl);
                        err_flag = 1;
                    }

                    if (strcmp(word, ".data") == 0)
                    {
                        size = count_data_words(p);
                        if (size < 0)
                        {
                            fprintf(stderr,"%s:%d: error: bad .data values\n", am_file, line_num);
                            err_flag = 1;
                        }
                        else dc += size;
                    }
                    else
                    {
                        size = count_str_words(p);
                        if (size < 0)
                        {
                            fprintf(stderr,"%s:%d: error: bad .string value\n", am_file, line_num);
                            err_flag = 1;
                        }
                        else dc += size;
                    }
                }
                else
                {
                    /* regular code label */
                    if (symbol_add(lbl, ic, TYPE_CODE) != 0)
                    {
                        fprintf(stderr,"%s:%d: error: duplicate label '%s'\n", am_file, line_num, lbl);
                        err_flag = 1;
                    }

                    size = calc_inst_size(word, p);
                    if (size < 0)
                    {
                        fprintf(stderr,"%s:%d: error: bad instruction '%s'\n", am_file, line_num, word);
                        err_flag = 1;
                    }
                    else ic += size;
                }
                continue;
            }
        }

        /* parse without label */
        p = (char *)ln;
        if (!get_token(&p, word, (int)sizeof(word))) continue;

        if (strcmp(word, ".data") == 0)
        {
            size = count_data_words(p);
            if (size < 0)
            {
                fprintf(stderr,"%s:%d: error: bad .data values\n", am_file, line_num);
                err_flag = 1;
            }
            else dc += size;
        }
        else if (strcmp(word, ".string") == 0)
        {
            size = count_str_words(p);
            if (size < 0)
            {
                fprintf(stderr,"%s:%d: error: bad .string value\n", am_file, line_num);
                err_flag = 1;
            }
            else dc += size;
        }
        else if (strcmp(word, ".entry") == 0)
        {
            if (parse_single_symbol_operand(p, word, (int)sizeof(word)) != 0)
            {
                fprintf(stderr,"%s:%d: error: bad .entry operand\n", am_file, line_num);
                err_flag = 1;
            }
            else if (symbol_mark_entry(word) != 0)
            {
                fprintf(stderr,"%s:%d: error: cannot mark '%s' as entry\n", am_file, line_num, word);
                err_flag = 1;
            }
        }
        else if (strcmp(word, ".extern") == 0)
        {
            if (parse_single_symbol_operand(p, word, (int)sizeof(word)) != 0)
            {
                fprintf(stderr,"%s:%d: error: bad .extern operand\n", am_file, line_num);
                err_flag = 1;
            }
            else if (symbol_add(word, 0, TYPE_EXTERN) != 0)
            {
                /* spec: duplicate .extern with same label is not an error */
                if (!(symbol_exists(word) && (symbol_get_attr(word) & TYPE_EXTERN)))
                {
                    fprintf(stderr,"%s:%d: error: duplicate symbol '%s'\n", am_file, line_num, word);
                    err_flag = 1;
                }
            }
        }
        else
        {
            size = calc_inst_size(word, p);
            if (size < 0)
            {
                fprintf(stderr,"%s:%d: error: bad instruction '%s'\n", am_file, line_num, word);
                err_flag = 1;
            }
            else ic += size;
        }
    }

    symbol_update_data_values(ic);

    if (ic + dc > MEMORY_SIZE)
    {
        fprintf(stderr, "%s: error: program exceeds memory limit (%d words)\n", am_file, MEMORY_SIZE);
        err_flag = 1;
    }

    if (symbol_all_entries_defined() != 0)
    {
        fprintf(stderr,"%s: error: .entry symbol not defined\n", am_file);
        err_flag = 1;
    }

    fclose(f);

    return err_flag ? -1 : 0;
}