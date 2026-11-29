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
 
#ifndef _ARENA_MAXALIGN
#define _ARENA_MAXALIGN (size_t)(2*sizeof(void*))
#endif

#ifndef _ARENA_ALIGN
#define _ARENA_ALIGN(x) do {(x) = ((x + (_ARENA_MAXALIGN - 1)) & ~(_ARENA_MAXALIGN - 1));} while(0)
#endif

#ifndef _ARENA_BLKSZ
#define _ARENA_BLKSZ (32*1024)
#endif 

struct mem_arena *mem_arena_init(){
    struct mem_arena *arena = calloc(1, sizeof(*arena));
    if(arena == NULL){
        return NULL;
    }
    arena->used = 0;
    arena->data = (uint8_t *)malloc(_ARENA_BLKSZ);
    if(arena->data == NULL){
        free(arena);
        return NULL;
    }
    return arena;
}


void *mem_arena_alloc(struct mem_arena *arena, size_t size){
    if(size > _ARENA_BLKSZ){
        return NULL;
    }
    _ARENA_ALIGN(size);
    if(arena->used > _ARENA_BLKSZ-size){
        fprintf(stderr, "Failed to alloc arena!!!!\nArena used up %zu space!\n", arena->used);
        exit(1);
        return NULL;
    }
    size_t cur = arena->used;
    arena->used += size;
    return &arena->data[cur];
}

void *mem_arena_calloc(struct mem_arena *arena, size_t number, size_t size){
    if(size != 0 && number > SIZE_MAX/size){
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

void mem_arena_dealloc(struct mem_arena *arena, size_t size){
    if(size > arena->used){
        fprintf(stderr, "Tried to dealloc more than what was allocated.\n");
        exit(1);
    }
    arena->used -= size;
}

void mem_arena_free(struct mem_arena *arena){
    if(arena == NULL){
        return;
    }
    if(arena->data != NULL){
        free(arena->data);
    }
    free(arena);
}