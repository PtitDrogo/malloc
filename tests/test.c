#include "libft.h"
#include "ft_malloc.h"

int main() {

    char *a = malloc(20);
    char *b = malloc(500);
    char *c = malloc(500);
    char *d = malloc(5000);
    ft_memcpy(a, "Salut la team", 14);
    ft_memcpy(b, "Salut la team 1", 16);
    ft_memcpy(c, "Salut la team 2", 16);
    ft_memcpy(d + 2000, "Salut la team 2", 16);

    show_hex_dump(NULL);
    char *x = realloc(a, 10);
    ft_memcpy(x, "Salut la team", 10);
    free(x);
    free(b);

    show_alloc_mem();

    free(c);
    free(a);
    free(d);

    show_alloc_mem();
    show_alloc_mem_ex();

    // use after free test
    //  char *p = malloc(32);

    // free(p);
    // p[0] = 'X';

    // for (int i = 0; i < 100; i++)
    //     malloc(32);

    // Canary test
    //  char *canary = malloc(20);
    //  ft_memcpy(canary, "Salut la team AAAAAAAAAAAAAAAAA", 20);
    //  free(canary);

    // double free test
    //  char *doublef = malloc(20);
    //  free(doublef);
    //  free(doublef);

    return (0);
}