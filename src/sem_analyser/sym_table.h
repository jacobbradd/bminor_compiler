/*
 * sym_table.h
 * This is an "internal" class for semantic analysis.
 * Current setup is this is a stack<map<id, symbol>>.
 * Actual symbols are stored in symbol registry.
 */

#ifndef __SYM_TABLE_H
#define __SYM_TABLE_H
#include "vtype_defs.h"
#include "symbol_defs.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

struct sm_entry{
	char *name;
	sym_id id;
    bool is_defined; /* for functions */
};

struct sym_map{
    struct sm_entry *entries;
    size_t size;
    size_t capacity;
};

struct sym_lres{
    sym_id id;
    size_t scope;
    bool is_defined;
};

struct sym_table{
    struct sym_map *stack;
    size_t size;
    size_t capacity;
    type_id cur_fn_ret;
};

size_t sym_table_get_scope();
bool sym_table_is_global_scope();
type_id sym_table_fn_get_ret_type();
sym_id sym_table_insert(char *name, type_id type, bool is_def);
sym_id sym_table_insert_fn(char *name, type_id type, bool is_def);
sym_id sym_table_insert_arg(char *name, type_id type);
struct sym_lres sym_table_lookup(char *name);
bool sym_table_has_in_top(char *name);
struct sym_lres sym_table_lookup_fn(char *name);

void sym_table_init();
void sym_table_enter();
void sym_table_enter_fn(type_id ret_type);
void sym_table_exit();
void sym_table_exit_fn();
void sym_table_teardown();

struct sym_map *sym_map_init();
void sym_map_teardown(struct sym_map *sm);
struct sm_entry *sym_map_lookup(struct sym_map *sm, char *name);
sym_id sym_map_insert(struct sym_map *sm, char *name, type_id type, locality_t loc, bool is_def);
sym_id sym_map_insert_fn(struct sym_map *sm, char *name, type_id type, bool is_def);
#endif
