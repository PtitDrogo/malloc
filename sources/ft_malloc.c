#include "ft_malloc.h"
#include "debug.h"
#include "ft_malloc_env.h"

t_zone_hdr *g_heap = NULL;
pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static t_zone_type get_alloc_type(size_t size) {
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

t_block_hdr *next_block(const t_zone_hdr *z, const t_block_hdr *b) {
    char *next = (char *)(b + 1) + ALIGN16(b->size);

    if (next >= (char *)z + z->total_size)
        return NULL;
    return (t_block_hdr *)next;
}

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

static bool has_other_zone_of_type(t_zone_hdr *self) {
    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        if (z != self && z->type == self->type) {
            return true;
        }
    }
    return false;
}

static void paint(void *p, size_t n, unsigned char c) {
    if (get_env()->scribble)
        ft_memset(p, c, n);
}

static void check_canary(const t_block_hdr *b) {
    if (!get_env()->canary)
        return;
    const unsigned char *p = (const unsigned char *)(b + 1);
    size_t cap = ALIGN16(b->size);

    for (size_t i = b->size; i < cap; i++)
        if (p[i] != SCRIBBLE_CANARY) {
            ft_printf(2, "free(): buffer overflow detected at %p\n", (void *)p);
            abort();
        }
}

static void set_canary(t_block_hdr *b) {
    size_t cap = ALIGN16(b->size);
    if (get_env()->canary && cap > b->size)
        ft_memset((char *)(b + 1) + b->size, SCRIBBLE_CANARY, cap - b->size);
}

// block is free, and b->size is aligned
static void split(t_block_hdr *block, size_t requested) {
    size_t need = ALIGN16(requested);

    if (block->size >= need + sizeof(t_block_hdr)) {
        t_block_hdr *rest = (t_block_hdr *)((char *)block + sizeof(t_block_hdr) + need);
        rest->size = block->size - need - sizeof(t_block_hdr);
        rest->used = false;
        paint(rest + 1, rest->size, SCRIBBLE_FREE);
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
    while (*link && (uintptr_t)*link < (uintptr_t)zone)
        link = &(*link)->next;
    zone->next = *link;
    *link = zone;
}

static bool is_intact(const t_block_hdr *block) {
    const unsigned char *p = (const unsigned char *)(block + 1);
    for (size_t i = 0; i < block->size; i++)
        if (p[i] != SCRIBBLE_FREE)
            return false;
    return true;
}

// Returns the start of mmap memory
static t_zone_hdr *create_zone(size_t size) {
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

static void coalesce(t_zone_hdr *zone) {
    t_block_hdr *block = (t_block_hdr *)(zone + 1);

    while (block) {
        t_block_hdr *next_b = next_block(zone, block);
        if (next_b && !block->used && !next_b->used) {
            block->size += sizeof(t_block_hdr) + next_b->size;
            paint(next_b, sizeof(t_block_hdr), SCRIBBLE_FREE);
        } else
            block = next_b;
    }
}

static void *malloc_unlocked(size_t size) {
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
static void free_unlocked(void *ptr) {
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

static void *realloc_unlocked(void *ptr, size_t size) {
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

static void print_zone(const t_zone_hdr *zone, size_t *total) {
    static const char *names[] = {"TINY", "SMALL", "LARGE"};
    ft_printf(1, "%s : %p\n", names[zone->type], (void *)zone);

    const t_block_hdr *block = (const t_block_hdr *)(zone + 1);
    while (block) {
        if (block->used) {
            char *start = (char *)(block + 1);
            ft_printf(1, "%p - %p : %zu bytes\n", start, start + block->size, block->size);
            *total += block->size;
        }
        block = (zone->type == LARGE) ? NULL : next_block(zone, block);
    }
}

void *malloc(size_t size) {
    pthread_mutex_lock(&g_lock);
    void *result = malloc_unlocked(size);
    record((t_event){'+', NULL, result, size, __builtin_return_address(0)});
    pthread_mutex_unlock(&g_lock);
    return result;
}

void free(void *ptr) {
    pthread_mutex_lock(&g_lock);
    free_unlocked(ptr);
    record((t_event){'-', ptr, NULL, 0, __builtin_return_address(0)});
    pthread_mutex_unlock(&g_lock);
}

void *realloc(void *ptr, size_t size) {
    pthread_mutex_lock(&g_lock);
    void *result = realloc_unlocked(ptr, size);
    record((t_event){'>', ptr, result, size, __builtin_return_address(0)});
    pthread_mutex_unlock(&g_lock);
    return result;
}

void show_alloc_mem(void) {
    pthread_mutex_lock(&g_lock);
    size_t total = 0;

    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        print_zone(z, &total);
    }
    ft_printf(1, "Total : %zu bytes\n", total);
    pthread_mutex_unlock(&g_lock);
}

void *calloc(size_t n, size_t size) {
    if (size && n > SIZE_MAX / size) {
        errno = ENOMEM;
        return NULL;
    }
    void *p = malloc(n * size);
    if (p)
        ft_memset(p, 0, n * size);
    return p;
}

static void lock_heap(void) { pthread_mutex_lock(&g_lock); }
static void unlock_heap(void) { pthread_mutex_unlock(&g_lock); }

__attribute__((constructor)) static void setup_fork(void) { pthread_atfork(lock_heap, unlock_heap, unlock_heap); }

__attribute__((destructor)) static void report_at_exit(void) {
    if (get_env()->show_at_exit)
        show_alloc_mem();
}