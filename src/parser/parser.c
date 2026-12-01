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


#include "ast.h"
#include "token_stream.h"
#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#define I_SUCK_AT_NESTED_ARRAYS 0

void parser_fail_print(const char *, ...);

struct ast_decl *parse_program(FILE *fp){
    token_stream_init(fp);
    advance_token();    
    struct ast_decl *decls = NULL;
    struct ast_decl **tail = &decls;
    while(peek_token() != TOKEN_EOF){
        *tail = parse_decl();
        tail = &(*tail)->next;
    }
    return decls;
}

struct ast_stmt *parse_code_block(){
    consume_token(TOKEN_LBRACE);
    struct ast_stmt *code = NULL;
    struct ast_stmt **tail = &code;
    while(peek_token() != TOKEN_RBRACE){
        *tail = parse_statement();
        tail = &(*tail)->next_stmt;
    }
    return code;
}

struct ast_decl *parse_fn_init_decl(struct token_stream *id, struct ast_vtype *type){
    struct ast_stmt* code = parse_code_block();
    if(!code){
        if(type->subtype->kind != VTYPE_VOID){
            parser_fail_print("(Semantic fail): Empty code for non-void type.\n");
        }
        code = create_stmt_empty_block();
    }
    consume_token(TOKEN_RBRACE);
    return create_ast_decl(id->text, type, 0, code, 0);
}
struct ast_decl *parse_arr_init_decl(struct token_stream *id, struct ast_vtype *type){
    /* { expr1, expr2, ... [,] } */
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
    return create_ast_decl(id->text, type, arr_list, 0, 0);
}
struct ast_decl *parse_decl(){
    /* empty declarations are allowed */
    while(peek_token() == TOKEN_SEMICOLON) advance_token();
    
    /* id: type [= value]*/
    struct ast_decl *res;
    struct token_stream *id = consume_token(TOKEN_ID);
    consume_token(TOKEN_COLON);
    struct ast_vtype *type = parse_type(false, false, false);
    if(type->kind == VTYPE_STRING && peek_token() != TOKEN_EQUALS){
        parser_fail_print("(sem fail): all strings must be initialized.\n");
    }
    if(peek_token() == TOKEN_EQUALS){
        advance_token(); /* EQUALS */
        if(type->kind == VTYPE_FN){
            res = parse_fn_init_decl(id, type);
        } else if(type->kind == VTYPE_ARRAY) {
            res = parse_arr_init_decl(id, type);
        } else {
            struct ast_expr *expr = parse_expression(0);
            res = create_ast_decl(id->text, type,  expr, 0, 0);
            consume_token(TOKEN_SEMICOLON);
        }
    } else if(type->kind == VTYPE_FN && peek_token() == TOKEN_LBRACE){
        /* function initialise without equals */
        res = parse_fn_init_decl(id, type);
    }else{
        res = create_ast_decl(id->text, type, 0, 0, 0);
        consume_token(TOKEN_SEMICOLON);
    }
    return res;
}




struct ast_vtype *parse_type_array(bool is_in_array, bool is_in_function, bool is_in_params){
    if(is_in_function){
        parser_fail_print("Returning arrays is not yet supported.\n");
    }
#if I_SUCK_AT_NESTED_ARRAYS
    if(is_in_array){
        parser_fail_print("Nested arrays not yet supported.\n");
    }
#endif
    /* parse "array[sz]" */
    advance_token(); /* ARRAY */
    consume_token(TOKEN_LBRACK);
    struct token_stream *arr_sz_token = consume_token(TOKEN_LIT_INT);
    int arr_sz = atoi(arr_sz_token->text);
    if(arr_sz < 0){
        parser_fail_print("Semantic fail: array size < 0.\n");
    }
    consume_token(TOKEN_RBRACK);
    return create_ast_vtype_array(arr_sz, parse_type(true, is_in_function, is_in_params));
}

struct ast_vtype *parse_type_fn(bool is_in_array, bool is_in_function, bool is_in_params){
    /* function [return type] ( [arg: type,]* ) */
    advance_token(); /* FUNCTION */
    if(is_in_array || is_in_function || is_in_params){
        parser_fail_print("Functional language features not yet supported.\n");
    }
    struct ast_vtype *ret_vtype = parse_type(is_in_array, true, is_in_params);
    consume_token(TOKEN_LPAREN);
    struct ast_param_list *args = NULL;
    struct ast_param_list **tail = &args;
    while(peek_token() != TOKEN_RPAREN){
        struct token_stream *arg_id = consume_token(TOKEN_ID);
        consume_token(TOKEN_COLON);
        struct ast_vtype *arg_type = parse_type(is_in_array,is_in_function,true);
        *tail = create_param_arg(arg_id->text, arg_type);
        tail = &(*tail)->next;
        if(peek_token() != TOKEN_COMMA){
            break;
        }
        advance_token(); /* COMMA */
    }
    consume_token(TOKEN_RPAREN);
    return create_ast_vtype_fn(ret_vtype, args);
}

struct ast_vtype *parse_type(bool is_in_array, bool is_in_function, bool is_in_params){
    /* 
     * No custom types yet, so this is (mostly) easy.
     */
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
        if(!is_in_function){
            parser_fail_print("(Semantic) fail: voids are only for function return.\n");
        }
        res = create_ast_vtype_normal(VTYPE_VOID);
        advance_token();
    }else if(l == TOKEN_KW_ARRAY){
        res = parse_type_array(is_in_array, is_in_function, is_in_params);
    }else if(l == TOKEN_KW_FUNCTION){
        res = parse_type_fn(is_in_array, is_in_function, is_in_params);
    }else{
        parser_fail_print("Expected a type but got %s\n", token_to_string[l]);
    }
    return res;
}




struct ast_stmt *parse_stmt_if(){ 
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
    return create_stmt_ifelse(cond, main_code, 0);
}

struct ast_stmt *parse_stmt_for(){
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
    auto main_code = parse_statement();
    return create_stmt_for(init, main_cond, next_expr, main_code);
}

struct ast_stmt *parse_statement(){
    /*
     * Statements currently can be:
     *  - print statements (currently one expression)
     *  - if-else statements
     *  - for statements
     *  - code blocks
     *  - expressions
     *  - local declarations
     *  - return statements
     *  - empty (just a semicolon)
     * We require a potential lookahead token to determine if it's a declaration.
     */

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
            advance_token();
            if(peek_token() != TOKEN_SEMICOLON){
                struct ast_expr *main_expr = parse_expression(0);
                consume_token(TOKEN_SEMICOLON);
                res = create_stmt_return(main_expr);
            }else{
                advance_token(); /* SEMICOLON */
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



void parser_fail_print(const char * err, ...){
    va_list args;
    va_start(args, err);
    fprintf(stderr, "Parser fail: ");
    vfprintf(stderr, err, args);
    token_stream_print_last_ten();
    exit(1);
}
