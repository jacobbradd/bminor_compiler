/*
 * scratch.h
 * helper data structure to allocate scratch space
 * this is strictly a singleton... should be careful
 */
 
#include <stddef.h>

struct scr_sp {
    void **list;
    size_t size;
    size_t capacity;
};

struct scr_sp *scratch_init();
void scratch_teardown(struct scr_sp *scratch);
void scratch_push(struct scr_sp *scratch, void *item);
