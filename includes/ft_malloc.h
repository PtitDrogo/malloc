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

typedef enum e_zone_type { TINY, SMALL, LARGE } t_zone_type;

#define ALIGN16(n) (((n) + 15) & ~(size_t)15)
#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct s_block_hdr {
    size_t size; // asked for size (for realloc) //we can potentially just store the size if we are being hackermen.
    bool used;
} t_block_hdr;

typedef struct s_zone_hdr {
    struct s_zone_hdr *next;
    // struct s_zone_hdr *prev; //for realloc and stuff
    size_t total_size; // passed to mmap
    size_t used_count;
    t_zone_type type;
} t_zone_hdr;

typedef struct s_meta_data_ptr {
    t_zone_hdr *zone;
    t_block_hdr *block;
    t_zone_hdr *prev;
} t_meta_data_ptr;

void *ft_malloc(size_t size);
void ft_free(void *ptr);
void *ft_realloc(void *ptr, size_t size);
void ft_show_alloc_mem(void);

#endif