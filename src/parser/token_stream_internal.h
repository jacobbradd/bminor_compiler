
/*
 * token_stream.h
 * Simple class encapsulating token streams.
 */
#ifndef __TOKEN_STREAM_INTERNAL_H
#define __TOKEN_STREAM_INTERNAL_H
 
#include "tokens.h"

struct token_data{
    lex_token_t token_id;
    char *text;
};

struct token_history{ /* ring buffer */
    struct token_data data[10];
    size_t head;
    size_t count;
    size_t tail;
};

/* td primitives */
void read_token(struct token_data *td);

/* th primitives */
struct token_data *th_read(struct token_history *th);
lex_token_t th_read_id(struct token_history *th);
char *th_read_text(struct token_history *th);
void th_push_token(struct token_history *th);
void th_push_td(struct token_history *th, struct token_data *td);
void th_dump(struct token_history *th);
#endif