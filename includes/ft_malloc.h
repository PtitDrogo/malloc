#ifndef MALLOC_H
#define MALLOC_H

#ifndef _DEFAULT_SOURCE
# define _DEFAULT_SOURCE
#endif
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "errno.h"

#include "libft.h"
#include <fcntl.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>

#define ALLOCS_PER_ZONE 128

#define ALIGN16(n) (((n) + 15) & ~(size_t)15)
#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define SCRIBBLE_USED 0x75
#define SCRIBBLE_FREE 0x66
#define SCRIBBLE_CANARY 0x63

typedef enum e_zone_type { TINY, SMALL, LARGE } t_zone_type;

typedef struct s_block_hdr {
    size_t size; // asked for size (for realloc)
    bool used;
} t_block_hdr;

typedef struct s_zone_hdr {
    struct s_zone_hdr *next;
    size_t total_size; // passed to mmap
    size_t used_count;
    t_zone_type type;
} t_zone_hdr;

typedef struct s_meta_data_ptr {
    t_zone_hdr *zone;
    t_block_hdr *block;
    t_zone_hdr *prev;
} t_meta_data_ptr;

// utils
t_meta_data_ptr find_meta_data(const void *ptr);
t_block_hdr *next_block(const t_zone_hdr *z, const t_block_hdr *b);

// api
void *malloc(size_t size);
void free(void *ptr);
void *realloc(void *ptr, size_t size);
void show_alloc_mem(void);
void show_hex_dump(void *ptr);
void *calloc(size_t n, size_t size);

#endif