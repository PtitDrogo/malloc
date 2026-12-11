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

static size_t get_block_size(t_zone_type alloc_type) { return PAGE_SIZE / (alloc_type == TINY ? 32 : 1); }

static t_block_hdr *next_block(const t_zone_hdr *z, const t_block_hdr *b) {
    char *next = (char *)(b + 1) + ALIGN16(b->size);

    if (next >= (char *)z + z->total_size)
        return NULL;
    return (t_block_hdr *)next;
}

size_t to_mmap_size(size_t size) {
    t_zone_type alloc_type = get_alloc_type(size);
    size_t new_size;
    if (alloc_type == LARGE) {
        new_size = size + sizeof(t_block_hdr);
    } else {
        new_size = (get_block_size(alloc_type) + sizeof(t_block_hdr)) * ALLOCS_PER_ZONE;
    }

    // round to page per subject
    size_t page = sysconf(_SC_PAGESIZE);
    return (new_size + sizeof(t_zone_hdr) + page - 1) / page * page;
}

static bool has_other_zone_of_type(t_zone_hdr *self) {
    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        if (z != self && z->type == self->type) {
            return true;
        }
    }
    return false;
}

// block is free, and b->size is already a multiple of 16
static void split(t_block_hdr *block, size_t requested) {
    size_t need = ALIGN16(requested);

    if (block->size > need) {
        t_block_hdr *rest = (t_block_hdr *)((char *)block + sizeof(t_block_hdr) + need);
        rest->size = block->size - need - sizeof(*rest);
        rest->used = false;
    }
    block->size = requested;
    block->used = true;
}

static void unlink_list(const t_zone_hdr *cur, t_zone_hdr *prev) {
    if (!prev) {
        g_heap = cur->next;
    } else {
        prev->next = cur->next;
    }
}

static void link_list(t_zone_hdr *zone) {
    t_zone_hdr **link = &g_heap;
    while (*link) {
        link = &(*link)->next;
    }
    *link = zone;
}

// Returns the start of mmap memory
static t_zone_hdr *create_zone(size_t size) {
    t_zone_type type = get_alloc_type(size);
    size_t total_size = to_mmap_size(size);

    void *ptr = mmap(NULL, total_size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (ptr == MAP_FAILED) {
        perror("mmap");
        return NULL;
    }

    t_zone_hdr *zone = (t_zone_hdr *)ptr;
    *zone = (t_zone_hdr){
        .next = NULL,
        .total_size = total_size,
        .type = type,
        .used_count = 1,
    };

    t_block_hdr *block = (t_block_hdr *)(zone + 1);

    if (type == LARGE) {
        block->size = size;
        block->used = true;
    } else {
        block->size = total_size - sizeof(t_zone_hdr) - sizeof(t_block_hdr);
        block->used = false;
        split(block, size);
    }
    return zone;
}

static t_meta_data_ptr find_meta_data(const void *ptr) {
    t_zone_hdr *prev = NULL;
    for (t_zone_hdr *z = g_heap; z; prev = z, z = z->next) {
        if ((char *)ptr <= (char *)z || (char *)ptr >= (char *)z + z->total_size)
            continue;

        t_block_hdr *b = (t_block_hdr *)(z + 1);
        while (b) {
            if (b + 1 == ptr) {
                return (t_meta_data_ptr){z, b, prev};
            }
            b = (z->type == LARGE) ? NULL : next_block(z, b); // Ugh
        }
        return (t_meta_data_ptr){NULL, NULL, NULL};
    }
    return (t_meta_data_ptr){NULL, NULL, NULL};
}

static void coalesce(t_zone_hdr *zone) {
    t_block_hdr *block = (t_block_hdr *)(zone + 1);

    while (block) {
        t_block_hdr *next_b = next_block(zone, block);
        if (next_b && !block->used && !next_b->used)
            block->size += sizeof(t_block_hdr) + next_b->size;
        else
            block = next_b;
    }
}

void *ft_malloc(size_t size) {
    if (size == 0 || size > SIZE_MAX - 15 - sizeof(t_zone_hdr) - sizeof(t_block_hdr) - PAGE_SIZE) {
        return NULL;
    }

    t_zone_type alloc_type = get_alloc_type(size);

    // Use already allocated memory
    if (g_heap && alloc_type != LARGE) {
        t_zone_hdr *zone = g_heap;
        while (zone) {
            if (zone->type == alloc_type) {
                for (t_block_hdr *b = (t_block_hdr *)(zone + 1); b; b = next_block(zone, b)) {
                    if (!b->used && b->size >= ALIGN16(size)) {
                        split(b, size);
                        zone->used_count++;
                        return b + 1;
                    }
                }
            }
            zone = zone->next;
        }
    }

    // Below code should stay the same, its for when we are creating a brand new zone, nothing changes.
    t_zone_hdr *ptr = create_zone(size);
    if (!ptr)
        return NULL;
    link_list(ptr);
    return (char *)ptr + sizeof(t_zone_hdr) + sizeof(t_block_hdr);
}

// A classic ft_free implementation just dereference the given pointer to flip the boolean.
// I am not 99% sure that a segfault on free will be tolerated by the 42 tests.
// So here we iterate through all the allocated zones to make sure the given pointer actually exists.

void ft_free(void *ptr) {
    if (ptr == NULL) {
        return;
    }

    t_meta_data_ptr ptr_hdrs = find_meta_data(ptr);
    t_block_hdr *block = ptr_hdrs.block;
    t_zone_hdr *zone = ptr_hdrs.zone;
    if (!block || !zone)
        return;

    if (zone->type == LARGE) {
        if (block->used) {
            block->used = false;
            zone->used_count--;
            unlink_list(zone, ptr_hdrs.prev);
            munmap(zone, zone->total_size);
        }
        return;
    }

    if (!block->used) {
        return;
    }

    block->used = false;
    block->size = ALIGN16(block->size);
    zone->used_count--;
    if (!zone->used_count && has_other_zone_of_type(zone)) {
        unlink_list(zone, ptr_hdrs.prev);
        munmap(zone, zone->total_size);
        return;
    }
    // so now below I should just coalesce my shit.
    coalesce(zone);
    return;
}

void *ft_realloc(void *ptr, size_t size) {
    if (!ptr)
        return ft_malloc(size);
    if (size == 0) {
        ft_free(ptr);
        return NULL;
    }

    t_meta_data_ptr ptr_hdrs = find_meta_data(ptr);
    if (!ptr_hdrs.block || !ptr_hdrs.block->used)
        return NULL;

    size_t capacity = ALIGN16(ptr_hdrs.block->size);
    if (size <= capacity) {
        if (ptr_hdrs.zone->type == LARGE) {
            ptr_hdrs.block->size = size;
        } else {
            ptr_hdrs.block->size = capacity;
            split(ptr_hdrs.block, size); // creates a free block from the leftover
            coalesce(ptr_hdrs.zone);     // merges it with a free neighbor
        }
        return ptr;
    }

    void *new_ptr = ft_malloc(size);
    if (!new_ptr)
        return NULL;
    ft_memcpy(new_ptr, ptr, MIN(ptr_hdrs.block->size, size));
    ft_free(ptr);
    return new_ptr;
}

static void print_zone(const t_zone_hdr *zone, size_t *total) {
    static const char *names[] = {"TINY", "SMALL", "LARGE"};
    ft_printf("%s : %p\n", names[zone->type], (void *)zone);

    const t_block_hdr *block = (const t_block_hdr *)(zone + 1);
    while (block) {
        if (block->used) {
            char *start = (char *)(block + 1);
            ft_printf("%p - %p : %zu bytes\n", start, start + block->size, block->size);
            *total += block->size;
        }
        block = (zone->type == LARGE) ? NULL : next_block(zone, block);
    }
}

void show_alloc_mem(void) {
    size_t total = 0;
    ft_printf("Load bearing ft_ft_printfs\n");

    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        print_zone(z, &total);
    }
    ft_printf("Total : %zu bytes\n", total);
}