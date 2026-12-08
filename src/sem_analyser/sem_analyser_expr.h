

#ifndef __SEM_ANALYSER_EXPR_H
#define __SEM_ANALYSER_EXPR_H

#include <assert.h>
#include "symbol_defs.h"

struct ast_vtype;
struct ast_expr;
struct SymbolTable;

struct type_registry;
void sem_analyser_expr_setup(struct type_registry *_reg);
void sem_analyser_expr_teardown();

type_id sem_analyse_expr(struct ast_expr *ast);
type_id sem_analyse_expr_arr_member(struct ast_expr *expr);
type_id sem_analyse_expr_fn_call(struct ast_expr *expr);
#endif
