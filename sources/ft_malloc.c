#include "ft_malloc.h"
#include <pthread.h>
#include <stdint.h>

// Points to the first allocated zone header.
static t_zone_hdr *g_heap = NULL;
// static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

// tricks to store the free bit into the aligned size.
// Technicaly breaks the exemple in the subject, but idc maybe i can be a cool kid.
#define FREE_BIT 1UL

#define GET_SIZE(h) ((h)->size & ~(size_t)15)
#define IS_FREE(h) ((h)->size & FREE_BIT)
#define SET_FREE(h) ((h)->size |= FREE_BIT)
#define SET_USED(h) ((h)->size &= ~FREE_BIT)

// Introducing "ft_" in front of each function while coding them

t_zone_type get_alloc_type(size_t size) {
    int alloc_type;
    if (size <= 128) {
        alloc_type = TINY;
    } else if (size <= 4096) {
        alloc_type = SMALL;
    } else {
        alloc_type = LARGE;
    }
    return alloc_type;
}

/*
    [t_zone_hdr HEADER]
    [t_block HEADER]
    [              ] // size = 128 || 4096 || infinite
    [t_block HEADER]
    [              ]
    [t_block HEADER]
    [              ]
    [t_block HEADER]
    [              ]

*/

static size_t get_block_size(t_zone_type alloc_type) { return PAGE_SIZE / (alloc_type == TINY ? 32 : 1); }

size_t to_mmap_size(size_t size) {
    t_zone_type alloc_type = get_alloc_type(size);
    size_t new_size;
    if (alloc_type == LARGE) {
        new_size = size + sizeof(t_block_hdr);
    } else {
        new_size = (get_block_size(alloc_type) + sizeof(t_block_hdr)) * ALLOCS_PER_ZONE;
    }
    return new_size + sizeof(t_zone_hdr);
}

static bool has_zone_of_type(t_zone_type type) {
    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        if (z->type == type) {
            return true;
        }
    }
    return false;
}

static void unlink_list(t_zone_hdr *cur, t_zone_hdr *prev) {
    if (!prev) {
        g_heap = cur->next;
    } else {
        prev->next = cur->next;
    }
}

void *ft_malloc(size_t size) {
    // NOTE this assumes i have no metadata what so ever, which is not true !
    if (size == 0 || size > SIZE_MAX - 15) {
        return NULL;
    }

    t_zone_type alloc_type = get_alloc_type(size);

    // Use already allocated memory
    if (g_heap && alloc_type != LARGE) {
        t_zone_hdr *zone = g_heap;
        while (zone) {
            if (zone->type == alloc_type && zone->used_count < ALLOCS_PER_ZONE) {
                size_t total_block_size = get_block_size(zone->type) + sizeof(t_block_hdr);
                t_block_hdr *cur_block = (t_block_hdr *)(zone + 1);

                for (size_t i = 0; i < ALLOCS_PER_ZONE; i++) {
                    t_block_hdr *block = (t_block_hdr *)((char *)cur_block + (i * total_block_size));
                    if (!block->used) {
                        block->used = true;
                        block->size = size;
                        zone->used_count++;
                        return block + 1;
                    }
                }
            }
            zone = zone->next;
        }
    }

    size_t total_size = to_mmap_size(size);
    void *ptr = mmap(NULL, total_size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (ptr == MAP_FAILED) {
        perror("mmap");
        return NULL;
    }

    // Lets pretend this is the case where nothing has been allocated yet.
    printf("total_size = %zu\n", total_size);

    t_zone_hdr *zone = (t_zone_hdr *)ptr;
    *zone = (t_zone_hdr){
        .next = NULL,
        .total_size = total_size,
        .type = alloc_type,
        .used_count = 1,
    };
    t_block_hdr *block = (t_block_hdr *)(zone + 1);
    block->used = true;
    block->size = size;

    t_zone_hdr **link = &g_heap;
    while (*link) {
        link = &(*link)->next;
    }
    *link = zone;

    return block + 1;
}

// A classic ft_free implementation just dereference the given pointer to flip the boolean.
// I am not 99% sure that a segfault on free will be tolerated by the 42 tests.
// So here we iterate through all the allocated zones to make sure the given pointer actually exists.

void ft_free(void *ptr) {
    if (ptr == NULL) {
        return;
    }

    t_zone_hdr *cur_zone = g_heap;
    t_zone_hdr *prev = NULL;
    while (cur_zone) {
        bool isPtrInZone = (char *)ptr > (char *)cur_zone && (char *)ptr < (char *)cur_zone + cur_zone->total_size;
        if (isPtrInZone) {
            t_block_hdr *cur_block = (t_block_hdr *)(cur_zone + 1);

            if (cur_zone->type == LARGE) {
                if (ptr == cur_block + 1 && !cur_block->used) {
                    cur_block->used = false;
                    cur_zone->used_count--;
                    unlink_list(cur_zone, prev);
                    munmap(cur_zone, cur_zone->total_size);
                }
                return;
            }

            size_t total_block_size = get_block_size(cur_zone->type) + sizeof(t_block_hdr);
            for (size_t i = 0; i < ALLOCS_PER_ZONE; i++) {
                t_block_hdr *b = (t_block_hdr *)((char *)cur_block + (i * total_block_size));
                if ((b + 1) == ptr) {
                    if (!b->used) {
                        b->used = false;
                        cur_zone->used_count--;
                    }

                    if (!cur_zone->used_count && has_zone_of_type(cur_zone->type)) {
                        unlink_list(cur_zone, prev);
                        munmap(cur_zone, cur_zone->total_size);
                    }
                    return;
                }
            }
        }
        prev = cur_zone;
        cur_zone = cur_zone->next;
    }
    return;
}

void *ft_realloc(void *ptr, size_t size) {
    (void)ptr;
    (void)size;
    return (NULL);
}


//Buggy stuff that doesnt really work cuz vibed, fix tomorrow.
static void print_zone(t_zone_hdr *zone, size_t *total) {
    static const char *names[] = {"", "TINY", "SMALL", "LARGE"};
    printf("%s : %p\n", names[zone->type], (void *)zone);

    size_t count = (zone->type == LARGE) ? 1 : ALLOCS_PER_ZONE;
    size_t stride = (zone->type == LARGE) ? 0
                  : get_block_size(zone->type) + sizeof(t_block_hdr);

    for (size_t i = 0; i < count; i++) {
        t_block_hdr *b = (t_block_hdr *)((char *)(zone + 1) + i * stride);
        if (!b->used) {
            continue;
        }
        char *start = (char *)(b + 1);
        printf("%p - %p : %zu bytes\n", (void *)start, (void *)(start + b->size), b->size);
        *total += b->size;
    }
}

void ft_show_alloc_mem(void) {
    size_t total = 0;
    ft_printf("Salut la team\n");

    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        print_zone(z, &total);
    }
    printf("Total : %zu bytes\n", total);
}