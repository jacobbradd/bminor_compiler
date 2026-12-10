#include "arena.h"
#include "ast.h"
#include "vtype.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static struct mem_arena *arena= NULL;


void ast_decls_setup(struct mem_arena *_arena){
    arena = _arena;
}
void ast_decls_teardown(){
    arena = NULL;
}

/* ====== ast_alist ====== */

struct ast_alist *ast_alist_init(){
    struct ast_alist *res = mem_arena_calloc(arena, 1, sizeof(*res));
    if(res == NULL){
        perror("calloc");
        exit(1);
    }
    return res;
}

static void ast_alist_resize(struct ast_alist *al){    
    assert(al != NULL);
    size_t old_cap = al->capacity;
    size_t new_cap = old_cap > 0 ? 2*old_cap : 4; 
    size_t var_size = sizeof(*al->list);
    al->list = mem_arena_realloc(arena, al->list, 
        old_cap*var_size, new_cap*var_size);
    al->capacity = new_cap;
}

void ast_alist_push(struct ast_alist *al, char *id, type_id type){
    if(al->size == al->capacity){
        ast_alist_resize(al);
    }
    struct ast_var *slot = &al->list[al->size];
    slot->id = id;
    slot->type = type;
    al->size++;
}

struct ast_var *ast_alist_get(struct ast_alist *al, size_t arg){
    assert(al != NULL && "alist not init");
    assert(al->list != NULL && "alist->list not init");
    assert(arg < al->size && "arg too big");
    return &al->list[arg];
}

/* ====== ast_decl ====== */
struct ast_decl *reserve_decl(){
    struct ast_decl *res = mem_arena_calloc(arena, 1, sizeof(*res));
    return res;
}
struct ast_decl *create_decl_nonfn(char *id, type_id type, struct ast_expr *val){
    struct ast_decl *res = mem_arena_calloc(arena, 1, sizeof(*res));
    set_decl_nonfn(res, id, type, val);
    return res;
}
struct ast_decl *create_decl_fn(char *id, type_id type, struct ast_alist *args, struct ast_stmts *code){
    struct ast_decl *res = mem_arena_calloc(arena, 1, sizeof(*res));
    set_decl_fn(res, id, type, args, code);
    return res;
}

void set_decl_nonfn(struct ast_decl *decl, char *id, type_id type, struct ast_expr *val){
    decl->id = id;
    decl->type = type;
    decl->val = val;
}
void set_decl_fn(struct ast_decl *decl, char *id, type_id type, struct ast_alist *args, struct ast_stmts *code){
    decl->id = id;
    decl->type = type;
    decl->fn.args = args;
    decl->fn.code = code;
}

bool ast_decl_is_defined(struct ast_decl *decl){
    if(vtype_is_fn(decl->type)){
        return decl->fn.code != NULL;
    }
    return decl->val != NULL;
}

/* ===== ast_decls ====== */
struct ast_decls *ast_decls_init(){
    struct ast_decls *decls = calloc(1, sizeof(*decls));
    if(decls == NULL){
        perror("calloc");
        exit(1);
    }
    decls->decl_list = calloc(8, sizeof(*decls->decl_list));
    if(decls->decl_list == NULL){
        perror("calloc");
        exit(1);
    }
    decls->capacity = 8;
    return decls;
}

void ast_decls_destroy(struct ast_decls *decls){
    free(decls->decl_list);
    decls->decl_list = NULL;
    free(decls);
}

void ast_decls_resize(struct ast_decls *decls){
    decls->decl_list = realloc(decls->decl_list, decls->capacity * 2 * sizeof(*decls->decl_list));
    if(decls->decl_list == NULL){
        perror("realloc");
        exit(1);
    }
    decls->capacity *= 2;
}


void ast_decls_next(struct ast_decls *decls){
    decls->index++;
}

void ast_decls_reset(struct ast_decls *decls){
    decls->index = 0;
}

struct ast_decl *ast_decls_emplace(struct ast_decls *decls){
    if(decls->size == decls->capacity){
        ast_decls_resize(decls);
    }
    size_t back = decls->size;
    decls->size++;
    memset(&decls->decl_list[back], 0, sizeof(decls->decl_list[back]));
    return &decls->decl_list[back];
}
void ast_decls_push_nonfn(struct ast_decls *decls, char *id, type_id type, struct ast_expr *val){   
    if(decls->size == decls->capacity){
        ast_decls_resize(decls);
    }
    decls->decl_list[decls->size].id = id;
    decls->decl_list[decls->size].type = type;
    decls->decl_list[decls->size].val = val;
    
    decls->size++;
}
void ast_decls_push_fn(struct ast_decls *decls, char *id, type_id type, struct ast_alist *args, struct ast_stmts *code){   
    if(decls->size == decls->capacity){
        ast_decls_resize(decls);
    }
    decls->decl_list[decls->size].id = id;
    decls->decl_list[decls->size].type = type;
    decls->decl_list[decls->size].fn.args = args;
    decls->decl_list[decls->size].fn.code = code;
    
    decls->size++;
}

struct ast_decl *ast_decls_get(struct ast_decls *decls){
    if(decls->index >= decls->size){
        return NULL;
    }
    return &decls->decl_list[decls->index];
}
struct ast_decl *ast_decls_get_ind(struct ast_decls *decls, size_t ind){
    assert(ind >= 0);
    if(ind >= decls->size){
        return NULL;
    }
    return &decls->decl_list[ind];
}