#include "ast.h"
#include "sem_analyser_expr.h"
#include "sym_table.h"
#include "symbol.h"
#include "sym_registry.h"
#include "type_registry.h"
#include "debug_utilities.h"
#include <assert.h>
#include <stdio.h>

/* TODO remove this */
static struct type_registry *reg = NULL;

void sem_analyser_expr_setup(struct type_registry *_reg){
    reg = _reg;
}
void sem_analyser_expr_teardown(){
    reg = NULL;
}
char type_lookup[8][10] = {"invalid", "void", "bool", "int", "char", "string", "array", "function"};

static void report_failure(struct ast_expr *expr){
    fprintf(stderr, "Here's the expression that failed:\n");
    print_ast_expr(expr, true);
    fprintf(stderr, "\n");
}


type_id sem_analyse_expr_fn_call(struct ast_expr *expr){
    struct ast_expr *fn = expr->left;
    struct sym_lres found = sym_table_lookup(fn->name);
    type_id res = VTYPE_INVALID;
    if(is_symbol(found.id)){
        res = get_symbol(found.id)->type;
    }else{
        report_failure(expr);
        sem_fail_print("No variable with name %s.", fn->name);
    }

    if(!vtype_is_fn(res)){
        report_failure(expr);
        sem_fail_print("You're trying to call something that isn't a function.");
    }
    /* it may have been a bad idea to use a pure binary tree */
    struct arg_list *res_args = &tyr_get(reg, res)->fn.args;
    auto goer_call = expr->right;
    for(size_t arg = 0; arg < res_args->size; arg++){
        if(goer_call == NULL){
            report_failure(expr);
            sem_fail_print("Incorrect number of arguments in function.");
        }
        type_id goer_type = sem_analyse_expr(goer_call->left);
        if(goer_type != args_get(res_args, arg)){
            report_failure(expr);
            sem_fail_print("Incorrect argument matching");            
        }
        goer_call = goer_call->right;
    }
    if(goer_call != NULL){
        report_failure(expr);
        sem_fail_print("Incorrect number of arguments in function.");
    }
    expr->type = tyr_get(reg, res)->fn.ret;
    return expr->type;

}



type_id sem_analyse_expr_arr_member(struct ast_expr *expr){
    assert(expr != NULL);
    type_id res = VTYPE_INVALID;
    if(expr->left){
        res = sem_analyse_expr(expr->left);
        if(expr->right && res != sem_analyse_expr(expr->right)){
            sem_fail_print("Inconsistent array member types.");
        }
    }else if(expr->right){
        res = sem_analyse_expr(expr->right);
    }else{
        res = VTYPE_ARR;
    }
    expr->type = res;
    return res;
}
type_id sem_analyse_expr(struct ast_expr *expr){
    /*
     * Main typechecking.
     */
    if(expr->kind == EXPR_ARR_MEMBER){
        return sem_analyse_expr_arr_member(expr);
    }
    if(expr->kind == EXPR_INCREMENT || expr->kind == EXPR_DECREMENT){
        /* Loop to support double increment (a++)++ */
        struct ast_expr *goer = expr->left;
        while(goer->kind == EXPR_INCREMENT || goer->kind == EXPR_DECREMENT){
            goer = goer->left;
        }
        if(goer->kind != EXPR_NAME){
            sem_fail_print("Trying to increment/decrement a non-variable.");
        }
        type_id res =sem_analyse_expr(goer);
        if(res != (type_id) VTYPE_INT){
            sem_fail_print("Trying to increment/decrement a non-integer variable.");
        }
        return res;
    }
    if(expr->kind == EXPR_FN_CALL){
        return sem_analyse_expr_fn_call(expr);
    }
    if(expr->kind == EXPR_ASSIGN){
        if(expr->left->kind != EXPR_NAME && expr->left->kind != EXPR_ARR_ACCESS){
            report_failure(expr);
            sem_fail_print("Trying to assign to a non-variable.");
        }
        /* TODO think about assigning arrays/strings */
        type_id lt = sem_analyse_expr(expr->left);
        type_id rt = sem_analyse_expr(expr->right);
        if(lt != rt){
            report_failure(expr);
            sem_fail_print("Incompatible types in assignment.");
        }
        struct ast_expr *var_name = expr->left;
        if(var_name->kind == EXPR_ARR_ACCESS){
            var_name = var_name->left;
        }
        assert(var_name->kind == EXPR_NAME);
        sym_table_insert(var_name->name, lt, true);
        expr->type = lt;
        return lt;
    }

    type_id lt = VTYPE_INVALID;
    type_id rt = VTYPE_INVALID;
    type_id res = VTYPE_INVALID;
    if(expr->left) lt = sem_analyse_expr(expr->left);
    if(expr->right) rt = sem_analyse_expr(expr->right);
    struct sym_lres found;
    switch(expr->kind){
        case EXPR_ARR_ACCESS:
            if(rt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Array access index is not an integer.");
            }
            /* TODO fix array access so it actually looks it up */
            assert(expr->left->kind == EXPR_NAME); /* should check parser */
            found = sym_table_lookup(expr->left->name);
            res = tyr_get(reg, get_symbol(lt)->type)->ar.subtype;
            break;
        case EXPR_EQUALITY:
        case EXPR_INEQUALITY:
            /* currently for int/char */
            if(lt != rt){
                sem_fail_print("Incompatible comparison types between %s and %s.",
                               type_lookup[tyr_get_prim(reg, lt)],
                               type_lookup[tyr_get_prim(reg, rt)]);
            }
            if(lt != VTYPE_INT && lt != VTYPE_CHAR){
                sem_fail_print("(In)equality not supported for type %s.", type_lookup[tyr_get_prim(reg, lt)]);
            }
            res = (type_id) VTYPE_BOOL;
            break;
        case EXPR_LESS:
        case EXPR_GREATER:
        case EXPR_GEQ:
        case EXPR_LEQ:
            if(lt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Cannot do comparison with type %s.", type_lookup[tyr_get_prim(reg, lt)]);
            }

            if(rt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Cannot do comparison with type %s.", type_lookup[tyr_get_prim(reg, rt)]);
            }
            res = (type_id) VTYPE_BOOL;
            break;
        case EXPR_BITNOT:
        case EXPR_NEGATION:
            if(lt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Cannot do arithmetic with type %s.", type_lookup[tyr_get_prim(reg, lt)]);
            }
            res = (type_id) VTYPE_INT;
            break;
        case EXPR_BITAND:
        case EXPR_BITOR:
        case EXPR_BITXOR:
        case EXPR_MULT:
        case EXPR_DIV:
        case EXPR_MOD:
        case EXPR_PLUS:
        case EXPR_MINUS:
            if(lt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Cannot do arithmetic with type %s.", type_lookup[tyr_get_prim(reg, lt)]);
            }

            if(rt != VTYPE_INT){
                report_failure(expr);
                sem_fail_print("Cannot do arithmetic with type %s.", type_lookup[tyr_get_prim(reg, rt)]);
            }
            res = (type_id) VTYPE_INT;
            break;
        case EXPR_NOT:
            if(lt != VTYPE_BOOL){
                report_failure(expr);
                sem_fail_print("Cannot do boolean logic with type %s.", type_lookup[tyr_get_prim(reg, lt)]);
            }
            res = (type_id) VTYPE_BOOL;
            break;
        case EXPR_AND:
        case EXPR_OR:
            if(lt != VTYPE_BOOL){
                report_failure(expr);
                sem_fail_print("Cannot do boolean logic with type %s.", type_lookup[tyr_get_prim(reg, lt)]);
            }

            if(rt != VTYPE_BOOL){
                report_failure(expr);
                sem_fail_print("Cannot do boolean logic  with type %s.", type_lookup[tyr_get_prim(reg, rt)]);
            }
            res = (type_id) VTYPE_INT;
            break;
        case EXPR_NAME:
            found = sym_table_lookup(expr->name);
            if(!is_symbol(found.id)){
                report_failure(expr);
                sem_fail_print("No variable with name %s.", expr->name);
            }
            if(found.is_defined == false && get_symbol_loc(found.id) != LOC_PARAM){
                report_failure(expr);
                sem_fail_print("Trying to use an undefined variable %s.", expr->name);
            }
            res = found.id;
            break;
        case EXPR_LIT_BOOL:
            res = VTYPE_BOOL;
            break;
        case EXPR_LIT_INT:
            res =  VTYPE_INT;
            break;
        case EXPR_LIT_CHAR:
            res = VTYPE_CHAR;
            break;
        case EXPR_LIT_STRING:
            res = VTYPE_STRING;
            break;
        default:
            break;
    }

    expr->type = res;
    return res;
}