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
    ast_stmts_teardown();
}

/* ast_vtype */
struct ast_vtype *create_ast_vtype_normal(vtype_kind_t kind){
    struct ast_vtype *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = kind;
    return res;
}

struct ast_vtype *create_ast_vtype_array(size_t arr_sz, struct ast_vtype *subtype){
    struct ast_vtype *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = VTYPE_ARRAY;
    res->arr_sz = arr_sz;
    res->subtype = subtype;
    if(res->subtype->kind == VTYPE_ARRAY){
        res->arr_stride = res->subtype->arr_sz * res->subtype->arr_stride;
    }else{
        res->arr_stride = 1;
    }
    return res;
}

struct ast_vtype *create_ast_vtype_fn(struct ast_vtype *ret_vtype, struct ast_param_list *args){
    struct ast_vtype *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->kind = VTYPE_FN;
    res->subtype = ret_vtype;
    res->args = args;
    return res;
}


/* deep copy */
struct ast_vtype * ast_vtype_copy(struct ast_vtype *type){
    if(!type) return NULL;
    auto res = create_ast_vtype_normal(type->kind);
    if(type->kind == VTYPE_ARRAY){
        res->arr_sz = type->arr_sz;
        res->arr_stride = type->arr_stride;
        res->subtype = ast_vtype_copy(type->subtype);
    }else if(type->kind == VTYPE_FN){
        res->subtype = ast_vtype_copy(type->subtype);
    }
    if(type->kind == VTYPE_FN && type->args){
        auto copied_args = create_param_arg(type->args->name, ast_vtype_copy(type->args->type));
        auto goer = type->args->next;
        res->args = copied_args;
        while(goer){
            copied_args->next = create_param_arg(goer->name, ast_vtype_copy(goer->type));
            copied_args = copied_args->next;
            goer = goer->next;
        }
    }
    return res;
}

bool vtype_match(struct ast_vtype *type1, struct ast_vtype *type2){
    if((type1 == 0) != (type2 == 0))
        return false;
    if(type1 == 0 && type2 == 0)
        return true;
    if(type1->kind != type2->kind)
        return false;
    if(!vtype_match(type1->subtype, type2->subtype))
        return false;
    if(type1->kind == VTYPE_FN){
        //Now check the ast_param_lists
        auto pl1 = type1->args;
        auto pl2 = type2->args;
        while(pl1 && pl2){
            if(!vtype_match(pl1->type, pl2->type))
                return false;
            pl1 = pl1->next;
            pl2 = pl2->next;
        }
        if(pl1 || pl2) return false;
    }
    if(type1->kind == VTYPE_ARRAY && type1->arr_sz != type2->arr_sz) return false;
    return true;
}


/* ast_param_list */

struct ast_param_list *create_param_arg(
    char *name,
    struct ast_vtype *type
){
    struct ast_param_list *res = mem_arena_calloc(arena, 1, sizeof(*res));
    res->name = name;
    res->type = type;
    return res;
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
