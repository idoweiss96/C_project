#include "second_pass.h"
#include "symbol_table.h"
#include "constants.h"
#include "utils.h"
#include "types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CODE MEMORY_SIZE
#define MAX_DATA MEMORY_SIZE

/* basic machine word struct */
typedef struct {
    int val;
    char are; /* A, R or E */
} m_word;

static m_word code_arr[MAX_CODE];
static m_word data_arr[MAX_DATA];
static int c_len;
static int d_len;
static int ic;
static int dc;
static int icf;
static int err_flag;

/* linked list to track externals we used */
typedef struct ext_node {
    char *name;
    int addr;
    struct ext_node *next;
} ext_node;

static ext_node *ext_head = NULL;

static void save_ext(const char *name, int address)
{
    ext_node *node;

    node = (ext_node *)malloc(sizeof(ext_node));
    if (!node)
    {
        err_flag = 1;
        return;
    }
    node->name = (char *)malloc(strlen(name) + 1);
    if (!node->name)
    {
        free(node);
        err_flag = 1;
        return;
    }
    strcpy(node->name, name);
    node->addr = address;
    node->next = ext_head;
    ext_head = node;
}

static void free_exts(void)
{
    ext_node *curr = ext_head;
    while (curr)
    {
        ext_node *tmp = curr->next;
        free(curr->name);
        free(curr);
        curr = tmp;
    }
    ext_head = NULL;
}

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

/* get filename without extension, strips from last dot */
static void get_raw_name(const char *path, char *buf, int max)
{
    const char *p;
    const char *last_dot = NULL;
    int len;

    if (!path || !buf || max <= 0) return;

    for (p = path; *p; p++)
        if (*p == '.') last_dot = p;

    len = last_dot ? (int)(last_dot - path) : (int)(p - path);
    if (len >= max) len = max - 1;

    strncpy(buf, path, (size_t)len);
    buf[len] = '\0';
}

/* convert int to 3 hex digits string */
static void num_to_hex(int val, char *buf)
{
    unsigned int u = (unsigned int)(val & 0xFFF); /* mask 12 bits */
    int i;

    for (i = 2; i >= 0; i--)
    {
        buf[i] = "0123456789ABCDEF"[u % 16];
        u /= 16;
    }
    buf[3] = '\0';
}

static int is_reg(const char *tok)
{
    if (!tok || tok[0] != 'r') return 0;
    return tok[1] >= '0' && tok[1] <= '7' && tok[2] == '\0';
}

/* reads strict integer token, optional leading # */
static int parse_val(const char *tok, int allow_hash, int *ok)
{
    char *endptr;
    long v;
    const char *p = tok;

    if (ok) *ok = 0;
    if (!tok) return 0;

    if (allow_hash && *p == '#') p++;
    if (*p == '\0') return 0;

    v = strtol(p, &endptr, 10);
    if (endptr == p || *endptr != '\0') return 0;

    if (ok) *ok = 1;
    return (int)v;
}

/* encode a single operand. sets value and ARE. returns addressing mode */
static int encode_oprnd(const char *tok, int curr_ic, int *out_val, char *out_are, int allow_rel)
{
    int target, dist;
    symbol_attribute attr;

    if (!tok || tok[0] == '\0') return -1;
    
    /* immediate # */
    if (tok[0] == '#')
    {
        int ok = 0;
        int raw = parse_val(tok, 1, &ok);
        if (!ok) return -1;
        if (raw < -2048 || raw > 2047) return -1; /* 12-bit 2's complement range */
        *out_val = raw & 0xFFF;
        *out_are = 'A';
        return 0;
    }
    
    /* relative % */
    if (tok[0] == '%' && allow_rel)
    {
        if (!symbol_exists(tok + 1)) return -1;
        attr = symbol_get_attr(tok + 1);

        if (attr & TYPE_EXTERN)
            return -1; /* spec p.5: relative addressing cannot use external labels */
        target = symbol_lookup(tok + 1);
        dist = target - (curr_ic + 1);
        *out_val = dist & 0xFFF;
        *out_are = 'A';
        return 2;
    }
    
    /* register */
    if (is_reg(tok))
    {
        *out_val = 1 << (tok[1] - '0');
        *out_are = 'A';
        return 3;
    }
    
    /* direct (label) */
    target = symbol_lookup(tok);
    if (target < 0) return -1;
    
    attr = symbol_get_attr(tok);
    *out_val = target & 0xFFF;
    
    if (attr & TYPE_EXTERN)
    {
        *out_are = 'E';
        save_ext(tok, curr_ic + 1);
    }
    else
    {
        *out_are = 'R';
    }
    return 1;
}

static int valid_src_mode(const char *op, int mode)
{
    if (strcmp(op, "lea") == 0) return mode == 1;
    return (mode >= 0 && mode <= 3);
}

static int valid_dst_mode(const char *op, int mode)
{
    if (strcmp(op, "cmp") == 0 || strcmp(op, "prn") == 0)
        return (mode >= 0 && mode <= 3);
    if (strcmp(op, "jmp") == 0 || strcmp(op, "bne") == 0 || strcmp(op, "jsr") == 0)
        return (mode == 1 || mode == 2);
    return (mode >= 1 && mode <= 3);
}

/* return opcode num */
static int find_op(const char *op)
{
    if (strcmp(op, "mov") == 0) return 0;
    if (strcmp(op, "cmp") == 0) return 1;
    if (strcmp(op, "add") == 0 || strcmp(op, "sub") == 0) return 2;
    if (strcmp(op, "lea") == 0) return 4;
    if (strcmp(op, "clr") == 0 || strcmp(op, "not") == 0 || strcmp(op, "inc") == 0 || strcmp(op, "dec") == 0) return 5;
    if (strcmp(op, "jmp") == 0 || strcmp(op, "bne") == 0 || strcmp(op, "jsr") == 0) return 9;
    if (strcmp(op, "red") == 0) return 12;
    if (strcmp(op, "prn") == 0) return 13;
    if (strcmp(op, "rts") == 0) return 14;
    if (strcmp(op, "stop") == 0) return 15;
    return -1;
}

/* return func num */
static int find_func(const char *op)
{
    if (strcmp(op, "add") == 0 || strcmp(op, "clr") == 0 || strcmp(op, "jmp") == 0) return 10;
    if (strcmp(op, "sub") == 0 || strcmp(op, "not") == 0 || strcmp(op, "bne") == 0) return 11;
    if (strcmp(op, "inc") == 0 || strcmp(op, "jsr") == 0) return 12;
    if (strcmp(op, "dec") == 0) return 13;
    return 0;
}

/* make the binary word for code */
static int build_inst(const char *op_name, char *args)
{
    int op, fn, s_mode = 0, d_mode = 0;
    int s_val = 0, d_val = 0;
    char s_are = 'A', d_are = 'A';
    char ops_buf[2][64];
    int base_w;
    int allow_rel = 0;
    int ops_needed = 1;
    int parsed_ops = 0;

    op = find_op(op_name);
    fn = find_func(op_name);
    if (op < 0) return -1;

    if (strcmp(op_name, "jmp") == 0 || strcmp(op_name, "bne") == 0 || strcmp(op_name, "jsr") == 0)
        allow_rel = 1;

    /* no args commands */
    if (strcmp(op_name, "rts") == 0 || strcmp(op_name, "stop") == 0)
    {
        const char *q = args ? args : "";
        while (*q == ' ' || *q == '\t') q++;
        if (*q != '\0' && *q != '\n' && *q != ';') return -1;
        if (c_len >= MAX_CODE) return -1;
        code_arr[c_len].val = (op << 8) | (fn << 4);
        code_arr[c_len].are = 'A';
        c_len++; ic++;
        return 0;
    }

    if (strcmp(op_name, "mov") == 0 || strcmp(op_name, "cmp") == 0 ||
        strcmp(op_name, "add") == 0 || strcmp(op_name, "sub") == 0 ||
        strcmp(op_name, "lea") == 0)
        ops_needed = 2;

    if (parse_operand_tokens(args ? args : "", (char *)ops_buf, 2, 64, &parsed_ops) != 0)
        return -1;
    if (parsed_ops != ops_needed) return -1;

    if (ops_needed == 2)
    {
        /* src extra word is at ic+1, dest extra word is at ic+2 */
        s_mode = encode_oprnd(ops_buf[0], ic, &s_val, &s_are, allow_rel);
        if (s_mode < 0) return -1;

        d_mode = encode_oprnd(ops_buf[1], ic + 1, &d_val, &d_are, allow_rel);
        if (d_mode < 0) return -1;

        if (!valid_src_mode(op_name, s_mode) || !valid_dst_mode(op_name, d_mode))
            return -1;
    }
    else
    {
        /* only dest: extra word is at ic+1 */
        d_mode = encode_oprnd(ops_buf[0], ic, &d_val, &d_are, allow_rel);
        if (d_mode < 0) return -1;

        if (!valid_dst_mode(op_name, d_mode)) return -1;
    }

    /* bits 11-8=opcode, 7-4=funct, 3-2=src_mode, 1-0=dst_mode */
    base_w = (op << 8) | (fn << 4) | (s_mode << 2) | d_mode;

    if (c_len >= MAX_CODE) return -1;
    code_arr[c_len].val = base_w;
    code_arr[c_len].are = 'A';
    c_len++; ic++;

    /* every operand always gets its own extra word per spec */
    if (ops_needed == 2)
    {
        if (c_len >= MAX_CODE) return -1;
        code_arr[c_len].val = s_val;
        code_arr[c_len].are = s_are;
        c_len++; ic++;
    }
    if (c_len >= MAX_CODE) return -1;
    code_arr[c_len].val = d_val;
    code_arr[c_len].are = d_are;
    c_len++; ic++;
    return 0;
}

static int encode_data_arr(char *p)
{
    int vals[MAX_DATA];
    int cnt;
    int i;

    if (parse_data_values(p, vals, MAX_DATA, &cnt) != 0)
    {
        err_flag = 1;
        return -1;
    }

    for (i = 0; i < cnt && d_len < MAX_DATA; i++)
    {
        if (vals[i] < -2048 || vals[i] > 2047) { err_flag = 1; return -1; }
        data_arr[d_len].val = vals[i] & 0xFFF;
        data_arr[d_len].are = 'A';
        d_len++; dc++;
    }
    if (i < cnt)
    {
        err_flag = 1;
        return -1; /* data segment overflow */
    }
    return 0;
}

static int encode_str_arr(const char *ln)
{
    const char *p;

    if (!ln)
    {
        err_flag = 1;
        return -1;
    }

    p = ln;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '"')
    {
        err_flag = 1;
        return -1;
    }

    p++;
    while (*p && *p != '"' && d_len < MAX_DATA)
    {
        data_arr[d_len].val = ((unsigned char)*p) & 0xFFF;
        data_arr[d_len].are = 'A';
        d_len++; dc++;
        p++;
    }

    if (*p != '"')
    {
        err_flag = 1;
        return -1;
    }
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '\0' && *p != '\n' && *p != ';')
    {
        err_flag = 1;
        return -1;
    }

    /* put the \0 at the end */
    if (d_len < MAX_DATA)
    {
        data_arr[d_len].val = 0;
        data_arr[d_len].are = 'A';
        d_len++; dc++;
    }
    else
    {
        err_flag = 1;
        return -1; /* data segment overflow: no room for string null terminator */
    }
    return 0;
}

/* parse a single line for second pass */
static int parse_ln(char *ln)
{
    char word[MAX_LABEL_LEN + 2];
    char lbl[MAX_LABEL_LEN + 2];
    char *p;

    if (is_empty_line(ln) || is_comment_line(ln)) return 0;

    p = skip_whitespace(ln);
    if (*p == ':') { err_flag = 1; return -1; }

    p = ln;
    if (!get_token(&p, word, (int)sizeof(word)))
    {
        if (*p != '\0' && *p != '\n' && *p != ';') { err_flag = 1; return -1; }
        return 0;
    }

    /* skip label, we got it in pass 1 */
    if (*p == ':')
    {
        p++;
        strncpy(lbl, word, (size_t)(MAX_LABEL_LEN + 1));
        lbl[MAX_LABEL_LEN + 1] = '\0';

        if (!get_token(&p, word, (int)sizeof(word)))
        {
            if (*p != '\0' && *p != '\n' && *p != ';') { err_flag = 1; return -1; }
            return 0; /* standalone label */
        }
        
        if (strcmp(word, ".entry") == 0 || strcmp(word, ".extern") == 0) return 0;

        if (strcmp(word, ".data") == 0)
            return encode_data_arr(p);
        if (strcmp(word, ".string") == 0)
            return encode_str_arr(p);

        return build_inst(word, p);
    }

    if (strcmp(word, ".data") == 0)
        return encode_data_arr(p);
    if (strcmp(word, ".string") == 0)
        return encode_str_arr(p);
    if (strcmp(word, ".entry") == 0 || strcmp(word, ".extern") == 0) return 0;

    return build_inst(word, p);
}

/* helper for foreach entry */
static void dump_entry(const char *name, int val, void *ctx)
{
    fprintf((FILE *)ctx, "%s %04d\n", name, val);
}

/* create all the files (.ob, .ent, .ext) */
static int make_files(const char *base, int has_ent, int has_ext)
{
    FILE *f;
    char fname[256];
    char hex[8];
    int i;
    int c_sz = ic - IC_INIT;

    /* main object file */
    sprintf(fname, "%s.ob", base);
    f = fopen(fname, "w");
    if (!f) return -1;
    
    fprintf(f, "%d %d\n", c_sz, dc);
    
    for (i = 0; i < c_len; i++)
    {
        num_to_hex(code_arr[i].val, hex);
        fprintf(f, "%04d %s %c\n", IC_INIT + i, hex, code_arr[i].are);
    }
    for (i = 0; i < d_len; i++)
    {
        num_to_hex(data_arr[i].val, hex);
        fprintf(f, "%04d %s %c\n", icf + i, hex, data_arr[i].are);
    }
    fclose(f);

    /* entry file */
    if (has_ent)
    {
        sprintf(fname, "%s.ent", base);
        f = fopen(fname, "w");
        if (f)
        {
            symbol_foreach_entry(dump_entry, f);
            fclose(f);
        }
    }

    /* extern file */
    if (has_ext && ext_head != NULL)
    {
        ext_node *curr;
        sprintf(fname, "%s.ext", base);
        f = fopen(fname, "w");
        if (f)
        {
            for (curr = ext_head; curr != NULL; curr = curr->next)
                fprintf(f, "%s %04d\n", curr->name, curr->addr);
            fclose(f);
        }
    }
    return 0;
}

/* second pass main entry */
int second_step(const char *fname)
{
    FILE *f;
    char am_file[256];
    char base[256];
    char ln[MAX_LINE_LEN + 2];
    int has_ent = 0;
    int has_ext = 0;
    int line_num = 0;

    if (!fname) return -1;

    make_am_name(fname, am_file, (int)sizeof(am_file));
    get_raw_name(am_file, base, (int)sizeof(base));

    f = fopen(am_file, "r");
    if (!f) return -1;

    c_len = 0;
    d_len = 0;
    ic = IC_INIT;
    dc = 0;
    ext_head = NULL;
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
        if (parse_ln(ln) != 0)
        {
            fprintf(stderr,"%s:%d: error\n", am_file, line_num);
            err_flag = 1;
        }
    }

    icf = ic;
    has_ext = (ext_head != NULL);
    has_ent = symbol_has_any_entry();

    fclose(f);

    if (!err_flag)
    {
        make_files(base, has_ent, has_ext);
    }

    free_exts();
    return err_flag ? -1 : 0;
}