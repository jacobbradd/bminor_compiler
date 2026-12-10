/*
 * scratch.c
 */
#include "scratch.h"
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <stddef.h>

struct scr_sp *scratch_init(){
    struct scr_sp *scratch = calloc(1, sizeof(*scratch));
    if(scratch == NULL){
        perror("calloc");
        exit(1);
    }
    scratch->list = malloc(4 * sizeof(scratch->list));
    if(scratch->list == NULL){
        perror("malloc");
        exit(1);
    }
    scratch->capacity = 4;
    return scratch;
}
void scratch_teardown(struct scr_sp *scratch){
    assert(scratch != NULL && scratch->list != NULL);
    free(scratch->list);
    free(scratch);
    scratch = NULL;
}

void scratch_push(struct scr_sp *scratch, void *item){
    assert(scratch != NULL && scratch->list != NULL);
    if(scratch->size == scratch->capacity){
        scratch->capacity *= 2;
        scratch->list = realloc(scratch->list, scratch->capacity * sizeof(*scratch->list));
        if(scratch->list == NULL){
            perror("realloc");
            exit(1);
        }
    }
    scratch->list[scratch->size] = item;
    scratch->size++;
}