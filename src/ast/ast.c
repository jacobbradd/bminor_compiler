/*
 * ast.c
 *
 * Implementation of the structures: mostly boring constructors.
 *
 *
 *
 */

#include "ast.h"
#include "ast_internal.h"

#include <stdlib.h>
#include "arena.h"
#include <stdio.h>

static struct mem_arena *arena = NULL;

void ast_setup(struct mem_arena* _arena){
    arena = _arena;
    ast_decls_setup(_arena);
    ast_stmts_setup(_arena);
}
void ast_teardown(){
    arena = NULL;
    ast_decls_teardown();
    ast_stmts_teardown();
}

/* ast_expr */
struct ast_expr *create_expr_op(expr_kind_t kind, struct ast_expr *left, struct ast_expr *right){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = kind;
    res->left = left;
    res->right = right;
    return res;
}

struct ast_expr *create_expr_name(char *name){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_NAME;
    res->name = name;
    return res;
}

struct ast_expr *create_expr_lit_int(int lit){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_LIT_INT;
    res->lit_int = lit;
    return res;
}

struct ast_expr *create_expr_lit_char(char lit){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_LIT_CHAR;
    res->lit_int = lit;
    return res;
}


struct ast_expr *create_expr_lit_true(){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_LIT_BOOL;
    res->lit_int = 1;
    return res;
}
struct ast_expr *create_expr_lit_false(){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_LIT_BOOL;
    res->lit_int = 0;
    return res;
}


struct ast_expr *create_expr_lit_string(char *string){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_LIT_STRING;
    res->lit_string = string;
    return res;
}


struct ast_expr *create_expr_arr_access(struct ast_expr * acc_ind, struct ast_expr *arr){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_ARR_ACCESS;
    res->left = arr;
    res->right = acc_ind;
    return res;
}


struct ast_expr *create_expr_fn_call(struct ast_expr *name, struct ast_expr *args){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_FN_CALL;
    res->left = name;
    res->right = args;
    return res;
}

struct ast_expr *create_expr_fn_arg(struct ast_expr *arg_val, struct ast_expr *next_args){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_FN_ARG;
    res->left = arg_val;
    res->right = next_args;
    return res;
}


struct ast_expr *create_expr_arr_member(struct ast_expr *member){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_ARR_MEMBER;
    res->left = member;
    return res;
}
