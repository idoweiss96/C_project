#include "utils.h"
#include <ctype.h>
#include <stdlib.h>
#include <limits.h>

void trim_whitespace(char *str)
{
    /* might implement later if needed, not used right now */
    (void)str;
}

/* removes all \r characters (handles Windows CRLF files) */
void strip_cr(char *s)
{
    char *r = s, *w = s;
    if (!s) return;
    while (*r) {
        if (*r != '\r') *w++ = *r;
        r++;
    }
    *w = '\0';
}

/* just skips spaces and tabs */
char *skip_whitespace(char *s)
{
    if (!s) return NULL;
    
    while (*s != '\0' && (*s == ' ' || *s == '\t'))
        s++;
        
    return s;
}

/* checks if the whole line is just spaces */
int is_empty_line(const char *s)
{
    if (!s) return 1;
    
    while (*s != '\0' && (*s == ' ' || *s == '\t'))
        s++;
        
    return *s == '\0' || *s == '\n';
}

/* checks if line starts with ; */
int is_comment_line(const char *s)
{
    if (!s) return 0;
    
    while (*s != '\0' && (*s == ' ' || *s == '\t'))
        s++;
        
    return *s == ';';
}

/* grabs the next word, handling commas */
int get_token(char **ptr, char *out, int max)
{
    char *p;
    int i = 0;

    if (!ptr || !*ptr || !out || max <= 0) return 0;
    
    p = skip_whitespace(*ptr);

    if (*p == '\0' || *p == '\n' || *p == ';') return 0;
    
    /* read until we hit space, comma, colon or end */
    while (i < max - 1 && *p != '\0' && *p != ' ' && *p != '\t'
           && *p != ',' && *p != ':' && *p != '\n')
    {
        out[i++] = *p++;
    }
    out[i] = '\0';
    
    *ptr = p; /* update pointer for next time */
    return i > 0;
}

int get_first_token_str(const char *ln, char *out, int max)
{
    char *p;

    if (!ln) return 0;
    
    p = (char *)ln;
    return get_token(&p, out, max);
}

/* parses strict comma-separated integers for .data */
int parse_data_values(const char *text, int *out_vals, int max_vals, int *out_count)
{
    const char *p;
    char *endptr;
    long val;
    int count;
    int expect_val;

    if (!text || !out_count) return -1;

    p = text;
    count = 0;
    expect_val = 1;

    while (*p != '\0' && *p != '\n' && *p != ';')
    {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0' || *p == '\n' || *p == ';') break;

        if (expect_val)
        {
            if (*p == ',') return -1; /* comma without value */

            val = strtol(p, &endptr, 10);
            if (endptr == p) return -1; /* no valid number */
            if (val < INT_MIN || val > INT_MAX) return -1;

            if (out_vals)
            {
                if (count >= max_vals) return -1;
                out_vals[count] = (int)val;
            }
            count++;
            p = endptr;
            expect_val = 0;
        }
        else
        {
            if (*p != ',') return -1; /* missing comma between values */
            p++;
            expect_val = 1;
        }
    }

    if (expect_val && count > 0) return -1; /* trailing comma */
    if (count == 0) return -1; /* empty .data list */

    *out_count = count;
    return 0;
}

/* parses strict comma-separated tokens for instruction operands */
int parse_operand_tokens(const char *text, char *out_buf, int max_tokens, int token_size, int *out_count)
{
    const char *p;
    int count;
    int expect_val;
    int len;
    char *dst;

    if (!text || !out_count || !out_buf || max_tokens <= 0 || token_size <= 1) return -1;

    p = text;
    count = 0;
    expect_val = 1;

    while (*p != '\0' && *p != '\n' && *p != ';')
    {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0' || *p == '\n' || *p == ';') break;

        if (expect_val)
        {
            if (*p == ',') return -1; /* comma without operand */
            if (count >= max_tokens) return -1;

            len = 0;
            dst = out_buf + (count * token_size);
            while (*p != '\0' && *p != '\n' && *p != ';' &&
                   *p != ',' && *p != ' ' && *p != '\t')
            {
                if (len >= token_size - 1) return -1;
                dst[len++] = *p;
                p++;
            }
            if (len == 0) return -1;
            dst[len] = '\0';

            count++;
            expect_val = 0;
        }
        else
        {
            if (*p != ',') return -1; /* missing comma */
            p++;
            expect_val = 1;
        }
    }

    if (expect_val && count > 0) return -1; /* trailing comma */
    if (count == 0)
    {
        *out_count = 0;
        return 0;
    }

    *out_count = count;
    return 0;
}