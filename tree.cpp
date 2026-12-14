#include "tree.h"
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>


void tree_construct(Tree* tree, Node* node){
    tree->head=node;
    tree->size = 1;
}

const char* func_operation_name(int operation){
    switch (operation){
        case OP_SIN: return "sin";
        case OP_COS: return "cos";
        case OP_LN: return "ln";
        default: return nullptr;
    }
}

void format_node_value(const Node* node, char* buffer, size_t size){
    if (node->type == CONSTANT){
        std::snprintf(buffer, size, "%.17g", node->number);
        return;
    }

    const char* name = node->type == OPERATION
                       ? func_operation_name(node->data) : nullptr;
    if (name){
        std::snprintf(buffer, size, "%s", name);
    }
    else{
        std::snprintf(buffer, size, "%c", node->data);
    }
}

void print_preorder(Node* node){ // to stdout
    if (!node){
        return;
    }

    printf("(");
    char value[32];
    format_node_value(node, value, sizeof(value));
    printf("%s", value);
    if (node->left != nullptr){
        print_preorder(node->left);
    }

    if (node->right != nullptr){
        print_preorder(node->right);
    }
    printf(")");

    return;
}

void print_preorder(Node* node, const char* filename){ // to file via filename

    FILE* fd = std::fopen(filename, "w");
    if (fd){
        print_preorder(node, fd);
        std::fclose(fd);
    }
    return;
}

void print_preorder(Node* node, FILE* fd){ // to file via fd
    if (!node){
        return;
    }

    if (fd == nullptr){
        printf("Файловый дескриптор пуст!\n");
        return;
    }
    fprintf(fd ,"(");
    char value[32];
    format_node_value(node, value, sizeof(value));
    fprintf(fd, "%s", value);
    if (node->left != nullptr){
        print_preorder(node->left, fd);
    }

    if (node->right != nullptr){
        print_preorder(node->right, fd);
    }
    fprintf(fd ,")");

    return;
}


char* print_preorder(Node* node, char* buffer_file, char* string, size_t len){ // tostring

    FILE* fd = std::fopen(buffer_file, "w");
    if (!fd){
        return buffer_file;
    }
    print_preorder(node, fd);
    if (std::fclose(fd) != 0){
        return buffer_file;
    }

    fd = std::fopen(buffer_file, "r");
    if (fd){
        if (len){
            string[std::fread(string, 1, len - 1, fd)] = '\0';
        }
        std::fclose(fd);
    }
    return buffer_file;
}


void print_inorder(Node* node){ // to stdout
    if (!node){
        return;
    }

    printf("(");

    char value[32];
    format_node_value(node, value, sizeof(value));
    if (node->type == OPERATION && func_operation_name(node->data)){
        printf("%s", value);
        print_inorder(node->left);
    }
    else{
        if (node->left != nullptr){
            print_inorder(node->left);
        }
        printf("%s", value);
    }

    if (node->right != nullptr){
        print_inorder(node->right);
    }
    printf(")");

    return;
}

void print_inorder(Node* node, const char* filename){ // to file via filename

    FILE* fd = std::fopen(filename, "w");
    if (fd){
        print_inorder(node, fd);
        std::fclose(fd);
    }
    return;
}

void print_inorder(Node* node, FILE* fd){ // to file via fd
    if (!node){
        return;
    }

    if (fd == nullptr){
        printf("Файловый дескриптор пуст!\n");
        return;
    }
    fprintf(fd ,"(");

    char value[32];
    format_node_value(node, value, sizeof(value));
    if (node->type == OPERATION && func_operation_name(node->data)){
        fprintf(fd, "%s", value);
        print_inorder(node->left, fd);
    }
    else{
        if (node->left != nullptr){
            print_inorder(node->left, fd);
        }
        fprintf(fd, "%s", value);
    }

    if (node->right != nullptr){
        print_inorder(node->right, fd);
    }
    fprintf(fd ,")");

    return;
}


char* print_inorder(Node* node, char* buffer_file, char* string, size_t len){ // tostring

    FILE* fd = std::fopen(buffer_file, "w");
    if (!fd){
        return buffer_file;
    }
    print_inorder(node, fd);
    if (std::fclose(fd) != 0){
        return buffer_file;
    }

    fd = std::fopen(buffer_file, "r");
    if (fd){
        if (len){
            string[std::fread(string, 1, len - 1, fd)] = '\0';
        }
        std::fclose(fd);
    }
    return buffer_file;
}


char* save_preorder(Node* node, const char* filename){

    std::fflush(stdout);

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

    FILE* fp = std::fopen(filename, "w+");

    dup2(fileno(fp), fileno(stdout));
    print_preorder(node);
    std::fflush(stdout);
    dup2(fd_stdout, fileno(stdout));
    std::rewind(fp);
    fread(data, 1024, 1, fp);
    fclose(fp);
    close(fd_stdout);
    return data;
}
