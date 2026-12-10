/*
 *
 * b_minor.c
 *
 * So far, the lexer and parser have been constructed.
 * Update: the code generator has been completed (mostly)!
 *
 * TODO
 * 1. Implement print. This is best done with a generator specifically for calling printf. DONE
 * 2. CF graph printer and reader.
 * 3. Control flow analysis/data flow analysis optimizations.
 * 4. Peephole optimizations on generated code.
 * 5. Another intermediate representation: linear IR.
 * 6. Maybe pointers aren't necessary? Java doesn't use them
 * 7. Structs, classes...
 * 8. Concatenate string literals like C does.
 *
 *
 * TODO certain features are not yet supported in the lexer and parser. This is partly due to my laziness in managing large enums/arrays.
 * It would help if I wrote a script which took the list of tokens and specifying which are ops and so on, and output the relevant array code.
 *
 * - Separating function declaration and intitialization is a semantic issue (the syntax already supports this, even for variables).
 * - Support auto type
 * - Support pointers
 * - Support structs? Parsing is easy: struct id {list of "parameters" like function args} assigns the struct name to optional id, else anonymous
 * - missing operators == and !=
 *
 * TODO I check if a constant is 0 during division, but what about actual division by 0?
 *
 *
 */
#define _POSIX_C_SOURCE 2

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#include "b_minor_lexer.h"
#include "ast.h"
#include "arena.h"
#include "parser.h"
#include "vtype.h"
#include "sem_analyser.h"
#include "sym_registry.h"
#include "debug_utilities.h"

#define DEBUGBM(...) if(verbose){printf(__VA_ARGS__);}

/* for now: memory for ast is handled with an arena */
static struct mem_arena *arena = NULL; 
static struct ast_decls *program_ast = NULL;
/* a little pointless since it all gets free'd anyway, but experimenting with atexit() */
void cleanup(){
    if(program_ast != NULL){
        ast_decls_destroy(program_ast);
        program_ast = NULL;
    }
    if(arena != NULL){
        mem_arena_free(arena);
        arena = NULL;
    }
}
    
int main(int argc, char **argv){
    bool verbose = false;
    bool lex_verbose = false;
    bool parser_verbose = false;
    int c;
    char output_filename[101] = "compiled.s";
    char *input_filename = NULL;
    while((c = getopt(argc, argv, "plvo:")) != -1){
        switch(c){
            case 'l':
                lex_verbose = true;
                break;
            case 'v':
                verbose = true;
                break;
            case 'p':
                parser_verbose = true;
                break;
            case 'o':
                if(strlen(optarg) > 100){
                    fprintf(stderr, "Output filename too long.\n");
                    exit(1);
                }
                strcpy(output_filename, optarg);
                break;
            case '?':
                fprintf(stderr, "Supported: -v -o.");
                exit(1);
        }
    }
    /* TODO support processing multiple files (loop through each file)*/
    if (optind < argc) {
        if(input_filename){
            fprintf(stderr, "Too many files specified.");
            exit(1);
        }
        input_filename = argv[optind];
    }
    FILE *in_file;
    if (input_filename){
        in_file = fopen(input_filename, "r");
        if(!in_file){
            perror("fopen");
            exit(1);
        }
    }else{
        in_file = stdin;
    }
    /* lexing */
    char lexed_filename[]= "/tmp/debug_XXXXXX";
    make_lex_file(in_file, lexed_filename,lex_verbose);
    if(in_file && in_file != stdin){
        fclose(in_file);
    }
    DEBUGBM("Lexed successfully.\n");
    
    /* parsing */
    /* set up arena, ast and vtypes */
    arena = mem_arena_init();
    atexit(cleanup);
    ast_setup(arena);
    vtype_init();
    
    FILE *lexed_file = fopen(lexed_filename, "r");
    if(lexed_file == NULL){
        perror("fopen");
        exit(1);
    }
    
    program_ast = parse_program(lexed_file);
    fclose(lexed_file);
    if(remove(lexed_filename) != 0){
        perror("remove");
        exit(1);
    }
    DEBUGBM("Parsed succesfully.\n");
    if(parser_verbose){
        print_ast_decls(program_ast, stdout);
    }
    /* semantic analysis  */
    sym_registry_init();
    sem_analyse(program_ast);
    DEBUGBM("Passed type-checking.\n");
    
    /* control flow ( :( ) 
    struct control_flow_node *cf = cf_gen(program_ast);
    DEBUGBM("Created the control flow successfully: %p.\n", cf);
    
    /* code gen 
    auto compiled_code = code_gen(cf);
    DEBUGBM("Succesfully compiled!\n");
    
    
    FILE *out_file = fopen(output_filename, "w");
    if(!out_file){
        perror("couldn't open output file");
        exit(1);
    }
    
    fprintf(out_file, "%s", compiled_code->charr);
    fclose(out_file);
    return 0;*/
}
