#include "ast.h"
#include <stdio.h>
#include <stdbool.h>
#include <assert.h>
static const char binop_to_string[][3] = {
    "*","%","/","+","-", "<",">","<=",">=","==","!=",
    "&","^","|", "&&", "||"
};
static const char unop_to_string[][3] = {
    "++","--", "!", "~", "-"
};


void print_ast_expr(struct ast_expr *expr, FILE *f){
    assert(expr != NULL && f != NULL);
    switch(expr->kind){
        case EXPR_UNOP:
            fprintf(f, "%s", unop_to_string[expr->unop.op]);
            fflush(f);
            print_ast_expr(expr->unop.arg, f);
            return;
        case EXPR_BINOP:
            print_ast_expr(expr->binop.left, f);
            fprintf(f, "%s", binop_to_string[expr->binop.op]);
            fflush(f);
            print_ast_expr(expr->binop.right, f);
            return;
        case EXPR_ASSIGN:
            print_ast_expr(expr->assign.lvalue, f);
            fprintf(f, "=");
            fflush(f);
            print_ast_expr(expr->assign.rvalue, f);
            return;
        case EXPR_NAME:
            fprintf(f, "%s", expr->varname.name);
            fflush(f);
            return;
        case EXPR_FN_CALL:
            assert(expr->fn_call.name != NULL);
            print_ast_expr(expr->fn_call.name, f);
            fprintf(f, "(");
            fflush(f);
            for(int i = 0; i < expr->fn_call.nargs; i++){
                print_ast_expr(expr->fn_call.args[i], f);
                fprintf(f, ",");
                fflush(f);
            }
            fprintf(f, ")");
            fflush(f);
            return;
        case EXPR_ARR_ACC:
            print_ast_expr(expr->arr_acc.arr, f);
            fprintf(f, "[");
            fflush(f);
            print_ast_expr(expr->arr_acc.index, f);
            fprintf(f, "]");
            fflush(f);
            return;
        case EXPR_LIT_BOOL:
            fprintf(f, "%s", expr->lit_bool ? "true" : "false");
            fflush(f);
            return;
        case EXPR_LIT_INT:
            fprintf(f, "%i", expr->lit_int);
            fflush(f);
            return;
        case EXPR_LIT_CHAR:
            fprintf(f, "\'%c\'", expr->lit_char);
            fflush(f);
            return;
        case EXPR_LIT_STR:
            fprintf(f, "\"%s\"", expr->lit_string);
            fflush(f);
            return;
        case EXPR_LIT_ARR:
            fprintf(f, "{");
            fflush(f);
            for(int i = 0; i < expr->lit_arr.size; i++){
                print_ast_expr(expr->lit_arr.membs[i], f);
                fprintf(f, ",");
                fflush(f);
            }
            fprintf(f, "}");
            fflush(f);
            return;
            
    }
}