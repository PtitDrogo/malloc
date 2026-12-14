// #include "../includes/ft_malloc.h"

#define M (1024 * 1024)
#include <stdlib.h>
#include <mcheck.h>

void show_alloc_mem(void);
void show_alloc_mem_ex(void);

int main() {
    mtrace();
    void *a = malloc(1);
    void *great = realloc(a, 15);
    void *great2 = realloc(great, 1);
    void *great3 = realloc(great2, 5000);
    free(great);
    free(great3);
    void *b = malloc(2);
    void *c = malloc(4);
    void *d = malloc(8);
    void *e = malloc(16);
    void *f = malloc(32);
    void *g = malloc(64);
    void *h = malloc(128);
    void *i = malloc(256);
    void *j = malloc(512);
    void *k = malloc(1024);
    void *l = malloc(1024 * 2);
    void *m = malloc(1024 * 4);
    void *n = malloc(1024 * 32);
    void *o = malloc(M);
    void *p = malloc(16 * M);
    void *q = malloc(128 * M);

    mtrace();
    // show_alloc_mem();
    free(a);
    free(b);
    free(c);
    free(d);
    free(e);
    free(f);
    free(g);
    free(h);
    free(i);
    free(j);
    free(k);
    free(l);
    free(m);
    free(n);
    free(o);
    free(p);
    free(q);
    // show_alloc_mem_ex();
    mtrace();
    return (0);
}