#ifndef PA2_H
#define PA2_H

#include <stdio.h>
#include <stdlib.h>

typedef enum { NODE_LEAF = 0, NODE_H = 1, NODE_V = 2 } NodeKind;

typedef struct Node {
    NodeKind     kind;
    int          label;
    int          w, h;
    int          x, y;
    struct Node *left;
    struct Node *right;
} Node;

typedef struct {
    Node **data;
    size_t len, cap;
} LeafArr;

int  parse_input(FILE *in, Node **root_out, LeafArr *leaves_out);
int  write_post_and_dim(Node *root, FILE *o1, FILE *o2);
int  assign_coords(Node *root);
void write_pack(const LeafArr *leaves, FILE *o3);
void free_tree(Node *root);

#endif
