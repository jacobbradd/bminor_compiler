#ifndef __AST_DECLS_H
#define __AST_DECLS_H
#include <stddef.h>

struct ast_vtype;
struct ast_expr;
struct ast_stmts;

struct ast_decl{
    char *id;
    struct ast_vtype *type;
    union{
        struct ast_expr *val;
        struct ast_stmts *code;
    };
};

struct ast_decls{
    struct ast_decl *decl_list;
    size_t index;
    size_t size;
    size_t capacity;
};


struct ast_decl *create_decl_nonfn(char *id, struct ast_vtype *type, struct ast_expr *val);
struct ast_decl *create_decl_fn(char *id, struct ast_vtype *type, struct ast_stmts *code);



struct ast_decls *ast_decls_init();
void ast_decls_destroy(struct ast_decls *decls);

void ast_decls_next(struct ast_decls *decls);
void ast_decls_reset(struct ast_decls *decls);
void ast_decls_push_nonfn(struct ast_decls *decls, char *id, struct ast_vtype *type, struct ast_expr *val);
void ast_decls_push_fn(struct ast_decls *decls, char *id, struct ast_vtype *type, struct ast_stmts *code);
struct ast_decl *ast_decls_get(struct ast_decls *decls);
struct ast_decl *ast_decls_get_ind(struct ast_decls *decls, size_t ind);

#endif
