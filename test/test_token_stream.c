#include "tokens.h"
#include "token_stream.h"
#include "token_stream_internal.h"

#include <criterion/criterion.h>
#include <criterion/new/assert.h>
#include <criterion/redirect.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>
static FILE *stream = NULL;
static struct token_data *td_test;
static struct token_history *th_test;
FILE* mock_stream(){
    FILE* res = tmpfile();
    if(res == NULL){
        perror("tmpfile");
        exit(1);
    }
    return res;
}

void td_setup(){
    stream = mock_stream();
    token_stream_init(stream);
    td_test = calloc(1, sizeof(*td_test));
    if(td_test == NULL){
        perror("calloc");
        exit(1);
    }
}

void td_teardown(){
    fclose(stream);
    free(td_test);
}

TestSuite(td_suite, .init = td_setup, .fini = td_teardown);

Test(td_suite, one_token_test){
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_LIT_INT, 3, "123");
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    read_token(td_test);
    cr_assert(eq(u32, td_test->token_id, TOKEN_LIT_INT));
    cr_assert(eq(str, td_test->text, "123"));
    read_token(td_test);
    cr_assert(eq(u32, td_test->token_id, TOKEN_EOF));
    cr_assert(eq(str, td_test->text, ""));
}

Test(td_suite, two_token_test){
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_LIT_STRING, 3, "123");
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_LIT_CHAR, 0, "");
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    read_token(td_test);  
    cr_assert(eq(u32, td_test->token_id, TOKEN_LIT_STRING));
    cr_assert(eq(str, td_test->text, "123"));
    read_token(td_test);
    cr_assert(eq(u32, td_test->token_id, TOKEN_LIT_CHAR));
    cr_assert(eq(str, td_test->text, ""));
    read_token(td_test);
    cr_assert(eq(u32, td_test->token_id, TOKEN_EOF));
    cr_assert(eq(str, td_test->text, ""));
}
void th_setup(){
    stream = mock_stream();
    token_stream_init(stream);
    td_test = calloc(1, sizeof(*td_test));
    th_test = calloc(1, sizeof(*th_test));
}
void th_teardown(){
    fclose(stream);
    free(th_test);
    free(td_test);
}

TestSuite(th_suite, .init = th_setup, .fini = th_teardown);

Test(th_suite, th_read_empty, .signal = SIGABRT){
    th_read(th_test);
}

Test(th_suite, th_dump_empty, .init = cr_redirect_stderr){
    th_dump(th_test);
    cr_assert_stderr_eq_str("");
}

Test(th_suite, th_one_token_dump, .init = cr_redirect_stderr){
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_LIT_INT, 3, "123");
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    th_push_token(th_test);
    th_dump(th_test);
    char expected[100] = "";
    sprintf(expected, "Token: TOKEN_LIT_INT, Text: 123\nTogether: \x1b[31m123\x1b[0m\n");
    cr_assert_stderr_eq_str(expected);
}

Test(th_suite, th_two_tokens_read){
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_LIT_INT, 3, "123");
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_ID, 8, "var_name");
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    th_push_token(th_test);
    th_push_token(th_test);
    cr_assert(eq(u32, th_read_id(th_test), TOKEN_ID));
    cr_assert(eq(str, th_read_text(th_test), "var_name"));
}

Test(th_suite, th_token_push_td){
    struct token_data td = {.token_id = TOKEN_LIT_INT, .text = "123"};
    th_push_td(th_test, &td);
    cr_assert(eq(u32, th_read_id(th_test), TOKEN_LIT_INT));
    cr_assert(eq(str, th_read_text(th_test), "123"));
}

Test(th_suite, th_two_tokens_dump, .init = cr_redirect_stderr){
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_LIT_INT, 3, "123");
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_ID, 8, "var_name");
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    th_push_token(th_test);
    th_push_token(th_test);
    th_dump(th_test);
    char expected[100] = "";
    sprintf(expected, "Token: TOKEN_LIT_INT, Text: 123\n"
    "Token: TOKEN_ID, Text: var_name\n"
    "Together: 123 \x1b[31mvar_name\x1b[0m\n");
    cr_assert_stderr_eq_str(expected);
}

void ts_setup(){
    stream = mock_stream();
    token_stream_init(stream);
}
void ts_teardown(){
    fclose(stream);
}

TestSuite(ts_suite, .init = ts_setup, .fini = ts_teardown);

Test(ts_suite, ts_one_token_init){
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_LIT_INT, 3, "123");
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    advance_token();
    lex_token_t res_id = peek_token();
    char* res_text = get_token_text();
    cr_assert(eq(u32, res_id, TOKEN_LIT_INT));
    cr_assert(eq(str, res_text, "123")); 
}

Test(ts_suite, ts_one_token_next){
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_LIT_INT, 3, "123");
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    advance_token();
    lex_token_t next_id = peek_next_token();
    cr_assert(eq(u32, next_id, TOKEN_EOF));
}

Test(ts_suite, ts_two_token_next){
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_KW_PRINT, 5, "print");
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_RBRACK, 1, "]");
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    advance_token();
    lex_token_t next_id = peek_next_token();
    lex_token_t res_id = peek_token();
    char* res_text = get_token_text();
    cr_assert(eq(u32, res_id, TOKEN_KW_PRINT));
    cr_assert(eq(str, res_text, "print")); 
    cr_assert(eq(u32, next_id, TOKEN_RBRACK));
    advance_token();
    res_id = peek_token();
    res_text = get_token_text();
    cr_assert(eq(u32, res_id, TOKEN_RBRACK));
    cr_assert(eq(str, res_text, "]"));  
}


Test(ts_suite, ts_two_token_next_print, .init = cr_redirect_stderr){
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_KW_PRINT, 5, "print");
    fprintf(stream, "%03d %07d %s\n", 
                TOKEN_RBRACK, 1, "]");
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    advance_token();
    advance_token();  
    token_stream_print_last_ten();
    char expected[200] = "";
    sprintf(expected, "Last tokens: \n"
    "Token: TOKEN_KW_PRINT, Text: print\n"
    "Token: TOKEN_RBRACK, Text: ]\n"
    "Together: print \x1b[31m]\x1b[0m\n");
    cr_assert_stderr_eq_str(expected);
}

Test(ts_suite, ts_full_stream, .init = cr_redirect_stderr){
    char texts[10][3] = {"01","02","03","04","05","06","07","08","09","10"};
    for(int i = 0; i < 10; i++){
        fprintf(stream, "%03d %07d %s\n", 
                    TOKEN_LIT_INT, 2, texts[i]);
    }
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    for(int i = 0; i < 10; i++){
        advance_token();
    }
    lex_token_t res_id = peek_token();
    char* res_text = get_token_text();
    cr_assert(eq(u32, res_id, TOKEN_LIT_INT));
    cr_assert(eq(str, res_text, "10")); 
    
    token_stream_print_last_ten();
    char *expected = NULL;
    size_t size = 0;
    FILE *exp_stream = open_memstream(&expected, &size);
    fprintf(exp_stream, "Last tokens: \n");
    for(int i = 0; i < 10; i++){
        fprintf(exp_stream, "Token: TOKEN_LIT_INT, Text: %s\n", texts[i]);
    }
    fprintf(exp_stream, "Together: ");
    for(int i = 0; i < 9 ; i++){
        fprintf(exp_stream, "%s ", texts[i]); 
    }
    fprintf(exp_stream, "\x1b[31m%s\x1b[0m\n", texts[9]);
    fclose(exp_stream);
    cr_assert_stderr_eq_str(expected);
    free(expected);  
}


Test(ts_suite, ts_full_stream_add_token, .init = cr_redirect_stderr){
    char texts[15][3] = {"01","02","03","04","05","06","07","08","09","10","11",
    "12","13","14","15"};
    for(int i = 0; i < 15; i++){
        fprintf(stream, "%03d %07d %s\n", 
                    TOKEN_LIT_INT, 2, texts[i]);
    }
    fprintf(stream, "%03d %07d \nEOF\n", TOKEN_EOF, 0);
    rewind(stream);
    for(int i = 0; i < 15; i++){
        advance_token();
    }
    lex_token_t res_id = peek_token();
    char* res_text = get_token_text();
    cr_assert(eq(u32, res_id, TOKEN_LIT_INT));
    cr_assert(eq(str, res_text, "15")); 
    
    
    token_stream_print_last_ten();
    char *expected = NULL;
    size_t size = 0;
    FILE *exp_stream = open_memstream(&expected, &size);
    fprintf(exp_stream, "Last tokens: \n");
    for(int i = 5; i < 15; i++){
        fprintf(exp_stream, "Token: TOKEN_LIT_INT, Text: %s\n", texts[i]);
    }
    fprintf(exp_stream, "Together: ");
    for(int i = 5; i < 14 ; i++){
        fprintf(exp_stream, "%s ", texts[i]); 
    }
    fprintf(exp_stream, "\x1b[31m%s\x1b[0m\n", texts[14]);
    fclose(exp_stream);
    cr_assert_stderr_eq_str(expected);
    free(expected);  
}
