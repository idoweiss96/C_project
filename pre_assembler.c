#include "pre_assembler.h"
#include "constants.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MCRO_CMD "mcro"
#define MCROEND_CMD "mcroend"

/* macro node struct for our linked list */
typedef struct MacroNode {
    char *name;
    char **lines;
    int line_cnt;
    struct MacroNode *next;
} MacroNode;

static MacroNode *m_list = NULL;

/* extracts first word from a line */
static void read_first_word(const char *ln, char *buf, int max_len)
{
    const char *p;
    int i = 0;

    if (!ln || !buf || max_len <= 0)
    {
        if (buf) buf[0] = '\0';
        return;
    }

    p = skip_whitespace((char *)ln);

    /* read until space or end of line */
    while (i < max_len - 1 && *p != '\0' && *p != ' ' && *p != '\t'
           && *p != ':' && *p != '\n')
    {
        buf[i++] = *p++;
    }
    buf[i] = '\0';
}

/* gets the instruction part, skips labels if they exist */
static int get_inst_word(const char *ln, char *buf, int max_len, const char **start_pos)
{
    const char *p;

    if (!ln || !buf || max_len <= 0) return 0;
    
    p = skip_whitespace((char *)ln);
    if (*p == '\0' || *p == '\n' || *p == ';') return 0;

    /* skip label if there is one — only continue if ':' is found */
    while (*p != '\0' && *p != ' ' && *p != '\t' && *p != ':')
        p++;

    if (*p != ':') return 0;
    p++;
    p = skip_whitespace((char *)p);

    if (*p == '\0' || *p == '\n' || *p == ';') return 0;
    
    if (start_pos)
        *start_pos = p;
        
    read_first_word(p, buf, max_len);
    
    return buf[0] != '\0';
}

/* search for macro by its name */
static MacroNode *find_mcro(const char *name)
{
    MacroNode *curr = m_list;
    while (curr)
    {
        if (strcmp(curr->name, name) == 0)
            return curr;
        curr = curr->next;
    }
    return NULL; /* not found */
}

/* add new macro to our linked list */
static int add_mcro(char *name, char **body, int count)
{
    MacroNode *node;
    int i;

    if (find_mcro(name))
        return -1; /* already exists! */

    node = (MacroNode *)malloc(sizeof(MacroNode));
    if (!node) return -1;

    node->name = (char *)malloc(strlen(name) + 1);
    if (!node->name)
    {
        free(node);
        return -1;
    }
    strcpy(node->name, name);
    
    node->line_cnt = count;
    node->lines = (char **)malloc((size_t)count * sizeof(char *));
    
    if (!node->lines)
    {
        free(node->name);
        free(node);
        return -1;
    }

    /* copy all the lines */
    for (i = 0; i < count; i++)
    {
        node->lines[i] = (char *)malloc(strlen(body[i]) + 1);
        if (!node->lines[i])
        {
            /* rollback on fail so we dont leak memory */
            while (--i >= 0) free(node->lines[i]);
            free(node->lines);
            free(node->name);
            free(node);
            return -1;
        }
        strcpy(node->lines[i], body[i]);
    }

    node->next = m_list;
    m_list = node;
    return 0;
}

/* free everything when done */
static void free_mcro_list(void)
{
    MacroNode *curr = m_list;
    MacroNode *nxt;
    int i;

    while (curr)
    {
        nxt = curr->next;
        free(curr->name);
        for (i = 0; i < curr->line_cnt; i++)
            free(curr->lines[i]);
        free(curr->lines);
        free(curr);
        curr = nxt;
    }
    m_list = NULL;
}

/* add .as extension if missing */
static void make_as_name(const char *arg, char *buf, int max)
{
    int len;

    if (!arg || !buf || max < 5) return;
    
    len = (int)strlen(arg);
    if (len >= 4 && arg[len - 3] == '.' && arg[len - 2] == 'a' && arg[len - 1] == 's')
    {
        strcpy(buf, arg);
    }
    else
    {
        strncpy(buf, arg, (size_t)(max - 4));
        buf[max - 4] = '\0';
        strcat(buf, ".as");
    }
}

/* change .as to .am, finds last dot so "my.proj.as" → "my.proj.am" */
static int make_am_name(const char *as_name, char *buf, int max)
{
    const char *p;
    const char *last_dot = NULL;
    int len;

    if (!as_name || !buf || max < 5) return -1;

    for (p = as_name; *p; p++)
        if (*p == '.') last_dot = p;

    len = last_dot ? (int)(last_dot - as_name) : (int)(p - as_name);
    if (len >= max - 4) return -1;

    strncpy(buf, as_name, (size_t)len);
    buf[len] = '\0';
    strcat(buf, ".am");

    return 0;
}

/* read file and save all macros */
static int pass1_macros(FILE *f)
{
    char ln[MAX_LINE_LEN + 2];
    char word[MAX_LABEL_LEN + 1];
    char *lines_arr[256];
    int cnt = 0;
    int inside_mcro = 0;
    char m_name[MAX_LABEL_LEN + 2]; /* +2 so read_first_word can read MAX_LABEL_LEN+1 chars, letting the length check below trigger */

    while (fgets(ln, (int)sizeof(ln), f))
    {
        if (strlen(ln) > 0 && ln[strlen(ln) - 1] != '\n' && !feof(f))
        {
            /* line is too long, spec says its an error */
            return -1;
        }
        strip_cr(ln);

        if (inside_mcro)
        {
            read_first_word(ln, word, (int)sizeof(word));
            if (strcmp(word, MCROEND_CMD) == 0)
            {
                /* check for junk after mcroend */
                const char *after = skip_whitespace((char *)ln);
                while (*after != '\0' && *after != ' ' && *after != '\t' &&
                       *after != '\n') after++;
                after = skip_whitespace((char *)after);
                if (*after != '\0' && *after != '\n') return -1;

                /* end of macro, save it */
                if (add_mcro(m_name, lines_arr, cnt) != 0)
                {
                    while (cnt > 0) free(lines_arr[--cnt]);
                    return -1;
                }

                /* free the temp array */
                while (cnt > 0)
                {
                    cnt--;
                    free(lines_arr[cnt]);
                }
                inside_mcro = 0;
            }
            else
            {
                /* still inside, save line */
                if (cnt >= 256)
                {
                    while (cnt > 0) free(lines_arr[--cnt]);
                    return -1;
                }
                lines_arr[cnt] = (char *)malloc(strlen(ln) + 1);
                if (!lines_arr[cnt])
                {
                    while (cnt > 0) free(lines_arr[--cnt]);
                    return -1;
                }
                strcpy(lines_arr[cnt], ln);
                cnt++;
            }
        }
        else
        {
            read_first_word(ln, word, (int)sizeof(word));
            if (strcmp(word, MCRO_CMD) == 0)
            {
                const char *after;
                char *p = skip_whitespace((char *)ln);
                while (*p != '\0' && *p != ' ' && *p != '\t') p++;

                p = skip_whitespace(p);
                read_first_word(p, m_name, (int)sizeof(m_name));

                if (m_name[0] == '\0') return -1; /* missing macro name */

                /* macro name must follow label naming rules */
                {
                    int vi;
                    int vlen = (int)strlen(m_name);
                    if (!((m_name[0] >= 'A' && m_name[0] <= 'Z') ||
                          (m_name[0] >= 'a' && m_name[0] <= 'z')))
                        return -1;
                    for (vi = 1; vi < vlen; vi++)
                        if (!((m_name[vi] >= 'A' && m_name[vi] <= 'Z') ||
                              (m_name[vi] >= 'a' && m_name[vi] <= 'z') ||
                              (m_name[vi] >= '0' && m_name[vi] <= '9')))
                            return -1;
                    if (vlen > MAX_LABEL_LEN) return -1;
                }

                /* macro name must not be a reserved word */
                {
                    static const char *ops[] = {
                        "mov","cmp","add","sub","lea","clr","not","inc","dec",
                        "jmp","bne","red","prn","jsr","rts","stop"
                    };
                    static const char *dirs[] = {
                        ".data",".string",".entry",".extern","mcro","mcroend"
                    };
                    int ri;
                    for (ri = 0; ri < (int)(sizeof(ops)/sizeof(ops[0])); ri++)
                        if (strcmp(m_name, ops[ri]) == 0) return -1;
                    for (ri = 0; ri < (int)(sizeof(dirs)/sizeof(dirs[0])); ri++)
                        if (strcmp(m_name, dirs[ri]) == 0) return -1;
                    /* also reject register names r0-r7 */
                    if (m_name[0] == 'r' && m_name[1] >= '0' && m_name[1] <= '7' && m_name[2] == '\0')
                        return -1;
                }

                /* check for junk after macro name on the mcro line */
                after = p;
                while (*after != '\0' && *after != ' ' && *after != '\t' &&
                       *after != '\n') after++;
                after = skip_whitespace((char *)after);
                if (*after != '\0' && *after != '\n') return -1;

                cnt = 0;
                inside_mcro = 1;
            }
        }
    }
    
    if (inside_mcro) return -1; /* forgot mcroend? */
    return 0;
}

/* write to .am file and expand the macros */
static int pass2_expand(FILE *in_f, FILE *out_f)
{
    char ln[MAX_LINE_LEN + 2];
    char word[MAX_LABEL_LEN + 1];
    const char *start_p;
    MacroNode *m;
    int i;

    rewind(in_f);
    
    while (fgets(ln, (int)sizeof(ln), in_f))
    {
        strip_cr(ln);
        read_first_word(ln, word, (int)sizeof(word));

        if (strcmp(word, MCRO_CMD) == 0)
        {
            /* ignore macro definitions, skip until mcroend */
            while (fgets(ln, (int)sizeof(ln), in_f))
            {
                strip_cr(ln);
                read_first_word(ln, word, (int)sizeof(word));
                if (strcmp(word, MCROEND_CMD) == 0) break;
            }
        }
        else if (get_inst_word(ln, word, (int)sizeof(word), &start_p) && (m = find_mcro(word)) != NULL)
        {
            /* print the label if it has one before the macro call */
            if (start_p > (const char *)ln)
            {
                int p_len = (int)(start_p - ln);
                for (i = 0; i < p_len; i++)
                {
                    fputc((int)(unsigned char)ln[i], out_f);
                }
                fputc('\n', out_f);
            }
            
            /* paste the macro lines */
            for (i = 0; i < m->line_cnt; i++)
            {
                fprintf(out_f, "%s", m->lines[i]);
            }
        }
        else if ((m = find_mcro(word)) != NULL)
        {
            /* Standalone macro call. Guard against "MACRONAME:\n": a label
               definition that get_inst_word rejected because nothing follows
               the colon. Detect by checking if word is followed by ':' in line. */
            const char *q = skip_whitespace((char *)ln);
            int wlen = (int)strlen(word);
            if (strncmp(q, word, (size_t)wlen) == 0 && q[wlen] == ':')
            {
                fprintf(out_f, "%s", ln); /* label definition, pass through */
            }
            else
            {
                for (i = 0; i < m->line_cnt; i++)
                    fprintf(out_f, "%s", m->lines[i]);
            }
        }
        else
        {
            /* just a normal line, print it */
            fprintf(out_f, "%s", ln);
        }
    }
    return 0;
}

int pre_asm_is_macro(const char *name)
{
    if (!name) return 0;
    return find_mcro(name) != NULL;
}

void pre_asm_cleanup(void)
{
    free_mcro_list();
}

/* the main function to run pre-assembler */
int start_pre_asm(const char *fname)
{
    FILE *in_f;
    FILE *out_f;
    char as_n[256];
    char am_n[256];
    int res;

    if (!fname) return -1;

    make_as_name(fname, as_n, (int)sizeof(as_n));

    in_f = fopen(as_n, "r");
    if (!in_f) return -1;

    if (pass1_macros(in_f) != 0)
    {
        fclose(in_f);
        return -1;
    }

    if (make_am_name(as_n, am_n, (int)sizeof(am_n)) != 0)
    {
        fclose(in_f);
        return -1;
    }

    out_f = fopen(am_n, "w");
    if (!out_f)
    {
        fclose(in_f);
        return -1;
    }

    res = (pass2_expand(in_f, out_f) != 0) ? -1 : 0;

    fclose(out_f);
    fclose(in_f);
    return res;
}