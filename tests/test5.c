#include "../includes/ft_malloc.h"

#define M (1024 * 1024)
#include <mcheck.h>
#include <stdlib.h>

int main() {
    // malloc(5000);

    mtrace();
    char *a = malloc(20);
    char *b = malloc(500);
    char *c = malloc(500);
    char *d = malloc(500);
    // char *awd = malloc(5000);
    // char *pp = malloc(5000);
    // char *ppp = malloc(5000);
    // char *zz = malloc(5000);
    // free(awd);
    // free(pp);
    // free(ppp);
    // free(zz);
    memcpy(a, "Salut la team", 14);
    memcpy(b, "Salut la team 1", 16);
    memcpy(c, "Salut la team 2", 16);
    memcpy(d, "Salut la team 3", 16);
    // show_hex_dump();
    char *x = realloc(a, 10);
    memcpy(x, "Salut la team", 15);
    free(x);

    // printf("\n");

    // malloc(15);
    // show_hex_dump(a);

    free(b);
    free(c);
    // show_alloc_mem();
    // show_hex_dump(NULL);
    free(a);
    free(d);
    malloc(20);
    show_alloc_mem();

    return (0);
}