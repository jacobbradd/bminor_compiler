#ifndef __SYMBOL_DEFS_H
#define __SYMBOL_DEFS_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    LOC_GLOBAL,
    LOC_LOCAL,
    LOC_PARAM
} locality_t;

#define SYMBOL_INVALID 0

typedef uint32_t sym_id;



#endif