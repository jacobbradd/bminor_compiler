/*
 * ast_stmts.h
 * 
 * Contains AST statements including code blocks (as `stmts`).
 * Statements can be many things, including local declarations or expressions.
 * The interface consists of simple constructors.
 * TODO make `stmts` not a dynamic array; you just copy a list created elsewhere.
 * That said, I'll keep the linked list interface for now.
 */
 
#ifndef __AST_STMTS_H
#define __AST_STMTS_H
#include <stddef.h>

struct mem_arena;
void ast_stmts_setup(struct mem_arena *_arena);
void ast_stmts_teardown();


struct ast_decl;
struct ast_expr;

typedef enum {
    STMT_DECL,
    STMT_EXPR,
    STMT_IFELSE,
    STMT_FOR,
    STMT_BLOCK,
    STMT_RETURN,
    STMT_PRINT
} stmt_kind_t;

struct ast_stmt{
    stmt_kind_t kind;
    union{
        struct ast_decl *decl;
        struct ast_expr *expr;
        struct {
            struct ast_expr *condn;
            struct ast_stmt *true_code;
            struct ast_stmt *else_code;
        } ifelst;
        struct {
            struct ast_expr *init_expr;
            struct ast_expr *condn;
            struct ast_expr *next_expr; 
            struct ast_stmt *code;
        } forst;
        struct ast_stmts *code_block;
        struct ast_expr *ret_expr;  
        struct ast_expr *print_expr;    
    };
};

struct ast_stmts{
    struct ast_stmt **stmt_list;
    size_t index;
    size_t size;
    size_t capacity;
};



struct ast_stmt *create_stmt_decl(struct ast_decl *decl);
struct ast_stmt *create_stmt_for(
    struct ast_expr *init_expr,
    struct ast_expr *main_expr,
    struct ast_expr *next_expr,
    struct ast_stmt *main_code
);
struct ast_stmt *create_stmt_ifelse(
    struct ast_expr *main_expr,
    struct ast_stmt *main_code,
    struct ast_stmt *else_code
);
struct ast_stmt *create_stmt_decl(struct ast_decl *decl);
struct ast_stmt *create_stmt_expr(struct ast_expr *main_expr);
struct ast_stmt *create_stmt_blck(struct ast_stmts *main_code);
struct ast_stmt *create_stmt_return(struct ast_expr *main_expr);
struct ast_stmt *create_stmt_print(struct ast_expr *main_expr);

struct ast_stmts *ast_stmts_init();
void ast_stmts_destroy(struct ast_stmts *stmts);

bool ast_stmts_is_empty(struct ast_stmts *stmts);
void ast_stmts_next(struct ast_stmts *stmts);
void ast_stmts_reset(struct ast_stmts *stmts);
void ast_stmts_push(struct ast_stmts *stmts, struct ast_stmt *stmt);
struct ast_stmt *ast_stmts_get(struct ast_stmts *stmts);
struct ast_stmt *ast_stmts_get_ind(struct ast_stmts *stmts, size_t ind);
#endif