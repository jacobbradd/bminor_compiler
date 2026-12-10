#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "type_registry.h"
#include "vtype.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
/*
 * type_registry: dynamic array id -> type
 * type_map hash type -> id (for lookups)
 */
 
static struct type_map *tlookup = NULL;

struct type_map{
    type_id *id_map;
    size_t size;
    size_t capacity;
};

void type_map_init();
void type_map_teardown();
type_id type_map_insert(struct type_registry *reg, struct vtype *ty);

/* ====== type_registry ====== */

struct type_registry *tyr_init(){
    struct type_registry *reg = calloc(1, sizeof(*reg));
    reg->tylist = calloc(512, sizeof(*reg->tylist));
    if(reg->tylist == NULL){
        perror("calloc");
        exit(1);
    }
    reg->capacity = 512;
    reg->size = 9; /* primitives */
    reg->tylist[0].prim = VTYPE_ERROR;
    reg->tylist[1].prim = VTYPE_VOID;
    reg->tylist[2].prim = VTYPE_BOOL;
    reg->tylist[3].prim = VTYPE_INT;
    reg->tylist[4].prim = VTYPE_CHAR;
    reg->tylist[5].prim = VTYPE_STRING;
    reg->tylist[6].prim = VTYPE_ARR;
    reg->tylist[7].prim = VTYPE_FN;
    reg->tylist[8].prim = VTYPE_EMPTY_ARR;
    type_map_init();
    return reg;
}
void tyr_teardown(struct type_registry *reg){
    free(reg->tylist);
    free(reg);
    type_map_teardown();
    tlookup = NULL;
}
void tyr_resize(struct type_registry *reg){
    reg->tylist = realloc(reg->tylist, 2*reg->capacity * sizeof(*reg->tylist));
    if(reg->tylist == NULL){
        perror("realloc");
        exit(1);
    }
    reg->capacity *= 2;
}

type_id register_type_prim(struct type_registry *reg, type_id primitive){
    return primitive;
}

type_id register_type_arr(struct type_registry *reg, size_t size, type_id subtype){
    if(reg->size == reg->capacity){
        tyr_resize(reg);
    }
    /* use reg->tylist for scratch space */
    struct vtype *cur_slot = &(reg->tylist[reg->size]);
    cur_slot->prim = VTYPE_ARR;
    cur_slot->ar.size = size;
    cur_slot->ar.subtype = subtype;
    type_id res = type_map_insert(reg, cur_slot); 
    if(res == VTYPE_INVALID){
        memset(cur_slot,0,sizeof(*cur_slot)); /* restore */
    }
    return res;
}

type_id register_type_fn(struct type_registry *reg, struct arg_list *args, type_id ret){
    if(reg->size == reg->capacity){
        tyr_resize(reg);
    }
    /* use reg->tylist for scratch space */
    struct vtype *cur_slot = &(reg->tylist[reg->size]);
    cur_slot->prim = VTYPE_FN;
    cur_slot->fn.args = args;
    cur_slot->fn.ret = ret;
    type_id res = type_map_insert(reg, cur_slot); 
    if(res == VTYPE_INVALID){
        memset(cur_slot,0,sizeof(*cur_slot)); /* restore */
    }
    return res;
}

struct vtype *tyr_get(struct type_registry *reg, type_id id){
    assert(id >= 1 && id <= reg->size);
    return &reg->tylist[id-1];
}

type_id tyr_get_prim(struct type_registry *reg, type_id id){
    assert(id >= 1 && id <= reg->size);
    return reg->tylist[id-1].prim;
}


/* ====== type_map ====== */


/* == hashing types == */
extern uint32_t hash_fn(void*, size_t);

uint32_t hash_combine(uint32_t h1, uint32_t h2){
	uint32_t combined[2] = {h1, h2};
	return hash_fn(combined, 2*sizeof(uint32_t));
}

uint32_t hash_args(struct arg_list *args){
    assert(args != NULL);
	if(args->size == 0){
		return 0;
	}	
	return hash_fn(args->list, args->size * sizeof(*args->list));
}
uint32_t hash_type(struct vtype *ty){
    assert(ty != NULL);
    if(ty->prim == VTYPE_FN){
		uint32_t h = hash_args(ty->fn.args);
        h = hash_combine(ty->fn.ret, h);
		return hash_combine(ty->prim, h);
    }else if(ty->prim == VTYPE_ARR){
		uint32_t ar_hash = hash_combine(ty->ar.size, ty->ar.subtype);
		return hash_combine(ty->prim, ar_hash);
	}
	return ty->prim;
}

uint32_t lookup_type(struct vtype *ty){
    assert(ty != NULL);
    return hash_type(ty) & (tlookup->capacity-1);
}

/* == type map == */

void type_map_init(){
    tlookup = calloc(1, sizeof(*tlookup)); 
    tlookup->id_map = calloc(64, sizeof(*tlookup->id_map));
    tlookup->capacity = 64;
}
void type_map_teardown(){
    free(tlookup->id_map);
    free(tlookup);
    tlookup = NULL;
}
void type_map_resize(struct type_registry *reg){
    assert(reg != NULL);
    free(tlookup->id_map); 
    tlookup->capacity *= 2;
    tlookup->id_map = calloc(tlookup->capacity, sizeof(*tlookup->id_map));
    if(tlookup->id_map == NULL){
        perror("calloc");
        exit(1);
    }
    for(type_id id = 0; id < reg->size; id++){
        uint32_t cur = lookup_type(tyr_get(reg, id));
        while(tlookup->id_map[cur]){
            cur = (cur + 1) & (tlookup->capacity - 1);
        }
        tlookup->id_map[cur] = id;
    }
}

type_id type_map_insert(struct type_registry *reg, struct vtype *ty){
    assert(reg != NULL && ty != NULL);
    if(tlookup->size == tlookup->capacity){
        type_map_resize(reg);
    }
    size_t cur = lookup_type(ty);
    type_id id_search;
    while( (id_search = tlookup->id_map[cur]) ){
        if(vtype_eq(ty, tyr_get(reg, id_search))){
            return id_search;
        }
        id_search++;
    }
    reg->size++;
    tlookup->id_map[cur] = reg->size;
    tlookup->size++;
    return reg->size;
}


