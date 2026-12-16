#include "internal.h"

t_zone_hdr *g_heap = NULL;
pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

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
