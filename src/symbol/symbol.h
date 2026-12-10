/*
 * symbol.h
 * 
 *
 *
 */

#ifndef __SYMBOL_H
#define __SYMBOL_H

#include "symbol_defs.h"
#include "vtype_defs.h"

struct symbol{
    char *name;
    type_id type;
    locality_t loc;
};

bool is_symbol(sym_id id);

#endif