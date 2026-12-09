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

int get_alloc_type(size_t size) {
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

static size_t get_block_size(int alloc_type) { return PAGE_SIZE / (alloc_type == TINY ? 32 : 1); }

size_t to_mmap_size(size_t size) {
    int alloc_type = get_alloc_type(size);
    size_t new_size;
    if (alloc_type == LARGE) {
        new_size = size + sizeof(t_block_hdr);
    } else {
        new_size = (get_block_size(alloc_type) + sizeof(t_block_hdr)) * ALLOCS_PER_ZONE;
    }
    printf("new Size in mmap = %li\n", new_size);
    return new_size + sizeof(t_zone_hdr);
}

void *ft_malloc(size_t size) {
    // NOTE this assumes i have no metadata what so ever, which is not true !
    if (size == 0 || size > SIZE_MAX - 15) {
        return NULL;
    }

    // Get the type of allocation
    int alloc_type = get_alloc_type(size);

    // I should look if there is already an allocation of this caliber that exists.
    // so theres already at least one other allocation
    if (g_heap && alloc_type != LARGE) {
        t_zone_hdr *cur = g_heap;

        while (cur->next) {
            if (cur->type == alloc_type && cur->used_count < ALLOCS_PER_ZONE) {
                // we can pick the first available zone here and call it a day.
                t_block_hdr *header = (t_block_hdr *)(cur + 1);
                // Fuck the linked list we just advance one by one.

                if (header->free) {
                    header->free = false;
                    cur->used_count++;
                    return header + 1;
                }
            }
            cur = cur->next;
        }
    }

    size_t pages = (size + PAGE_SIZE - 1) / PAGE_SIZE; // tkt
    size_t page_len = pages * PAGE_SIZE + sizeof(t_block_hdr);
    printf("%lu\n", pages);

    void *ptr = mmap(NULL, page_len, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (ptr == MAP_FAILED) {
        perror("mmap");
        return NULL;
    }

    // Lets pretend this is the case where nothing has been allocated yet.

    if (!g_heap) {
        g_heap = (t_zone_hdr *)ptr;
        *g_heap = (t_zone_hdr){
            .next = NULL,
            // .prev = NULL,
            .total_size = page_len,
            .type = alloc_type,
            .used_count = 1,
        };
    }

    // Returning the start of the usable memory.
    return ptr + sizeof(t_zone_hdr) + sizeof(t_block_hdr);
}

// A classic ft_free implementation just dereference the given pointer to flip the boolean.
// I am not 99% sure that a segfault on free will be tolerated by the 42 tests.
// So here we iterate through all the allocated zones to make sure the given pointer actually exists.

void ft_free(void *ptr) {
    if (ptr == NULL) {
        return;
    }

    t_zone_hdr *cur_zone = g_heap;
    while (cur_zone) {
        bool isPtrInZone = (char *)ptr > (char *)cur_zone && (char *)ptr < (char *)cur_zone + cur_zone->total_size;
        if (isPtrInZone) {
            t_block_hdr *cur_block = (t_block_hdr *)(cur_zone + 1);

            if (cur_zone->type == LARGE) {
                if (ptr == cur_block + 1 && !cur_block->free) {
                    cur_block->free = true;
                    cur_zone->used_count--;
                }
                return;
            }

            size_t total_block_size = get_block_size(cur_zone->type) + sizeof(t_block_hdr);
            for (size_t i = 0; i < ALLOCS_PER_ZONE; i++) {
                t_block_hdr *b = (t_block_hdr *)((char *)cur_block + (i * total_block_size));

                if ((b + 1) == ptr) {
                    if (!b->free) {
                        b->free = true;
                        cur_zone->used_count--;
                    }
                    return;
                }
            }
        }
        cur_zone = cur_zone->next;
    }
    return;
}

void *ft_realloc(void *ptr, size_t size) {
    (void)ptr;
    (void)size;
    return (NULL);
}

void ft_show_alloc_mem(void) {
    // t_block_hdr *cur = g_heap;

    ft_printf("g_heap ptr address %p\n", g_heap);

    // while (cur) {
    //     ft_printf("Block address: %p\n", cur);
    //     ft_printf("Size: %zu bytes\n", cur->size);
    //     ft_printf("Free: %s\n", cur->free ? "yes" : "no");
    //     // ft_printf("Next: %p\n", cur->next);
    //     ft_printf("-------------------------\n");

    //     cur++;
    // }
}