/*
 * arena.h
 * In the end I didn't like recursively freeing the ast tree, 
 * or figuring out how to do it in an interative manner,
 * so here's an arena data structure.
 * Reference: https://www.gingerbill.org/article/2019/02/08/memory-allocation-strategies-002/
 *
 */
#ifndef __ARENA_H
#define __ARENA_H
#include <stddef.h>
#include <stdint.h>

struct mem_block {
    uint8_t *data;
    size_t used;
    size_t size;
};

struct mem_arena {
    struct mem_block *blks;
    size_t size;
    size_t capacity;
    void *last_off;
    size_t last_alloc;
};
struct mem_arena *mem_arena_init();
void *mem_arena_alloc(struct mem_arena *arena, size_t size);
/* TODO either don't realloc at all, or add metadata for old_alloc */
void *mem_arena_realloc(struct mem_arena *arena, void *buf, size_t old_alloc, size_t new_alloc);
void *mem_arena_calloc(struct mem_arena *arena, size_t number, size_t size);
void mem_arena_free(struct mem_arena *arena);
void mem_arena_teardown(struct mem_arena *arena);



#endif
