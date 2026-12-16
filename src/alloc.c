#include "internal.h"

void *malloc_unlocked(size_t size) {
    if (size == 0)
        return NULL;
    if (size > SIZE_MAX - 15 - sizeof(t_zone_hdr) - sizeof(t_block_hdr) - get_env()->page_size) {
        errno = ENOMEM;
        return NULL;
    }

    if (get_env()->fail_at) {
        increment_alloc_count();
        if (get_env()->alloc_count == get_env()->fail_at) {
            errno = ENOMEM;
            return NULL;
        }
    }

    t_zone_type alloc_type = get_alloc_type(size);

    if (alloc_type != LARGE) {
        for (t_zone_hdr *zone = g_heap; zone; zone = zone->next) {
            if (zone->type != alloc_type)
                continue;
            for (t_block_hdr *b = (t_block_hdr *)(zone + 1); b; b = next_block(zone, b)) {
                if (b->used || b->size < ALIGN16(size))
                    continue;
                if (get_env()->check_uaf && !is_intact(b)) {
                    ft_printf(2, "malloc(): use after free detected in free block at %p\n", (void *)(b + 1));
                    abort();
                }
                split(b, size);
                zone->used_count++;
                paint(b + 1, size, SCRIBBLE_USED);
                set_canary(b);
                return b + 1;
            }
        }
    }

    t_zone_hdr *zone = create_zone(size);
    if (!zone)
        return NULL;
    link_list(zone);

    void *result = (char *)zone + sizeof(t_zone_hdr) + sizeof(t_block_hdr);
    paint(result, size, SCRIBBLE_USED);
    set_canary((t_block_hdr *)(zone + 1));
    return result;
}

static void check_invalid_free(void *ptr) {
    for (t_zone_hdr *z = g_heap; z && get_env()->check_double_free; z = z->next) {
        if ((char *)ptr > (char *)z && (char *)ptr < (char *)z + z->total_size) {
            ft_printf(2, "free(): invalid pointer %p\n", ptr);
            abort();
        }
    }
}

// we don't trust ptr, hence this implementation.
void free_unlocked(void *ptr) {
    if (ptr == NULL) {
        return;
    }

    t_meta_data_ptr ptr_hdrs = find_meta_data(ptr);
    t_block_hdr *block = ptr_hdrs.block;
    t_zone_hdr *zone = ptr_hdrs.zone;
    if (!block || !zone) {
        check_invalid_free(ptr);
        return;
    }
    if (!block->used) {
        if (get_env()->check_double_free) {
            ft_printf(2, "free(): double free detected at %p\n", block + 1);
            abort();
        }
        return;
    }
    check_canary(block);
    block->used = false;
    zone->used_count--;
    if (zone->type == LARGE) {
        unlink_list(zone, ptr_hdrs.prev);
        munmap(zone, zone->total_size);
        return;
    }

    block->size = ALIGN16(block->size);
    if (!zone->used_count && has_other_zone_of_type(zone)) {
        unlink_list(zone, ptr_hdrs.prev);
        munmap(zone, zone->total_size);
        return;
    }
    paint(block + 1, block->size, SCRIBBLE_FREE);
    coalesce(zone);
    return;
}

void *realloc_unlocked(void *ptr, size_t size) {
    if (!ptr)
        return malloc_unlocked(size);
    if (size == 0) {
        free_unlocked(ptr);
        return NULL;
    }

    t_meta_data_ptr ptr_hdrs = find_meta_data(ptr);
    if (!ptr_hdrs.block || !ptr_hdrs.block->used)
        return NULL;

    check_canary(ptr_hdrs.block);

    size_t capacity = ALIGN16(ptr_hdrs.block->size);
    if (size <= capacity) {
        if (ptr_hdrs.zone->type == LARGE) {
            ptr_hdrs.block->size = size;
        } else {
            ptr_hdrs.block->size = capacity;
            split(ptr_hdrs.block, size);
            coalesce(ptr_hdrs.zone);
        }
        set_canary(ptr_hdrs.block);
        return ptr;
    }

    void *new_ptr = malloc_unlocked(size);
    if (!new_ptr)
        return NULL;
    ft_memcpy(new_ptr, ptr, MIN(ptr_hdrs.block->size, size));
    free_unlocked(ptr);
    return new_ptr;
}
