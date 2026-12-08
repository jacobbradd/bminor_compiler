#ifndef __DEBUG_UTILITIES_H
#define __DEBUG_UTILITIES_H
struct ast_expr;

void print_ast_expr(struct ast_expr *expr, bool to_error);
void parser_fail_print(const char * err, ...);
void sem_fail_print(const char * err, ...);


#endif