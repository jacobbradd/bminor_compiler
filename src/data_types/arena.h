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
struct mem_arena {
    size_t used;
    uint8_t *data;
};
struct mem_arena *mem_arena_init();
void *mem_arena_alloc(struct mem_arena *arena, size_t size);
void *mem_arena_calloc(struct mem_arena *arena, size_t number, size_t size);
void mem_arena_free(struct mem_arena *arena);



#endif
