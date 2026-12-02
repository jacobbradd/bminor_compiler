#include "parser_internal.h"
#include "token_stream.h"
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>

void parser_fail_print(const char * err, ...){
    va_list args;
    va_start(args, err);
    fprintf(stderr, "Parser fail: ");
    vfprintf(stderr, err, args);
    token_stream_print_last_ten();
    exit(1);
}
