#include "ast.h"
#include <stdio.h>
char expr_to_string[30][5] = {
    "","","++","--","!","~","-","*","%","/","+","-","<",">","<=",">=","==","!=","&","^", "|","&&","||",
    "="
};

void print_ast_expr(struct ast_expr *expr, bool to_error){
    auto f = stdout;
    if(to_error) f = stderr;
    switch(expr->kind){
        case EXPR_ARR_MEMBER:
            return; //TODO I've forgotten how I made this one
        case EXPR_ARR_ACCESS:
            fprintf(f, "[");
            print_ast_expr(expr->left, to_error);
            fprintf(f, "]");
            return;
        case EXPR_FN_CALL:
            if(expr->left) print_ast_expr(expr->left, to_error);
            fprintf(f, "(");
            if(expr->right) print_ast_expr(expr->right, to_error);
            fprintf(f, ")");
            return;
        case EXPR_FN_ARG:
            print_ast_expr(expr->left, to_error);
            if(expr->right){
                fprintf(f, ",");
                print_ast_expr(expr->right, to_error);
            }
            return;
        case EXPR_NAME:
            fprintf(f, "%s", expr->name);
            return;
        case EXPR_LIT_BOOL:
            fprintf(f, "%s", expr->lit_int ? "true" : "false");
            return;
        case EXPR_LIT_INT:
            fprintf(f, "%i", expr->lit_int);
            return;
        case EXPR_LIT_CHAR:
            fprintf(f, "%c", expr->lit_int);
            return;
        case EXPR_LIT_STRING:
            fprintf(f, "%s", expr->lit_string);
            return;
        case EXPR_NOT:
        case EXPR_BITNOT:
        case EXPR_NEGATION:
            fprintf(f, "%s", expr_to_string[expr->kind]);
            if(expr->left) print_ast_expr(expr->left, to_error);
            return;
        default:
            if(expr->left) print_ast_expr(expr->left, to_error);
            fprintf(f, "%s", expr_to_string[expr->kind]);
            if(expr->right) print_ast_expr(expr->right, to_error);
            return;
    }
}