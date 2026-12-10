#ifndef __DEBUG_UTILITIES_H
#define __DEBUG_UTILITIES_H
#include <stdio.h>
#include "vtype_defs.h"
struct ast_decls;
struct ast_decl;
struct ast_stmts;
struct ast_stmt;
struct ast_expr;
struct ast_alist;

void parser_fail_print(const char * err, ...);
void sem_fail_print(const char * err, ...);

void print_ast_decls(struct ast_decls *decls, FILE* f);
void print_ast_decl(struct ast_decl *decl, FILE* f);
void print_ast_stmts(struct ast_stmts *stmts, FILE* f);
void print_ast_stmt(struct ast_stmt *stmt, FILE* f);
void print_ast_alist(struct ast_alist *al, FILE *f);
void print_ast_type(type_id type, FILE *f);
void print_ast_expr(struct ast_expr *expr, FILE *f);

#endif