#include "internal.h"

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

static size_t get_block_size(t_zone_type alloc_type) { return get_env()->page_size / (alloc_type == TINY ? 32 : 1); }

static size_t to_mmap_size(size_t size) {
    t_zone_type alloc_type = get_alloc_type(size);
    size_t new_size;
    if (alloc_type == LARGE) {
        new_size = ALIGN16(size) + sizeof(t_block_hdr);
    } else {
        new_size = (get_block_size(alloc_type) + sizeof(t_block_hdr)) * ALLOCS_PER_ZONE;
    }

    size_t page = get_env()->page_size;
    return (new_size + sizeof(t_zone_hdr) + page - 1) / page * page;
}

bool has_other_zone_of_type(t_zone_hdr *self) {
    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        if (z != self && z->type == self->type) {
            return true;
        }
    }
    return false;
}

void unlink_list(const t_zone_hdr *cur, t_zone_hdr *prev) {
    if (!prev) {
        g_heap = cur->next;
    } else {
        prev->next = cur->next;
    }
}

void link_list(t_zone_hdr *zone) {
    t_zone_hdr **link = &g_heap;
    while (*link && (uintptr_t)*link < (uintptr_t)zone)
        link = &(*link)->next;
    zone->next = *link;
    *link = zone;
}

// Returns the start of mmap memory
t_zone_hdr *create_zone(size_t size) {
    t_zone_type type = get_alloc_type(size);
    size_t total_size = to_mmap_size(size);

    void *ptr = mmap(NULL, total_size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (ptr == MAP_FAILED) {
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

t_meta_data_ptr find_meta_data(const void *ptr) {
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
