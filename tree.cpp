#include "tree.h"
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>


void tree_construct(Tree* tree, Node* node){
    tree->head=node;
    tree->size = 1;
}

void print_preorder(Node* node){ // to stdout

    printf("(");
    printf("%s", node->data);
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
    print_preorder(node, fd);
    std::fclose(fd);
    return;
}

void print_preorder(Node* node, FILE* fd){ // to file via fd

    if (fd == nullptr){
        printf("Файловый дескриптор пуст!\n");
        return;
    }
    fprintf(fd ,"(");
    fprintf(fd ,"%s", node->data);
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
    print_preorder(node, fd);
    std::fread(string, 1, len, fd);
    std::fclose(fd);
    return buffer_file;
}


void print_inorder(Node* node){ // to stdout

    printf("(");

    if (node->left != nullptr){
        print_inorder(node->left);
    }

    printf("%s", node->data);

    if (node->right != nullptr){
        print_inorder(node->right);
    }
    printf(")");

    return;
}

void print_inorder(Node* node, const char* filename){ // to file via filename

    FILE* fd = std::fopen(filename, "w");
    print_inorder(node, fd);
    std::fclose(fd);
    return;
}

void print_inorder(Node* node, FILE* fd){ // to file via fd

    if (fd == nullptr){
        printf("Файловый дескриптор пуст!\n");
        return;
    }
    fprintf(fd ,"(");

    if (node->left != nullptr){
        print_inorder(node->left, fd);
    }

    fprintf(fd ,"%s", node->data);

    if (node->right != nullptr){
        print_inorder(node->right, fd);
    }
    fprintf(fd ,")");

    return;
}


char* print_inorder(Node* node, char* buffer_file, char* string, size_t len){ // tostring

    FILE* fd = std::fopen(buffer_file, "w");
    print_inorder(node, fd);
    std::fread(string, 1, len, fd);
    std::fclose(fd);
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
