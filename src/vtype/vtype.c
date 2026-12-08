#include "vtype.h"
#include "arena.h"
#include "type_registry.h"
#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>

/* TODO please fix this; don't put reg in vtype.c */
static struct type_registry *reg = NULL;
static struct mem_arena *arg_arena = NULL;

/* TODO make void return */
struct type_registry *vtype_init(){
    reg = tyr_init();
    arg_arena = mem_arena_init();
    return reg;
}

void vtype_teardown(){
    tyr_teardown(reg);
    reg = NULL;
    mem_arena_teardown(arg_arena);
    arg_arena = NULL;
}

struct arg_list *arg_list_init(){
    struct arg_list *res = mem_arena_calloc(arg_arena, 1, sizeof(*res));
    res->list = mem_arena_calloc(arg_arena, 4, sizeof(*res->list));
    res->capacity = 4;
    return res;
}

static void arg_list_resize(struct arg_list *al){
    al->list = mem_arena_realloc(arg_arena, al, 2 * al->capacity * sizeof(*al->list));
    al->capacity *= 2;
}

void arg_list_push(struct arg_list *al, type_id type){
    if(al->size == al->capacity){
        arg_list_resize(al);
    }
    al->list[al->size] = type;
    al->size++;
}

type_id arg_list_get(struct arg_list *al, size_t arg){
    assert(arg >= 0 && arg < al->size);
    return al->list[arg];
}



type_id vtype_prim(struct vtype* t){
    return t->prim;
}

type_id vtype_fn_ret(struct vtype *t){
    return t->fn.ret;
}

type_id args_get(struct arg_list *args, size_t arg_pos){
    return args->list[arg_pos];
}

bool args_eq(struct arg_list *args1, struct arg_list *args2){
    if(args1->size != args2->size){
        return false;
    }
    for(size_t arg = 0; arg < args1->size; arg++){
        if(args_get(args1, arg) != args_get(args2, arg)){
            return false;
        }
    }
    return true;
}

bool vtype_eq(struct vtype *type1, struct vtype *type2){
    assert(type1);
    assert(type2);
    if(type1->prim != type2->prim){
        return false;
    }
    if(type1->prim == VTYPE_ARR){
        bool size_match = (type1->ar.size == type2->ar.size);
        bool subt_match = (type1->ar.subtype == type2->ar.subtype);
        return size_match == subt_match;
    }else if(type1->prim == VTYPE_FN){
        return (type1->fn.ret == type2->fn.ret) && args_eq(&type1->fn.args, &type2->fn.args);
    }
    return true;
}
bool vtype_is_fn(type_id id){
    assert(id >= 1 && id <= reg->size);
    return tyr_get(reg, id)->prim == VTYPE_FN;
}
bool vtype_is_arr(type_id id){
    assert(id >= 1 && id <= reg->size);
    return tyr_get(reg, id)->prim == VTYPE_ARR;
}
type_id create_vtype_prim(vtype_kind_t kind){
    return (type_id) kind;
}

type_id create_vtype_arr(size_t size, type_id subtype){
    return register_type_arr(reg, size, subtype);
}

type_id create_vtype_fn(struct arg_list *args, type_id ret){
    return register_type_fn(reg, args, ret);
}


struct vtype *get_type(type_id tid){
    return tyr_get(reg, tid);
}