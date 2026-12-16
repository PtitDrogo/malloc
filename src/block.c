#include "internal.h"

t_block_hdr *next_block(const t_zone_hdr *z, const t_block_hdr *b) {
    char *next = (char *)(b + 1) + ALIGN16(b->size);

    if (next >= (char *)z + z->total_size)
        return NULL;
    return (t_block_hdr *)next;
}

// block is free, and b->size is aligned
void split(t_block_hdr *block, size_t requested) {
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

void coalesce(t_zone_hdr *zone) {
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
