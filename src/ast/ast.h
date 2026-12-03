/*
 * ast.h
 *
 * An AST structure for B-minor as outlined in Introduction to Compilers and Language Design by Douglas Thain.
 *
 * Defines structs for the program AST.
 * Basic hierarchy: program -> declaration -> statement -> expression
 *
 * A program is a linked list of declarations.
 * A declaration is a variable or function declaration. The function "value" is a statement - the code block.
 * A statement can consist of many things: declarations, expressions, other statements, if/else code blocks, for blocks, etc.
 * 
 * An expression can be a function call, a return, arithmetic/logical expressions, literals or variables, assignments, etc.
 * An expression is just an expression (binary) AST, which at its core holds a literal value.
 *
 * Notes: 
 *  `for` consists of 3 expressions and a code block
 *  `if/else` consists of 1 expression with up to 2 code blocks
 * So, a "statement" can consist of a declaration, up to 3 expressions, and up to 2 statements.
 *
 * A type consists of the type itself (as an enum), and a potential subttype for arrays, and a parameter list for functions.
 * Function calling: will express as a tree of arguments (like a linked list but worse).
 */

#ifndef __AST_H
#define __AST_H

#include "ast_decls.h"
#include "ast_stmts.h"
#include <stddef.h>
/* enums */
typedef enum {
    VTYPE_BOOL,
    VTYPE_INT,
    VTYPE_CHAR,
    VTYPE_STRING,
    VTYPE_ARRAY,
    VTYPE_FN,
    VTYPE_VOID
} vtype_kind_t;


typedef enum { /*ordered by high-to-low operator precedence*/
    EXPR_ARR_ACCESS,
    EXPR_FN_CALL,
    EXPR_INCREMENT,
    EXPR_DECREMENT,
    EXPR_NOT,
    EXPR_BITNOT,
    EXPR_NEGATION,
    EXPR_MULT,
    EXPR_MOD,
    EXPR_DIV,
    EXPR_PLUS,
    EXPR_MINUS,
    EXPR_LESS,
    EXPR_GREATER,
    EXPR_LEQ,
    EXPR_GEQ,
    EXPR_EQUALITY,
    EXPR_INEQUALITY,
    EXPR_BITAND,
    EXPR_BITXOR,
    EXPR_BITOR,
    EXPR_AND,
    EXPR_OR,
    EXPR_ASSIGN,
    EXPR_FN_ARG,
    EXPR_NAME,
    EXPR_LIT_BOOL,
    EXPR_LIT_INT,
    EXPR_LIT_CHAR,
    EXPR_LIT_STRING,
    EXPR_ARR_MEMBER,
} expr_kind_t;

/* structs */
struct ast_decl;
struct ast_decls;
struct ast_stmt;
struct ast_stmts;

struct ast_vtype{
    vtype_kind_t kind;
    size_t arr_sz;
    size_t arr_stride;
    struct ast_vtype *subtype;
    struct ast_param_list *args;
};

struct ast_param_list{
    char *name;
    struct ast_vtype *type;
    struct ast_param_list *next;
};


struct ast_expr{
    expr_kind_t kind;
    struct ast_expr *left;
    struct ast_expr *right;
    struct ast_vtype *type; /* typed AST filled later */
    union{
        char * name;
        int lit_int;
        char * lit_string;
    };
};


/* interface */
struct mem_arena;
void ast_setup(struct mem_arena* _arena);
void ast_teardown();

/* ast_vtype */
struct ast_vtype *create_ast_vtype_normal(vtype_kind_t kind);
struct ast_vtype *create_ast_vtype_array(size_t arr_sz, struct ast_vtype *subtype);
struct ast_vtype *create_ast_vtype_fn(struct ast_vtype *ret_vtype, struct ast_param_list *args);
struct ast_vtype * ast_vtype_copy(struct ast_vtype *type);
bool vtype_match(struct ast_vtype *type1, struct ast_vtype *type2);

/* ast_param_list */
struct ast_param_list *create_param_arg(
    char *name,
    struct ast_vtype *type
);

/* ast_expr */
struct ast_expr *create_expr_op(
    expr_kind_t kind, 
    struct ast_expr *left, 
    struct ast_expr *right);
struct ast_expr *create_expr_name(char *name);
struct ast_expr *create_expr_lit_int(int lit);
struct ast_expr *create_expr_lit_char(char lit);
struct ast_expr *create_expr_lit_true();
struct ast_expr *create_expr_lit_false();
struct ast_expr *create_expr_lit_string(char *string);
struct ast_expr *create_expr_arr_access(struct ast_expr * acc_ind, struct ast_expr *arr);
struct ast_expr *create_expr_fn_call(struct ast_expr *name, struct ast_expr *args);
struct ast_expr *create_expr_fn_arg(struct ast_expr *arg_val, struct ast_expr *next_args);
struct ast_expr *create_expr_arr_member(struct ast_expr *member);

#endif

