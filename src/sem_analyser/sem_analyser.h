

#ifndef __SEM_ANALYSER_H
#define __SEM_ANALYSER_H

struct ast_decls;
void sem_analyse(struct ast_decls *ast, struct type_registry *_reg);

#endif
