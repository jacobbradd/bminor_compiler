#include <stdbool.h>
#include "symbol_defs.h"

bool is_symbol(sym_id id){
	return id != SYMBOL_INVALID;
}