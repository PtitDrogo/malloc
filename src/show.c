#include "internal.h"

static const char *g_zone_names[] = {"TINY", "SMALL", "LARGE"};

static void print_block_meta(const t_zone_hdr *z, const t_block_hdr *b) {
    size_t capacity = (z->type == LARGE) ? b->size : ALIGN16(b->size);

    ft_printf(1, "+-- BLOCK [%s] -------------------------------------------\n", b->used ? "USED" : "FREE");
    ft_printf(1, "| size   : %zu bytes (+%zu padding)\n", b->size, capacity - b->size);
    ft_printf(1, "| offset : +%zu from zone start\n", (size_t)((const char *)b - (const char *)z));
    ft_printf(1, "| zone   : %s, %zu blocks used\n", g_zone_names[z->type], z->used_count);
    ft_printf(1, "+--------------------------------------------------------\n");
}

static void put_byte(unsigned char c) {
    static const char hex[] = "0123456789abcdef";

    ft_printf(1, "%c%c ", hex[c >> 4], hex[c & 0xF]);
}

static void hex_line(const unsigned char *p, size_t n) {
    char ascii[17] = {0};

    ft_printf(1, "%p:  ", (const void *)p);
    for (size_t i = 0; i < 16; i++) {
        if (i < n) {
            put_byte(p[i]);
            ascii[i] = (p[i] >= 32 && p[i] < 127) ? p[i] : '.';
        } else {
            ft_printf(1, "   ");
        }
        if (i == 7)
            ft_printf(1, " ");
    }
    ft_printf(1, " |%s|\n", ascii);
}

static void hex_dump_block(const t_zone_hdr *z, const t_block_hdr *b) {
    const unsigned char *data = (const unsigned char *)(b + 1);

    print_block_meta(z, b);
    if (!b->used) {
        ft_printf(1, "  (free, contents not shown)\n\n");
        return;
    }

    for (size_t off = 0; off < b->size; off += 16)
        hex_line(data + off, MIN((size_t)16, b->size - off));
    ft_printf(1, "\n");
}

void show_hex_dump(void *ptr) {
    const t_zone_hdr *z;
    const t_block_hdr *start_block = NULL;

    pthread_mutex_lock(&g_lock);
    z = g_heap;
    if (ptr) {
        t_meta_data_ptr meta = find_meta_data(ptr);
        if (!meta.block) {
            ft_printf(1, "could not find ptr\n");
            pthread_mutex_unlock(&g_lock);
            return;
        }
        z = meta.zone;
        start_block = meta.block;
    }

    for (; z; z = z->next) {
        ft_printf(1, "==== %s ZONE %p | %zu bytes | %zu used ====\n\n", g_zone_names[z->type], (const void *)z,
                  z->total_size, z->used_count);

        const t_block_hdr *b = start_block ? start_block : (const t_block_hdr *)(z + 1);
        start_block = NULL;
        while (b) {
            hex_dump_block(z, b);
            b = (z->type == LARGE) ? NULL : next_block(z, b);
        }
    }
    pthread_mutex_unlock(&g_lock);
}
static void print_zone(const t_zone_hdr *zone, size_t *total) {
    ft_printf(1, "%s : %p\n", g_zone_names[zone->type], (void *)zone);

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

void show_alloc_mem(void) {
    pthread_mutex_lock(&g_lock);
    size_t total = 0;

    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        print_zone(z, &total);
    }
    ft_printf(1, "Total : %zu bytes\n", total);
    pthread_mutex_unlock(&g_lock);
}
