/*
 * ast.c
 * Sets up the declaration, statements and expression AST systems.
 */

#include "ast.h"
#include <stdlib.h>
#include "arena.h"
#include <stdio.h>

static struct mem_arena *arena = NULL;

void ast_setup(struct mem_arena* _arena){
    arena = _arena;
    ast_decls_setup(_arena);
    ast_stmts_setup(_arena);
    ast_expr_setup(_arena);
}
void ast_teardown(){
    arena = NULL;
    ast_decls_teardown();
    ast_stmts_teardown();
    ast_expr_teardown();
}