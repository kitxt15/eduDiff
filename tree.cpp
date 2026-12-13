#include "tree.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


void tree_construct(Tree* tree, Node* node){
    tree->head=node;
    tree->size = 1;
}

const char* unary_operation_name(int operation){
    switch (operation){
        case OP_SIN: return "sin";
        case OP_COS: return "cos";
        case OP_LN: return "ln";
        default: return nullptr;
    }
}

void format_node_value(const Node* node, char* buffer, size_t size){
    if (node->type == CONSTANT){
        snprintf(buffer, size, "%d", node->data);
        return;
    }

    const char* name = node->type == OPERATION
                       ? unary_operation_name(node->data) : nullptr;
    if (name){
        snprintf(buffer, size, "%s", name);
    }
    else{
        snprintf(buffer, size, "%c", node->data);
    }
}

void print_preorder(Node* node){
    print_preorder(node, stdout);
}

void print_preorder(Node* node, const char* filename){
    FILE* fp = fopen(filename, "w");
    if (fp){
        print_preorder(node, fp);
        fclose(fp);
    }
}

void print_preorder(Node* node, FILE* fp){
    if (!node || !fp){
        return;
    }

    char value[32];
    format_node_value(node, value, sizeof(value));
    fprintf(fp, "(%s", value);
    print_preorder(node->left, fp);
    print_preorder(node->right, fp);
    fputc(')', fp);
}

char* print_preorder(Node* node, char* buffer_file, char* string, size_t len){
    FILE* fp = fopen(buffer_file, "w+");
    if (fp){
        print_preorder(node, fp);
        if (len){
            rewind(fp);
            string[fread(string, 1, len - 1, fp)] = '\0';
        }
        fclose(fp);
    }
    return buffer_file;
}

void print_inorder(Node* node){
    print_inorder(node, stdout);
}

void print_inorder(Node* node, const char* filename){
    FILE* fp = fopen(filename, "w");
    if (fp){
        print_inorder(node, fp);
        fclose(fp);
    }
}

void print_inorder(Node* node, FILE* fp){
    if (!node || !fp){
        return;
    }

    char value[32];
    format_node_value(node, value, sizeof(value));
    fputc('(', fp);
    if (node->type == OPERATION && unary_operation_name(node->data)){
        fputs(value, fp);
        print_inorder(node->left, fp);
    }
    else{
        print_inorder(node->left, fp);
        fputs(value, fp);
        print_inorder(node->right, fp);
    }
    fputc(')', fp);
}

char* print_inorder(Node* node, char* buffer_file, char* string, size_t len){
    FILE* fp = fopen(buffer_file, "w+");
    if (fp){
        print_inorder(node, fp);
        if (len){
            rewind(fp);
            string[fread(string, 1, len - 1, fp)] = '\0';
        }
        fclose(fp);
    }
    return buffer_file;
}

char* save_preorder(Node* node, const char* filename){

    fflush(stdout);

    char* data = (char*)calloc(1, 1024);
    if (data == nullptr){
        printf(RED "Ошибка - не удалось выделить память\n" RESET);
        return nullptr;
    }

    int fd_stdout = dup(fileno(stdout));
    if (fd_stdout == -1){
        printf(RED "Ошибка - не удалось сохранить файловый дескриптор\n" RESET);
        return nullptr;
    }

    FILE* fp = fopen(filename, "w+");

    dup2(fileno(fp), fileno(stdout));
    print_preorder(node);
    fflush(stdout);
    dup2(fd_stdout, fileno(stdout));
    rewind(fp);
    fread(data, 1024, 1, fp);
    fclose(fp);
    close(fd_stdout);
    return data;
}
