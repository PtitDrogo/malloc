#include <stdio.h>
#include <stdlib.h>
#include "ft_malloc.h"

/* run with FT_MALLOC_CHECK_UAF=1 */
int main(void) {
    char *a = malloc(32);
    char *b = malloc(32);
    char *c = malloc(32);

    free(b);
    b[0] = 'X';           /* use after free */
    free(a);              /* merge repaints b and erases the evidence */
    void *d = malloc(32); /* should abort */
    fprintf(stderr, "BUG: use after free not detected\n");
    free(c);
    free(d);
    return 0;
}