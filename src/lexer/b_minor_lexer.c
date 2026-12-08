#include "tokens.h"
#include <stdio.h>
#include <stdlib.h>
#include "b_minor_lexer.h"

extern FILE *yyin;
extern int yylex();
extern int yyleng;
extern char *yytext;

void make_lex_file(FILE *in_file, char *lexed_filename, bool lex_verbose) {
    yyin = in_file;
    
    /* open temporary lexed output file */
    int fd = mkstemp(lexed_filename);
    if(fd == -1){
        perror("mkstemp failed");
        exit(1);
    }
    FILE *output = fdopen(fd, "w");
    if(!output){
        perror("couldn't open lexed file");
        fclose(output);
        exit(1);
    }
    
    /* actual lexer */
    if(lex_verbose){
        printf("==== Begin Lexed Code ====\n");
    }
    while(1) {
        lex_token_t t = yylex();
        if(t == TOKEN_NULL_ERROR){
            fprintf(stderr, "Fatal: caught null byte in source.\n");
            fclose(output);
            remove(lexed_filename);
            exit(1);
        }
        if(t==TOKEN_EOF) break;
        if(t == TOKEN_LIT_CHAR || t == TOKEN_LIT_STRING){
            printf("String found: %s\n", yytext);
            yytext[yyleng-1] = 0; 
            fprintf(output,"%03d %07d %s\n",t,yyleng-2,yytext+1);
            if(lex_verbose){
                printf("%s %07d %s\n",token_to_string[t],yyleng-2,yytext+1);
            }
        }else{
            fprintf(output,"%03d %07d %s\n",t,yyleng,yytext);
            if(lex_verbose){
                printf("%s %07d %s\n",token_to_string[t],yyleng,yytext);
            }
        }
    }
    fprintf(output,"%03d %07d \n", TOKEN_EOF, 0);
    fprintf(output,"EOF\n");
    if(lex_verbose){
        printf("==== End Lexed Code ====\n");
    }
    
    fclose(output);
}
