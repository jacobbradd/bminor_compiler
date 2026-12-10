/*
 * ast.c
 *
 * Implementation of the structures: mostly boring constructors.
 *
 *
 *
 */

#include "ast.h"
#include "arena.h"

#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>

static struct mem_arena *arena = NULL;

void ast_expr_setup(struct mem_arena* _arena){
    arena = _arena;
    ast_decls_setup(_arena);
    ast_stmts_setup(_arena);
}
void ast_expr_teardown(){
    arena = NULL;
}

/* ast_expr */
struct ast_expr *create_expr_binop(binop_kind_t op, struct ast_expr *left, struct ast_expr *right){
    assert(left != NULL && right != NULL);
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_BINOP;
    res->binop.op = op;
    res->binop.left = left;
    res->binop.right = right;
    return res;
}

struct ast_expr *create_expr_unop(unop_kind_t op, struct ast_expr *arg){
    assert(arg != NULL);
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_UNOP;
    res->unop.op = op;
    res->unop.arg = arg;
    return res;
}

struct ast_expr *create_expr_assign(struct ast_expr *lvalue, struct ast_expr *rvalue){  
    assert(lvalue != NULL && rvalue != NULL);
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_ASSIGN;
    res->assign.lvalue = lvalue;
    res->assign.rvalue = rvalue;
    return res;
}

struct ast_expr *create_expr_name(char *name){
    assert(name != NULL);
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_NAME;
    res->varname.name = name;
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
    res->lit_char = lit;
    return res;
}


struct ast_expr *create_expr_lit_true(){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_LIT_BOOL;
    res->lit_bool = 1;
    return res;
}
struct ast_expr *create_expr_lit_false(){
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_LIT_BOOL;
    res->lit_bool = 0;
    return res;
}


struct ast_expr *create_expr_lit_string(char *string){
    assert(string != NULL);
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_LIT_STR;
    res->lit_string = string;
    return res;
}


struct ast_expr *create_expr_arr_access(struct ast_expr *index, struct ast_expr *arr){
    assert(index != NULL && arr != NULL);
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_ARR_ACC;
    res->arr_acc.arr = arr;
    res->arr_acc.index = index;
    return res;
}

struct ast_expr *create_expr_fn_call(struct ast_expr *name, size_t nargs, void **args){
    assert(name != NULL && args != NULL);
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_FN_CALL;
    res->fn_call.name = name;
    res->fn_call.nargs = nargs;
    if(nargs > 0){
        res->fn_call.args = mem_arena_alloc(arena, nargs * sizeof(*res->fn_call.args));
        memcpy(res->fn_call.args, args, nargs * sizeof(*res->fn_call.args));
    }
    return res;
}
struct ast_expr *create_expr_lit_arr(size_t size, void **membs){
    assert(membs != NULL);
    struct ast_expr *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = EXPR_LIT_ARR;
    res->lit_arr.size = size;
    if(size > 0){
        res->lit_arr.membs = mem_arena_alloc(arena, size * sizeof(*res->lit_arr.membs));
        memcpy(res->lit_arr.membs, membs, size * sizeof(*res->lit_arr.membs));
    }
    return res;
}
