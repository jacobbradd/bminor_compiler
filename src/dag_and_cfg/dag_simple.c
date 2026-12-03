#include "ast.h"
#include "dag_simple.h"
#include <stdio.h>
#include <stdlib.h>
struct dag_node *_dagify_expr_helper(struct dag_node **root, struct ast_expr *expr);
unsigned get_type_size(struct ast_vtype *type);
struct dag_node *_check_dag_exists(struct dag_node *root, struct dag_node *new_dag);
void _insert_dag_or_replace(struct dag_node **root, struct dag_node **new_dag);


void print_dag(struct dag_node *d){
    if(!d) return;
    switch(d->kind){
        case DAG_DEREF:
            printf("DEREF(");
            print_dag(d->left);
            printf(")");
            break;
        case DAG_FN_CALL:
            printf("FN(");
            print_dag(d->left);
            if(d->right) {
                auto goer = d->right;
                while(goer){
                    printf(",");
                    print_dag(goer->left);
                    goer = goer->right;
                }
            }
            printf(")");
            break;
        case DAG_INCREMENT:
            printf("INC(");
            print_dag(d->left);
            printf(")");
            break;
        case DAG_DECREMENT:
            printf("DEC(");
            print_dag(d->left);
            printf(")");
            break;
        case DAG_NOT:
            printf("LOGNOT(");
            print_dag(d->left);
            printf(")");
            break;
        case DAG_BITNOT:
            printf("BITNOT(");
            print_dag(d->left);
            printf(")");
            break;
        case DAG_NEGATION:
            printf("NEG(");
            print_dag(d->left);
            printf(")");
            break;
        case DAG_MULT:
            printf("MUL(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_MOD:
            printf("MUL(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_DIV:
            printf("DIV(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_PLUS:
            printf("ADD(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_MINUS:
            printf("SUB(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_LESS:
            printf("LESS(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_GREATER:
            printf("MORE(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_LEQ:
            printf("LEQ(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_GEQ:
            printf("GEQ(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_EQUALITY:
            printf("EQ(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_INEQUALITY:
            printf("NEQ(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_BITAND:
            printf("BITAND(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_BITXOR:
            printf("BITXOR(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");
            break;
        case DAG_BITOR:
            printf("BITOR(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");

            break;
        case DAG_AND:
            printf("LOGAND(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");

            break;
        case DAG_OR:
            printf("LOGOR(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");

            break;
        case DAG_ASSIGN:
            printf("ASSIGN(");
            print_dag(d->left);
            printf(",");
            print_dag(d->right);
            printf(")");

            break;
        case DAG_FN_ARG:

            break;
        case DAG_NAME:
            printf("%s", d->name);
            break;
        case DAG_LIT_BOOL:
            printf("%s", d->lit_int ? "true" : "false");

            break;
        case DAG_LIT_INT:
            printf("%d", d->lit_int);


            break;
        case DAG_LIT_CHAR:
            printf("%c", d->lit_int);

            break;
        case DAG_LIT_STRING:
            printf("%s", d->lit_string);
            break;
        case DAG_ARR_MEMBER:
            break;
        default:
            break;
    }
}

/* returns size in quad words */
unsigned get_type_size(struct ast_vtype *type){
    switch(type->kind){
        case VTYPE_BOOL:
        case VTYPE_CHAR:
        case VTYPE_INT:
        case VTYPE_STRING:
            return 1;
        case VTYPE_ARRAY:
            return type->arr_sz * get_type_size(type->subtype);
        default:
            fprintf(stderr, "WARNING: Calling type size of VOID or FN.\n");
            return 0;
    }
}

struct dag_node *_check_dag_exists(struct dag_node *root, struct dag_node *new_dag){

    /*
     * Checks if a literal already exists. But I think I won't use this after all.
     */
    while(root)
    {
        if(root->left == new_dag->left && root->right == new_dag->right && root->kind == new_dag->kind){
            if(root->kind == DAG_LIT_BOOL || root->kind == DAG_LIT_CHAR || root->kind == DAG_LIT_INT){
                if(root->lit_int == new_dag->lit_int){
                    return root;
                }
            }else if(root->kind == DAG_LIT_STRING){
                if(root->lit_string == new_dag->lit_string){
                    return root;
                }
            }else if(root->kind == DAG_NAME){
                if(root->name == new_dag->name){
                    return root;
                }
            }else{
                return root;
            }
        }
        root = root->next;
    }
    return 0;
}

void _insert_dag_or_replace(struct dag_node **root, struct dag_node **new_dag){
    /*
     * Value numbering: look for node if already exists and reuse.
     *
     */
    auto found_d = _check_dag_exists(*root, *new_dag);
    if(found_d){
       free(*new_dag);
       *new_dag = found_d;
    }else{
        /* TODO use a dynamic array for decls and stmts */
        if(*root == 0){
            *root = *new_dag;
        }else{
            auto goer = *root;
            while(goer->next) goer = goer->next;
            goer->next = *new_dag;
        }
    }
}

void _dag_constant_fold(struct dag_node *dag, struct dag_node **l, struct dag_node **r){

    /*
     * extremely basic constant folding
     * NOTE that there can be dead leaves due to conflicting with val-numbering
     * NOTE for future: find a canonical ordering for commutative operations
     */

    switch(dag->kind){
        case DAG_NOT:
            if((*l)->kind == DAG_LIT_BOOL){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = 1 - (*l)->lit_int;
                (*l)=0;
                dag->ershov = 1;
            }break;
        case DAG_BITNOT:
            if((*l)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                dag->lit_int = ~((*l)->lit_int);
                (*l)=0;
                dag->ershov = 1;
            }break;
        case DAG_NEGATION:
            if((*l)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                dag->lit_int = -((*l)->lit_int);
                (*l)=0;
                dag->ershov = 1;
            }break;
        case DAG_MULT:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                dag->lit_int = ((*l)->lit_int) * ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_MOD:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                if((*r)->lit_int == 0){
                    fprintf(stderr, "Fail: modulo by 0.\n");
                    exit(1);
                }
                dag->lit_int = ((*l)->lit_int) % ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_DIV:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                if((*r)->lit_int == 0){
                    fprintf(stderr, "Fail: division by 0.\n");
                    exit(1);
                }
                dag->lit_int = ((*l)->lit_int) / ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_PLUS:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                dag->lit_int = ((*l)->lit_int) + ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_MINUS:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                dag->lit_int = ((*l)->lit_int) - ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_LESS:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) < ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_GREATER:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) > ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_GEQ:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) >= ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_LEQ:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) <= ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_EQUALITY:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) == ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }if((*l)->kind == DAG_LIT_CHAR && (*r)->kind == DAG_LIT_CHAR){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) == ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_INEQUALITY:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) != ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }if((*l)->kind == DAG_LIT_CHAR && (*r)->kind == DAG_LIT_CHAR){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) != ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_BITAND:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                dag->lit_int = ((*l)->lit_int) & ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_BITXOR:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                dag->lit_int = ((*l)->lit_int) ^ ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_BITOR:
            if((*l)->kind == DAG_LIT_INT && (*r)->kind == DAG_LIT_INT){
                dag->kind = DAG_LIT_INT;
                dag->lit_int = ((*l)->lit_int) | ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_OR:
            if((*l)->kind == DAG_LIT_BOOL && (*r)->kind == DAG_LIT_BOOL){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) || ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        case DAG_AND:
            if((*l)->kind == DAG_LIT_BOOL && (*r)->kind == DAG_LIT_BOOL){
                dag->kind = DAG_LIT_BOOL;
                dag->lit_int = ((*l)->lit_int) && ((*r)->lit_int);
                (*l)=0;
                (*r)=0;
                dag->ershov = 1;
            }break;
        default:
    }
}


struct dag_node *_dagify_expr_arr_access_helper(struct dag_node **root, struct ast_expr *expr){
    if(expr->kind == EXPR_ARR_ACCESS && expr->left->kind == EXPR_ARR_ACCESS){
        struct dag_node* new_dag = calloc(1, sizeof(*new_dag));
        new_dag->kind = DAG_PLUS;
        new_dag->left = _dagify_expr_arr_access_helper(root, expr->left);
        new_dag->right = calloc(1, sizeof(struct dag_node));
        new_dag->right->kind = DAG_MULT;
        new_dag->right->left = _dagify_expr_helper(root, expr->right);
        new_dag->right->right = calloc(1, sizeof(struct dag_node));
        new_dag->right->right->kind = DAG_LIT_INT;
        new_dag->right->right->ershov = 1;
        new_dag->right->right->lit_int = get_type_size(expr->type);
        new_dag->right->right->type = create_ast_vtype_normal(VTYPE_INT);
        new_dag->right->type = create_ast_vtype_normal(VTYPE_INT);
        new_dag->type = create_ast_vtype_normal(VTYPE_INT);
        new_dag->right->ershov = new_dag->right->right->ershov + (new_dag->right->right->ershov == 1);
        new_dag->ershov = new_dag->right->ershov;
        if(new_dag->left->ershov >= new_dag->right->ershov) new_dag->ershov = new_dag->left->ershov + (new_dag->right->ershov == new_dag->left->ershov);
        _insert_dag_or_replace(root, &new_dag);
        return new_dag;
    }else if(expr->kind == EXPR_ARR_ACCESS && expr->left->kind == EXPR_NAME){
        struct dag_node* new_dag = calloc(1, sizeof(struct dag_node));
        new_dag->kind = DAG_MULT;
        new_dag->left = _dagify_expr_helper(root, expr->right);
        new_dag->right = calloc(1, sizeof(struct dag_node));
        new_dag->right->kind = DAG_LIT_INT;
        new_dag->right->ershov = 1;
        new_dag->right->lit_int = get_type_size(expr->type);
        new_dag->right->type = create_ast_vtype_normal(VTYPE_INT);
        new_dag->type = create_ast_vtype_normal(VTYPE_INT);
        new_dag->ershov = new_dag->right->ershov + (new_dag->right->ershov == 1);
        _insert_dag_or_replace(root, &new_dag);
        return new_dag;
    }else{
        fprintf(stderr, "Runtime error: dagify expr access helper somehow didn't hit EXPR_A_A.\n");
        __builtin_trap();
        exit(1);
    }
}

struct dag_node *_dagify_expr_arr_access(struct dag_node **root, struct ast_expr *expr){
    /*
     * TODO
     * 1. Adjust sizeof code to handle different type sizes (e.g. char is a byte) [big change]
     * 2. Create a test suite to make sure ershov is correct.
     */
    struct dag_node *new_dag  = calloc(1, sizeof(*new_dag));
    new_dag->kind = DAG_DEREF;
    auto arr_name_node = expr->left;
    while(arr_name_node->kind == EXPR_ARR_ACCESS) arr_name_node = arr_name_node->left;
    new_dag->left = _dagify_expr_helper(root, arr_name_node);
    new_dag->right = _dagify_expr_arr_access_helper(root, expr);
    new_dag->type = ast_vtype_copy(expr->left->type->subtype);
    new_dag->ershov = new_dag->right->ershov;
    _insert_dag_or_replace(root, &new_dag);
    return new_dag;
}

struct dag_node *_dagify_expr_helper(struct dag_node **root, struct ast_expr *expr){
    if(expr->kind == EXPR_ARR_ACCESS){
        return _dagify_expr_arr_access(root, expr);
    }
    struct dag_node *l = 0;
    struct dag_node *r = 0;
    if(expr->left) l =_dagify_expr_helper(root, expr->left);
    if(expr->right) r = _dagify_expr_helper(root, expr->right);


    struct dag_node *new_dag = calloc(1, sizeof(*new_dag));
    switch(expr->kind){
        case EXPR_NAME:
            new_dag->kind = DAG_NAME;
            new_dag->name = expr->name;
            new_dag->ershov = 1;
            break;
        case EXPR_LIT_BOOL:
        case EXPR_LIT_CHAR:
        case EXPR_LIT_INT:
            new_dag->kind = (dag_kind_t)expr->kind;
            new_dag->lit_int = expr->lit_int;
            new_dag->ershov = 1;
            break;
        case EXPR_LIT_STRING:
            new_dag->kind = DAG_LIT_STRING;
            new_dag->lit_string = expr->lit_string;
            new_dag->ershov = 1;
        default:
            new_dag->kind = (dag_kind_t)expr->kind;
    }
    _dag_constant_fold(new_dag, &l, &r);
    new_dag->type = ast_vtype_copy(expr->type);
    ///////////////////////////////// Ershov begin
    //TODO check I did ershov right here...
    //I don't think I did. It really just checks if you do the same thing twice
    if(l) {
        new_dag->left = l;
        new_dag->ershov = l->ershov;
    }
    if(r) {
        new_dag->right = r;
        new_dag->ershov = r->ershov;
    }
    if(new_dag->kind == DAG_FN_ARG || new_dag->kind == DAG_FN_CALL ){
        if(l) new_dag->ershov = l->ershov;
        if(r != 0 && r->ershov > new_dag->ershov) new_dag->ershov = r->ershov;
    }else if(l && r){
        if(new_dag->kind == DAG_AND || new_dag->kind == DAG_OR){
            //Due to jumping, it's always just in the first register
            new_dag->ershov = 1;
        }else if(l == r){
            new_dag->ershov = l->ershov;
        }else if(l->ershov == r->ershov) {
            new_dag->ershov = l->ershov + 1;
        }else if(l->ershov > r->ershov){
            new_dag->ershov = l->ershov;
        }else{
            new_dag->ershov = r->ershov;
        }
    }
    ///////////////////////////////// Ershov end


    _insert_dag_or_replace(root, &new_dag);
    return new_dag;
}

struct dag_node *dagify_expr(struct ast_expr *expr){
    struct dag_node *root = 0;
    return _dagify_expr_helper(&root, expr);
}
