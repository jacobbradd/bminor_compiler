#include "tokens.h"
#include "b_minor_lexer.h"
#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <stdio.h>
#include <unistd.h>
static FILE* in_file = NULL;
static char out_path[] =  "/tmp/lex_test_XXXXXX";
static FILE* out_file = NULL;

void setup(){
}

void teardown(){
    if(in_file){
        fclose(in_file);
        in_file = NULL;
    }
    if(out_file){
        fclose(out_file);
        out_file = NULL;
    }
    remove(out_path);
    strcpy(out_path, "/tmp/lex_test_XXXXXX");
}

TestSuite(lex_suite, .fini = teardown);


Test(lex_suite, tokenise_operators){
    const char *source = "* +";
    in_file = fmemopen((void*) source, strlen(source), "r");
    cr_assert_not_null(in_file);
    
    make_lex_file(in_file, out_path, false);
    cr_assert_not_null(out_path, "make_lex_file didn't return filename");
    
    out_file = fopen(out_path, "r");
    cr_assert_not_null(out_file, "temp %s$ does not exist", out_path);
    
    char expected[100] = "";
    sprintf(expected, "%03d %07d *\n%03d %07d +\n%03d %07d \nEOF\n", 
                        TOKEN_MULTIPLY, 1, 
                        TOKEN_PLUS, 1, 
                        TOKEN_EOF, 0);
    cr_assert_file_contents_eq_str(out_file, expected);
}

Test(lex_suite, underscore_int_lit){
    const char *source = "2_30__0";
    in_file = fmemopen((void*) source, strlen(source), "r");
    cr_assert_not_null(in_file);
    
    make_lex_file(in_file, out_path, false);
    cr_assert_not_null(out_path, "make_lex_file didn't return filename");
    
    out_file = fopen(out_path, "r");
    cr_assert_not_null(out_file, "temp %s$ does not exist", out_path);
    
    char actual[100] = "";
    fread(actual, 1, sizeof(actual) - 1, out_file);
    char expected[100] = "";
    sprintf(expected, "%03d %07d 2_30__0\n%03d %07d \nEOF\n", 
                        TOKEN_LIT_INT, (int)strlen(source),
                        TOKEN_EOF, 0);
    cr_assert_str_eq(actual, expected);
}

Test(lex_suite, token_starting_underscore){
    const char *source = "_2_30__0";
    in_file = fmemopen((void*) source, strlen(source), "r");
    cr_assert_not_null(in_file);
    
    make_lex_file(in_file, out_path, false);
    cr_assert_not_null(out_path, "make_lex_file didn't return filename");
    
    out_file = fopen(out_path, "r");
    cr_assert_not_null(out_file, "temp %s$ does not exist", out_path);
    
    char actual[100] = "";
    fread(actual, 1, sizeof(actual) - 1, out_file);
    char expected[100] = "";
    sprintf(expected, "%03d %07d _2_30__0\n%03d %07d \nEOF\n", 
                        TOKEN_ID, (int)strlen(source),
                        TOKEN_EOF, 0);
    cr_assert_str_eq(actual, expected);
}
Test(lex_suite, token_int_ending_underscore){
    const char *source = "23_0__";
    in_file = fmemopen((void*) source, strlen(source), "r");
    cr_assert_not_null(in_file);
    
    make_lex_file(in_file, out_path, false);
    cr_assert_not_null(out_path, "make_lex_file didn't return filename");
    
    out_file = fopen(out_path, "r");
    cr_assert_not_null(out_file, "temp %s$ does not exist", out_path);
    
    char actual[100] = "";
    fread(actual, 1, sizeof(actual) - 1, out_file);
    char expected[100] = "";
    sprintf(expected, "%03d %07d 23_0__\n%03d %07d \nEOF\n", 
                        TOKEN_ID, (int)strlen(source),
                        TOKEN_EOF, 0);
    cr_assert_str_neq(actual, expected);
}