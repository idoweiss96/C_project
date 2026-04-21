#include "symbol_table.h"
#include "constants.h"
#include <stdlib.h>
#include <string.h>

typedef struct sym_node {
    char *name;
    int val;
    symbol_attribute attr;
    struct sym_node *next;
} sym_node;

static sym_node *head = NULL;

int symbol_add(const char *name, int val, symbol_attribute attr)
{
    sym_node *p = head;
    sym_node *node;

    if (!name) return -1;

    while (p)
    {
        if (strcmp(p->name, name) == 0)
        {
            /* .entry may create a placeholder before the label exists */
            if ((p->attr & TYPE_ENTRY) != 0 &&
                (p->attr & (TYPE_CODE | TYPE_DATA | TYPE_EXTERN)) == 0)
            {
                if (attr & TYPE_EXTERN) return -1;
                if ((attr & TYPE_CODE) || (attr & TYPE_DATA))
                {
                    p->val = val;
                    p->attr = (symbol_attribute)(p->attr | attr);
                    return 0;
                }
            }
            return -1;
        }
        p = p->next;
    }

    node = (sym_node *)malloc(sizeof(sym_node));
    if (!node) return -1;

    node->name = (char *)malloc(strlen(name) + 1);
    if (!node->name)
    {
        free(node);
        return -1;
    }
    strcpy(node->name, name);
    
    node->val = val;
    node->attr = attr;
    node->next = head;
    head = node;
    
    return 0;
}

int symbol_lookup(const char *name)
{
    sym_node *p = head;
    while (p)
    {
        if (strcmp(p->name, name) == 0) return p->val;
        p = p->next;
    }
    return -1;
}

int symbol_exists(const char *name)
{
    sym_node *p = head;
    if (!name) return 0;
    while (p)
    {
        if (strcmp(p->name, name) == 0) return 1;
        p = p->next;
    }
    return 0;
}

/* update data addresses at the end of pass 1 */
void symbol_update_data_values(int icf)
{
    sym_node *p = head;
    while (p)
    {
        /* תוקן מ-ATTR ל-TYPE */
        if (p->attr & TYPE_DATA) p->val += icf;
        p = p->next;
    }
}

/* mark existing or new symbol as entry */
int symbol_mark_entry(const char *name)
{
    sym_node *p = head;
    if (!name) return -1;
    
    while (p)
    {
        if (strcmp(p->name, name) == 0)
        {
            if (p->attr & TYPE_EXTERN) return -1; /* extern and entry on same symbol is illegal */
            p->attr |= TYPE_ENTRY;
            return 0;
        }
        p = p->next;
    }
    return symbol_add(name, 0, TYPE_ENTRY);
}

symbol_attribute symbol_get_attr(const char *name)
{
    sym_node *p = head;
    while (p)
    {
        if (strcmp(p->name, name) == 0) return p->attr;
        p = p->next;
    }
    return (symbol_attribute)0;
}

/* run function on all entry symbols (for .ent file) */
void symbol_foreach_entry(void (*fn)(const char *name, int value, void *ctx), void *ctx)
{
    sym_node *p = head;
    while (p)
    {
        /* תוקן מ-ATTR ל-TYPE */
        if (p->attr & TYPE_ENTRY) fn(p->name, p->val, ctx);
        p = p->next;
    }
}

int symbol_has_any_entry(void)
{
    sym_node *p = head;
    while (p)
    {
        /* תוקן מ-ATTR ל-TYPE */
        if (p->attr & TYPE_ENTRY) return 1;
        p = p->next;
    }
    return 0;
}

/* clean up the whole list */
void free_syms(void)
{
    sym_node *curr = head;
    while (curr)
    {
        sym_node *tmp = curr->next;
        free(curr->name);
        free(curr);
        curr = tmp;
    }
    head = NULL;
}

/* returns 0 if every entry symbol also has a code/data definition, -1 otherwise */
int symbol_all_entries_defined(void)
{
    sym_node *p = head;
    while (p)
    {
        if ((p->attr & TYPE_ENTRY) &&
            !(p->attr & (TYPE_CODE | TYPE_DATA)))
            return -1;
        p = p->next;
    }
    return 0;
}

/* wrapper to reset before starting a new file */
void reset_sym_tab(void)
{
    free_syms();
}