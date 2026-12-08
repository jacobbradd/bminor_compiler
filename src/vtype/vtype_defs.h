#ifndef __VTYPE_DEFS_H
#define __VTYPE_DEFS_H
#include <stddef.h>
#include <stdint.h>

typedef uint32_t type_id;

typedef enum {
    VTYPE_INVALID,
    VTYPE_VOID,
    VTYPE_BOOL,
    VTYPE_INT,
    VTYPE_CHAR,
    VTYPE_STRING,
    VTYPE_ARR,
    VTYPE_FN,
} vtype_kind_t;




#endif
