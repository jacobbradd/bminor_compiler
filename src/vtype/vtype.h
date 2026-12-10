/*
 * vtype.h
 * Two globals: one persistant type list, and a mapping 
 * to look up the type while populating the list (interning).
 * At the end of parsing, the map is not longer needed.
 */
#ifndef __VTYPE_H
#define __VTYPE_H
#include <stdlib.h>
#include <stdbool.h>
#include "vtype_defs.h"

struct arg_list{
    type_id *list;
    size_t capacity;
    size_t size;
};


struct arg_list *arg_list_init();
void arg_list_push(struct arg_list *al, type_id type);
type_id arg_list_get(struct arg_list *al, size_t arg);

struct vtype{
    type_id prim;
    union{
        struct {
            unsigned size;
            type_id subtype; 
        } ar;
        struct{
            struct arg_list *args;
            type_id ret;
        } fn;
    }; 
};

type_id vtype_prim(struct vtype *t);
type_id vtype_fn_ret(struct vtype *t);

bool args_eq(struct arg_list *args1, struct arg_list *args2);
bool vtype_eq(struct vtype *type1, struct vtype *type2);
bool vtype_is_fn(type_id id);
bool vtype_is_arr(type_id id);

void vtype_init();
void vtype_teardown();

type_id create_vtype_prim(vtype_kind_t kind);
type_id create_vtype_arr(size_t size, type_id subtype);
type_id create_vtype_fn(struct arg_list *args, type_id ret);

struct vtype *get_type(type_id tid);
type_id get_type_prim(type_id tid);
unsigned get_type_arr_size(type_id tid);
type_id get_type_arr_subtype(type_id tid);
struct arg_list *get_type_fn_args(type_id tid);
type_id get_type_fn_ret(type_id tid);

#endif
