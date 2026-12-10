#include "token_stream.h"
#include "parser.h"
#include "vtype.h"
#include "debug_utilities.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <assert.h>


type_id parse_type_array(){
    /* array \[ sz \] type */
    advance_token(); /* ARRAY */
    consume_token(TOKEN_LBRACK);
    if(peek_token() != TOKEN_LIT_INT){
        parser_fail_print("Expected integer size in array type.\n");
    }
    size_t arr_sz = atoi(get_token_text());
    advance_token(); /* LIT_INT */
    consume_token(TOKEN_RBRACK);
    return create_vtype_arr(arr_sz, parse_type());
}

type_id parse_type_fn(struct ast_alist *decl_args){
    /* function [return type] \( [arg: type,]* \) */
    advance_token(); /* function */
    type_id ret_vtype = parse_type();
    consume_token(TOKEN_LPAREN);
    struct arg_list *args = arg_list_init();
    while(peek_token() != TOKEN_RPAREN){
        char* arg_id = get_token_text();
        consume_token(TOKEN_ID);
        consume_token(TOKEN_COLON);
        type_id arg_type = parse_type();
        arg_list_push(args, arg_type);
        ast_alist_push(decl_args, arg_id, arg_type);
        if(peek_token() != TOKEN_COMMA){
            break;
        }
        advance_token(); /* , */
    }
    consume_token(TOKEN_RPAREN);
    return create_vtype_fn(args, ret_vtype);
}

type_id parse_type(){
    type_id res;
    lex_token_t l = peek_token();
    assert(l != TOKEN_KW_FUNCTION);
    if(l == TOKEN_KW_INT){
        res = create_vtype_prim(VTYPE_INT);
        advance_token();
    }else if(l == TOKEN_KW_BOOL){
        res = create_vtype_prim(VTYPE_BOOL);
        advance_token();
    }else if(l == TOKEN_KW_CHAR){
        res = create_vtype_prim(VTYPE_CHAR);
        advance_token();
    }else if(l == TOKEN_KW_STRING){
        res = create_vtype_prim(VTYPE_STRING);
        advance_token();
    }else if(l == TOKEN_KW_VOID){
        res = create_vtype_prim(VTYPE_VOID);
        advance_token();
    }else if(l == TOKEN_KW_ARRAY){
        res = parse_type_array();
    }else{
        parser_fail_print("Expected a type but got %s\n", token_to_string[l]);
    }
    return res;
}



