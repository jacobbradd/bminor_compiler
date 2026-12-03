
/*
 * token_stream.h
 * Simple class encapsulating token streams.
 */
#ifndef __TOKEN_STREAM_H
#define __TOKEN_STREAM_H
 
#include "tokens.h"
#include <stdio.h>

struct token_stream;

void token_stream_init(FILE* fp);

lex_token_t peek_token();
char *get_token_text();
lex_token_t peek_next_token();


bool token_stream_is_end();
void consume_token(lex_token_t token);
void advance_token();
void token_stream_print_last_ten();


#endif