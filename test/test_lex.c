/*
 * Unit tests for the lexer.
 * I trust the flex output, so I am testing quirks in the definition of tokens.
 */

#include "tokens.h"
#include "b_minor_lexer.h"
#include <criterion/criterion.h>
#include <criterion/new/assert.h>
#include <criterion/redirect.h>
#include <stdio.h>
#include <unistd.h>
static FILE *in_file = NULL;
static char out_path[] =  "/tmp/lex_test_XXXXXX";
static FILE *out_file = NULL;

/* save some writing */
#define CR_ARR(arr)       ((struct cr_mem){ (arr), sizeof(arr) })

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
    
    char actual[100] = "";
    fread(actual, 1, sizeof(actual) - 1, out_file);
    char expected[100] = "";
    sprintf(expected, "%03d %07d *\n%03d %07d +\n%03d %07d \nEOF\n", 
                        TOKEN_MULTIPLY, 1, 
                        TOKEN_PLUS, 1, 
                        TOKEN_EOF, 0);
    cr_assert(eq(str,actual, expected));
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
    cr_assert(eq(str,actual, expected));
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
    cr_assert(eq(str,actual, expected));
}

/* integers are not allowed to end in an underscore; this should separate into 23_0 and _ */
Test(lex_suite, token_int_ending_underscore){
    const char *source = "23_0_";
    in_file = fmemopen((void*) source, strlen(source), "r");
    cr_assert_not_null(in_file);
    
    make_lex_file(in_file, out_path, false);
    cr_assert_not_null(out_path, "make_lex_file didn't return filename");
    
    out_file = fopen(out_path, "r");
    cr_assert_not_null(out_file, "temp %s$ does not exist", out_path);
    
    char actual[100] = "";
    fread(actual, 1, sizeof(actual) - 1, out_file);
    char expected[100] = "";
    sprintf(expected, "%03d %07d 23_0\n%03d %07d _\n%03d %07d \nEOF\n", 
                        TOKEN_LIT_INT, 4,
                        TOKEN_ID, 1,
                        TOKEN_EOF, 0);
    cr_assert(eq(str,actual, expected));
}

/* I didn't properly test e.g. \0 - I should ban it*/
static void check_null_stderr(void) {
    fflush(stderr);
    cr_assert_stderr_eq_str("Fatal: caught null byte in source.\n");
    out_file = fopen(out_path, "r");
    cr_assert_null(out_file);
}

Test(lex_suite, token_string_badnullbytes,.exit_code = 1, .init = cr_redirect_stderr){
    atexit(check_null_stderr);
    const char *source = "\"hel\0lo\"";
    in_file = fmemopen((void*) source, 7, "r");
    
    cr_assert_not_null(in_file);
    
    make_lex_file(in_file, out_path, false); 
}

/* String and characters get stripped */
Test(lex_suit, strip_char_and_string){
    const char *source = "'a' \"str\"";
    in_file = fmemopen((void*) source, strlen(source), "r");
    cr_assert_not_null(in_file);

    make_lex_file(in_file, out_path, false);
    cr_assert_not_null(out_path, "make_lex_file didn't return filename");

    out_file = fopen(out_path, "r");
    cr_assert_not_null(out_file, "temp %s$ does not exist", out_path);

    char actual[100] = "";
    fread(actual, 1, sizeof(actual) - 1, out_file);
    char expected[100] = "";
    sprintf(expected, "%03d %07d a\n%03d %07d str\n%03d %07d \nEOF\n",
                        TOKEN_LIT_CHAR, 1,
                        TOKEN_LIT_STRING, 3,
                        TOKEN_EOF, 0);
    cr_assert(eq(str,actual, expected));
}
