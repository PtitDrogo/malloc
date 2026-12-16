#include <stdlib.h>
#include <unistd.h>
#include "ft_malloc.h"

int main(void)
{
    alarm(3); /* a hang shows up as "Alarm clock" */
    void *p = malloc((size_t)1 << 60); /* mmap fails */
    if (!p)
        write(1, "OK: got NULL\n", 13);
    return 0;
}