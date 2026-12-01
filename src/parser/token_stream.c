
/*
 * token_stream.c
 * Main functionality is in advance_token()
 */
 
#include "token_stream.h"
#include <stdio.h>
#include <stdlib.h>
struct token_stream{
    lex_token_t token;
    char * text;
    struct token_stream *next;
    struct token_stream *prev;
};

static struct token_stream *input = NULL;
static FILE * stream;

extern void parser_fail_print(const char * err, ...); /* TODO don't have this here.. */

void token_stream_init(FILE *fp){
    stream = fp;
}

void expect_token(lex_token_t token){
    if(peek_token() != token){
        parser_fail_print("Expected %s but got %s.\n", token_to_string[token], token_to_string[peek_token()] );
    }
}


lex_token_t peek_token(){
    return input->token;
}

lex_token_t peek_next_token(){
    if(input->next == 0){
        advance_token();
        input = input->prev;
    }
    return input->next->token;
}


struct token_stream *consume_token(lex_token_t token){
    expect_token(token);
    struct token_stream *res = input;
    advance_token();
    return res;
}
char *get_token_text(){
    return input->text;
}
/* */
void advance_token(){
    if(input && input->next){
        input = input->next;
    }else{
        struct token_stream *next_token = calloc(1, sizeof(struct token_stream));
        unsigned sz;
        int val_intermediate = 0;
        lex_token_t val = 0;
        /* read standard token */
        if(fscanf(stream, " %03d %07d ",&val_intermediate, &sz) != 2){
            perror("failed to read stream");
            exit(1);
        }
        val = (lex_token_t) val_intermediate;
        next_token->token = val;

        /* Handle strings and chars (unclip them) */
        if(val == TOKEN_LIT_STRING || val == TOKEN_LIT_CHAR){
            sz -= 2;
            fgetc(stream);
        }
        char *next_line = calloc(sz+1,sizeof(char));
        unsigned num_chars_read = fread(next_line, 1,sz, stream);
        if(sz != num_chars_read){
            printf("Reading fail. That's my bad.\n");
            exit(1);
        }
        if(val == TOKEN_LIT_STRING || val == TOKEN_LIT_CHAR){
            fgetc(stream);
        }
        /*empty lines*/
        while(fgetc(stream) != '\n'){} 

        next_token->text = next_line;
        if(input){
            input->next = next_token;
            next_token->prev = input;
            input = next_token;
        }else{
            input = next_token;
        }
#ifdef DEBUG
        printf("Advance: %s with text %s\n", token_to_string[input->token], input->text);
#endif
    }
}

void token_stream_print_last_ten(){
    fprintf(stderr, "Last 10 tokens:\n");
    struct token_stream *old_input = input;
    for(int i = 0; i < 11 && input != 0 && input->prev != 0; i++){
        input = input->prev;
    }
    while(input != old_input){
        fprintf(stderr, "Token: %s. Text: %s.\n", token_to_string[input->token], input->text);
        input = input->next;
    }
    fprintf(stderr, "Token: %s. Text: %s.\n", token_to_string[input->token], input->text);
    fprintf(stderr, "Together:\n");
    old_input = input;
    for(int i = 0; i < 11 && input != 0 && input->prev != 0; i++){
        input = input->prev;
    }
    while(input != old_input){
        fprintf(stderr, "%s ", input->text);
        if(input->token == TOKEN_SEMICOLON){
            fprintf(stderr, "\n");
        }
        input = input->next;
    }
    fprintf(stderr, "\x1b[31m%s\x1b[0m\n", input->text);
}