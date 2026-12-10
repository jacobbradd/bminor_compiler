/*
 * sym_table.c
 * As before, we only need one table at a time, so it's singleton time.
 *
 */


#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdbool.h>

#include "sym_table.h"
#include "sym_registry.h"
#include "symbol.h"
#include "symbol_defs.h"
#include "debug_utilities.h"


static struct sym_table *table = NULL;


/* ====== sym_table ====== */


static void sym_table_resize(){
	assert(table->stack->capacity <= 1024);
	table->stack = realloc(table->stack, 2*table->capacity*sizeof(*table->stack));
	if(table->stack == NULL){
		perror("calloc");
		exit(1);
	}
	table->capacity *= 2;
}


/* == interface == */

void sym_table_init(){
    assert(sym_registry_is_initialised());
	table = calloc(1, sizeof(*table));
	if(table == NULL){
		perror("calloc");
		exit(1);
	}
	table->stack = calloc(8, sizeof(*table->stack));
	if(table->stack == NULL){
		perror("calloc");
		exit(1);
	}
	table->capacity = 8;
	sym_table_enter();
}

void sym_table_teardown(){
	while(table->size > 0){
		sym_table_exit();
	}
	free(table->stack);
	free(table);
	table = NULL;
}


void sym_table_enter(){
	if(table->size == table->capacity){
		sym_table_resize();
	}
	size_t scope = table->size;
    struct sym_map *sm = &table->stack[scope];
    sm->entries = calloc(512, sizeof(*sm->entries));
	if(sm->entries == NULL){
		perror("calloc");
		exit(1);
	}
    sm->size = 0;
    sm->capacity = 512;
	table->size++;
}

void sym_table_enter_fn(type_id ret_type){ 
	sym_table_enter();
    table->cur_fn_ret = ret_type;    
}

void sym_table_exit(){
	assert(table->size > 0);
	size_t scope = table->size - 1;
	free(table->stack[scope].entries);
	table->size--;
}

void sym_table_exit_fn(){
    sym_table_exit();
    table->cur_fn_ret = (type_id) VTYPE_INVALID;
}

type_id sym_table_fn_get_ret_type(){
    return table->cur_fn_ret;
}

inline bool sym_table_is_global_scope(){
	return table->size == 1;
}

size_t sym_table_get_scope(){
	assert(table->size > 0);
	return table->size - 1;
}

struct sym_lres sym_table_lookup(char *name){
	/* walk backwards through scope */
	assert(table->size > 0);
	size_t scope = table->size;
	while(scope > 0){
        scope--;
		struct sm_entry *res = sym_map_lookup(&table->stack[scope], name);
		if(res != NULL){
            /*
            printf("Symbol %u found:(\nname:%s\ntype:", res->id, res->name);
            print_ast_type(get_symbol_type(res->id), stdout);
            printf(") endsymb \n");*/
			return (struct sym_lres) {res->id, scope, res->is_defined};
		}
	}
	return (struct sym_lres) {SYMBOL_INVALID, 0, 0};
}

bool sym_table_has_in_top(char *name){
	assert(table->size > 0);
	size_t scope = table->size - 1;
    struct sm_entry *res = sym_map_lookup(&table->stack[scope], name);
    if(res != NULL){
        return true;
    }
	return false;
}

struct sym_lres sym_table_lookup_fn(char *name){
	assert(table->size > 0);
    struct sm_entry *res = sym_map_lookup(&table->stack[0], name);
    if(res != NULL){
        return (struct sym_lres) {res->id, 0, res->is_defined};
    }
	return (struct sym_lres) {SYMBOL_INVALID, 0, 0};
}

sym_id sym_table_insert(char *name, type_id type, bool is_def){
	assert(table->size > 0);
	if(table->size == table->capacity){
		sym_table_resize();
	}
	/* insert in highest scope */
	size_t scope = table->size - 1;
	return sym_map_insert(&table->stack[scope], name, type,
		sym_table_is_global_scope() ? LOC_GLOBAL : LOC_LOCAL, is_def);
}
sym_id sym_table_insert_fn(char *name, type_id type, bool is_def){
	assert(table->size > 0);
	if(table->size == table->capacity){
		sym_table_resize();
	}
	return sym_map_insert_fn(&table->stack[0], name, type, is_def);
}


sym_id sym_table_insert_arg(char *name, type_id type){
	assert(table->size > 0);
	if(table->size == table->capacity){
		sym_table_resize();
	}
	/* insert in highest scope */
	size_t scope = table->size - 1;
	return sym_map_insert(&table->stack[scope], name, type, LOC_PARAM, false);
}



/* ====== sym_map ====== */

/* == helpers == */

extern uint32_t hash_fn(const void *data, size_t len);

static uint32_t hash_string(const char* name, unsigned size){
	assert((size > 0) && ((size & (size-1)) == 0));
	/* size assumed a power of 2 */
	uint32_t h = hash_fn(name, strlen(name));
	return h & (size - 1);
}


static void sym_map_insert_no_resize(struct sym_map *sm, struct sm_entry *ent){
	/* assumes all keys are unique */
	assert(ent != NULL && ent->name != NULL);
	uint32_t h = hash_string(ent->name, sm->capacity);
	while(sm->entries[h].name){
		h = (h+1) & (sm->capacity - 1); 
	}
	sm->entries[h] = *ent;
	sm->size++;
}

static void sym_map_resize(struct sym_map *sm){
	size_t old_cap = sm->capacity;
	struct sm_entry *old_entries = sm->entries;
	sm->capacity *= 2;
	sm->entries = calloc(sm->capacity, sizeof(*sm->entries));
	if(sm->entries == NULL){
		perror("calloc");
		exit(1);
	}
	for(size_t i = 0; i < old_cap; i++){
		if(old_entries[i].name != NULL){
			sym_map_insert_no_resize(sm, &old_entries[i]);
		}
	}
}

/* == interface == */
struct sym_map *sym_map_init(){
	struct sym_map *sm = calloc(1, sizeof(*sm));
	if(sm == NULL){
		perror("calloc");
		exit(1);
	}
	sm->entries = calloc(512, sizeof(*sm->entries));
	if(sm->entries == NULL){
		perror("calloc");
		exit(1);
	}
	sm->capacity = 512;
	return sm;
}

void sym_map_teardown(struct sym_map *sm){
	free(sm->entries);
	free(sm);
}

struct sm_entry *sym_map_lookup(struct sym_map *sm, char *name){
	uint32_t h = hash_string(name, sm->capacity);
	while(sm->entries[h].name){
		if(strcmp(sm->entries[h].name, name) == 0){
			return &sm->entries[h];
		}
		h = (h+1) & (sm->capacity - 1); 
	}
	return NULL;
}

sym_id sym_map_insert(struct sym_map *sm, char *name, type_id type, locality_t loc, bool is_def){
	if(sm->size == sm->capacity){
		sym_map_resize(sm);
	}
	uint32_t h = hash_string(name, sm->capacity);
	while(sm->entries[h].name){
		if(strcmp(sm->entries[h].name, name) == 0){
            sm->entries[h].is_defined = sm->entries[h].is_defined || is_def;
			return sm->entries[h].id;
		}
		h = (h+1) & (sm->capacity - 1); 
	}
	sym_id new_id = register_symbol(name, type, loc);
	sm->entries[h].name = name;
	sm->entries[h].id = new_id;
    sm->entries[h].is_defined = is_def;
	sm->size++;
	return new_id;
}

sym_id sym_map_insert_fn(struct sym_map *sm, char *name, type_id type, bool is_def){
    if(sm->size == sm->capacity){
		sym_map_resize(sm);
	}
	uint32_t h = hash_string(name, sm->capacity);
	while(sm->entries[h].name){
		if(strcmp(sm->entries[h].name, name) == 0){
            sm->entries[h].is_defined = sm->entries[h].is_defined || is_def;
			return sm->entries[h].id;
		}
		h = (h+1) & (sm->capacity - 1); 
	}
	sym_id new_id = register_symbol(name, type, LOC_GLOBAL);
	sm->entries[h].name = name;
	sm->entries[h].id = new_id;
    sm->entries[h].is_defined = is_def;
	sm->size++;
	return new_id;
}