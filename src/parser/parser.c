/*
 *
 * parser.c
 * This is a recursive descent parser from
 *      decl -> stmt -> expr.
 * Expressions are dealt with in expr_parser.c (Pratt parsing)
 * Declarations have an associated type; this is like a recursive parsing subsystem.
 * Example: id: array [5] array [2] int
 *
 * TODO define an auto keyword: it expects an assignment immediately
 *      the best part is the semantic analyser can fill it in later 
 *
 * New: trailing commas are allowed.
 */


#include "token_stream.h"
#include "parser.h"
#include "parser_internal.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

struct ast_decls *parse_program(FILE *fp){
    token_stream_init(fp);
    struct ast_decls *decls = ast_decls_init();
    while(!token_stream_is_end()){
        parse_decl(decls);
    }
    return decls;
}

struct ast_stmts *parse_code_block(){
    /* { [stmts] } */
    consume_token(TOKEN_LBRACE);
    struct ast_stmts *code = ast_stmts_init();
    while(peek_token() != TOKEN_RBRACE){
        struct ast_stmt *stmt = parse_statement();
        ast_stmts_push(code, stmt);
    }
    return code;
}


/* === parse declarations === */
void parse_fn_init_decl(struct ast_decls *decls, char* var_id, struct ast_vtype *type){
    struct ast_stmts* code = parse_code_block();
    if(ast_stmts_is_empty(code)){
        if(type->subtype->kind != VTYPE_VOID){
            parser_fail_print("Error: Empty code for non-void type.\n");
        }
    }
    consume_token(TOKEN_RBRACE);
    ast_decls_push_fn(decls, var_id, type, code);
}

void parse_arr_init_decl(struct ast_decls *decls, struct ast_vtype *type){
    /* { [expr,]* } */
    consume_token(TOKEN_LBRACE);
    struct ast_expr *arr_list = NULL;
    struct ast_expr **tail = &arr_list;
    while(peek_token() != TOKEN_RBRACE){
        *tail = create_expr_arr_member(parse_expression(0));
        tail = &(*tail)->right;
        if(peek_token() != TOKEN_COMMA){
            break;
        }
        advance_token(); /* COMMA - note trailing commas are allowed*/
    }
    consume_token(TOKEN_RBRACE);
    ast_decls_push_nonfn(decls, var_id, type, arr_list);
}
void parse_decl(struct ast_decls *decls){
    /* empty declarations are allowed */
    while(peek_token() == TOKEN_SEMICOLON){
        advance_token();
    }
    /* id: type [= value]; */
    struct ast_decl *res;
    
    char* var_id = get_token_text();
    consume_token(TOKEN_ID);
    consume_token(TOKEN_COLON);
    struct ast_vtype *type = parse_type();
    
    if(type->kind == VTYPE_STRING && peek_token() != TOKEN_EQUALS){
        parser_fail_print("Error: all strings must be initialized.\n");
    }
    
    if(peek_token() == TOKEN_EQUALS){
        advance_token(); /* EQUALS */
        if(type->kind == VTYPE_FN){
            parse_fn_init_decl(decls, var_id, type);
        } else if(type->kind == VTYPE_ARRAY) {
            parse_arr_init_decl(decls, var_id, type);
            consume_token(TOKEN_SEMICOLON);
        } else {
            struct ast_expr *expr = parse_expression(0);
            ast_decls_push_nonfn(var_id, type,  expr);
            consume_token(TOKEN_SEMICOLON);
        }
    } else if(type->kind == VTYPE_FN && peek_token() == TOKEN_LBRACE){
        /* function initialise without equals */
        parse_fn_init_decl(decls, var_id, type);
    }else{
        if(type->kind == VTYPE_FN){
            ast_decls_push_fn(decls, var_id, type, NULL);
        }else{
            ast_decls_push_nonfn(decls, var_id, type, NULL);
        }
        consume_token(TOKEN_SEMICOLON);
    }
}


/* === parse statements === */

struct ast_stmt *parse_stmt_if(){ 
    /* if ( expr ) stmt [else stmt] */ 
    advance_token(); /* if */
    consume_token(TOKEN_LPAREN);
    struct ast_expr *cond = parse_expression(0);
    consume_token(TOKEN_RPAREN);
    struct ast_stmt *main_code = parse_statement();
    if(peek_token() == TOKEN_KW_ELSE) {
        advance_token(); /* else */
        struct ast_stmt *else_code = parse_statement();
        return create_stmt_ifelse(cond, main_code, else_code);
    }
    return create_stmt_ifelse(cond, main_code, NULL);
}

struct ast_stmt *parse_stmt_for(){
    /* for ( [expr] ; [expr] ; [expr] ) stmt */
    advance_token(); /* FOR */
    consume_token(TOKEN_LPAREN);

    struct ast_expr *init = 0;
    if(peek_token() != TOKEN_SEMICOLON){
        /*Note: C allows declarations here ("clause-1"), but B minor does not.*/
        init = parse_expression(0);
    }
    consume_token(TOKEN_SEMICOLON);
    struct ast_expr *main_cond = 0;
    if(peek_token() != TOKEN_SEMICOLON){
        main_cond = parse_expression(0);
    }
    consume_token(TOKEN_SEMICOLON);
    struct ast_expr *next_expr = 0;
    if(peek_token() != TOKEN_RPAREN){
        next_expr = parse_expression(0);
    }
    consume_token(TOKEN_RPAREN);
    struct ast_stmt *main_code = parse_statement();
    return create_stmt_for(init, main_cond, next_expr, main_code);
}

struct ast_stmt *parse_statement(){
    struct ast_stmt *res = 0;
    lex_token_t cur_token = peek_token();
    while(cur_token == TOKEN_SEMICOLON){
        advance_token(); /* SEMICOLON */
        cur_token = peek_token();
    }
    switch(cur_token){
        case TOKEN_KW_PRINT:
            advance_token(); /* PRINT */
            res = create_stmt_print(parse_expression(0));
            consume_token(TOKEN_SEMICOLON);
            break;
        case TOKEN_KW_IF:
            res = parse_stmt_if();
            break;
        case TOKEN_KW_FOR:
            res = parse_stmt_for();
            break;
        case TOKEN_LBRACE:
            struct ast_stmt *code = parse_code_block();
            if(!code){
                code = create_stmt_empty_block();
            }
            res = create_stmt_blck(code);
            advance_token(); /* RBRACE */
            break;
        case TOKEN_LIT_INT:
        case TOKEN_LIT_CHAR:
        case TOKEN_LIT_STRING:
        case TOKEN_LIT_TRUE:
        case TOKEN_LIT_FALSE:
            printf("I can't think of any useful situation where a statement should begin with a literal, actually.\n");
            struct ast_expr *main_expr = parse_expression(0);
            consume_token(TOKEN_SEMICOLON);
            res = create_stmt_expr(main_expr);
            break;
        case TOKEN_ID:
            /* declaration or expression */
            if(peek_next_token() == TOKEN_COLON){
                struct ast_decl *dec = parse_decl();
                res = create_stmt_decl(dec);
            }else{
                struct ast_expr *main_expr = parse_expression(0);
                consume_token(TOKEN_SEMICOLON);
                res = create_stmt_expr(main_expr);
            }
            break;
        case TOKEN_KW_RETURN:
            /* return [expr]; */
            advance_token(); /* return */
            if(peek_token() != TOKEN_SEMICOLON){
                struct ast_expr *main_expr = parse_expression(0);
                consume_token(TOKEN_SEMICOLON);
                res = create_stmt_return(main_expr);
            }else{
                advance_token(); /* ; */
                res = create_stmt_return(NULL);
            }
            break;
        case TOKEN_EOF:
            parser_fail_print("Hit the end of file while parsing statement(s).\n");
            exit(1);
        default:
            parser_fail_print("No support for token %s currently in statements.\n", token_to_string[cur_token]);
            exit(1);
    }
    return res;
}


/* === parse types === */


struct ast_vtype *parse_type_array(){
    /* array \[ sz \] type */
    advance_token(); /* ARRAY */
    consume_token(TOKEN_LBRACK);
    if(peek_token() != TOKEN_LIT_INT){
        parser_fail_print("Expected integer size in array type.\n");
    }
    int arr_sz = atoi(get_token_text());
    advance_token(); /* LIT_INT */
    consume_token(TOKEN_RBRACK);
    return create_ast_vtype_array(arr_sz, parse_type());
}

struct ast_vtype *parse_type_fn(){
    /* function [return type] ( [arg: type,]* ) */
    advance_token(); /* FUNCTION */
    struct ast_vtype *ret_vtype = parse_type();
    consume_token(TOKEN_LPAREN);
    struct ast_param_list *args = NULL;
    struct ast_param_list **tail = &args;
    while(peek_token() != TOKEN_RPAREN){
        consume_token(TOKEN_ID);
        char* arg_id = get_token_text();
        consume_token(TOKEN_COLON);
        struct ast_vtype *arg_type = parse_type();
        *tail = create_param_arg(arg_id, arg_type);
        tail = &(*tail)->next;
        if(peek_token() != TOKEN_COMMA){
            break;
        }
        advance_token(); /* COMMA */
    }
    consume_token(TOKEN_RPAREN);
    return create_ast_vtype_fn(ret_vtype, args);
}

struct ast_vtype *parse_type(){
    struct ast_vtype *res;
    lex_token_t l = peek_token();
    if(l == TOKEN_KW_INT){
        res = create_ast_vtype_normal(VTYPE_INT);
        advance_token();
    }else if(l == TOKEN_KW_BOOL){
        res = create_ast_vtype_normal(VTYPE_BOOL);
        advance_token();
    }else if(l == TOKEN_KW_CHAR){
        res = create_ast_vtype_normal(VTYPE_CHAR);
        advance_token();
    }else if(l == TOKEN_KW_STRING){
        res = create_ast_vtype_normal(VTYPE_STRING);
        advance_token();
    }else if(l == TOKEN_KW_VOID){
        res = create_ast_vtype_normal(VTYPE_VOID);
        advance_token();
    }else if(l == TOKEN_KW_ARRAY){
        res = parse_type_array();
    }else if(l == TOKEN_KW_FUNCTION){
        res = parse_type_fn();
    }else{
        parser_fail_print("Expected a type but got %s\n", token_to_string[l]);
    }
    return res;
}



