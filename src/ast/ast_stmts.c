#include "arena.h"
#include "ast.h"
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
static struct mem_arena *arena= NULL;

void ast_stmts_setup(struct mem_arena *_arena){
    arena = _arena;
}
void ast_stmts_teardown(){
    arena = NULL;
}

struct ast_stmt *create_stmt_decl(struct ast_decl *decl){
    struct ast_stmt *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = STMT_DECL;
    res->decl = decl;
    return res;
}
struct ast_stmt *create_stmt_for(
    struct ast_expr *init_expr,
    struct ast_expr *main_expr,
    struct ast_expr *next_expr,
    struct ast_stmt *main_code
){
    struct ast_stmt *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = STMT_FOR;
    res->forst.init_expr = init_expr;
    res->forst.condn = main_expr;
    res->forst.next_expr = next_expr;
    res->forst.code = main_code;
    return res;
}

struct ast_stmt *create_stmt_ifelse(
    struct ast_expr *main_expr,
    struct ast_stmt *main_code,
    struct ast_stmt *else_code
){
    struct ast_stmt *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = STMT_IFELSE;
    res->ifelst.condn = main_expr;
    res->ifelst.true_code = main_code;
    res->ifelst.else_code = else_code;
    return res;

}

struct ast_stmt *create_stmt_expr(struct ast_expr *main_expr){
    struct ast_stmt *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = STMT_EXPR;
    res->expr = main_expr;
    return res;

}
struct ast_stmt *create_stmt_blck(struct ast_stmts *main_code){
    struct ast_stmt *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = STMT_BLOCK;
    res->code_block = main_code;
    return res;

}

struct ast_stmt *create_stmt_return(struct ast_expr *main_expr){
    struct ast_stmt *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = STMT_RETURN;
    res->ret_expr = main_expr;
    return res;

}
struct ast_stmt *create_stmt_print(struct ast_expr *main_expr){
    struct ast_stmt *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = STMT_PRINT;
    res->print_expr = main_expr;
    return res;
}


/* ast_stmts */

struct ast_stmts *ast_stmts_init(){
    struct ast_stmts *stmts = mem_arena_calloc(arena, 1, sizeof(*stmts));
    if(stmts == NULL){
        perror("calloc");
        exit(1);
    }
    stmts->stmt_list = mem_arena_calloc(arena, 4, sizeof(*stmts->stmt_list));
    if(stmts->stmt_list == NULL){
        perror("calloc");
        exit(1);
    }
    stmts->capacity = 4;
    return stmts;
}

void ast_stmts_destroy(struct ast_stmts *stmts){
    free(stmts->stmt_list);
    stmts->stmt_list = NULL;
    free(stmts);
}

void ast_stmts_resize(struct ast_stmts *stmts){
    assert(stmts != NULL);
    size_t old_cap = stmts->capacity;
    size_t new_cap = 2*old_cap;
    size_t stmt_size = sizeof(*stmts->stmt_list);
    stmts->stmt_list = mem_arena_realloc(arena, stmts->stmt_list,
         old_cap * stmt_size, new_cap * stmt_size);
    if(stmts->stmt_list == NULL){
        perror("calloc");
        exit(1);
    }    
    stmts->capacity = new_cap;
}


void ast_stmts_next(struct ast_stmts *stmts){
    stmts->index++;
}

void ast_stmts_reset(struct ast_stmts *stmts){
    stmts->index = 0;
}

bool ast_stmts_is_empty(struct ast_stmts *stmts){
    return stmts->size == 0;
}

void ast_stmts_push(struct ast_stmts *stmts, struct ast_stmt *stmt){
    if(stmts->size == stmts->capacity){
        ast_stmts_resize(stmts);
    }
    stmts->stmt_list[stmts->size] = stmt;
    stmts->size++;
}

struct ast_stmt *ast_stmts_get(struct ast_stmts *stmts){
    if(stmts->index >= stmts->size){
        return NULL;
    }
    return stmts->stmt_list[stmts->index];
}
struct ast_stmt *ast_stmts_get_ind(struct ast_stmts *stmts, size_t ind){
    assert(ind >= 0);
    if(ind >= stmts->size){
        return NULL;
    }
    return stmts->stmt_list[ind];
}