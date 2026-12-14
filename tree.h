#include <stdio.h>
#include "colors.h"
typedef struct {
  char* str;
} NodeElem_t;

enum type {
        OPERATION,
        CONSTANT,
        VARIABLE
};


typedef struct Node{
    struct Node* parent;
    short type;
    int data;
    double number;
    struct Node* left;
    struct Node* right;
    bool isFree;
} Node;

typedef struct {
    Node* head;
    size_t size;
} Tree;

enum Operation {
    OP_ADD = '+',
    OP_SUB = '-',
    OP_MUL = '*',
    OP_DIV = '/',
    OP_POW = '^',
    OP_SIN = -1,
    OP_COS = -2,
    OP_LN = -3
};

const char* func_operation_name(int operation);
void format_node_value(const Node* node, char* buffer, size_t size);

void  tree_construct(Tree* tree, Node* node);
void  print_preorder(Node* node);
void  print_preorder(Node* node, const char* filename);
void  print_preorder(Node* node, FILE* fp);
char* print_preorder(Node* node, char* buffer_file, char* string, size_t len);

void  print_inorder(Node* node);
void  print_inorder(Node* node, const char* filename);
void  print_inorder(Node* node, FILE* fp);
char* print_inorder(Node* node, char* buffer_file, char* string, size_t len);

[[deprecated("Использовать fprintf_preorder или sprintf_preorder вместо. save_preorder() не оптимизирована.")]]
char* save_preorder(Node* node, const char* filename);
