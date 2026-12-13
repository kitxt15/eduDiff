#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tree.cpp"

#define README_FN             "a.md"
#define DUMP_FILENAME         "dump"
#define DIFF_DUMP_FILENAME    "dump2"
#define TEX_FILENAME          "texik.tex"
#define MAX_VAL_SIZE          64

#define _NEW_NODE_PTR  ((Node*) calloc(1, sizeof(Node)))

#define _C             copy_subtree(node)
#define _CL            copy_subtree(node->left)
#define _CR            copy_subtree(node->right)

#define _DL            diff_node(node->left)
#define _DR            diff_node(node->right)

#define _LT            node->left->type
#define _RT            node->right->type
#define _LD            node->left->data
#define _RD            node->right->data
#define _T             node->type
#define _D             node->data

#define _ADD(l, r) create_node(OPERATION, OP_ADD, l, r)
#define _SUB(l, r) create_node(OPERATION, OP_SUB, l, r)
#define _MUL(l, r) create_node(OPERATION, OP_MUL, l, r)
#define _DIV(l, r) create_node(OPERATION, OP_DIV, l, r)
#define _DEG(l, r) create_node(OPERATION, OP_POW, l, r)
#define _UNARY(op, arg) create_node(OPERATION, op, arg, nullptr)
#define _NEW_NUM(n)    create_node(CONSTANT, n, nullptr, nullptr)

#define NODE_TYPE_TO_STRING(type) (type == CONSTANT ? "CONSTANT" : type == OPERATION ? "OPERATION" : "VARIABLE")

//NOTE: спросить про обертки между tree and nodes

void   dump_tree            (Tree *tree);
void   dump_node_recur      (Node *node, FILE *fp);
void   dump_dump            (char *dump, int c, int l, int r);
void   clean_file           (const char *filename);
bool   load_dump            (const char* filename, Tree* tree);
size_t load_dump_iteration  (const char* str, Node* node);
void   free_tree            (Node* node);
bool   init_tree            (Node* node);
void   print_node           (Node* node);
void   print_tree           (Node* node);

void  diff_tree(Tree* tree);
Node* diff_node(Node* node);

size_t optimize_tree(Node* node, Tree* tree);
void   optimize(Node* node);

void optimize_node(Node* node, int value);
void optimize_node_with_children(Node* node, Node* child);

Node* create_node(char type, int value, Node* l, Node* r);

Node* copy_subtree(Node* node);
void copy_node(Node* node1, Node* node2);


// LaTex

FILE* init_texdump(const char* filename);
void  insert_texdump(FILE* fp, Node* node);
void  finish_texdump(FILE* fp, const char* filename);

FILE* fp_tex = nullptr;
Tree tree_diff = {};

int main(){
    Tree tree = {};
    Node node = {};
    tree_construct(&tree, &node);

    printf("Читаю операции\n");
    if (!load_dump(DUMP_FILENAME, &tree)){
        free_tree(tree.head);
        return 1;
    }

    FILE* fp = fopen(README_FN, "w");
    fp_tex = init_texdump(TEX_FILENAME);
    if (!fp || !fp_tex){
        fprintf(stderr, "Не удалось открыть файлы отчёта\n");
        if (fp){
            fclose(fp);
        }
        if (fp_tex){
            fclose(fp_tex);
        }
        free_tree(tree.head);
        return 1;
    }
    fclose(fp);

    // Записываем дерево в новом формате после успешного чтения.
    print_preorder(tree.head, DUMP_FILENAME);
    print_preorder(tree.head);
    putchar('\n');
    dump_tree(&tree);
    print_preorder(tree.head, DIFF_DUMP_FILENAME);
    print_tree(tree.head);

    tree_diff = tree;
    diff_tree(&tree_diff);
    print_tree(tree_diff.head);
    dump_tree(&tree_diff);
    print_preorder(tree_diff.head, DIFF_DUMP_FILENAME);

    optimize_tree(tree_diff.head, &tree_diff);
    getchar();

    print_tree(tree_diff.head);
    dump_tree(&tree_diff);
    print_preorder(tree_diff.head, DIFF_DUMP_FILENAME);

    free_tree(tree.head);
    free_tree(tree_diff.head);
    free(tree_diff.head);
    finish_texdump(fp_tex, TEX_FILENAME);
    return 0;
}

void dump_tree(Tree* tree){
    FILE* fp = fopen(README_FN, "a");
    Node* node = tree->head;
    if (fp){
        fputs("```mermaid\n"
                   "    flowchart TD\n"
                   "    classDef block fill:#EFF6FF,stroke:#60A5FA,stroke-width:1.5px,color:#172554;\n",
                   fp);
        if (!node->left && !node->right){
            char value[MAX_VAL_SIZE];
            format_node_value(node, value, sizeof(value));
            fprintf(fp, "n%zx(\"%s\")\n", (size_t)(uintptr_t)node, value);
        }
        dump_node_recur(node, fp);
        fputs("```\n", fp);
        fclose(fp);
    }

    fputs("\\(\\displaystyle ", fp_tex);
    insert_texdump(fp_tex, node);
    fputs("\\)\\par\n", fp_tex);
}

void dump_node_recur(Node* node, FILE* fp){
    char value[MAX_VAL_SIZE];
    format_node_value(node, value, sizeof(value));
    Node* children[] = {node->left, node->right};
    for (int i = 0; i < 2; ++i){
        Node* child = children[i];
        if (!child){
            continue;
        }

        char child_value[MAX_VAL_SIZE];
        format_node_value(child, child_value, sizeof(child_value));
        bool leaf = !child->left && !child->right;
        fprintf(fp, "n%zx(\"%s\") -->|%s| n%zx(\"%s\")%s\n",
                     (size_t)(uintptr_t)child, child_value,
                     NODE_TYPE_TO_STRING(child->type), (size_t)(uintptr_t)node,
                     value, leaf ? ":::block" : "");
        if (!leaf){
            dump_node_recur(child, fp);
        }
    }
}

void clean_file(const char *filename)
{
    FILE *fp = fopen(filename, "w");
    fclose(fp);
}



static bool read_node_value(const char* token, Node* node){
    if (token[0] == '\0'){
        return false;
    }

    char* end = nullptr;
    errno = 0;
    long number = strtol(token, &end, 10);
    if (*end == '\0'){
        node->type = CONSTANT;
        node->data = (int)number;
        return true;
    }

    if (token[1] == '\0'){
        unsigned char symbol = token[0];
        if (strchr("+-*/^", symbol)){
            node->type = OPERATION;
        }
        else if (isalpha(symbol)){
            node->type = VARIABLE;
        }
        else{
            return false;
        }
        node->data = symbol;
        return true;
    }

    if (strcmp(token, "sin") == 0){
        node->data = OP_SIN;
    }
    else if (strcmp(token, "cos") == 0){
        node->data = OP_COS;
    }
    else if (strcmp(token, "ln") == 0){
        node->data = OP_LN;
    }
    else{
        return false;
    }

    node->type = OPERATION;
    return true;
}

bool init_tree(Node* node){
    if (node->type != OPERATION){
        return !node->left && !node->right;
    }

    if (unary_operation_name(node->data)){
        return node->left && !node->right && init_tree(node->left);
    }

    if (!node->left && !node->right){
        return false;
    }

    if (!node->right){
        node->right = create_node(CONSTANT, 0, nullptr, nullptr);
        node->right->parent = node;
    }
    if (!node->left){
        node->left = create_node(CONSTANT, 0, nullptr, nullptr);
        node->left->parent = node;
    }

    return init_tree(node->left) && init_tree(node->right);
}

void print_node (Node* node){
    if (!node){
        return;
    }
    printf("----------------------------\n");
    char value[MAX_VAL_SIZE];
    format_node_value(node, value, sizeof(value));
    printf("УЗЕЛ: [%p]:<%s> РОДИТЕЛЬ: <%p>\n", (void*)node, value, (void*)node->parent);
    if (node->left) {printf("L: [%p] \n ", (void*)node->left);}
    if (node->right) {printf("R: [%p]\n", (void*)node->right);}
    printf("TYPE: %d = %s\n", node->type, NODE_TYPE_TO_STRING(node->type));
    char side = '-';
    const Node* parent = node->parent;
    if (parent) {
        if (parent->left == node) {
            side = 'L';
        } else if (parent->right == node) {
            side = 'R';
        } else {
            side = '?';
        }
    }
    printf("FROM: %c\n", side);
    printf("----------------------------\n");
}


void print_tree (Node* node){

    if (!node) {return;}

    if(node->left){
        print_tree(node->left);
    }

    if (node->right){
        print_tree(node->right);
    }

    print_node(node);
}

void diff_tree(Tree* tree){
    Node* node = tree->head;

    if (!node){
        printf("ERROR | Node is nullptr! \n");
        return;
    }
    tree->head = diff_node(node);
    return;
}

Node* diff_node(Node* node){
    if (_T == CONSTANT){
        return _NEW_NUM(0);
    }
    if (_T == VARIABLE){
        return _NEW_NUM(1);
    }

    switch (_D){
        case OP_ADD:
            return _ADD(_DL, _DR);
        case OP_SUB:
            return _SUB(_DL, _DR);
        case OP_MUL:
            return _ADD(_MUL(_DL, _CR), _MUL(_CL, _DR));
        case OP_DIV:
            if (_RT == CONSTANT && _RD == 0){
                fprintf(stderr, "Делить на ноль нельзя!\n");
                abort();
            }
            return _DIV(_SUB(_MUL(_DL, _CR), _MUL(_DR, _CL)), _DEG(_CR, _NEW_NUM(2)));
        case OP_POW:
            if (_RT == CONSTANT){
                if (_LT == CONSTANT || _RD == 0){
                    return _NEW_NUM(0);
                }
                if (_RD == 1){
                    return _DL;
                }
                return _MUL(_CR, _MUL(_DEG(_CL, _SUB(_CR, _NEW_NUM(1))), _DL));
            }
            if (_LT == CONSTANT){
                return _MUL(_MUL(_UNARY(OP_LN, _CL), _C), _DR);
            }
            break;
        case OP_SIN:
            return _MUL(_UNARY(OP_COS, _CL), _DL);
        case OP_COS:
            return _MUL(_MUL(_NEW_NUM(-1), _UNARY(OP_SIN, _CL)), _DL);
        case OP_LN:
            return _DIV(_DL, _CL);
    }

    fprintf(stderr, "Неподдерживаемое выражение для дифференцирования\n");
    abort();
}

bool load_dump(const char* filename, Tree* tree){
    FILE* file = fopen(filename, "rb");
    if (!file){
        fprintf(stderr, "Не удалось открыть дамп %s\n", filename);
        return false;
    }

    long file_size = -1;
    if (fseek(file, 0, SEEK_END) == 0){
        file_size = ftell(file);
    }
    if (file_size < 0 || fseek(file, 0, SEEK_SET) != 0){
        fclose(file);
        fprintf(stderr, "Не удалось определить размер дампа %s\n", filename);
        return false;
    }

    size_t size = (size_t)file_size;
    char* dump = (char*)calloc(size + 1, 1);
    if (!dump){
        fclose(file);
        fprintf(stderr, "Не удалось выделить память для дампа %s\n", filename);
        return false;
    }

    size_t bytes_read = fread(dump, 1, size, file);
    fclose(file);
    if (bytes_read != size){
        free(dump);
        fprintf(stderr, "Не удалось прочитать дамп %s\n", filename);
        return false;
    }

    const char* spaces = " \t\r\n";
    size_t start = strspn(dump, spaces);
    size_t consumed = load_dump_iteration(dump + start, tree->head);
    size_t end = start + consumed;
    end += strspn(dump + end, spaces);
    free(dump);

    if (consumed && end == size && init_tree(tree->head)){
        return true;
    }

    fprintf(stderr, "Некорректный дамп %s\n", filename);
    return false;
}

size_t load_dump_iteration(const char* str, Node* node){
    if (str[0] != '('){
        return 0;
    }

    char token[MAX_VAL_SIZE] = {};
    size_t i = 1;
    while (str[i] != '(' && str[i] != ')' && str[i] != '\0'){
        if (i == sizeof(token)){
            return 0;
        }
        token[i - 1] = str[i];
        ++i;
    }

    if (!read_node_value(token, node)){
        return 0;
    }

    if (str[i] == '('){
        Node* left = _NEW_NODE_PTR;
        if (!left){
            return 0;
        }

        size_t consumed = load_dump_iteration(str + i, left);
        if (consumed == 0){
            free(left);
            return 0;
        }

        left->parent = node;
        node->left = left;
        i += consumed;
    }

    if (str[i] == '('){
        Node* right = _NEW_NODE_PTR;
        size_t consumed = right ? load_dump_iteration(str + i, right) : 0;
        if (consumed == 0){
            free(right);
            free_tree(node->left);
            node->left = nullptr;
            return 0;
        }

        right->parent = node;
        node->right = right;
        i += consumed;
    }

    if (str[i] == ')'){
        return i + 1;
    }

    free_tree(node->left);
    free_tree(node->right);
    node->left = nullptr;
    node->right = nullptr;
    return 0;
}

void free_tree(Node* node){
    if (!node){
        return;
    }

    if(node->left != nullptr){
        free_tree(node->left);
    }
    if(node->right != nullptr){
        free_tree(node->right);
    }

    if( node->parent ){
        free(node);
    }
}



Node* copy_subtree(Node* node){
    print_node(node);

    Node* ptr = _NEW_NODE_PTR;
    copy_node(node, ptr);

    if (node->left){
        ptr->left         = copy_subtree(node->left);
        ptr->left->parent = ptr;
    }
    if (node->right){
        ptr->right         = copy_subtree(node->right);
        ptr->right->parent = ptr;
    }

    return ptr;

}

void copy_node(Node* node1, Node* node2){
    if(node1 == nullptr || node2 == nullptr){
        return;
    }
    node2->data = node1->data;
    node2->type=node1->type;

}

size_t optimize_tree(Node* node, Tree* tree){
    if (!node){
        return 0;
    }

    optimize_tree(node->left, tree);
    optimize_tree(node->right, tree);
    if (node->left && node->right){
        optimize(node);
    }
    return 0;
}

void optimize(Node* node){
    bool left_constant = _LT == CONSTANT;
    bool right_constant = _RT == CONSTANT;
    bool left_zero = left_constant && _LD == 0;
    bool right_zero = right_constant && _RD == 0;

    if (left_constant && right_constant && (_D == OP_ADD || _D == OP_SUB || _D == OP_MUL)){
        long long value = _LD;
        switch (_D){
            case OP_ADD: value += _RD; break;
            case OP_SUB: value -= _RD; break;
            case OP_MUL: value *= _RD; break;
        }
        if (value >= INT_MIN && value <= INT_MAX){
            optimize_node(node, (int)value);
        }
        return;
    }

    switch (_D){
        case OP_MUL:
            if (left_zero || right_zero){
                optimize_node(node, 0);
            }
            else if (right_constant && _RD == 1){
                optimize_node_with_children(node, node->left);
            }
            else if (left_constant && _LD == 1){
                optimize_node_with_children(node, node->right);
            }
            break;
        case OP_POW:
            if (left_zero && right_constant && _RD > 0){
                optimize_node(node, 0);
            }
            else if (right_zero && !left_zero){
                optimize_node(node, 1);
            }
            break;
        case OP_DIV:
            if (right_zero){
                fprintf(stderr, "Делить на ноль нельзя!\n");
                abort();
            }
            if (left_zero){
                optimize_node(node, 0);
            }
            break;
        case OP_ADD:
            if (left_zero){
                optimize_node_with_children(node, node->right);
            }
            else if (right_zero){
                optimize_node_with_children(node, node->left);
            }
            break;
        case OP_SUB:
            if (left_zero){
                _D = OP_MUL;
                _LD = -1;
            }
            else if (right_zero){
                optimize_node_with_children(node, node->left);
            }
            break;
    }
}

void optimize_node(Node* node, int value){
    dump_tree(&tree_diff);
    free_tree(node->left);
    free_tree(node->right);
    node->type = CONSTANT;
    node->data = value;
    node->left = nullptr;
    node->right = nullptr;
}

void optimize_node_with_children(Node* node, Node* child){
    dump_tree(&tree_diff);
    Node* sibling = child == node->left ? node->right : node->left;
    free_tree(sibling);

    copy_node(child, node);
    node->left = child->left;
    node->right = child->right;
    if (node->left){
        node->left->parent = node;
    }
    if (node->right){
        node->right->parent = node;
    }
    free(child);
}

Node* create_node(char type, int value, Node* l, Node* r){
    Node* ptr = _NEW_NODE_PTR;
    ptr->type = type;
    ptr->data = value;
    ptr->left=l;
    ptr->right=r;

    if(l){
        l->parent = ptr;
    }

    if (r){
        r->parent = ptr;
    }
    return ptr;
}

FILE* init_texdump(const char* filename){
    FILE* fp = fopen(filename, "w");
    if (!fp){
        return nullptr;
    }
    fputs("\
    \\documentclass{article}\n\
    \\usepackage{amsmath}\n\
    \\usepackage[hmargin=15mm]{geometry}\n\
    \\begin{document}\n\
    \\begin{flushleft}\n", fp);
    return fp;
}

void insert_texdump(FILE* fp, Node* node){
    if (!node){
        return;
    }

    if (node->type != OPERATION){
        char value[MAX_VAL_SIZE];
        format_node_value(node, value, sizeof(value));
        fputs(value, fp);
        return;
    }

    const char* name = unary_operation_name(node->data);
    if (name){
        fprintf(fp, "\\%s(", name);
        insert_texdump(fp, node->left);
        fputc(')', fp);
        return;
    }

    switch (node->data){
        case OP_ADD:
        case OP_SUB:
            fputc('(', fp);
            insert_texdump(fp, node->left);
            fprintf(fp, " %c ", node->data);
            insert_texdump(fp, node->right);
            fputc(')', fp);
            break;
        case OP_MUL:
            insert_texdump(fp, node->left);
            fputs(" \\cdot ", fp);
            insert_texdump(fp, node->right);
            break;
        case OP_DIV:
            fputs("\\frac{", fp);
            insert_texdump(fp, node->left);
            fputs("}{", fp);
            insert_texdump(fp, node->right);
            fputc('}', fp);
            break;
        case OP_POW:
            fputc('(', fp);
            insert_texdump(fp, node->left);
            fputs(")^{", fp);
            insert_texdump(fp, node->right);
            fputc('}', fp);
            break;
    }
}

void finish_texdump(FILE* fp, const char* filename){

    fputs("\\end{flushleft}\n\
    \\end{document}", fp);

    size_t len = strlen(filename);
    char* temp = (char*)calloc(len + 32, 1);
    fclose(fp);
    snprintf(temp, len + 32, "pdflatex %s", filename);
    system(temp);
    free(temp);
}
