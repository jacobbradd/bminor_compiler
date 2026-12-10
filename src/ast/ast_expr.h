/*
 * ast_expr.h
 * Contains the main expression AST.
 * Used to be binary tree, now array and function calls are no longer binary.
 * Generally everything is structured better.
 */
 
#ifndef __AST_EXPR_H
#define __AST_EXPR_H
 
#include <stdint.h>
#include <stddef.h>


struct mem_arena;
void ast_expr_setup(struct mem_arena *_arena);
void ast_expr_teardown();

/* TODO make it so postfix and prefix inc/dec are different */
typedef enum {
    /* variable */
    UNOP_INC,
    UNOP_DEC,
    /* bool */
    UNOP_NOT,
    /* bitwise */
    UNOP_BITNOT,
    /* arith */
    UNOP_NEG,
} unop_kind_t;

typedef enum {
    /* arith */
    BINOP_MULT,
    BINOP_MOD,
    BINOP_DIV,
    BINOP_PLUS,
    BINOP_MINUS,
    /* comparison */
    BINOP_LESS,
    BINOP_GRTR,
    BINOP_LEQ,
    BINOP_GEQ,
    BINOP_EQ,
    BINOP_NEQ,
    /* bitwise */
    BINOP_BITAND,
    BINOP_BITXOR,
    BINOP_BITOR,
    /* logical */
    BINOP_AND,
    BINOP_OR,
} binop_kind_t;

typedef enum {
    EXPR_UNOP,
    EXPR_BINOP,
    EXPR_ASSIGN,
    EXPR_NAME,
    EXPR_FN_CALL,
    EXPR_ARR_ACC,
    EXPR_LIT_BOOL,
    EXPR_LIT_INT,
    EXPR_LIT_CHAR,
    EXPR_LIT_STR,
    EXPR_LIT_ARR
} expr_kind_t;

struct ast_expr {
    expr_kind_t kind;
    union{
        struct {
           binop_kind_t op;
           struct ast_expr *left;
           struct ast_expr *right;
        } binop;
        struct {
            unop_kind_t op;
            struct ast_expr *arg;
        } unop;
        struct {
            struct ast_expr *lvalue;
            struct ast_expr *rvalue;
        } assign;
        struct {
            char *name;
            sym_id symbol_id; /* filled by sem_analyse */
        } varname;
        struct {
            struct ast_expr *name;
            struct ast_expr **args;
            size_t nargs;
        } fn_call;
        struct {
            struct ast_expr *arr;
            struct ast_expr *index;
        } arr_acc;
        uint8_t lit_bool;
        int lit_int;
        char lit_char;
        char *lit_string;
        struct {
            struct ast_expr **membs;
            size_t size;
        } lit_arr;
    };
    type_id type; /* filled by sem_analyse */
};


/* interface */

struct ast_expr *create_expr_binop(
    binop_kind_t op, 
    struct ast_expr *left, 
    struct ast_expr *right);
    
struct ast_expr *create_expr_unop(unop_kind_t op, struct ast_expr *arg);

struct ast_expr *create_expr_assign(struct ast_expr *lvalue, struct ast_expr *rvalue);

struct ast_expr *create_expr_name(char *name);

struct ast_expr *create_expr_lit_int(int lit);

struct ast_expr *create_expr_lit_char(char lit);

struct ast_expr *create_expr_lit_true();
struct ast_expr *create_expr_lit_false();

struct ast_expr *create_expr_lit_string(char *string);

struct ast_expr *create_expr_arr_access(struct ast_expr *index, struct ast_expr *arr);

/* TODO due to laziness with generics I have void** instead of struct ast_expr** */
struct ast_expr *create_expr_fn_call(struct ast_expr *name, size_t nargs, void **args);

struct ast_expr *create_expr_lit_arr(size_t size, void **membs);

#endif