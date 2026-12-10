#include "ast.h"
#include "debug_utilities.h"
#include "vtype.h"

#include <assert.h>
#include <stdio.h>
#include <stddef.h>

void print_ast_decls(struct ast_decls *decls, FILE* f){
    assert(decls != NULL && f != NULL);
    ast_decls_reset(decls);
    for(struct ast_decl *decl; (decl = ast_decls_get(decls)); ast_decls_next(decls)){
        print_ast_decl(decl, f);
        fprintf(f, ",\n");
    }
}

void print_ast_decl(struct ast_decl *decl, FILE* f){
    assert(decl != NULL && f != NULL);
    fprintf(f, "decl(\n");
    
    fprintf(f, "name:");
    if(decl->id != NULL){
        fprintf(f, "%s", decl->id);
    }else{
        fprintf(f, "(null) (test only)");
    }
    fprintf(f, "\n");
    fprintf(f, "type:");
    print_ast_type(decl->type, f);
    fprintf(f, "\n");
    if(vtype_is_fn(decl->type)){
        fprintf(f, "val: fn(\n");
        if(decl->fn.args != NULL){
            fprintf(f, "args:[");
            print_ast_alist(decl->fn.args, f);
            fprintf(f, "]\n");
        }else{
            fprintf(f, "no args (test only),\n");
        }
        if(decl->fn.code != NULL){
            fprintf(f,"fcode:[\n");
            print_ast_stmts(decl->fn.code, f);
            fprintf(f, "] endfcode\n");
        }else{
            fprintf(f, "no code,\n");
        }
        fprintf(f, ") endfn \n");
    }else{   
        if(decl->val != NULL){
            fprintf(f, "val:");
            print_ast_expr(decl->val, f);
            fprintf(f, "\n");
        }else{
            fprintf(f, "no val,\n");
        }
    }
    fprintf(f, ") enddecl ");
}

void print_ast_stmts(struct ast_stmts *stmts, FILE* f){
    assert(stmts != NULL && f != NULL);
    ast_stmts_reset(stmts);
    for(struct ast_stmt *stmt; (stmt = ast_stmts_get(stmts)); ast_stmts_next(stmts)){
        print_ast_stmt(stmt, f);
        fprintf(f, ",\n");
    }
}


void print_ast_stmt(struct ast_stmt *stmt, FILE* f){
    assert(stmt != NULL && f != NULL);
    fprintf(f, "stmt:(\n");
    switch(stmt->kind){
        case STMT_DECL:
            print_ast_decl(stmt->decl, f);
            break;
        case STMT_EXPR:
            print_ast_expr(stmt->expr, f);
            break;
        case STMT_IFELSE:
            fprintf(f,"ifel(\n");
            fprintf(f, "condn:");
            if(stmt->ifelst.condn){
                print_ast_expr(stmt->ifelst.condn, f);
            }else{
                fprintf(f, "(null) (test only)\n");
            }
            fprintf(f, "\n");
            if(stmt->ifelst.true_code != NULL){
                fprintf(f, "true:");
                print_ast_stmt(stmt->ifelst.true_code, f);
                fprintf(f, "\n");
            }else{
                fprintf(f, "no true code (test only)\n");
            }
            if(stmt->ifelst.else_code != NULL){
                fprintf(f, "else:");
                print_ast_stmt(stmt->ifelst.else_code, f);
                fprintf(f, "\n");
            }else{
                fprintf(f, "no else code\n");
            }
            fprintf(f, ") endifel\n");
            break;
        case STMT_FOR:
            fprintf(f,"for(\n");
            fprintf(f, "init:");
            if(stmt->forst.init_expr){
                print_ast_expr(stmt->forst.init_expr, f);
            }else{
                fprintf(f, "(null)");
            }
            fprintf(f, "\n");
            fprintf(f, "condn:");
            if(stmt->forst.condn){
                print_ast_expr(stmt->forst.condn, f);
            }else{
                fprintf(f, "(null)");
            }
            fprintf(f, "\n");
            fprintf(f, "next:");
            if(stmt->forst.next_expr){
                print_ast_expr(stmt->forst.next_expr, f);
            }else{
                fprintf(f, "(null)");
            }
            fprintf(f, "\n");
            
            if(stmt->forst.code != NULL){
                fprintf(f, "code:");
                print_ast_stmt(stmt->forst.code, f);
                fprintf(f, "\n");
            }else{
                fprintf(f, "no for code (test only)\n");
            }
            fprintf(f, ")endfor\n");
            break;
        case STMT_BLOCK:
            fprintf(f, "block:[");
            print_ast_stmts(stmt->code_block, f);
            fprintf(f, "] endblock\n");
            break;
        case STMT_RETURN:
            if(stmt->ret_expr){
                fprintf(f, "return:");
                print_ast_expr(stmt->ret_expr, f);
                fprintf(f, "\n");
            }else{
                fprintf(f, "return:(void)\n");
            }
            break;
        case STMT_PRINT:
            if(stmt->print_expr){
                fprintf(f, "print:");
                print_ast_expr(stmt->print_expr, f);
                fprintf(f, "\n");
            }else{
                fprintf(f, "print:(void) (test only)\n");
            }
            break;
        
    }
    fprintf(f, ") endstmt ");
}

void print_ast_alist(struct ast_alist *al, FILE *f){
    assert(al != NULL);
    for(size_t arg = 0; arg < al->size; arg++){
        struct ast_var *cur_arg = ast_alist_get(al, arg);
        assert(cur_arg->id != NULL);
        fprintf(f, "%s:", cur_arg->id);
        print_ast_type(cur_arg->type, f);
        fprintf(f, ",");
    }
}

char vtype_lookup[][12] = {"error", "invalid", "void", "bool", "int", "char", "string", "array", "function", "emp_arr"};


void print_ast_type(type_id type, FILE *f){
    if(type == VTYPE_INVALID){
        fprintf(f, "(invalid)");
        fflush(f);
        return;
    }
    if(type == VTYPE_ERROR){
        fprintf(f, "(error)");
        fflush(f);
        return;
    }
    
    struct vtype *t = get_type(type);
    fprintf(f, "%s ", vtype_lookup[t->prim]);
    if(t->prim == VTYPE_ARR){
        fprintf(f,"[%u] ", t->ar.size);
        print_ast_type(t->ar.subtype, f);
    }else if(t->prim == VTYPE_FN){
        print_ast_type(t->fn.ret, f);
        if(t->fn.args != NULL){
            fprintf(f, "[");
            for(size_t arg = 0; arg < t->fn.args->size; arg++){
                print_ast_type(arg_list_get(t->fn.args, arg), f); 
                fprintf(f, ",");
            }
            fprintf(f, "]");
        }else{
            fprintf(f, "[null args (test only)]");
        }
    }
}