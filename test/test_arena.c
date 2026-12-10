
/*
 * test_arena.c
 * I forgot to test this on its own. Basically just check blocks work correctly.
 */

#include "arena.c"
#include "inc_test.h"


static struct mem_arena *arena = NULL;


void setup_arena(){
    arena = mem_arena_init();
    cr_assert(arena != NULL);
}

void teardown_arena(){
    mem_arena_teardown(arena);
    arena = NULL;
}


TestSuite(arena_suite, .init = setup_arena, .fini = teardown_arena);

Test(arena_suite, alloc_one){
    char *data = mem_arena_alloc(arena, 16);
    cr_assert(data != NULL);
    cr_assert(arena->size == 1);
    cr_assert(arena->capacity == 2);
    cr_assert(ma_last_blk(arena) != NULL);
    cr_assert(arena->last_off == &arena->blks[0].data[0]);
    cr_assert(ma_last_blk(arena)->used == 16);
    cr_assert(ma_last_blk(arena)->size == _ARENA_BLKSZ);
    cr_assert(arena->last_alloc == 16);
}

Test(arena_suite, alloc_two){
    char *data1 = mem_arena_alloc(arena, 16);
    char *data2 = mem_arena_alloc(arena, 48);
    cr_assert(data1 != NULL);
    cr_assert(data2 != NULL);
    cr_assert(arena->size == 1);
    cr_assert(arena->last_off == &arena->blks[0].data[16]);
    cr_assert(ma_last_blk(arena)->used == 16+48);
    cr_assert(ma_last_blk(arena)->size == _ARENA_BLKSZ);
    cr_assert(arena->last_alloc == 48);
}


Test(arena_suite, alloc_large){
    char *data1 = mem_arena_alloc(arena, 10000);
    size_t actual_alloc = 10000;
    _ARENA_ALIGN(actual_alloc);
    cr_assert(ne(ptr, data1, NULL));
    cr_assert_eq(arena->size, 1);
    cr_assert_eq(arena->capacity, 2);
    cr_assert(eq(ptr, arena->last_off, &arena->blks[0].data[0]));
    cr_assert_eq(ma_last_blk(arena)->used, actual_alloc);
    cr_assert_eq(ma_last_blk(arena)->size, actual_alloc);
    cr_assert_eq(arena->last_alloc, actual_alloc);
}

Test(arena_suite, alloc_overflow){
    char *data1 = mem_arena_alloc(arena, 3000);
    char *data2 = mem_arena_alloc(arena, 3000);
    size_t actual_alloc = 3000;
    _ARENA_ALIGN(actual_alloc);
    cr_assert(ne(ptr, data1, NULL));
    cr_assert(ne(ptr, data2, NULL));
    cr_assert_eq(arena->size, 2);
    cr_assert_eq(arena->capacity, 2);
    cr_assert(eq(ptr, arena->last_off, &arena->blks[1].data[0]));
    cr_assert_eq(ma_last_blk(arena)->used, actual_alloc);
    cr_assert_eq(ma_last_blk(arena)->size, _ARENA_BLKSZ);
    cr_assert_eq(arena->last_alloc, actual_alloc);
}

Test(arena_suite, alloc_overflow_resize){
    char *data1 = mem_arena_alloc(arena, 3000);
    char *data2 = mem_arena_alloc(arena, 3000);
    char *data3 = mem_arena_alloc(arena, 3000);
    size_t actual_alloc = 3000;
    _ARENA_ALIGN(actual_alloc);
    cr_assert(ne(ptr, data1, NULL));
    cr_assert(ne(ptr, data2, NULL));
    cr_assert(ne(ptr, data3, NULL));
    cr_assert_eq(arena->size, 3);
    cr_assert_eq(arena->capacity, 4);
    cr_assert(eq(ptr, arena->last_off, &arena->blks[2].data[0]));
    cr_assert_eq(ma_last_blk(arena)->used, actual_alloc);
    cr_assert_eq(ma_last_blk(arena)->size, _ARENA_BLKSZ);
    cr_assert_eq(arena->last_alloc, actual_alloc);
}

Test(arena_suite, realloc_base){
    char *data1 = mem_arena_alloc(arena, 1000);
    data1 = mem_arena_realloc(arena, data1, 1000, 2000);
    size_t actual_alloc = 2000;
    _ARENA_ALIGN(actual_alloc);
    cr_assert(ne(ptr, data1, NULL));
    cr_assert_eq(arena->size, 1);
    cr_assert_eq(arena->capacity, 2);
    cr_assert(eq(ptr, arena->last_off, &arena->blks[0].data[0]));
    cr_assert_eq(ma_last_blk(arena)->used, actual_alloc);
    cr_assert_eq(ma_last_blk(arena)->size, _ARENA_BLKSZ);
    cr_assert_eq(arena->last_alloc, actual_alloc);
}


Test(arena_suite, realloc_empty){
    char *data = NULL;
    data = mem_arena_realloc(arena, data, 0, 16);
    cr_assert(data != NULL);
    cr_assert(arena->size == 1);
    cr_assert(arena->capacity == 2);
    cr_assert(ma_last_blk(arena) != NULL);
    cr_assert(arena->last_off == &arena->blks[0].data[0]);
    cr_assert(ma_last_blk(arena)->used == 16);
    cr_assert(ma_last_blk(arena)->size == _ARENA_BLKSZ);
    cr_assert(arena->last_alloc == 16);
}

Test(arena_suite, realloc_large){
    char *data1 = mem_arena_alloc(arena, 1000);
    cr_assert(ne(ptr, data1, NULL));
    size_t first_alloc = 1000;
    _ARENA_ALIGN(first_alloc);
    data1 = mem_arena_realloc(arena, data1, 1000, 5000);
    size_t actual_alloc = 5000;
    _ARENA_ALIGN(actual_alloc);
    cr_assert(ne(ptr, data1, NULL));
    cr_assert_eq(arena->size, 2);
    cr_assert_eq(arena->capacity, 2);
    cr_assert(eq(ptr, arena->last_off, &arena->blks[1].data[0]));
    cr_assert_eq(ma_last_blk(arena)->used, actual_alloc);
    cr_assert_eq(ma_last_blk(arena)->size, actual_alloc);
    cr_assert_eq(arena->last_alloc, actual_alloc);
}

Test(arena_suite, realloc_overflow){
    char *data1 = mem_arena_alloc(arena, 2500);
    cr_assert(ne(ptr, data1, NULL));
    char *data2 = mem_arena_alloc(arena, 1000);
    cr_assert(ne(ptr, data2, NULL));
    size_t first_alloc = 2500;
    _ARENA_ALIGN(first_alloc);
    size_t second_alloc = 1000;
    _ARENA_ALIGN(second_alloc);
    cr_assert_eq(arena->size, 1);
    cr_assert_eq(arena->capacity, 2);
    data2 = mem_arena_alloc(arena, 2500);
    size_t actual_alloc = 2500;
    _ARENA_ALIGN(actual_alloc);
    cr_assert_eq(arena->size, 2);
    cr_assert_eq(arena->capacity, 2);
    cr_assert(eq(ptr, arena->last_off, &arena->blks[1].data[0]));
    cr_assert_eq(ma_last_blk(arena)->used, actual_alloc);
    cr_assert_eq(ma_last_blk(arena)->size, _ARENA_BLKSZ);
    cr_assert_eq(arena->last_alloc, actual_alloc);   
}

Test(arena_suite, alloc_on_exactly_full_block){
    /* fill to exactly a block, then allocate a little more */
    for (int i = 0; i < 256; i++) {
        mem_arena_alloc(arena, 16);
    }
    char *data = mem_arena_calloc(arena, 40, sizeof(char));
    cr_assert(ne(ptr, data, NULL));
    cr_assert_eq(arena->size, 2);
    cr_assert_eq(arena->capacity, 2);   
}

Test(arena_suite, realloc_smaller_then_larger){
    char *expected = "this is a random sentence to check overwriting";
    size_t len = strlen(expected) + 1;
    
    char *a = mem_arena_alloc(arena, len);
    cr_assert(ne(ptr, a, NULL));
    memcpy(a, expected, len);
    a = mem_arena_realloc(arena, a, len, 16);
    a = mem_arena_realloc(arena, a, 16, len);
    a[15] = '\0';
    cr_assert(eq(str, a, "this is a rando"));
}

Test(arena_suite, realloc_check_overwrite){
    char *expected = "this is a random sentence to check overwriting";
    size_t len = strlen(expected) + 1;

    char *a = mem_arena_alloc(arena, len);
    cr_assert(ne(ptr, a, NULL));
    memcpy(a, expected, len);
    char *b = mem_arena_alloc(arena, 128);
    cr_assert(ne(ptr, b, NULL));
    memset(b, 'B', 128);
    char *c = mem_arena_realloc(arena, a, len, 128);
    cr_assert(ne(ptr, c, NULL));
    cr_assert(eq(str, c, expected));
}

Test(arena_suite, realloc_shrink_then_realloc_grow){
    char *expected = "this is a random sentence to check overwriting";
    size_t len = strlen(expected) + 1;
    
    char *a = mem_arena_alloc(arena, len);
    cr_assert(ne(ptr, a, NULL));
    memcpy(a, expected, len);
    a = mem_arena_realloc(arena, a, len, 16);
    char *b = mem_arena_alloc(arena, 64);
    cr_assert(ne(ptr, b, NULL));
    memset(b, 'B', 64);
    a = mem_arena_realloc(arena, a, 16, len);
    cr_assert(ne(ptr, a, NULL));
    a[15] = '\0';
    cr_assert(eq(str, a, "this is a rando"));
}