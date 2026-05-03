#include "pa2.h"

struct pe { Node *p; int slot; };

static int leaves_push(LeafArr *a, Node *n) {
    if (a->len == a->cap) {
        size_t nc = a->cap ? a->cap * 2 : 64;
        Node **nd = realloc(a->data, nc * sizeof(*nd));
        if (!nd) return 0;
        a->data = nd;
        a->cap = nc;
    }
    a->data[a->len++] = n;
    return 1;
}

void free_tree(Node *root) {
    if (!root) return;
    size_t cap = 64, top = 0;
    Node **stk = malloc(cap * sizeof(*stk));
    if (!stk) return;
    stk[top++] = root;
    while (top > 0) {
        Node *x = stk[--top];
        Node *l = x->left, *r = x->right;
        free(x);
        if (l) {
            if (top == cap) {
                cap *= 2;
                Node **t = realloc(stk, cap * sizeof(*stk));
                if (!t) break;
                stk = t;
            }
            stk[top++] = l;
        }
        if (r) {
            if (top == cap) {
                cap *= 2;
                Node **t = realloc(stk, cap * sizeof(*stk));
                if (!t) break;
                stk = t;
            }
            stk[top++] = r;
        }
    }
    free(stk);
}

int parse_input(FILE *in, Node **root_out, LeafArr *leaves_out) {
    char buf[256];
    Node *root = NULL;
    struct pe *stk = NULL;
    size_t sp = 0, cap = 0;
    int ok = 1;

    leaves_out->data = NULL;
    leaves_out->len = 0;
    leaves_out->cap = 0;
    *root_out = NULL;

    while (fgets(buf, sizeof(buf), in)) {
        if (buf[0] == '\n' || buf[0] == '\r' || buf[0] == '\0') continue;

        Node *n = malloc(sizeof(*n));
        if (!n) { ok = 0; break; }
        n->left = NULL;
        n->right = NULL;
        n->label = 0;
        n->w = 0;
        n->h = 0;
        n->x = 0;
        n->y = 0;

        if (buf[0] == 'H' || buf[0] == 'V') {
            n->kind = (buf[0] == 'H') ? NODE_H : NODE_V;
        } else {
            n->kind = NODE_LEAF;
            if (sscanf(buf, "%d(%d,%d)", &n->label, &n->w, &n->h) != 3) {
                free(n);
                ok = 0;
                break;
            }
        }

        if (!root) {
            root = n;
        } else if (sp == 0) {
            free(n);
            ok = 0;
            break;
        } else {
            struct pe *t = &stk[sp - 1];
            if (t->slot == 0) {
                t->p->left = n;
                t->slot = 1;
            } else {
                t->p->right = n;
                sp--;
            }
        }

        if (n->kind == NODE_LEAF) {
            if (!leaves_push(leaves_out, n)) { ok = 0; break; }
        } else {
            if (sp == cap) {
                size_t nc = cap ? cap * 2 : 32;
                struct pe *ns = realloc(stk, nc * sizeof(*ns));
                if (!ns) { ok = 0; break; }
                stk = ns;
                cap = nc;
            }
            stk[sp].p = n;
            stk[sp].slot = 0;
            sp++;
        }
    }

    if (ok && (!root || sp != 0)) ok = 0;

    if (!ok) {
        free(stk);
        free_tree(root);
        free(leaves_out->data);
        leaves_out->data = NULL;
        leaves_out->len = 0;
        leaves_out->cap = 0;
        *root_out = NULL;
        return 0;
    }

    free(stk);
    *root_out = root;
    return 1;
}

int write_post_and_dim(Node *root, FILE *o1, FILE *o2) {
    size_t c1 = 64, t1 = 0, c2 = 64, t2 = 0;
    Node **s1 = malloc(c1 * sizeof(*s1));
    if (!s1) return 0;
    Node **s2 = malloc(c2 * sizeof(*s2));
    if (!s2) { free(s1); return 0; }
    s1[t1++] = root;

    while (t1 > 0) {
        Node *x = s1[--t1];
        if (t2 == c2) {
            c2 *= 2;
            Node **nn = realloc(s2, c2 * sizeof(*s2));
            if (!nn) { free(s1); free(s2); return 0; }
            s2 = nn;
        }
        s2[t2++] = x;
        if (x->kind != NODE_LEAF) {
            if (t1 + 2 > c1) {
                while (c1 < t1 + 2) c1 *= 2;
                Node **nn = realloc(s1, c1 * sizeof(*s1));
                if (!nn) { free(s1); free(s2); return 0; }
                s1 = nn;
            }
            s1[t1++] = x->left;
            s1[t1++] = x->right;
        }
    }
    free(s1);

    while (t2 > 0) {
        Node *x = s2[--t2];
        if (x->kind == NODE_LEAF) {
            fprintf(o1, "%d(%d,%d)\n", x->label, x->w, x->h);
            fprintf(o2, "%d(%d,%d)\n", x->label, x->w, x->h);
        } else {
            int wl = x->left->w, hl = x->left->h;
            int wr = x->right->w, hr = x->right->h;
            if (x->kind == NODE_H) {
                x->w = (wl > wr) ? wl : wr;
                x->h = hl + hr;
                fputs("H\n", o1);
                fprintf(o2, "H(%d,%d)\n", x->w, x->h);
            } else {
                x->w = wl + wr;
                x->h = (hl > hr) ? hl : hr;
                fputs("V\n", o1);
                fprintf(o2, "V(%d,%d)\n", x->w, x->h);
            }
        }
    }
    free(s2);
    return 1;
}

int assign_coords(Node *root) {
    root->x = 0;
    root->y = 0;
    size_t cap = 64, top = 0;
    Node **stk = malloc(cap * sizeof(*stk));
    if (!stk) return 0;
    stk[top++] = root;
    while (top > 0) {
        Node *x = stk[--top];
        if (x->kind == NODE_LEAF) continue;
        Node *L = x->left, *R = x->right;
        if (x->kind == NODE_H) {
            L->x = x->x;
            L->y = x->y + R->h;
            R->x = x->x;
            R->y = x->y;
        } else {
            L->x = x->x;
            L->y = x->y;
            R->x = x->x + L->w;
            R->y = x->y;
        }
        if (top + 2 > cap) {
            while (cap < top + 2) cap *= 2;
            Node **t = realloc(stk, cap * sizeof(*stk));
            if (!t) { free(stk); return 0; }
            stk = t;
        }
        stk[top++] = L;
        stk[top++] = R;
    }
    free(stk);
    return 1;
}

void write_pack(const LeafArr *leaves, FILE *o3) {
    for (size_t i = 0; i < leaves->len; i++) {
        Node *n = leaves->data[i];
        fprintf(o3, "%d((%d,%d)(%d,%d))\n", n->label, n->w, n->h, n->x, n->y);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 5) return EXIT_FAILURE;

    FILE *o1 = fopen(argv[2], "w");
    if (!o1) return EXIT_FAILURE;
    FILE *o2 = fopen(argv[3], "w");
    if (!o2) { fclose(o1); return EXIT_FAILURE; }
    FILE *o3 = fopen(argv[4], "w");
    if (!o3) { fclose(o1); fclose(o2); return EXIT_FAILURE; }

    FILE *in = fopen(argv[1], "r");
    if (!in) {
        fclose(o1);
        fclose(o2);
        fclose(o3);
        return EXIT_FAILURE;
    }

    Node *root = NULL;
    LeafArr leaves;
    if (!parse_input(in, &root, &leaves)) {
        fclose(in);
        fclose(o1);
        fclose(o2);
        fclose(o3);
        return EXIT_FAILURE;
    }
    fclose(in);

    int ok = 1;
    if (!write_post_and_dim(root, o1, o2)) ok = 0;
    if (ok && !assign_coords(root)) ok = 0;
    if (ok) write_pack(&leaves, o3);

    free_tree(root);
    free(leaves.data);
    fclose(o1);
    fclose(o2);
    fclose(o3);

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
