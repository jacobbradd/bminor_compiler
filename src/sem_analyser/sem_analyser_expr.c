#include "ast.h"
#include "sem_analyser_expr.h"
#include "sym_table.h"
#include "symbol.h"
#include "sym_registry.h"
#include "vtype.h"
#include "debug_utilities.h"
#include <assert.h>
#include <stdio.h>

char type_lookup[][12] = {"error", "invalid", "void", "bool", "int", "char", "string", "array", "function", "emp_arr"};

static void report_failure(struct ast_expr *expr){
    fprintf(stderr, "Here's the expression that failed:\n");
    print_ast_expr(expr, stderr);
    fprintf(stderr, "\n");
}

/* == helpers == */

bool is_lvalue(struct ast_expr *expr){
    /* TODO easiest would be to add is_lvalue to ast 
     * which has the advantage of making certain code gen easier
     */
    assert(expr != NULL);
    while(expr != NULL && expr->kind != EXPR_NAME){
        if(expr->kind == EXPR_UNOP){
            unop_kind_t op = expr->unop.op;
            if(op != UNOP_INC && op != UNOP_DEC){
                return false;
            }
            expr = expr->unop.arg;
        }else if(expr->kind == EXPR_ARR_ACC){
            expr = expr->arr_acc.arr;
        }else{
            return false;
        }
    }
    return expr != NULL && expr->kind == EXPR_NAME;
}
bool is_arr_acc(struct ast_expr *expr){
    /* TODO not here */
    assert(expr != NULL);
    while(expr != NULL && expr->kind != EXPR_NAME){
        if(expr->kind == EXPR_ARR_ACC){
            expr = expr->arr_acc.arr;
        }else{
            return false;
        }
    }
    return expr != NULL && expr->kind == EXPR_NAME;
}

struct ast_expr *resolve_lvalue_name(struct ast_expr *expr){
    /* one day will resolve structs here too */
    while(expr != NULL && expr->kind == EXPR_ARR_ACC){
        expr = expr->arr_acc.arr;
    }
    assert(expr != NULL && expr->kind == EXPR_NAME);
    return expr;
}

/* ===== */


type_id sem_analyse_expr_fn_call(struct ast_expr *fn){
    assert(fn != NULL);
    if(fn->type == VTYPE_ERROR){
        return VTYPE_ERROR;
    }
    struct ast_expr *fn_name_e = fn->fn_call.name;
    if(fn_name_e->kind != EXPR_NAME){
        report_failure(fn);
        sem_fail_print("Function call does not call a function name.");
        fn->type = VTYPE_ERROR;
        return VTYPE_ERROR;
    }
    char *fn_name = fn_name_e->varname.name;
    struct sym_lres found = sym_table_lookup(fn_name);
    type_id res = VTYPE_INVALID;
    if(is_symbol(found.id)){
        res = get_symbol(found.id)->type;
    }else{
        report_failure(fn);
        sem_fail_print("No variable with name %s.", fn_name);
        fn->type = VTYPE_ERROR;
        return VTYPE_ERROR;
    }

    if(!vtype_is_fn(res)){
        report_failure(fn);
        sem_fail_print("Variable %s is not a function.", fn_name);
        fn->type = VTYPE_ERROR;
        return VTYPE_ERROR;
    }
    
    struct arg_list *res_args = get_type(res)->fn.args;
    if(res_args->size != fn->fn_call.nargs){
        report_failure(fn);
        sem_fail_print("Arg list does not match for function %s.", fn_name);
        fn->type = VTYPE_ERROR;
        return VTYPE_ERROR;
    }
    bool failed = false;
    for(size_t arg = 0; arg < res_args->size; arg++){
        type_id arg_type = sem_analyse_expr(fn->fn_call.args[arg]);
        if(arg_type == VTYPE_ERROR){
            failed = true;
        }
        if(arg_type != arg_list_get(res_args, arg) && !failed){
            report_failure(fn);
            sem_fail_print("Incorrect argument matching");
            failed = true;
        }
    }
    if(failed){
        fn->type = VTYPE_ERROR;
    }else{
        fn->type = get_type(res)->fn.ret;
    }
    return fn->type;

}

type_id sem_analyse_lit_arr(struct ast_expr *arr){
    /* no jagged lit arrays allowed, so that print works
     * else I would have to take the java approach? 
     */
    assert(arr != NULL);
    if(arr->type == VTYPE_ERROR){
        return VTYPE_ERROR;
    }
    struct ast_expr **membs = arr->lit_arr.membs;
    size_t size = arr->lit_arr.size;
    if(size == 0){
        return VTYPE_EMPTY_ARR;
    }
    type_id cur_type = sem_analyse_expr(membs[0]);    
    if(cur_type == VTYPE_ERROR){
        arr->type = VTYPE_ERROR;
        return arr->type;
    }
    if(size == 1){
        arr->type = cur_type;
        return cur_type;
    }
    type_id next_type;
    bool failed = false;
    for(size_t arg = 1; arg < size; arg++){
        next_type = sem_analyse_expr(membs[arg]);
        if(next_type == VTYPE_ERROR){
            failed = true;
        }
        if(cur_type != next_type && !failed){
            report_failure(arr);
            sem_fail_print("Inconsistent array member types.");
            failed = true;
        }
        cur_type = next_type;
    }
    if(failed){
        arr->type = VTYPE_ERROR;
    }else{
        arr->type = create_vtype_arr(size, cur_type);
    }
    return arr->type;
    
}

type_id sem_analyse_unop(struct ast_expr *expr){
    assert(expr != NULL && expr->unop.arg != NULL);
    if(expr->type == VTYPE_ERROR){
        return VTYPE_ERROR;
    }
    unop_kind_t op = expr->unop.op;
    if(op == UNOP_INC || op == UNOP_DEC){
        /* TODO this is quadratic in depth.. fix it */
        if(!is_lvalue(expr->unop.arg)){
            report_failure(expr);
            sem_fail_print("Trying to increment/decrement a non-variable.");
            expr->type = VTYPE_ERROR;
            return VTYPE_ERROR;
        }
        type_id res = sem_analyse_expr(expr->unop.arg);
        
        if(res == VTYPE_ERROR){
            expr->type = VTYPE_ERROR;
            return expr->type;
        }
        if(res != (type_id) VTYPE_INT){
            report_failure(expr);
            sem_fail_print("Trying to increment/decrement a non-integer variable.");
            expr->type = VTYPE_ERROR;
            return VTYPE_ERROR;
        }
        expr->type = res;
        return res;
    }
    type_id res = sem_analyse_expr(expr->unop.arg);
    if(res == VTYPE_ERROR){
        expr->type = VTYPE_ERROR;
        return expr->type;
    }
    if(op == UNOP_BITNOT || op == UNOP_NEG){
        if(res != VTYPE_INT){
            report_failure(expr);
            sem_fail_print("Cannot do arithmetic with type %s.", type_lookup[get_type_prim(res)]);
            expr->type = VTYPE_ERROR;
            return VTYPE_ERROR;
        }
        expr->type = res;
        return res;
    }
    if(op == UNOP_NOT){
        if(res != VTYPE_BOOL){
            report_failure(expr);
            sem_fail_print("Cannot do negation with type %s.", type_lookup[get_type_prim(res)]);
            expr->type = VTYPE_ERROR;
            return VTYPE_ERROR;
        }
        expr->type = res;
        return res;
    }
    expr->type = VTYPE_ERROR;
    return VTYPE_ERROR;
}

type_id sem_analyse_binop(struct ast_expr *expr){
    assert(expr != NULL && expr->binop.left != NULL && expr->binop.right != NULL);
    if(expr->type == VTYPE_ERROR){
        return VTYPE_ERROR;
    }
    
    type_id lt = sem_analyse_expr(expr->binop.left);
    type_id rt = sem_analyse_expr(expr->binop.right);
    if(lt == VTYPE_ERROR || rt == VTYPE_ERROR){
        expr->type = VTYPE_ERROR;
        return expr->type;
    }
    binop_kind_t op = expr->binop.op;
    switch(op){
        case BINOP_EQ:
        case BINOP_NEQ:
            /* currently for int/char */
            if(lt != rt){
                report_failure(expr);
                sem_fail_print("Incompatible comparison types between %s and %s.",
                               type_lookup[get_type_prim(lt)],
                               type_lookup[get_type_prim(rt)]);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }
            if(lt != VTYPE_INT && lt != VTYPE_CHAR){
                report_failure(expr);
                sem_fail_print("(In)equality not supported for type %s.", type_lookup[get_type_prim(lt)]);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }
            expr->type = (type_id) VTYPE_BOOL;
            return expr->type;
        case BINOP_LESS:
        case BINOP_GRTR:
        case BINOP_GEQ:
        case BINOP_LEQ:
            if(lt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Cannot do comparison with type %s.", type_lookup[get_type_prim(lt)]);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }

            if(rt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Cannot do comparison with type %s.", type_lookup[get_type_prim(rt)]);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }
            expr->type = (type_id) VTYPE_BOOL;
            return expr->type;
        case BINOP_BITAND:
        case BINOP_BITXOR:
        case BINOP_BITOR:
        case BINOP_MULT:
        case BINOP_MOD:
        case BINOP_DIV:
        case BINOP_PLUS:
        case BINOP_MINUS:
            if(lt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Cannot do arithmetic with type %s.", type_lookup[get_type_prim(lt)]);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }

            if(rt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Cannot do arithmetic with type %s.", type_lookup[get_type_prim(rt)]);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }
            expr->type = (type_id) VTYPE_INT;
            return expr->type;
        case BINOP_AND:
        case BINOP_OR:
            if(lt != VTYPE_BOOL){
                report_failure(expr);
                sem_fail_print("Cannot do boolean logic with type %s.", type_lookup[get_type_prim(lt)]);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }

            if(rt != VTYPE_BOOL){
                report_failure(expr);
                sem_fail_print("Cannot do boolean logic  with type %s.", type_lookup[get_type_prim(rt)]);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }
            expr->type = (type_id) VTYPE_INT;
            return expr->type;
        default:
            return VTYPE_ERROR;
    }

}

type_id sem_analyse_assign(struct ast_expr *expr){
    assert(expr != NULL && expr->assign.lvalue != NULL && expr->assign.rvalue != NULL);
    if(expr->type == VTYPE_ERROR){
        return VTYPE_ERROR;
    }
    if(!is_lvalue(expr->assign.lvalue)){
        report_failure(expr);
        sem_fail_print("Trying to assign to a non-variable.");
        expr->type = VTYPE_ERROR;
        return VTYPE_ERROR;
    }
    /* TODO think about assigning arrays/strings */
    /* for now, array lit assignment must be a perfect match */
    /* (and not even covered by this code) */
    type_id lt = sem_analyse_expr(expr->assign.lvalue);
    type_id rt = sem_analyse_expr(expr->assign.rvalue);
    if(lt == VTYPE_ERROR || rt == VTYPE_ERROR){
        expr->type = VTYPE_ERROR;
        return expr->type;
    }
    if(lt != rt){
        report_failure(expr);
        sem_fail_print("Incompatible types in assignment.");
        expr->type = VTYPE_ERROR;
        return VTYPE_ERROR;
    }
    if(get_type_prim(lt) == VTYPE_ARR){
        report_failure(expr);
        sem_fail_print("Cannot assign whole arrays currently.");
        expr->type = VTYPE_ERROR;
        return VTYPE_ERROR;
    }
    struct ast_expr *var_name_e = resolve_lvalue_name(expr->assign.lvalue);
    sym_table_insert(var_name_e->varname.name, lt, true);
    expr->type = lt;
    return lt;
}



type_id sem_analyse_arr_acc(struct ast_expr *expr){
    assert(expr != NULL);
    if(expr->type == VTYPE_ERROR){
        return VTYPE_ERROR;
    }
    struct ast_expr *arr = expr->arr_acc.arr;
    struct ast_expr *index = expr->arr_acc.index;
    type_id arr_t = sem_analyse_expr(arr);
    type_id ind_t = sem_analyse_expr(index);
    if(arr_t == VTYPE_ERROR || ind_t == VTYPE_ERROR){
        expr->type = VTYPE_ERROR;
        return expr->type;
    }
    if(get_type_prim(ind_t) != VTYPE_INT){
        report_failure(expr);
        sem_fail_print("Array access index is not an integer.");
        expr->type = VTYPE_ERROR;
        return VTYPE_ERROR;
    }
    /* TODO finish/fix this */
    if(!is_arr_acc(expr)){
        report_failure(expr);
        sem_fail_print("Tried array access on something not an array.");
        expr->type = VTYPE_ERROR;
        return VTYPE_ERROR;
        
    }
    struct ast_expr *var_name_e = resolve_lvalue_name(expr->arr_acc.arr);

    struct sym_lres found = sym_table_lookup(var_name_e->varname.name);
    if(get_type_prim(get_symbol_type(found.id)) != VTYPE_ARR){
        report_failure(expr);
        sem_fail_print("Tried array access on a variable which is not an array.");
        expr->type = VTYPE_ERROR;
        return VTYPE_ERROR;
    }
    
    expr->type = get_type_arr_subtype(get_symbol(found.id)->type);
    return expr->type;
    
}

type_id sem_analyse_expr(struct ast_expr *expr){
    /*
     * Main typechecking.
     */
    assert(expr != NULL);
    if(expr->type == VTYPE_ERROR){
        return VTYPE_ERROR;
    }
    switch(expr->kind){
        case EXPR_UNOP:
            return sem_analyse_unop(expr);
        case EXPR_BINOP:
            return sem_analyse_binop(expr);
        case EXPR_ASSIGN:
            return sem_analyse_assign(expr);
        case EXPR_NAME:
        {
            char *name = expr->varname.name;
            struct sym_lres found = sym_table_lookup(name);
            if(!is_symbol(found.id)){
                report_failure(expr);
                sem_fail_print("No variable with name %s.", name);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }
            if(found.is_defined == false && get_symbol_loc(found.id) != LOC_PARAM){
                report_failure(expr);
                sem_fail_print("Trying to use an undefined variable %s.", name);
                expr->type = VTYPE_ERROR;
                return VTYPE_ERROR;
            }
            expr->type = get_symbol_type(found.id);
            return expr->type;
        }
        case EXPR_FN_CALL:
            return sem_analyse_expr_fn_call(expr);
        case EXPR_ARR_ACC:
            return sem_analyse_arr_acc(expr);
        case EXPR_LIT_BOOL:
            return VTYPE_BOOL;
            break;
        case EXPR_LIT_INT:
            return VTYPE_INT;
            break;
        case EXPR_LIT_CHAR:
            return VTYPE_CHAR;
            break;
        case EXPR_LIT_STR:
            return VTYPE_STRING;
        case EXPR_LIT_ARR:
            return sem_analyse_lit_arr(expr);
        default:
            return VTYPE_ERROR;
    }
}