/*
 * arena.c
 * TODO look at https://nullprogram.com/blog/2023/09/27/
 */
 
 
#include "arena.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <assert.h>
 
#ifndef _ARENA_MAXALIGN
#define _ARENA_MAXALIGN (size_t)(2*sizeof(void*))
#endif

#ifndef _ARENA_ALIGN
#define _ARENA_ALIGN(x) do {(x) = ((x + (_ARENA_MAXALIGN - 1)) & ~(_ARENA_MAXALIGN - 1));} while(0)
#endif

#ifndef _ARENA_BLKSZ
#define _ARENA_BLKSZ (4 << 10)
#endif 



/* == helpers == */

static inline struct mem_block *ma_last_blk(struct mem_arena *arena){
    assert(arena != NULL && arena->size > 0);
    return &arena->blks[arena->size-1];
}

static inline void *ma_cur_offset(struct mem_arena *arena){
    assert(arena != NULL && arena->size > 0);
    struct mem_block *cur = ma_last_blk(arena);
    return &cur->data[cur->used];
}

static void mem_arena_resize(struct mem_arena *arena){
    assert(arena!= NULL && arena->size >= arena->capacity);
    size_t new_cap = arena->capacity ? 2 * arena->capacity : 2;
    arena->blks = realloc(arena->blks, new_cap * sizeof(*arena->blks));
    if(arena->blks == NULL){
        perror("realloc");
        exit(1);
    }
    arena->capacity = new_cap;
}
static void ma_resize_last_blk(struct mem_arena *arena, size_t size){
    assert(arena->size > 0 && "ma_resize_last_blk: zero size"); 
    struct mem_block *cur = ma_last_blk(arena);
    cur->data = realloc(cur->data, size * sizeof(*cur->data));
    if(cur->data == NULL){
        perror("realloc");
        exit(1);
    }
    cur->size = size;
}

static void mem_arena_new_blk(struct mem_arena *arena, size_t size){   
    assert(arena != NULL);
    if(size < _ARENA_BLKSZ){
        size = _ARENA_BLKSZ;
    }
    if(arena->size == arena->capacity){
        mem_arena_resize(arena);
    }
    if(arena->size > 0 && ma_last_blk(arena)->used == 0){
        if(size > ma_last_blk(arena)->size){
            ma_resize_last_blk(arena, size);
        }
        return;
    }
    struct mem_block *cur = &arena->blks[arena->size];
    cur->data = malloc(size*sizeof(*cur->data));
    if(cur->data == NULL){
        perror("malloc");
        exit(1);
    }
    cur->used = 0;
    cur->size = size;
    arena->size++;
}

static void ma_teardown_blks(struct mem_arena *arena){
    assert(arena != NULL);
    for(int blk = 0; blk < arena->size; blk++){
        if(arena->blks[blk].data != NULL){
            free(arena->blks[blk].data);
        }
    }
    free(arena->blks);
}


/* == interface == */

struct mem_arena *mem_arena_init(){
    struct mem_arena *arena = calloc(1, sizeof(*arena));
    if(arena == NULL){
        perror("calloc");
        exit(1);
    }
    arena->size = 0;
    arena->capacity = 0;
    return arena;
}

void *mem_arena_alloc(struct mem_arena *arena, size_t size){
    assert(arena != NULL);
    _ARENA_ALIGN(size);
    void *cur_off;
    if(arena->size == 0 || size > _ARENA_BLKSZ 
    || ma_last_blk(arena)->used > _ARENA_BLKSZ-size){
        mem_arena_new_blk(arena, size);
    }
    cur_off = ma_cur_offset(arena);
    struct mem_block *cur_blk = ma_last_blk(arena);
    cur_blk->used += size;
    arena->last_off = cur_off;
    arena->last_alloc = size;
    return cur_off;
}

/* TODO either don't realloc at all, or add metadata for old_alloc */
void *mem_arena_realloc(struct mem_arena *arena, void *buf, size_t old_alloc, size_t new_alloc){
    assert(arena != NULL);
    _ARENA_ALIGN(old_alloc);
    _ARENA_ALIGN(new_alloc);
    if(buf == NULL){
        return mem_arena_alloc(arena, new_alloc);
    }
    struct mem_block *cur_blk = ma_last_blk(arena);
    /* try to reuse data or else reserve new */
    assert(cur_blk->used >= arena->last_alloc);
    if(arena->last_off == buf && cur_blk->used - arena->last_alloc + new_alloc <= cur_blk->size){
        cur_blk->used = cur_blk->used - arena->last_alloc + new_alloc;
        arena->last_alloc = new_alloc;
        return buf;
    }
    if(new_alloc <= old_alloc){
        return buf;
    }
    void *res = mem_arena_alloc(arena, new_alloc);
    if(res == NULL){
        return NULL;
    }
    memcpy(res, buf, old_alloc);
    return res;
}

void *mem_arena_calloc(struct mem_arena *arena, size_t number, size_t size){
    if (size != 0 && number > SIZE_MAX/size){
        return NULL;
    }
    size_t total = number*size;
    void *res = mem_arena_alloc(arena, total);
    if(res == NULL){
        return NULL;
    }
    memset(res, 0, total);
    return res;
}

void mem_arena_free(struct mem_arena *arena){
    mem_arena_teardown(arena);
}


void mem_arena_teardown(struct mem_arena *arena){
    if(arena == NULL){
        return;
    }
    ma_teardown_blks(arena);
    free(arena);
}