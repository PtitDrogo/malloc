#include <stdio.h>
#include <stdlib.h>
#include "ft_malloc.h"

/* run with FT_MALLOC_CHECK_DOUBLE_FREE=1 */
int main(void)
{
    void *a = malloc(32);
    void *b = malloc(32);
    void *c = malloc(32);

    free(a);
    free(b); /* b is merged into a */
    free(b); /* should abort */
    fprintf(stderr, "BUG: double free not detected\n");
    free(c);
    return 0;
}