/*
 * test_vtype.c
 * Tests the interface given in vtype.h, and makes sure
 * the ids are being uniquely assigned correctly.
 * Mainly test that arg_list works, and array and function types work.
 */

#include "vtype.c"
#include "type_registry.c"
#include "inc_test.h"

void setup(){
    vtype_init();
    cr_assert(ne(ptr, reg, NULL));
    cr_assert(ne(ptr, arg_arena, NULL));
}

void teardown(){
    vtype_teardown();
}

TestSuite(vtype_suite, .init=setup, .fini = teardown);

Test(vtype_suite, register_a_type){
    type_id tid = create_vtype_arr(5, VTYPE_INT);
    cr_assert_eq(tid, 8);
    cr_assert_eq(reg->size, 8);
    cr_assert_eq(get_type_prim(tid), VTYPE_ARR);
    cr_assert(vtype_is_arr(tid));
}

Test(vtype_suite, same_or_diff_type){
    type_id tid1 = create_vtype_arr(5, VTYPE_INT);
    type_id tid2 = create_vtype_arr(5, VTYPE_INT);
    cr_assert_eq(tid1, tid2);
    type_id tid3 = create_vtype_arr(6, VTYPE_INT);
    cr_assert(ne(int, tid3, tid2));
    type_id tid4 = create_vtype_arr(7, VTYPE_INT);
    tid4 = create_vtype_arr(5, VTYPE_INT);
    cr_assert_eq(tid4, tid2);
    cr_assert(eq(int, tid3, 9));
    
}


Test(vtype_suite, make_an_arg){
    type_id tid = create_vtype_arr(5, VTYPE_INT);
    cr_assert_eq(tid, 8);
    cr_assert_eq(reg->size, 8);
    cr_assert_eq(get_type_prim(tid), VTYPE_ARR);
    
    struct arg_list *al = arg_list_init();
    cr_assert_eq(al->size, 0);
    cr_assert_eq(al->capacity, 0);
    arg_list_push(al, tid);
    cr_assert(eq(int, al->size, 1));
    cr_assert(eq(int, arg_list_get(al, 0), tid));
    cr_assert(eq(int, get_type_prim(arg_list_get(al, 0)), VTYPE_ARR)); 
}

Test(vtype_suite, make_fn_empty_args){
    struct arg_list *al = arg_list_init();
    cr_assert(ne(ptr, al, NULL));
    type_id tid = create_vtype_fn(al, VTYPE_VOID);
    cr_assert_eq(tid, 8);
    cr_assert_eq(get_type_prim(tid), VTYPE_FN);
    cr_assert_eq(get_type_fn_args(tid)->size, 0);
    cr_assert_eq(get_type_fn_ret(tid), VTYPE_VOID);
}


Test(vtype_suite, make_fn_one_arg){
    struct arg_list *al = arg_list_init();
    cr_assert(ne(ptr, al, NULL));
    type_id tid = create_vtype_fn(al, VTYPE_VOID);
    cr_assert_eq(tid, 8);
    cr_assert_eq(get_type_prim(tid), VTYPE_FN);
    cr_assert_eq(get_type_fn_args(tid)->size, 0);
    cr_assert_eq(get_type_fn_ret(tid), VTYPE_VOID);
}


Test(vtype_suite, make_fn_make_three_arg){
    struct arg_list *al = arg_list_init();
    type_id tid1 = create_vtype_arr(5, VTYPE_INT);
    type_id tid2 = create_vtype_arr(6, VTYPE_INT);
    type_id tid3 = create_vtype_arr(7, VTYPE_INT);
    arg_list_push(al, tid1);
    arg_list_push(al, tid2);
    arg_list_push(al, tid3);
    
    cr_assert(ne(ptr, al, NULL));
    cr_assert(eq(int, al->size, 3));
    cr_assert(eq(int, al->capacity, 4));
    type_id tid = create_vtype_fn(al, VTYPE_INT);
    cr_assert_eq(tid, 11);
    cr_assert_eq(get_type_prim(tid), VTYPE_FN);
    cr_assert(vtype_is_fn(tid));
    cr_assert_eq(get_type_fn_args(tid)->size, 3);
    cr_assert_eq(get_type_fn_ret(tid), VTYPE_INT);
    cr_assert_eq(reg->size, 11);
    /* test two identical arg lists give same tid */
    struct arg_list *al2 = arg_list_init();
    arg_list_push(al2, tid1);
    arg_list_push(al2, tid2);
    arg_list_push(al2, create_vtype_arr(7, VTYPE_INT));
    type_id tid4= create_vtype_fn(al2, VTYPE_INT);
    cr_assert_eq(tid, tid4);
     
    /* test reordered arg list give diff tid */
    struct arg_list *al3 = arg_list_init();
    arg_list_push(al3, tid1);
    arg_list_push(al3, tid3);
    arg_list_push(al3, tid2);
    type_id tid5 = create_vtype_fn(al3, VTYPE_INT);
    cr_assert(ne(int,tid, tid5));
    
    /* test almost identical arg lists give different tid */
    struct arg_list *al4 = arg_list_init();
    arg_list_push(al4, tid1);
    arg_list_push(al4, tid2);
    arg_list_push(al4, create_vtype_arr(8, VTYPE_INT));
    type_id tid6 = create_vtype_fn(al4, VTYPE_INT);
    cr_assert(ne(int,tid, tid6));
    
    cr_assert(eq(int, reg->size-7, 7));
}