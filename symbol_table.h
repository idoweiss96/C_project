#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "types.h"

int symbol_add(const char *name, int val, symbol_attribute attr);
int symbol_lookup(const char *name);
int symbol_exists(const char *name);
void symbol_update_data_values(int icf);
int symbol_mark_entry(const char *name);
symbol_attribute symbol_get_attr(const char *name);
void symbol_foreach_entry(void (*fn)(const char *name, int value, void *ctx), void *ctx);
int symbol_has_any_entry(void);
int symbol_all_entries_defined(void);

/* These are the renamed ones: */
void reset_sym_tab(void);
void free_syms(void);

#endif