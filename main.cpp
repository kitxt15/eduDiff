#include <cassert>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdio.h>
#include <filesystem>
#include "tree.cpp"

#define README_FN             "a.md"
#define DUMP_FILENAME         "dump"
#define DIFF_DUMP_FILENAME    "dump2"
#define TEX_FILENAME          "texik.tex"
#define DUMP_SIZE             1024
#define MAX_VAL_SIZE          64

#define _NEW_NODE_PTR  ((Node*) calloc(1, sizeof(Node)))
#define _NEW_VAL       ((char*) calloc(1, MAX_VAL_SIZE))

#define _NEW_NODE(type, val, l, r) (create_node(type, val, l, r))
#define _NEW_FUNC(func)            _NEW_NODE(FUNCTION, func, nullptr, nullptr)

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

#define _P             node->parent
#define _PR            node->parent->right
#define _PL            node->parent->left


#define _ADD(l, r)     create_node(OPERATION, "+", l, r)
#define _SUB(l, r)     create_node(OPERATION, "-", l, r)
#define _MUL(l, r)     create_node(OPERATION, "*", l, r)
#define _DIV(l, r)     create_node(OPERATION, "/", l, r)
#define _DEG(l, r)     create_node(OPERATION, "^", l, r)
#define _COM(l, r)     create_node(OPERATION, "o", l, r)
#define _NEW_NUM(n)    create_node(CONSTANT, n, nullptr, nullptr)

#define NODE_TYPE_TO_STRING(type) (type == CONSTANT ? "CONSTANT" : type == OPERATION ? "OPERATION" : type == FUNCTION ? "FUNCTION" : "VARIABLE")

//NOTE: спросить про обертки между tree and nodes

void   dump_tree            (Tree *tree);
void   dump_node_recur      (Node *node, FILE *fp);
void   dump_dump            (char *dump, int c, int l, int r);
void   clean_file           (const char *filename);
void   load_dump            (char* filename, Tree* tree);
size_t load_dump_iteration  (char* str, Node* node);
void   free_tree            (Node* node);
void   init_tree            (Node* node);
void   print_node           (Node* node);
void   print_tree           (Node* node);

void  diff_tree(Tree* tree);
Node* diff_node(Node* node);

size_t optimize_tree(Node* node, Tree* tree);
void optimize(Node* node, Tree* tree);

void optimize_node(Node* node, int op , const char* val);
void optimize_node_with_children(Node* node, Node* child);

Node* create_node(char type, const char* value, Node* l, Node* r);

void copy_tree(Node* node1, Node* node2);
Node* copy_subtree(Node* node);
void copy_node(Node* node1, Node* node2);

void init_fiction_node(Node* node);
int get_constant(Node* node);

// LaTex

FILE* init_texdump(char* filename);
void  insert_texdump(FILE *fp, Node *node, Node *arg);
void  finish_texdump(FILE* fp, char* filename);

char* tree_dump2 = (char*)calloc(1, DUMP_SIZE);

FILE* fp_tex = init_texdump(TEX_FILENAME);

Tree tree_diff = {};

int main()
{
    // TODO: ask ded about nodeelem_t
    //
    printf("Читаю операции\n");
    FILE* fp = std::fopen(README_FN, "w");
    char* tree_dump = (char*)calloc(1, DUMP_SIZE);
    Tree tree = {};
    Node node = {};
    Node node_diff = {};

    tree_construct(&tree, &node);
    tree_construct(&tree_diff, &node_diff);

    load_dump(DUMP_FILENAME, &tree);
    init_tree(tree.head);

    // print_preorder(&node);
    char temp[64] = {0};
    Node* node_cur = tree.head;
    char answer[32] = {0};
    Node* prev_node = nullptr;

    // tree_dump = save_preorder(tree.head, "temp");
    print_preorder(tree.head, DUMP_FILENAME, tree_dump, DUMP_SIZE);

    printf("%s\n", tree_dump);
    printf("%s\n", tree_dump2);


    dump_tree(&tree);


    //diff
    copy_tree(tree.head, tree_diff.head);
    print_preorder(tree_diff.head, DIFF_DUMP_FILENAME, tree_dump2, DUMP_SIZE);


    printf(RED "PRINTING TREE\n" RESET);
    print_tree(tree_diff.head);

    diff_tree(&tree_diff);

    printf(RED "PRINTING TREE\n" RESET);
    print_tree(tree_diff.head);

    dump_tree(&tree_diff);
    print_preorder(tree_diff.head, DIFF_DUMP_FILENAME, tree_dump2, DUMP_SIZE);

    optimize_tree(tree_diff.head, &tree_diff);
    getchar();

    printf(RED "PRINTING TREE\n" RESET);
    print_tree(tree_diff.head);

    dump_tree(&tree_diff);
    print_preorder(tree_diff.head, DIFF_DUMP_FILENAME, tree_dump2, DUMP_SIZE);

    free_tree(tree.head);
    free_tree(tree_diff.head);

    finish_texdump(fp_tex, TEX_FILENAME);
    return 0;
}

void dump_tree(Tree *tree)
{
    FILE *fp = std::fopen(README_FN, "a");
    Node *node = tree->head;


    std::fputs("```mermaid\n\
        flowchart TD\n\
        classDef block fill:#EFF6FF,stroke:#60A5FA,stroke-width:1.5px,color:#172554;\n",
               fp);
    if(tree->head->left == nullptr && tree->head->right == nullptr){
        fprintf(fp, "%lu(\"%s\")\n", (uintptr_t)node, node->data);
    }
    dump_node_recur(node, fp);
    std::fputs("```\n", fp);

    std::fclose(fp);

    fputs("\\(\\displaystyle ", fp_tex);
    insert_texdump(fp_tex, tree->head, nullptr);
    fputs("\\)\\par\n", fp_tex);

    //NOTE: TEX/GNUPLOT
}

void dump_node_recur(Node *node, FILE *fp)
{

    char *ptr = (char *)calloc(512, 1);

    if (node->left != nullptr)
    {
        if (node->left->right != nullptr || node->left->left != nullptr)
        {

            sprintf(ptr, "%lu(\"%s\") -->|%s| %lu(\"%s\")\n", (uintptr_t)node->left, node->left->data, NODE_TYPE_TO_STRING(node->left->type), (uintptr_t)node, node->data);
            std::fputs(ptr, fp);
            dump_node_recur(node->left, fp);
        }
        else
        {
            sprintf(ptr, "%lu(\"%s\") -->|%s| %lu(\"%s\"):::block\n", (uintptr_t)node->left, node->left->data, NODE_TYPE_TO_STRING(node->left->type),(uintptr_t)node, node->data);
            std::fputs(ptr, fp);
        }
    }

    if (node->right != nullptr)
    {
        //NOTE: TO MAKE TREE UPSIDE DOWN CHANGE node->left || node->right to node and node to node->right || node->left
        // printf("[%lx]: %s [%lx]: right\n", (uintptr_t)node, node->data, (uintptr_t)node->right);
        if (node->right->right != nullptr || node->right->left != nullptr)
        {
            sprintf(ptr, "%lu(\"%s\") -->|%s| %lu(\"%s\")\n", (uintptr_t)node->right, node->right->data, NODE_TYPE_TO_STRING(node->right->type), (uintptr_t)node, node->data);
            std::fputs(ptr, fp);
            dump_node_recur(node->right, fp);
        }
        else
        {
            sprintf(ptr, "%lu(\"%s\") -->|%s| %lu(\"%s\"):::block\n", (uintptr_t)node->right, node->right->data, NODE_TYPE_TO_STRING(node->right->type), (uintptr_t)node, node->data);
            std::fputs(ptr, fp);
        }
    }

    free(ptr);
}

void clean_file(const char *filename)
{
    FILE *fp = std::fopen(filename, "w");
    std::fclose(fp);
}



int read_node_value(Node* node){
    if (!node){return -1;}
    int type = 0;
    char* temp = (char*)calloc(1, MAX_VAL_SIZE);
    int check = sscanf(node->data, "%d", (int *)temp);
    printf(RED "%s = <%d>\n" RESET, node->data, check);
    if (check != 0){
        type = CONSTANT;
    }
    else{
        sscanf(node->data, "%s", temp);
        char first_chr = temp[0];
        if (std::isalpha(first_chr) && first_chr != 'o'){
            printf("lalaq\n%s, %zu", node->data, strlen(node->data));

            if (strlen(node->data) == 1){
                printf("lalaq\n%s, %zu", node->data, strlen(node->data));

                type = VARIABLE;
            }
            else if (strlen(temp) == 0){
                printf(RED "ERROR | NODE->DATA IS EMPTY \n" RESET);
            }
            else{
                printf("IM A FUNCTIONS");

                type = FUNCTION;
            }
        }
        else{
            type = OPERATION;
        }
    }

    free(temp);
    return type;

}

void init_fiction_node(Node* node){
    node->type = CONSTANT;
    char* ptr = (char *)calloc(1, sizeof(int));
    ptr[0] = '0';
    node->data = ptr;
    node->left = nullptr;
    node->right = nullptr;
}

void init_tree(Node* node){

    if (node->left != nullptr && node->right == nullptr){
        Node* ptr = (Node*)calloc(1, sizeof(Node));
        init_fiction_node(ptr);
        printf("Добавляю узел 0. \n");
        node->right = ptr;
        ptr->parent = node;
    }

    if (node->left == nullptr && node->right != nullptr){
        Node* ptr = (Node*)calloc(1, sizeof(Node));
        init_fiction_node(ptr);
        printf("Добавляю узел 0. \n");
        node->left = ptr;
        ptr->parent = node;
    }


    if(node->left != nullptr){
        init_tree(node->left);
    }
    if(node->right != nullptr){
        init_tree(node->right);
    }

    node->type = read_node_value(node);

}


void print_node (Node* node){
    if (!node || !node->data){
        return;
    }
    printf("----------------------------\n");
    printf("УЗЕЛ: [%p]:<%s> РОДИТЕЛЬ: <%p>\n", node,node->data, node->parent);
    if (node->left) {printf("L: [%p] \n ", node->left);}
    if (node->right) {printf("R: [%p]\n", node->right);}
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
    switch(node->type){
        case CONSTANT: {
            char* data = _NEW_VAL;
            Node* ptr = _NEW_NUM("0");
            return ptr;
        }

        case VARIABLE:
        {
            char* data = _NEW_VAL;
            Node* ptr = _NEW_NUM("1");
            return ptr;

        }
        case OPERATION:
        {
            switch(_D[0]){
                case '+':
                    return _ADD(_DL, _DR);
                case '-':
                    return _SUB(_DL, _DR);
                case '*':
                    return _ADD(_MUL(_DL, _CR), _MUL(_CL, _DR));
                case '^':
                    if      ((_LT == VARIABLE || (_LT == OPERATION && _LD[0] == 'o'))
                            &&
                            _RT == CONSTANT)
                    {
                        return _MUL(_CR, _MUL(_DEG(_CL, _SUB(_CR, _NEW_NUM("1"))), _DL));
                    }
                    else if (_LT == CONSTANT
                             &&
                             (_RT == VARIABLE  || (_RT == OPERATION && _RD[0] == 'o') ))
                    {
                        return _MUL(_MUL(_COM(_NEW_FUNC("ln"), _CL), _C), _DR);
                    }
                    else if (_LT == CONSTANT && _RT == CONSTANT){
                        return node;
                    }
                    else{
                        printf(RED "ERROR | Неприемлимое выражение \n" RESET);
                        abort();
                    }


                case '/':
            {
                if (_RD[0] == '0'){
                    printf("Делить на ноль нельзя!\n");
                    return nullptr;
                }
                else
                {
                    return _DIV(_SUB(_MUL(_DL, _CR), _MUL(_DR, _CL)), _DEG(_CR, _NEW_NUM("2")));
                }
            }
            }
            case 'o':
            {
                if (_LT == FUNCTION && strcmp(_LD, "ln") == 0){
                    return _MUL(_DIV(_NEW_NUM("1"), _CR) , _DR);
                }
                return _MUL(create_node(OPERATION, "o", _DL, _CR), _DR);
            }
            break;
        break;
        }
        case FUNCTION:
        {
            if (strcmp("sin", node->data) == 0){
                return _NEW_FUNC("cos");
            }
            else if (strcmp("cos", node->data) == 0){
                return _MUL( _NEW_FUNC("sin"), _NEW_NUM("-1"));
            }
            // else if (strcmp("ln", node->data) == 0){
            //     return _MUL(_DIV( _NEW_NUM("1"), _CR), _DR);
            // }
            // else if (strcmp("log", node->data )== 0){
            //     return _MUL(_DIV( _NEW_NUM("1"), _MUL(_COM(_NEW_FUNC("ln"), _CR) , _CR), _DR)
            // }
        }
    }
    return nullptr;
}


void load_dump(char* filename, Tree* tree){
    FILE* fd = std::fopen(filename, "r");
    char* ptr = (char*)calloc(512, 1);

    size_t file_size = std::filesystem::file_size(DUMP_FILENAME);
    std::fread(ptr, file_size+8, 1, fd);
    //Проверка на одинаковое кол-во скобок

    size_t lb = 0;
    size_t rb = 0;
    for (int i = 0; i < strlen(ptr); i++){
        if (ptr[i] == '('){
            lb++;
        }
        else if (ptr[i] == ')'){
            rb++;
        }
    }

    if (lb != rb) {
        printf(RED "ERROR | Некорректный дамп: кол-во '(' != кол-ву ')'\n" RESET);
        return;
    }

    load_dump_iteration(ptr, tree->head);
    free(ptr);
    fclose(fd);
}

size_t load_dump_iteration(char* str, Node* node){
    Node* ptr_left  = _NEW_NODE_PTR;
    Node* ptr_right = _NEW_NODE_PTR;

    char* data_str = (char*)calloc(1, MAX_VAL_SIZE);
    size_t i = 0;
    size_t j = 0;
    if (str[i] == '(' || str[i]  == ')'){
        i++;
    }
    for (;  str[i] != '(' && str[i] != ')' ; i++){
        printf("Записываю букву: %c\n", str[i]);
        data_str[j++] = str[i];
    }

    node->data = data_str;

    if (str[i] == '('){
       node->left = ptr_left;
       // printf("Запускаю левую итерацию для <%s>!\n", data_str);
       ptr_left->parent = node;
       size_t read_left = load_dump_iteration(str + i, ptr_left);
       if (read_left == 0) {
               free(ptr_right);
               return 0;
           }
       i += read_left;
    }
    else{
        free(ptr_left);
    }

    if (str[i] == '('){
        node->right = ptr_right;

        ptr_right->parent = node;
        size_t read_right = load_dump_iteration(str+i, ptr_right);
        if (read_right == 0){
            free(ptr_right);
            return 0;
        }
        i += read_right;
    }
    else{
        free(ptr_right);
    }

    return str[i] == ')' ? i + 1 : 0;

}

void free_tree(Node* node){

    if(node->left != nullptr){
        free_tree(node->left);
    }
    if(node->right != nullptr){
        free_tree(node->right);
    }

    free(node->data);

    if( node->parent ){
        free(node);
    }
}



void copy_tree(Node* node1, Node* node2){

    printf("Копирую %s\n", node1->data);
    if (node1->left && node1->right){
        printf("детишки: L: %s R: %s \n", node1->left->data, node1->right->data);
    }


    if (node1->left != nullptr){
        Node* ptr_l = _NEW_NODE_PTR;
        node2->left = ptr_l;
        ptr_l->parent = node2;
        copy_tree(node1->left, ptr_l);
    }

    if (node1->right != nullptr){
        Node* ptr_r = _NEW_NODE_PTR;
        node2->right = ptr_r;
        ptr_r->parent = node2;
        copy_tree(node1->right, ptr_r);
    }

    copy_node(node1, node2);
    print_node(node2);
    return;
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
    node2->data = _NEW_VAL;
    std::memcpy(node2->data, node1->data, strlen(node1->data));
    node2->type=node1->type;

}

size_t optimize_tree(Node* node, Tree* tree){

    if (node->left && node->right){ // дерево все равно бинарное, если у него нету детей то и упрощать нечего.
        optimize_tree(node->left, tree);
        optimize_tree(node->right, tree);
        optimize(node, tree);
    }
    return 0;
}

void optimize(Node* node, Tree* tree){
    if (_T == OPERATION){
    printf("im here with %s\n", _D);
        switch (_D[0]){
            case '*':
        {

            // ДВЕ КОНСТАНТЫ
            //TODO: сократить через дсл
            if ((_RT == CONSTANT
                 &&
                 _LT == CONSTANT))
            {
                char temp[MAX_VAL_SIZE] = {0};
                sprintf(temp, "%d", get_constant(node->left)*get_constant(node->right));
                optimize_node(node, CONSTANT, temp);

            }

            // УМНОЖЕНИЕ НА 0
            else if((_RD[0] == '0' && _RT == CONSTANT)
                                   ||
                    (_LD[0] == '0' && _LT == CONSTANT)
            )
            {

                optimize_node(node, CONSTANT, "0");

            }
            else if(((strcmp(_RD, "1") == 0 && _RT == CONSTANT)
            )){
                optimize_node_with_children(node, node->left);
            }
            else if(((strcmp(_LD, "1") == 0 && _LT == CONSTANT)
            )){
                optimize_node_with_children(node, node->right);
            }


            break;
        }

            case '^':
        {
            //ВОЗВЕДЕНИЕ 0 В СТЕПЕНЬ
            if(
               (_LD[0] == '0' && _LT == CONSTANT)
            )
            {

                optimize_node(node, CONSTANT, "0");

            }
            else if
            (
                (_RD[0] == '0' && _RT == CONSTANT)
            ){
                //edit tree
                optimize_node(node, CONSTANT, "1");
            }
            break;
        }

            case '/':
        {

            if
            (
                _RD[0] == '0' && _RT == CONSTANT
            ){
                printf(RED "ERROR | ДЕЛЕНИЕ НА НОЛЬ\n" RESET);
                abort();
            }
            else if(
               _LD[0] == '0' && _LT == CONSTANT
            )
            {
                //edit tree
                optimize_node(node, CONSTANT, "0");
            }
            break;
        }
            case '+':
        {

            // ДВЕ КОНСТАНТЫ

            if ((_RT == CONSTANT
                 &&
                 _LT == CONSTANT))
            {
                char temp[MAX_VAL_SIZE] = {0};
                sprintf(temp, "%d", get_constant(node->left)+get_constant(node->right));
                optimize_node(node, CONSTANT, temp);

            }
            //СЛОЖЕНИЕ С 0
            else if(
               _LD[0] == '0' && _LT == CONSTANT
            )
            {
                optimize_node_with_children(node, node->right);
            }
            else if
            (
                _RD[0] == '0' && _RT == CONSTANT
            ){
                optimize_node_with_children(node, node->left);
            }
            break;
        }
            case '-':
        {

            // ДВЕ КОНСТАНТЫ

            if ((_RT == CONSTANT
                 &&
                 _LT == CONSTANT))
            {
                char temp[MAX_VAL_SIZE] = {0};
                sprintf(temp, "%d", get_constant(node->left)-get_constant(node->right));
                optimize_node(node, CONSTANT, temp);
            }
            //ВЫЧИТАНИЕ С НУЛЕМ
            else if(
               _LD[0] == '0' && _LT == CONSTANT
            )
            {
                std::strcpy(_D, "*");
                std::strcpy(_LD, "-1");
            }
            else if
            (
                _RD[0] == '0' && _RT == CONSTANT
            ){
                optimize_node_with_children(node, node->left);
            }
            break;
        }

        }

    }

    return;
}

void optimize_node(Node* node, int op, const char* val){
    dump_tree(&tree_diff);
    std::strcpy(_D, val);
    _T = op;
    free_tree(node->left);
    free_tree(node->right);
    node->left = nullptr;
    node->right = nullptr;
}

void optimize_node_with_children(Node* node, Node* child){
    dump_tree(&tree_diff);
    _T = child->type;
    free(_D);
    _D = child->data;

    node->right = child->right;
    node->left = child->left;

    child->left->parent = node;
    child->right->parent = node;

    free(child);
}

Node* create_node(char type, const char* value, Node* l, Node* r){
    Node* ptr = _NEW_NODE_PTR;
    ptr->type = type;
    ptr->data = _NEW_VAL;
    std::memcpy(ptr->data, value, strlen(value));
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

int get_constant(Node* node){
    int ret_val = 0;
    printf("writing node->data: %s\n", node->data);
    sscanf(node->data, "%d\n", &ret_val );
    return ret_val;
}

FILE* init_texdump(char* filename){
    FILE* fp = std::fopen(filename, "w");
    std::fputs("\
    \\documentclass{article}\n\
    \\usepackage{amsmath}\n\
    \\usepackage[hmargin=15mm]{geometry}\n\
    \\begin{document}\n\
    \\begin{flushleft}\n", fp);
    return fp;
}

void insert_texdump(FILE *fp, Node *node, Node *arg)
{
    if (node == NULL)
        return;

    if (node->type == FUNCTION) {
        fprintf(fp, "\\operatorname{%s}", node->data);
        if (arg != NULL) {
            fputc('(', fp);
            insert_texdump(fp, arg, NULL);
            fputc(')', fp);
        }
        return;
    }

    if (node->type != OPERATION) {
        fputs(node->data, fp);
        return;
    }

    switch (node->data[0]) {
        case '+':
        case '-':
            fputc('(', fp);
            insert_texdump(fp, node->left, arg);
            fprintf(fp, " %c ", node->data[0]);
            insert_texdump(fp, node->right, arg);
            fputc(')', fp);
            break;
        case '*':
            insert_texdump(fp, node->left, arg);
            fputs(" \\cdot ", fp);
            insert_texdump(fp, node->right, arg);
            break;
        case '/':
            fputs("\\frac{", fp);
            insert_texdump(fp, node->left, arg);
            fputs("}{", fp);
            insert_texdump(fp, node->right, arg);
            fputc('}', fp);
            break;

        case '^':
            fputc('(', fp);
            insert_texdump(fp, node->left, arg);
            fputs(")^{", fp);
            insert_texdump(fp, node->right, arg);
            fputc('}', fp);
            break;

        case 'o':
            insert_texdump(fp, node->left, node->right);
            break;
    }
}


void finish_texdump(FILE* fp, char* filename){

    std::fputs("\\end{flushleft}\n\
    \\end{document}", fp);

    size_t len = strlen(filename);
    char* temp = (char*)calloc(len + 32, 1);
    std::fclose(fp);
    sprintf(temp, "pdflatex %s", filename);
    system(temp);
    free(temp);
}
