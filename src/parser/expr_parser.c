/*
 * expr_parser.c
 * This is implemented as a Pratt parser.
 * The whole thing is very simple, and the only two nontrival things are function calls and array acces.
 * These are not any harder: just some recursive-descent-style parsing.
 * TODO: fix prefix operator precedence (set up unit tests first)
 */


#include "ast.h"
#include "token_stream.h"
#include "parser.h"
#include "debug_utilities.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>


#define TOKEN_LBRACK_PREC 200
#define TOKEN_LPAREN_PREC 200
#define TOKEN_INCREMENT_PREC 200
#define TOKEN_DECREMENT_PREC 200
#define TOKEN_LOGNOT_PREC 180
#define TOKEN_BITNOT_PREC 180
#define TOKEN_MULTIPLY_PREC 150
#define TOKEN_DIVIDE_PREC 150
#define TOKEN_MOD_PREC 150
#define TOKEN_PLUS_PREC 130
#define TOKEN_MINUS_PREC 130
#define TOKEN_LESS_PREC 90
#define TOKEN_LEQ_PREC 90
#define TOKEN_GREATER_PREC 90
#define TOKEN_GEQ_PREC 90
#define TOKEN_EQUALITY_PREC 70
#define TOKEN_INEQUALITY_PREC 70
#define TOKEN_BITAND_PREC 60
#define TOKEN_BITXOR_PREC 55
#define TOKEN_BITOR_PREC 50
#define TOKEN_LOGAND_PREC 40
#define TOKEN_LOGOR_PREC 30
#define TOKEN_EQUALS_PREC 20
#define TOKEN_ID_PREC 0
#define TOKEN_LBRACE_PREC 0
#define TOKEN_RBRACE_PREC 0
#define TOKEN_RBRACK_PREC 0
#define TOKEN_RPAREN_PREC 0
#define TOKEN_COLON_PREC 0
#define TOKEN_COMMA_PREC 0
#define TOKEN_SEMICOLON_PREC 0
#define TOKEN_EOF_PREC 0
#define TOKEN_KW_FOR_PREC 0
#define TOKEN_KW_IF_PREC 0
#define TOKEN_KW_ELSE_PREC 0
#define TOKEN_KW_BOOL_PREC 0
#define TOKEN_KW_ARRAY_PREC 0
#define TOKEN_KW_FUNCTION_PREC 0
#define TOKEN_KW_INT_PREC 0
#define TOKEN_KW_CHAR_PREC 0
#define TOKEN_KW_STRING_PREC 0
#define TOKEN_KW_RETURN_PREC 0
#define TOKEN_KW_PRINT_PREC 0
#define TOKEN_KW_VOID_PREC 0
#define TOKEN_KW_WHILE_PREC 0
#define TOKEN_LIT_TRUE_PREC 0
#define TOKEN_LIT_FALSE_PREC 0
#define TOKEN_LIT_INT_PREC 0
#define TOKEN_LIT_STRING_PREC 0
#define TOKEN_LIT_CHAR_PREC 0

static const int expr_lbp[] = {
    TOKEN_EOF_PREC,
    TOKEN_KW_FOR_PREC,
    TOKEN_KW_IF_PREC,
    TOKEN_KW_ELSE_PREC,
    TOKEN_KW_BOOL_PREC,
    TOKEN_KW_ARRAY_PREC,
    TOKEN_KW_FUNCTION_PREC,
    TOKEN_KW_INT_PREC,
    TOKEN_KW_CHAR_PREC,
    TOKEN_KW_STRING_PREC,
    TOKEN_KW_RETURN_PREC,
    TOKEN_KW_PRINT_PREC,
    TOKEN_KW_VOID_PREC,
    TOKEN_KW_WHILE_PREC,
    TOKEN_LIT_TRUE_PREC,
    TOKEN_LIT_FALSE_PREC,
    TOKEN_LIT_INT_PREC,
    TOKEN_LIT_STRING_PREC,
    TOKEN_LIT_CHAR_PREC,
    TOKEN_PLUS_PREC,
    TOKEN_MINUS_PREC,
    TOKEN_MULTIPLY_PREC,
    TOKEN_DIVIDE_PREC,
    TOKEN_MOD_PREC,
    TOKEN_LESS_PREC,
    TOKEN_LEQ_PREC,
    TOKEN_GREATER_PREC,
    TOKEN_GEQ_PREC,
    TOKEN_BITAND_PREC,
    TOKEN_BITXOR_PREC,
    TOKEN_BITOR_PREC,
    TOKEN_BITNOT_PREC,
    TOKEN_LOGAND_PREC,
    TOKEN_LOGOR_PREC,
    TOKEN_LOGNOT_PREC,
    TOKEN_INCREMENT_PREC,
    TOKEN_DECREMENT_PREC,
    TOKEN_ID_PREC,
    TOKEN_LBRACE_PREC,
    TOKEN_RBRACE_PREC,
    TOKEN_LBRACK_PREC,
    TOKEN_RBRACK_PREC,
    TOKEN_LPAREN_PREC,
    TOKEN_RPAREN_PREC,
    TOKEN_COLON_PREC,
    TOKEN_COMMA_PREC,
    TOKEN_EQUALS_PREC,
    TOKEN_SEMICOLON_PREC,
    TOKEN_EQUALITY_PREC,
    TOKEN_INEQUALITY_PREC
};

extern void parser_fail_print(const char * err, ...);

struct ast_expr *expr_nud(lex_token_t cur_token){
    if(cur_token == TOKEN_MINUS){
        advance_token(); /* - */
        return create_expr_op(EXPR_NEGATION, parse_expression(expr_lbp[cur_token]-1), 0);
    }else if(cur_token == TOKEN_LOGNOT){
        advance_token(); /* ! */
        return create_expr_op(EXPR_NOT, parse_expression(expr_lbp[cur_token]-1),0);
    }else if(cur_token == TOKEN_BITNOT){
        advance_token(); /* ~ */
        return create_expr_op(EXPR_BITNOT, parse_expression(expr_lbp[cur_token]-1),0);
    }else if(cur_token == TOKEN_LPAREN){
        advance_token(); /* ( */
        auto res = parse_expression(0);
        consume_token(TOKEN_RPAREN);
        return res;
    }else if(cur_token == TOKEN_LBRACE){ /* array as an expression */
        advance_token(); /* { */
        struct ast_expr *arr_list = NULL;
        struct ast_expr **tail = &arr_list;
        while(peek_token() != TOKEN_RBRACE){
            *tail = create_expr_arr_member(parse_expression(0));
            tail = &(*tail)->right;
            if(peek_token() != TOKEN_COMMA){
                break;
            }
            advance_token(); /* COMMA */
        }
        consume_token(TOKEN_RBRACE);
        return arr_list;
    }else{ /* nonud */
        parser_fail_print("Reached an unexpected ender %s in an expression. Don't do empty expressions.\n", token_to_string[cur_token]);
    }

    return 0;

}

struct ast_expr *expr_led(lex_token_t cur_token, struct ast_expr *left){
    /*
     * All left-associative operators can rely on expr_lbp and be grouped together.
     * Assignment is right-assocative, the rest are left-associative. 
     */
    if(cur_token == TOKEN_PLUS){
        advance_token();
        return create_expr_op(EXPR_PLUS, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_MULTIPLY){
        advance_token();
        return create_expr_op(EXPR_MULT, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_MINUS){
        advance_token();
        return create_expr_op(EXPR_MINUS, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_DIVIDE){
        advance_token();
        return create_expr_op(EXPR_DIV, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_MOD){
        advance_token();
        return create_expr_op(EXPR_MOD, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_BITAND){
        advance_token();
        return create_expr_op(EXPR_BITAND, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_BITXOR){
        advance_token();
        return create_expr_op(EXPR_BITXOR, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_BITOR){
        advance_token();
        return create_expr_op(EXPR_BITOR, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_LOGAND){
        advance_token();
        return create_expr_op(EXPR_AND, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_LOGOR){
        advance_token();
        return create_expr_op(EXPR_OR, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_LESS){
        advance_token();
        return create_expr_op(EXPR_LESS, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_LEQ){
        advance_token();
        return create_expr_op(EXPR_LEQ, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_GREATER){
        advance_token();
        return create_expr_op(EXPR_GREATER, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_GEQ){
        advance_token();
        return create_expr_op(EXPR_GEQ, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_EQUALITY){
        advance_token();
        return create_expr_op(EXPR_EQUALITY, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_INEQUALITY){
        advance_token();
        return create_expr_op(EXPR_INEQUALITY, left, parse_expression(expr_lbp[cur_token]));
    }else if(cur_token == TOKEN_EQUALS){
        advance_token();
        return create_expr_op(EXPR_ASSIGN, left, parse_expression(expr_lbp[cur_token]-1));
    }else if(cur_token == TOKEN_INCREMENT){
        advance_token();
        return create_expr_op(EXPR_INCREMENT, left,0);
    }else if(cur_token == TOKEN_DECREMENT){
        advance_token();
        return create_expr_op(EXPR_DECREMENT, left,0);
    }else if(cur_token == TOKEN_LPAREN){
        if(left->kind != EXPR_NAME){
            parser_fail_print("Operator %s not yet supported.\n", token_to_string[cur_token]);
        }
        // fn( (expr,)* )
        advance_token();
        struct ast_expr *arg_list = NULL;
        struct ast_expr **tail = &arg_list;
        while(peek_token() != TOKEN_RPAREN){
            *tail = create_expr_fn_arg(parse_expression(0), 0);
            tail = &(*tail)->right;
            if(peek_token() != TOKEN_COMMA){
                break;
            }
            advance_token(); /* COMMA */
        }
        consume_token(TOKEN_RPAREN); 
        return create_expr_fn_call(left, arg_list);
    }else if(cur_token == TOKEN_LBRACK){
        if(left->kind != EXPR_NAME && left->kind != EXPR_ARR_ACCESS){
            parser_fail_print("Operator %s not yet supported.\n", token_to_string[cur_token]);
        }
        /* arr[index] */
        advance_token(); /* LBRACK */
        struct ast_expr *arr_acc = parse_expression(0);
        consume_token(TOKEN_RBRACK);
        return create_expr_arr_access(arr_acc, left);
    }
    /* noled */
    parser_fail_print("Operator %s not yet supported.\n", token_to_string[cur_token]);
    return NULL;
}

struct ast_expr *parse_expression(int right_binding_power){
    struct ast_expr *left = NULL;
    lex_token_t cur_token = peek_token();
    if(cur_token == TOKEN_LIT_INT){
        left = create_expr_lit_int(atoi(get_token_text()));
        advance_token();
    }else if(cur_token == TOKEN_LIT_CHAR){
        left = create_expr_lit_char(get_token_text()[0]);
        advance_token();
    }else if(cur_token == TOKEN_LIT_STRING){        
        left = create_expr_lit_string(get_token_text());
        advance_token();
    }else if(cur_token == TOKEN_LIT_TRUE){
        left = create_expr_lit_true();
        advance_token();
    }else if(cur_token == TOKEN_LIT_FALSE){
        left = create_expr_lit_false();
        advance_token();
    }else if(cur_token == TOKEN_ID){
        left = create_expr_name(get_token_text());
        advance_token();
    }else{
        left = expr_nud(cur_token);
    }

    while(right_binding_power < expr_lbp[peek_token()]){
        lex_token_t t = peek_token();
        left = expr_led(t, left);
    }
    /* todo have it print last tokens on expression if verbose */
    return left;
}


