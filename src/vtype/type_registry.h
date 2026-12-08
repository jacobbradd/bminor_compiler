#ifndef __TYPE_REGISTRY_H
#define __TYPE_REGISTRY_H
#include "vtype_defs.h"
#include <stdlib.h>

struct arg_list;
struct vtype;

struct type_registry{
    struct vtype *tylist;
    size_t size;
    size_t capacity; 
};



struct type_registry *tyr_init();
void tyr_teardown(struct type_registry *reg);

type_id register_type_prim(struct type_registry *reg, type_id primitive);
type_id register_type_arr(struct type_registry *reg, size_t size, type_id subtype);
type_id register_type_fn(struct type_registry *reg, struct arg_list *args, type_id ret);
struct vtype *tyr_get(struct type_registry *reg, type_id id);
type_id tyr_get_prim(struct type_registry *reg, type_id id);
#endif
