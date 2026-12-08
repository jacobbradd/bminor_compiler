#ifndef __AST_INTERNAL_H
#define __AST_INTERNAL_H

struct mem_arena;

void ast_stmts_setup(struct mem_arena *_arena);
void ast_decls_setup(struct mem_arena *_arena);
void ast_vtype_setup(struct mem_arena *_arena);
void ast_stmts_teardown();
void ast_decls_teardown();
void ast_vtype_teardown();
    
#endif