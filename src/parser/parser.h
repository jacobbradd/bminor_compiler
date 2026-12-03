#ifndef __PARSER_H
#define __PARSER_H

#include <stdio.h>
struct ast_decls;
struct ast_decl;
struct ast_stmt;
struct ast_expr;
struct ast_vtype;

struct ast_decls *parse_program(FILE * fp);
struct ast_decl *parse_decl();
struct ast_stmt *parse_statement();
struct ast_expr *parse_expression(int);
struct ast_vtype *parse_type();

#endif
