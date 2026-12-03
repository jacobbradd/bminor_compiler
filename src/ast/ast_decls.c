#include "arena.h"
#include "ast.h"
#include "ast_internal.h"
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
struct ast_decl *create_decl_nonfn(char *id, struct ast_vtype *type, struct ast_expr *val){
    struct ast_decl *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->id = id;
    res->type = type;
    res->val = val;
    return res;
}
struct ast_decl *create_decl_fn(char *id, struct ast_vtype *type, struct ast_stmts *code){
    struct ast_decl *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->id = id;
    res->type = type;
    res->code = code;
    return res;
}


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
    struct ast_decl *new_world = calloc(decls->capacity * 2, sizeof(*new_world));
    if(new_world == NULL){
        perror("calloc");
        exit(1);
    }    
    memcpy(new_world, decls->decl_list, decls->capacity * sizeof(*decls->decl_list));
    free(decls->decl_list);
    decls->decl_list = new_world;
    decls->capacity *= 2;
}


void ast_decls_next(struct ast_decls *decls){
    decls->index++;
}

void ast_decls_reset(struct ast_decls *decls){
    decls->index = 0;
}

void ast_decls_push_nonfn(struct ast_decls *decls, char *id, struct ast_vtype *type, struct ast_expr *val){   
    if(decls->size == decls->capacity){
        ast_decls_resize(decls);
    }
    decls->decl_list[decls->size].id = id;
    decls->decl_list[decls->size].type = type;
    decls->decl_list[decls->size].val = val;
    
    decls->size++;
}
void ast_decls_push_fn(struct ast_decls *decls, char *id, struct ast_vtype *type, struct ast_stmts *code){   
    if(decls->size == decls->capacity){
        ast_decls_resize(decls);
    }
    decls->decl_list[decls->size].id = id;
    decls->decl_list[decls->size].type = type;
    decls->decl_list[decls->size].code = code;
    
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