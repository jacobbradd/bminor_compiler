/*
 * ast_decls.h
 * 
 * Contains AST declarations as a list (as `decls`).
 * Declarations may be variables or functions.
 * Functions have different behaviour to variables, and have an argument list
 * which needs to be populated via the `ast_alist` interface.
 * The interface consists of simple constructors.
 *
 */

#ifndef __AST_DECLS_H
#define __AST_DECLS_H
#include <stddef.h>
#include "vtype_defs.h"
#include "symbol_defs.h"

struct mem_arena;
void ast_decls_setup(struct mem_arena *_arena);
void ast_decls_teardown();

struct ast_expr;
struct ast_stmts;

/* TODO think about moving this into ast_decl */
struct ast_var{
    char *id;
    type_id type;
    unsigned sym_id; /* filled by sem_analyse */ 
};

struct ast_alist{
    struct ast_var *list;
    size_t size;
    size_t capacity;
};

struct ast_decl{
    char *id;
    type_id type;
    unsigned sym_id; /* filled by sem_analyse */
    union{
        struct ast_expr *val;
        struct {
            struct ast_alist *args;
            struct ast_stmts *code;
        } fn;
    };
};

struct ast_decls{
    struct ast_decl *decl_list;
    size_t index;
    size_t size;
    size_t capacity;
};

struct ast_alist *ast_alist_init();
void ast_alist_push(struct ast_alist *al, char *id, type_id type);
struct ast_var *ast_alist_get(struct ast_alist *al, size_t arg);

/* should be called ast_decl_init() */
struct ast_decl *reserve_decl();

struct ast_decl *create_decl_nonfn(char *id, type_id type, struct ast_expr *val);
void set_decl_nonfn(struct ast_decl *decl, char *id, type_id type, struct ast_expr *val);

struct ast_decl *create_decl_fn(char *id, type_id type,
                struct ast_alist *args, struct ast_stmts *code);
void set_decl_fn(struct ast_decl *decl, char *id, type_id type, 
                struct ast_alist *args, struct ast_stmts *code);

bool ast_decl_is_defined(struct ast_decl *decl);
void ast_decl_set_defined(struct ast_decl *decl);

struct ast_decls *ast_decls_init();
void ast_decls_destroy(struct ast_decls *decls);

void ast_decls_next(struct ast_decls *decls);
void ast_decls_reset(struct ast_decls *decls);
struct ast_decl *ast_decls_emplace(struct ast_decls *decls);
void ast_decls_push_nonfn(struct ast_decls *decls, char *id, type_id type, struct ast_expr *val);
void ast_decls_push_fn(struct ast_decls *decls, char *id, type_id type, 
                struct ast_alist *args, struct ast_stmts *code);
struct ast_decl *ast_decls_get(struct ast_decls *decls);
struct ast_decl *ast_decls_get_ind(struct ast_decls *decls, size_t ind);

#endif
