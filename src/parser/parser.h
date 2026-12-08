#ifndef __PARSER_H
#define __PARSER_H
#include "vtype_defs.h"
#include <stdio.h>
struct ast_decls;
struct ast_decl;
struct ast_stmt;
struct ast_expr;
struct ast_vtype;
struct ast_alist;

struct ast_decls *parse_program(FILE * fp);
void parse_global_decl(struct ast_decls *);
void parse_decl(struct ast_decl *);
struct ast_stmt *parse_statement();
struct ast_expr *parse_expression(int);
type_id parse_type();
type_id parse_type_fn(struct ast_alist *decl_args);
type_id parse_type_array();

#endif
