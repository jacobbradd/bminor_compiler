#ifndef __CODE_GEN_H
#define __CODE_GEN_H
#include "string_t.h"
struct control_flow_node;

string *code_gen(struct control_flow_node *cf);

#endif