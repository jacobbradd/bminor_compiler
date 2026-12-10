
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "sym_registry.h"
#include "symbol.h"
#include "arena.h"
static struct sym_registry *sreg = NULL;
static struct mem_arena *arena = NULL; /* separate sreg arena */

static inline sym_id cur_sid(){
    return (sym_id) sreg->size;
}

void sym_registry_init(){
    sreg = calloc(1, sizeof(*sreg));
    if(sreg == NULL){
        perror("calloc");
        exit(1);
    }
    sreg->syms = calloc(1024, sizeof(*sreg->syms));
    if(sreg->syms == NULL){
        perror("calloc");
        exit(1);
    }
    sreg->capacity = 1024;
    arena = mem_arena_init();
}


bool sym_registry_is_initialised(){
    return sreg != NULL && arena != NULL;
}

void sym_registry_teardown(){
    free(sreg->syms);
    free(sreg);
    sreg = NULL;
    mem_arena_teardown(arena);
    arena = NULL;
}

static void sym_registry_resize(){
    sreg->syms = realloc(sreg->syms, 2 * sreg->capacity * sizeof(*sreg->syms));
    if(sreg->syms == NULL){
        perror("realloc");
        exit(1);
    }
    sreg->capacity *= 2;
}

sym_id register_symbol(char *name, type_id type, locality_t loc){
    if(sreg->size == sreg->capacity){
        sym_registry_resize();
    }
    struct symbol *cur_slot = &sreg->syms[sreg->size];
    cur_slot->name = name;
    cur_slot->type = type;
    cur_slot->loc = loc;
    sreg->size++;
    return sreg->size;
}

struct symbol *get_symbol(sym_id id){
    assert(id > 0 && id <= sreg->size);
    return &sreg->syms[id-1];
}

char *get_symbol_name(sym_id id){
    assert(id > 0 && id <= sreg->size);
    return sreg->syms[id-1].name;
}

type_id get_symbol_type(sym_id id){ 
    assert(id > 0 && id <= sreg->size);
    return sreg->syms[id-1].type;
}

locality_t get_symbol_loc(sym_id id){
    assert(id > 0 && id <= sreg->size);
    return sreg->syms[id-1].loc;
}