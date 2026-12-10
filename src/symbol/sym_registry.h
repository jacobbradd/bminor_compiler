/*
 * sym_registry.h
 * Array holding symbols for interning
 * Maps sym_id -> Symbol, 1-indexed (0 is SYMBOL_INVALID).
 * As usual this is a singleton.
 */

#ifndef __SYM_REGISTRY_H
#define __SYM_REGISTRY_H

#include "vtype_defs.h"
#include "symbol_defs.h"
#include <stddef.h>

struct symbol;

struct sym_registry{
	struct symbol *syms;
	size_t size;
	size_t capacity;
};

void sym_registry_init();
bool sym_registry_is_initialised();
void sym_registry_teardown();

sym_id register_symbol(char *name, type_id type, locality_t loc);
struct symbol *get_symbol(sym_id id);
char *get_symbol_name(sym_id id);
type_id get_symbol_type(sym_id id);
locality_t get_symbol_loc(sym_id id);

#endif