
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#define ALIGN16(n) (((n) + 15) & ~(size_t)15)

typedef struct s_block_hdr {
    size_t size;
    bool used;
} t_block_hdr;

static void split(t_block_hdr *block, size_t requested) {
    size_t need = ALIGN16(requested);

    if (block->size >= need + sizeof(t_block_hdr)) {
        t_block_hdr *rest = (t_block_hdr *)((char *)block + sizeof(t_block_hdr) + need);

        rest->size = block->size - need - sizeof(t_block_hdr);
        rest->used = false;
    }

    block->size = requested;
    block->used = true;
}

int main(void) {
    unsigned char memory[128] = {0};
    t_block_hdr *block = (t_block_hdr *)memory;

    size_t header_size = sizeof(t_block_hdr);
    size_t requested = 32;

    // Leave exactly one byte less than the header size.
    block->size = ALIGN16(requested) + header_size - 1;
    block->used = false;

    printf("Header size: %zu\n", header_size);
    printf("Original block size: %zu\n", block->size);
    printf("Requested size: %zu\n", requested);

    split(block, requested);

    t_block_hdr *rest = (t_block_hdr *)(memory + header_size + ALIGN16(requested));

    printf("Remaining block size: %zu\n", rest->size);

    if (rest->size > 1000000)
        printf("BUG CONFIRMED: unsigned underflow!\n");

    return 0;
}
