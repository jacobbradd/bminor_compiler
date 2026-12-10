/*
 * test_symbol.c
 * Tests symbol.h and sym_registry.h interfaces alone.
 * sym_registry is a simple dynamic array, so not too much to test.
 */

#include "inc_test.h"

#include "vtype.h"
#include "symbol.c"
#include "sym_registry.c"

void setup(){
    sym_registry_init();
    cr_assert(sym_registry_is_initialised());
}

void teardown(){
    sym_registry_teardown();
    cr_assert_eq(sym_registry_is_initialised(), false);
}

TestSuite(symbol_suite, .init = setup, .fini = teardown);

Test(symbol_suite, reg_one_symb){
    register_symbol("var", VTYPE_INT, LOC_LOCAL);
    cr_assert_eq(sreg->size, 1);
    cr_assert_eq(get_symbol_loc(1), LOC_LOCAL);
    cr_assert(ne(ptr, get_symbol_name(1), NULL));
    cr_assert(eq(str,get_symbol_name(1), "var"));
}

Test(symbol_suite, try_get_on_empty, .signal = SIGABRT){
    get_symbol(1);
}

Test(symbol_suite, try_get_invalid, .signal = SIGABRT){
    register_symbol("var", VTYPE_INT, LOC_GLOBAL);
    get_symbol(0);
}

Test(symbol_suite, reg_a_lot_of_symbs){
    for(int i =0; i < 2000; i++){
        register_symbol("var", VTYPE_INT, LOC_LOCAL);
    }
    cr_assert_eq(sreg->size, 2000);
    cr_assert_eq(sreg->capacity, 2048);
    cr_assert_eq(get_symbol_loc(100), LOC_LOCAL);
    cr_assert(ne(ptr, get_symbol_name(100), NULL));
    cr_assert(eq(str,get_symbol_name(100), "var"));
}
