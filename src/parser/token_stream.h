
/*
 * token_stream.h
 * Simple class encapsulating token streams.
 */
#ifndef __TOKEN_STREAM_H
#define __TOKEN_STREAM_H
 
#include "tokens.h"
#include <stdio.h>

struct token_stream{
    lex_token_t token;
    char * text;
    struct token_stream *next;
    struct token_stream *prev;
};

void token_stream_init(FILE* fp);

lex_token_t peek_token();
lex_token_t  peek_next_token();
struct token_stream *consume_token(lex_token_t token);
void advance_token();
void token_stream_print_last_ten();
char *get_token_text();

#endif