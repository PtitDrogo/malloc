#ifndef INTERNAL_H
#define INTERNAL_H

#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "ft_malloc.h"
#include "libft.h"

#include <errno.h>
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

/* ---- macros ---- */

#define ALLOCS_PER_ZONE 128
#define HISTORY_LENGTH 128

#define ALIGN16(n) (((n) + 15) & ~(size_t)15)
#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define SCRIBBLE_USED 0x75
#define SCRIBBLE_FREE 0x66
#define SCRIBBLE_CANARY 0x63

/* ---- types ---- */

typedef enum e_zone_type { TINY, SMALL, LARGE } t_zone_type;

typedef struct s_block_hdr {
    size_t size; // asked for size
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

typedef struct s_event {
    char op; // '+', '-', '>'
    void *ptr_in;
    void *ptr_out;
    size_t size;
    char *caller;
} t_event;

typedef struct s_env_vars {
    bool initialized;
    bool scribble;
    bool verbose;
    bool show_at_exit;
    bool check_uaf;
    bool canary;
    bool check_double_free;

    size_t fail_at; // 0 = ignore
    size_t alloc_count;

    size_t page_size;
} t_env_vars;

/* ---- globals ---- */

extern t_zone_hdr *g_heap;
extern pthread_mutex_t g_lock;

/* ---- env.c ---- */

const t_env_vars *get_env(void);
void increment_alloc_count(void);

/* ---- alloc.c ---- */

void *malloc_unlocked(size_t size);
void free_unlocked(void *ptr);
void *realloc_unlocked(void *ptr, size_t size);

/* ---- zone.c ---- */

t_zone_type get_alloc_type(size_t size);
t_zone_hdr *create_zone(size_t size);
void link_list(t_zone_hdr *zone);
void unlink_list(const t_zone_hdr *cur, t_zone_hdr *prev);
bool has_other_zone_of_type(t_zone_hdr *self);
t_meta_data_ptr find_meta_data(const void *ptr);

/* ---- block.c ---- */

t_block_hdr *next_block(const t_zone_hdr *z, const t_block_hdr *b);
void split(t_block_hdr *block, size_t requested);
void coalesce(t_zone_hdr *zone);

/* ---- debug.c ---- */

void paint(void *p, size_t n, unsigned char c);
void check_canary(const t_block_hdr *b);
void set_canary(t_block_hdr *b);
bool is_intact(const t_block_hdr *block);
void record(t_event e);

#endif
