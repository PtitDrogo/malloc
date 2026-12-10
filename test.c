#include "ft_malloc.h"
#include "stdint.h"

#define ALLOC_SIZE 60

int main(void) {

    // printf("page size = %li\n", sysconf(_SC_PAGESIZE));
    // printf("page size = %li\n", sysconf(_SC_PAGESIZE) / 32);
    // printf("page size = %li\n", sysconf(_SC_PAGESIZE) / 4);

    // size_t test1 = to_mmap_size(12);
    // size_t test2 = to_mmap_size(4000);
    // size_t test3 = to_mmap_size(12000);

    // printf("test to mmap size %li\n", test1);
    // printf("test to mmap size %li\n", test2);
    // printf("test to mmap size %li\n", test3);

    // printf("size of t_zone_hdr %li\n", sizeof(t_zone_hdr));
    char *ptr;
    // for (int i = 0; i < 130; i++) {
    //     ptr = ft_malloc(ALLOC_SIZE);
    // }

    // for (int i = 0; i < 130; i++) {
    //     ptr = ft_malloc(4000);
    // }

    for (int i = 0; i < 5; i++) {
        ptr = ft_malloc(ALLOC_SIZE);
        if (!ptr) {
            printf("we got Null lets return\n");
            return 1;
        }
    }
    printf("SIZE MAX = : %lu\n", SIZE_MAX);
    // ptr[SIZE_MAX - 16] = 'C';

    ft_show_alloc_mem();
    printf("\n");
    struct rlimit rl;
    getrlimit(RLIMIT_AS, &rl);
    printf("LIMIT: soft: %lu, hard: %lu\n", (unsigned long)rl.rlim_cur, (unsigned long)rl.rlim_max);

    t_block_hdr *metadata = (t_block_hdr *)ptr - 1;

    ft_printf("Block address: %p\n", metadata);
    ft_printf("Size: %u bytes\n", (unsigned int)metadata->size);
    ft_printf("Used: %s\n", metadata->used ? "yes" : "no");
    ft_printf("-------------------------\n");

    return 0;
}

// int fd = open("README.MD", O_RDWR);
// struct stat sb;

// if (fstat(fd, &sb) == -1) {
//     perror("Could not get file size");
// }
// printf("the size of a page is %ld\n", sysconf(_SC_PAGESIZE));
// char *mapped_memory = mmap(NULL, sb.st_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, fd, 0);
// if (mapped_memory == MAP_FAILED) {
//     perror("mmap failed for some reason");
//     return 1;
// }

// for (int i = 0; i < sb.st_size; i++) {
//     printf("%c", mapped_memory[i]);
//     mapped_memory[i] = '5';
// }
// printf("\n");
// printf("The size of the mapped memory is %lu\n", sb.st_size);

// munmap(mapped_memory, sb.st_size);