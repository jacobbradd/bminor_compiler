/*
 * The DAG is just like the AST for expressions, except there are some extra dag node kinds.
 * Also I'll label them closer to assembly instructions?'
 * Okay actually, this whole thing will be completely reworked entirely!
 */

#ifndef __DAG_SIMPLE_H
#define __DAG_SIMPLE_H

struct ast_decl;
struct ast_expr;

typedef enum { /* ordered by high-to-low operator precedence */
    DAG_DEREF,
    DAG_FN_CALL,
    DAG_INCREMENT,
    DAG_DECREMENT,
    DAG_NOT,
    DAG_BITNOT,
    DAG_NEGATION,
    DAG_MULT,
    DAG_MOD,
    DAG_DIV,
    DAG_PLUS,
    DAG_MINUS,
    DAG_LESS,
    DAG_GREATER,
    DAG_LEQ,
    DAG_GEQ,
    DAG_EQUALITY,
    DAG_INEQUALITY,
    DAG_BITAND,
    DAG_BITXOR,
    DAG_BITOR,
    DAG_AND,
    DAG_OR,
    DAG_ASSIGN,
    DAG_FN_ARG,
    DAG_NAME,
    DAG_LIT_BOOL,
    DAG_LIT_INT,
    DAG_LIT_CHAR,
    DAG_LIT_STRING,
    DAG_ARR_MEMBER
} dag_kind_t;

struct dag_node{
    dag_kind_t kind;
    struct dag_node *left;
    struct dag_node *right;
    struct dag_node *next;
    struct ast_vtype *type;
    int ershov;
    union{
        char *name;
        int lit_int;
        char *lit_string;
    };
};

typedef enum {
    CF_DECL,
    CF_NOP,
    CF_RET,
    CF_DAG, 
    /* start bad design */
    CF_ENDIF, 
    CF_ENDELSE,
    CF_ENDFOR, 
    CF_GOTO, 
    /* end bad design */
    CF_SCOPE_ENTER,
    CF_SCOPE_EXIT,
    CF_PRINT
} cf_kind_t;


/*
 * TODO rework this entirely. It's just not good.
 */
struct control_flow_node{
    cf_kind_t kind;
    struct ast_decl* decl;
    struct dag_node *dag;
    struct control_flow_node *code; 
    struct control_flow_node *next;
    struct control_flow_node *false_next;
    unsigned fn_ershov; 
    unsigned fn_decls;
    unsigned fn_call_args;
};


struct control_flow_node *cf_create_decl(struct ast_decl* decl);
struct control_flow_node *cf_create_nop();
struct control_flow_node *cf_create_endfor();
struct control_flow_node *cf_create_endif();
struct control_flow_node *cf_create_dag(struct ast_expr* expr);
struct control_flow_node *cf_create_ret(struct ast_expr* expr);
struct control_flow_node *cf_create_goto();
struct control_flow_node *cf_create_scope_enter();
struct control_flow_node *cf_create_scope_exit();
struct control_flow_node *cf_create_print(struct ast_expr* expr);
struct control_flow_node *cf_create_endelse();

struct dag_node *dagify_expr(struct ast_expr *expr);
struct control_flow_node * cf_gen(struct ast_decls *program);

void print_dag(struct dag_node *d);
#endif
