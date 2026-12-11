#include <malloc.h>
#include <stdio.h>

int main(void) {
    malloc_info(0, stdout);

    printf("\n\n\n\n--------------------\n\n\n\n");
    malloc(100);
    malloc(5000);
    malloc(50000);
    malloc(100000);

    malloc_stats();
    return 0;
}