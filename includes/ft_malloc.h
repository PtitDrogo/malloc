#ifndef MALLOC_H
#define MALLOC_H

#define _DEFAULT_SOURCE

#include "libft.h"
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

#define PAGE_SIZE sysconf(_SC_PAGESIZE) // Change this later so i dont syscall everytime ig.
#define ALLOCS_PER_ZONE 128

#define TINY 1
#define SMALL 2
#define LARGE 3
#define ALIGN16(n) (((n) + 15) & ~(size_t)15)

typedef struct s_block_hdr {
    size_t size; // asked for size (for realloc) //we can potentially just store the size if we are being hackermen.
    bool free;
} t_block_hdr;

typedef struct s_zone_hdr {
    struct s_zone_hdr *next;
    // struct s_zone *prev; //Not super sure I need it but zones are kinda free.
    size_t total_size; // passed to mmap
    size_t used_count;
    int type; // TINY/SMALL/LARGE
} t_zone_hdr;

void *ft_malloc(size_t size);
void ft_free(void *ptr);
void *ft_realloc(void *ptr, size_t size);
void ft_show_alloc_mem(void);

// tmp for testing.
size_t to_mmap_size(size_t size);

#endif