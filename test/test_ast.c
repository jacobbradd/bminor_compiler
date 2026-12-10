
/*
 * test_ast.c
 * This just tests that ast_stmts and ast_decls are done right,
 * because the rest are quite boring constructors.
 * TODO make vtype tests because these are completely new
 * TODO test the alist stuff which is new
 */


#include "ast.h"
#include "arena.h"
#include <criterion/criterion.h>
#include <criterion/new/assert.h>
#include <criterion/redirect.h>
#include <stdio.h>


static struct mem_arena *arena = NULL;
static struct ast_decls *decls = NULL;
static struct ast_stmts *stmts = NULL;

void setup_arena(){
    arena = mem_arena_init();
    ast_setup(arena);
}

void teardown_arena(){
    mem_arena_teardown(arena);
    arena = NULL;
    ast_teardown();
}

void setup_decls(){
    setup_arena();
    decls = ast_decls_init();
    if(!decls){
        fprintf(stderr, "Failed to set up decls\n");
        exit(1);
    }
}
void teardown_decls(){
    teardown_arena();
    ast_decls_destroy(decls);    
}

TestSuite(ast_decl_suite, .init = setup_decls, .fini = teardown_decls);

Test(ast_decl_suite, lit_int_decl_test){
    ast_decls_push_nonfn(decls, "test1", create_vtype_prim(VTYPE_INT), create_expr_lit_int(5));
    struct ast_decl* res = ast_decls_get(decls);
    cr_assert(eq(int, res->val->lit_int, 5));
    cr_assert(eq(str, res->id, "test1"));
    cr_assert(eq(int, res->type, VTYPE_INT));
}

Test(ast_decl_suite, lit_string_decl_test){
    ast_decls_push_nonfn(decls, "hello", create_vtype_prim(VTYPE_STRING), create_expr_lit_string("world"));
    struct ast_decl* res = ast_decls_get(decls);
    cr_assert(eq(str, res->id, "hello"));
    cr_assert(eq(str, res->val->lit_string, "world"));
    cr_assert(eq(int, res->type, VTYPE_STRING));
}

Test(ast_decl_suite, navigate_decls){    
    ast_decls_push_nonfn(decls, "test1", 0, NULL);
    ast_decls_push_nonfn(decls, "test2", 0, NULL);
    struct ast_alist *args = ast_alist_init();
    char argnames[3][5] = {"arg1","arg2","arg3"};
    for(int i = 0; i < 3; i++){
        ast_alist_push(args, argnames[i], 0);
    }
    ast_decls_push_fn(decls, "test3", 0, args, NULL);
    struct ast_decl *res = ast_decls_get(decls);
    cr_assert(eq(ptr, res, &decls->decl_list[0]));
    cr_assert(eq(str, res->id, "test1"));
    ast_decls_next(decls);
    res = ast_decls_get(decls);
    cr_assert(eq(ptr, res, &decls->decl_list[1]));
    cr_assert(eq(str, res->id, "test2"));
    ast_decls_next(decls);
    res = ast_decls_get(decls);
    cr_assert(eq(ptr, res, &decls->decl_list[2]));
    cr_assert(eq(str, res->id, "test3"));
    cr_assert(eq(str, ast_alist_get(res->fn.args, 1)->id, "arg2"));
}
Test(ast_decl_suite, get_empty){    
    cr_assert(eq(ptr, NULL, ast_decls_get(decls)));
}
Test(ast_decl_suite, scroll_past){    
    ast_decls_push_nonfn(decls, "test1", 0, NULL);
    ast_decls_next(decls);
    ast_decls_next(decls);
    cr_assert(eq(ptr, NULL, ast_decls_get(decls)));
    ast_decls_reset(decls);
    cr_assert(eq(ptr, &decls->decl_list[0], ast_decls_get(decls)));
}
Test(ast_decl_suite, resize_test){
    char tests[12][3] = {"01","02","03","04","05","06","07","08","09","10","11","12"};
    for(int i = 0; i < 12; i++){
        ast_decls_push_nonfn(decls, tests[i], 0, NULL);
    }
    for(int i = 0; i < 9; i++){
        ast_decls_next(decls);
    }
    struct ast_decl *res = ast_decls_get(decls);
    cr_assert(eq(str, res->id, "10"));
    ast_decls_reset(decls);
    for(int i = 0; i < 6; i++){
        ast_decls_next(decls);
    }
    res = ast_decls_get(decls);
    cr_assert(eq(str, res->id, "07"));
    ast_decls_reset(decls);
}

void setup_stmts(){
    setup_arena();
    stmts = ast_stmts_init();
    if(!stmts){
        fprintf(stderr, "Failed to set up stmts\n");
        exit(1);
    }
}
void teardown_stmts(){
    teardown_arena();
    ast_stmts_destroy(stmts);    
}

TestSuite(ast_stmt_suite, .init = setup_stmts, .fini = teardown_stmts);

Test(ast_stmt_suite, get_empty){    
    cr_assert(eq(ptr, NULL, ast_stmts_get(stmts)));
}


Test(ast_stmt_suite, navigate_stmts){    
    ast_stmts_push(stmts, create_stmt_decl(create_decl_nonfn("test1", 0, NULL)));
    ast_stmts_push(stmts, create_stmt_decl(create_decl_nonfn("test2", 0, NULL)));
    ast_stmts_push(stmts, create_stmt_decl(create_decl_nonfn("test3", 0, NULL)));
    struct ast_stmt *res = ast_stmts_get(stmts);
    cr_assert(eq(ptr, res, stmts->stmt_list[0]));
    cr_assert(eq(str, res->decl->id, "test1"));
    ast_stmts_next(stmts);
    res = ast_stmts_get(stmts);
    cr_assert(eq(ptr, res, stmts->stmt_list[1]));
    cr_assert(eq(str, res->decl->id, "test2"));
    ast_stmts_next(stmts);
    res = ast_stmts_get(stmts);
    cr_assert(eq(ptr, res, stmts->stmt_list[2]));
    cr_assert(eq(str, res->decl->id, "test3"));
}

Test(ast_stmt_suite, scroll_past){    
    ast_stmts_push(stmts, create_stmt_decl(create_decl_nonfn("test1", 0, NULL)));
    ast_stmts_next(stmts);
    ast_stmts_next(stmts);
    cr_assert(eq(ptr, NULL, ast_stmts_get(stmts)));
    ast_stmts_reset(stmts);
    cr_assert(eq(ptr, stmts->stmt_list[0], ast_stmts_get(stmts)));
}
Test(ast_stmt_suite, resize_test){
    char tests[12][3] = {"01","02","03","04","05","06","07","08","09","10","11","12"};
    for(int i = 0; i < 12; i++){
    ast_stmts_push(stmts, create_stmt_decl(create_decl_nonfn(tests[i], 0, NULL)));
    }
    for(int i = 0; i < 9; i++){
        ast_stmts_next(stmts);
    }
    struct ast_stmt *res = ast_stmts_get(stmts);
    cr_assert(eq(str, res->decl->id, "10"));
    ast_stmts_reset(stmts);
    for(int i = 0; i < 6; i++){
        ast_stmts_next(stmts);
    }
    res = ast_stmts_get(stmts);
    cr_assert(eq(str, res->decl->id, "07"));
    ast_stmts_reset(stmts);
}