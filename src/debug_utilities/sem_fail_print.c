#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>

void sem_fail_print(const char * err, ...){
    va_list args;
    va_start(args, err);
    fprintf(stderr, "Semantic fail: ");
    vfprintf(stderr, err, args);
    fprintf(stderr, "\n");
    exit(1);
}

