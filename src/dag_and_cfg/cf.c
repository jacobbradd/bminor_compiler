#include "ast.h"
#include "dag_simple.h"
#include <stdio.h>
#include <stdlib.h>
struct control_flow_node *cf_gen_block(struct ast_stmt *stmt);
struct control_flow_node *cf_gen_stmt(struct ast_stmt *stmt);
struct control_flow_node *cf_gen_decl(struct ast_decl *decl);

struct control_flow_node *_cf_get_tail(struct control_flow_node *root){
    if(root == 0) return 0;
    //to deal with loops, always exit via false
    while(root->next) {
        if(root->false_next) {
            root = root->false_next;
        } else {
            root = root->next;
        }
    }
    return root;

}


struct control_flow_node *cf_gen_block(struct ast_stmt *stmt){
    if(stmt->kind == STMT_EMPTY_BLOCK) return cf_create_nop();
    auto res = cf_create_scope_enter();
    auto goer = res;
    while(stmt){
        goer->next = cf_gen_stmt(stmt);
        if(goer->next) {
            if(goer->next->fn_ershov > res->fn_ershov){
                res->fn_ershov = goer->next->fn_ershov;
            }
            if(goer->next->fn_call_args > res->fn_call_args){
                res->fn_call_args = goer->next->fn_call_args;
            }
            res->fn_decls += goer->next->fn_decls;
            goer = _cf_get_tail(goer->next);
        }
        stmt = stmt->next_stmt;
    }
    goer->next = cf_create_scope_exit();
    return res;
}

struct control_flow_node *cf_gen_fn_block(struct ast_stmt *stmt){
    if(stmt->kind == STMT_EMPTY_BLOCK) return cf_create_nop();
    //initial scope is handled outside of function declaration
    //so that arguments also enter scope

    auto res = cf_gen_stmt(stmt);
    stmt = stmt->next_stmt;
    //auto res = cf_create_scope_enter();
    auto goer = res;
    while(stmt){
        goer->next = cf_gen_stmt(stmt);
        if(goer->next) {
            if(goer->next->fn_ershov > res->fn_ershov){
                res->fn_ershov = goer->next->fn_ershov;
            }
            if(goer->next->fn_call_args > res->fn_call_args){
                res->fn_call_args = goer->next->fn_call_args;
            }
            res->fn_decls += goer->next->fn_decls;
            goer = _cf_get_tail(goer->next);
        }
        stmt = stmt->next_stmt;
    }
    //goer->next = cf_create_scope_exit();
    return res;
}


struct control_flow_node *cf_gen_stmt(struct ast_stmt *stmt){
    if(stmt == 0) {
        fprintf(stderr, "ERROR: 0 Statement found during CF generation.\n");
        exit(1);
    }
    switch(stmt->kind){
        case STMT_DECL:
            return cf_gen_decl(stmt->decl);
        case STMT_EXPR:
            return cf_create_dag(stmt->main_expr);
        case STMT_BLOCK:
            return cf_gen_block(stmt->main_code);
        case STMT_RETURN:
            return cf_create_ret(stmt->main_expr);
        case STMT_IFELSE:{
            auto res = cf_create_dag(stmt->main_expr);
            res->next = cf_gen_stmt(stmt->main_code);
            if(res->next->fn_ershov > res->fn_ershov){
                res->fn_ershov = res->next->fn_ershov;
            }
            if(res->next->fn_call_args > res->fn_call_args){
                res->fn_call_args = res->next->fn_call_args;
            }
            auto main_after = _cf_get_tail(res->next);
            main_after->next = cf_create_endif();
            if(stmt->else_code){
                res->false_next = cf_gen_stmt(stmt->else_code);
                if(res->false_next->fn_ershov > res->fn_ershov){
                    res->fn_ershov = res->false_next->fn_ershov;
                }
                if(res->false_next->fn_call_args > res->fn_call_args){
                    res->fn_call_args = res->false_next->fn_call_args;
                }
                auto false_after = _cf_get_tail(res->false_next);
                false_after->next = cf_create_endelse();
                false_after->next->next = main_after->next;
            }else{
                res->false_next = cf_create_endelse();
                res->false_next->next = main_after->next;
            }
            return res;
        }
        case STMT_FOR:{
            //I allowed empty expressions in for loops, so I have to account for this

            //Apparently expressions in a for loop are scoped
            struct control_flow_node *res = cf_create_scope_enter();
            struct control_flow_node * goer = 0;
            struct control_flow_node * for_conditional = 0;
            if(stmt->main_expr){
                for_conditional = cf_create_dag(stmt->main_expr);
                if(for_conditional->fn_ershov > res->fn_ershov){
                    res->fn_ershov = for_conditional->fn_ershov;
                }
                if(for_conditional->fn_call_args > res->fn_call_args){
                    res->fn_call_args = for_conditional->fn_call_args;
                }
            }else{
                //Empty expression means infinite loop.
                auto t = create_expr_lit_true();
                for_conditional = cf_create_dag(t);
                free(t);
            }
            if(stmt->init_expr){
                res->next = cf_create_dag(stmt->init_expr);
                if(res->next->fn_ershov > res->fn_ershov){
                    res->fn_ershov = res->next->fn_ershov;
                }
                if(res->next->fn_call_args > res->fn_call_args){
                    res->fn_call_args = res->next->fn_call_args;
                }
                res->next->next = for_conditional;
            }else{
                res->next = for_conditional;
            }
            for_conditional->false_next = cf_create_endfor();
            for_conditional->false_next->next = cf_create_scope_exit();
            //HACK fix this garbage
            for_conditional->next = cf_gen_stmt(stmt->main_code);
            if(for_conditional->next->fn_ershov > res->fn_ershov){
                res->fn_ershov = for_conditional->next->fn_ershov;
            }
            if(for_conditional->next->fn_call_args > res->fn_call_args){
                res->fn_call_args = for_conditional->next->fn_call_args;
            }
            goer = _cf_get_tail(for_conditional->next);
            if(stmt->next_expr){
                goer->next = cf_create_dag(stmt->next_expr);
                if(goer->next->fn_ershov > res->fn_ershov){
                    res->fn_ershov = goer->next->fn_ershov;
                }
                if(goer->next->fn_call_args > res->fn_call_args){
                    res->fn_call_args = goer->next->fn_call_args;
                }
                goer = goer->next;
            }
            goer->next = cf_create_goto();
            goer->next->next = for_conditional;
            return res;
        }
        case STMT_EMPTY_BLOCK:
            return cf_create_nop();
        case STMT_PRINT:
            return cf_create_print(stmt->main_expr);
        default:
            return 0;
    }

}

struct control_flow_node *cf_gen_decl(struct ast_decl *decl){
    if(decl->type->kind == VTYPE_FN && decl->code){
        struct control_flow_node *res = cf_create_decl(decl);
        res->code = cf_gen_fn_block(decl->code);
        res->fn_ershov = res->code->fn_ershov;
        res->fn_call_args = res->code->fn_call_args;
        res->fn_decls = res->code->fn_decls;
        return res;
    }else if(decl->type->kind != VTYPE_FN){
        return cf_create_decl(decl);
    }else{
        return 0;
    }
}

struct control_flow_node * cf_gen(struct ast_decls *program){
    ast_decls_reset(program);
    struct ast_decl *decl;
    while(decl = ast_decls_get(program)){
        struct control_flow_node *res = cf_gen_decl(decl);
        ast_decls_next(program);
    }

    return res;
}

struct control_flow_node *cf_create_decl(struct ast_decl* decl){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_DECL;
    res->decl = decl;
    if(decl->val) {
        res->dag = dagify_expr(decl->val);
        res->fn_ershov = res->dag->ershov;
        if(decl->type->kind != VTYPE_ARRAY){
            res->fn_decls = 1;
        }else{
            res->fn_decls = decl->type->arr_sz * decl->type->arr_stride;
        }
    }
    return res;
}
struct control_flow_node *cf_create_nop(){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_NOP;
    return res;
}
struct control_flow_node *cf_create_endfor(){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_ENDFOR;
    return res;
}
struct control_flow_node *cf_create_endif(){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_ENDIF;
    return res;
}
struct control_flow_node *cf_create_dag(struct ast_expr* expr){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_DAG;
    res->dag = dagify_expr(expr);
    res->fn_call_args = 0;
    //TODO this isn't nearly enough
    if(res->dag->kind == DAG_FN_CALL){
        auto goer = res->dag->right;
        while(goer){
            res->fn_call_args++;
            goer = goer->right;
        }
    }
    res->fn_ershov = res->dag->ershov;
    return res;

}
struct control_flow_node *cf_create_ret(struct ast_expr* expr){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_RET;
    res->dag = dagify_expr(expr);
    res->fn_ershov = res->dag->ershov;
    if(res->dag->kind == DAG_FN_CALL){
        auto goer = res->dag->right;
        while(goer){
            res->fn_call_args++;
            goer = goer->right;
        }
    }
    return res;

}
struct control_flow_node *cf_create_goto(){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_GOTO;
    return res;
}
struct control_flow_node *cf_create_scope_enter(){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_SCOPE_ENTER;
    return res;

}
struct control_flow_node *cf_create_scope_exit(){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_SCOPE_EXIT;
    return res;
}
struct control_flow_node *cf_create_print(struct ast_expr* expr){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_PRINT;
    res->dag = dagify_expr(expr);
    res->fn_ershov = res->dag->ershov;
    if(res->dag->kind == DAG_FN_CALL){
        auto goer = res->dag->right;
        while(goer){
            res->fn_call_args++;
            goer = goer->right;
        }
    }
    return res;
}

struct control_flow_node *cf_create_endelse(){
    struct control_flow_node *res = calloc(1, sizeof(*res));
    res->kind = CF_ENDELSE;
    return res;
}




