/*
 * ast.h
 *
 * This is the "main header" for declarations, statements and expressions.
 * 
 * An AST structure for B-minor as outlined in Introduction to Compilers and Language Design by Douglas Thain.
 * Some modifications have been made (see the relevant headers and the notes).
 */

#ifndef __AST_H
#define __AST_H

#include "ast_decls.h"
#include "ast_stmts.h"
#include "ast_expr.h"
#include <stddef.h>

/* interface */
struct mem_arena;
void ast_setup(struct mem_arena* _arena);
void ast_teardown();

#endif

