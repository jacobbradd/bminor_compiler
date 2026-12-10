/*
 * sem_analyser.c
 *
 * This performs (somewhat strict) type-checking on the ast.
 * Array bounds are the only finicky thing I think; now they're checked exactly.
 *
 * TODO handle empty arrays. I think it'll be easiest to just have a VTYPE_EMPTY_ARR
 *
 */


#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <assert.h>

#include "ast.h"
#include "sem_analyser.h"
#include "sem_analyser_expr.h"
#include "sym_table.h"
#include "symbol.h"
#include "sym_registry.h"
#include "debug_utilities.h"
#include "vtype.h"

static void sem_analyse_stmts(struct ast_stmts *stmts);
static void sem_analyse_stmt(struct ast_stmt *stmt);
static void sem_analyse_decl(struct ast_decl *decl);


void sem_analyse(struct ast_decls *ast){  
    assert(ast != NULL);
    sym_table_init();
    
    ast_decls_reset(ast);
    for(struct ast_decl *decl; (decl = ast_decls_get(ast)); ast_decls_next(ast)){
        sem_analyse_decl(decl);
    }
    assert(sym_table_is_global_scope());
    /* TODO check if any function or variable hasn't been defined */
    /* could do it in map teardown? would have to track keys */
    sym_table_teardown();
}

void sem_analyse_fn_decl_defn(struct ast_decl *decl){  
    assert(decl != NULL && vtype_is_fn(decl->type));
    sym_table_enter_fn(get_type_fn_ret(decl->type));
    struct ast_alist *args = decl->fn.args;
    for(size_t arg = 0; arg < args->size; arg++){
        struct ast_var *cur_arg = ast_alist_get(args, arg);
        /* Check no duplicate names.*/
        char *arg_name = cur_arg->id;
        if(sym_table_has_in_top(arg_name)){
            sem_fail_print("Used same function arg name twice.");
        }
        cur_arg->sym_id = sym_table_insert_arg(arg_name, cur_arg->type);
    }
    sem_analyse_stmts(decl->fn.code);    
    sym_table_exit_fn();
}

void sem_analyse_fn_decl(struct ast_decl *decl){  
    assert(decl != NULL);
    if(!sym_table_is_global_scope()){
        sem_fail_print("Function arguments in definition don't match declaration.");
        return;
    }
    struct sym_lres found = sym_table_lookup_fn(decl->id);
    bool is_defined = ast_decl_is_defined(decl);
    if(!is_symbol(found.id)){
        decl->sym_id = sym_table_insert_fn(decl->id, decl->type, is_defined);
        if(is_defined){
            sem_analyse_fn_decl_defn(decl);
        }
        return;
    }
    if(found.is_defined){
        sem_fail_print("Function %s already defined.", decl->id);
        return;
    }
    if(!is_defined){
        sem_fail_print("Function %s is being declared twice.", decl->id);
        return;
    }
    /* type checking */
    if(decl->type != get_symbol(found.id)->type){
        sem_fail_print("Function %s signature doesn't match declaration.", decl->id);
        return;
    }
    decl->sym_id = sym_table_insert_fn(decl->id, decl->type, true);
    sem_analyse_fn_decl_defn(decl);
}

bool can_assign(type_id dt, type_id et){
    if(get_type_prim(dt) == VTYPE_ARR && get_type_arr_size(dt) == 0
        && et == VTYPE_EMPTY_ARR){
            return true;
    }
    return dt == et;
}

void sem_analyse_decl(struct ast_decl *decl){     
    assert(decl != NULL);
    if(vtype_is_fn(decl->type)){
        sem_analyse_fn_decl(decl);
        return;
    }
    /* variable declaration */
    char *name = decl->id;
    type_id type = decl->type;
    bool is_def = ast_decl_is_defined(decl);
    struct sym_lres found = sym_table_lookup(name);
    if(is_symbol(found.id) && found.scope == sym_table_get_scope()){
        sem_fail_print("Declared the same variable twice.\nVariable: %s", decl->id);
        return;
    }
    sym_table_insert(name, type, false);
    if(is_def){
        type_id t = sem_analyse_expr(decl->val);
        /* type checking - note it checks exact array bounds for arrays*/
        if(t != VTYPE_ERROR && !can_assign(type, t)){
            /* todo add debug data */
            sem_fail_print("Initialization value doesn't match type for %s.", decl->id);
        }
        /* TODO make upgrades all over so I can do auto keyword */
        if(t == VTYPE_EMPTY_ARR){
            decl->val->type = type;
        }
        sym_table_insert(name, type, true);
   }
}

void sem_analyse_stmts(struct ast_stmts *stmts){ 
    assert(stmts != NULL);
    ast_stmts_reset(stmts);
    for(struct ast_stmt *stmt; (stmt = ast_stmts_get(stmts)); ast_stmts_next(stmts)){
        sem_analyse_stmt(stmt);
    }
}

void sem_analyse_stmt(struct ast_stmt *stmt){
    assert(stmt != NULL);
    if(stmt->kind == STMT_DECL){
        if(stmt->decl)
            sem_analyse_decl(stmt->decl);
    }else if(stmt->kind == STMT_EXPR){
        if(stmt->expr){
            sem_analyse_expr(stmt->expr);
        }
    }else if(stmt->kind == STMT_IFELSE){
        sem_analyse_expr(stmt->ifelst.condn);
        if(stmt->ifelst.true_code) {
            sem_analyse_stmt(stmt->ifelst.true_code);
        }
        if(stmt->ifelst.else_code){
            sem_analyse_stmt(stmt->ifelst.else_code);
        }
    }else if(stmt->kind ==  STMT_BLOCK){
        sym_table_enter();
        sem_analyse_stmts(stmt->code_block);
        sym_table_exit();
    }else if(stmt->kind == STMT_FOR){
        sym_table_enter();
        if(stmt->forst.init_expr){
            sem_analyse_expr(stmt->forst.init_expr);
        }
        if(stmt->forst.condn){
            type_id t = sem_analyse_expr(stmt->forst.condn);
            if(vtype_prim(get_type(t)) != VTYPE_BOOL){
                sem_fail_print("For loop middle expression is not a boolean.");
            }
        }
        if(stmt->forst.next_expr){
            sem_analyse_expr(stmt->forst.next_expr);
        }
        if(stmt->forst.code) {
            sem_analyse_stmt(stmt->forst.code);
        }
        sym_table_exit();
    }else if(stmt->kind == STMT_RETURN){
        type_id ret;
        if(stmt->ret_expr){
            ret = sem_analyse_expr(stmt->ret_expr);
        }else{
            ret = (type_id) VTYPE_VOID;
        }
        /* type check return value */
        if(sym_table_fn_get_ret_type() != ret){
            if(ret == (type_id) VTYPE_VOID){
                sem_fail_print("Returned a value on a void function.");                
            }else{
                sem_fail_print("Return type doesn't match function return.");
            }
        }
    }else if(stmt->kind == STMT_PRINT){
        sem_analyse_expr(stmt->print_expr);
    }else{
        sem_fail_print("Somehow gave a non-existent statement kind. Nice!");
    }
}

