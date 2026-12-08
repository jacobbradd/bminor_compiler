
/*
 * token_stream.c
 * Main functionality is in read_token()
 */
#include "arena.h"
#include "token_stream.h"
#include "token_stream_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
extern void parser_fail_print(const char * err, ...); /* TODO don't have this here.. */

struct token_stream {
    struct token_history hist;
    struct token_data next;
    bool has_next;
};

/* currently set up as a "singleton" */
static struct token_stream *input = NULL;
static FILE * stream;
static struct mem_arena *arena = NULL;

/* td primitives */
void read_token(struct token_data *td){
    unsigned sz;
    unsigned val;
    if(fscanf(stream, "%3d %7d",&val, &sz) != 2){
        fprintf(stderr, "Fatal: Ran out of lines in lexed file.\n");
        exit(1);
    }
    if(fgetc(stream) != ' '){
        fprintf(stderr, "Fatal: Lexed token format error (missing space).\n");
        exit(1);
    }
    td->token_id = (lex_token_t) val;
    char *data = mem_arena_calloc(arena, sz+1,sizeof(char));
    unsigned num_chars_read = fread(data, 1,sz, stream);
    if(sz != num_chars_read || fgetc(stream) != '\n'){
        fprintf(stderr, "Fatal: Lexed token format error.\n");
        exit(1);
    }
    td->text = data;
}

/* th primitives */

struct token_data *th_read(struct token_history *th){
    assert(th->count != 0 && "zero tokens in history");
    return &th->data[(th->tail + 9)%10];
}
lex_token_t th_read_id(struct token_history *th){
    assert(th->count != 0);
    return th->data[(th->tail + 9)%10].token_id;
}
char *th_read_text(struct token_history *th){
    assert(th->count != 0);
    return th->data[(th->tail + 9)%10].text;
}

struct token_data *th_next_slot(struct token_history *th){
    if(th->count == 10){
        th->head = (th->head + 1)%10;
    }else{
        th->count++;
    }
    struct token_data *slot = &th->data[th->tail];
    th->tail = (th->tail + 1)%10;
    return slot;
}

void th_push_token(struct token_history *th){
    read_token(th_next_slot(th));
}
void th_push_td(struct token_history *th, struct token_data *td){
    *th_next_slot(th) = *td;
}
void th_dump(struct token_history *th){
    for(int i = 0; i < th->count ; i++){
        struct token_data *cur = &(th->data[(th->head + i)%10]);
        fprintf(stderr, "Token: %s, Text: %s\n",token_to_string[cur->token_id], cur->text); 
    }
    if(th->count == 0){
        return;
    }
    fprintf(stderr, "Together: ");
    for(int i = 0; i < th->count - 1 ; i++){
        struct token_data *cur = &(th->data[(th->head + i)%10]);
        fprintf(stderr, "%s ", cur->text); 
    }
    fprintf(stderr, "\x1b[31m%s\x1b[0m\n", th_read_text(th));
}

/* token stream interface */

void token_stream_init(FILE *fp){
    if(stream != NULL){
        fprintf(stderr, "Token stream already initialised.\n");
        exit(1);
    }
    stream = fp;
    arena = mem_arena_init();
    if(arena == NULL){
        fprintf(stderr, "Failed to set up arena.\n");
        exit(1);
    }
    input = calloc(1, sizeof(*input));
    if(input == NULL){
        fprintf(stderr, "Failed to calloc token stream.\n");
        exit(1);
    }
    input->has_next = false;
}

lex_token_t peek_token(){
    return th_read_id(&input->hist);
}
lex_token_t peek_next_token(){
    if(input->has_next == false){
        read_token(&input->next);
        input->has_next = true;
    }
    return input->next.token_id;
}
char *get_token_text(){
    return th_read_text(&input->hist);
}

void advance_token(){
    if(input->has_next){
        th_push_td(&input->hist, &input->next);
        input->has_next = false;
        return;
    }
    th_push_token(&input->hist);
}

bool token_stream_is_end(){
    return peek_token() == TOKEN_EOF;
}
void consume_token(lex_token_t token){
    if(peek_token() != token){
        parser_fail_print("Expected %s but got %s.\n", token_to_string[token], token_to_string[peek_token()] );
    }
    advance_token();
}

void token_stream_print_last_ten(){
    fprintf(stderr, "Last tokens: \n");
    th_dump(&input->hist);
}