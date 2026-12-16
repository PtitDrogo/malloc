#ifndef DEBUG_H
#define DEBUG_H

#include <pthread.h>
#include <stddef.h>

#define HISTORY_LENGTH 128

typedef struct s_event {
    char op; // '+', '-', '>'
    void *ptr_in;
    void *ptr_out;
    size_t size;
    char *caller;
} t_event;

extern pthread_mutex_t g_lock;
extern t_zone_hdr *g_heap;

void record(t_event e);
void show_alloc_mem_ex(void);

#endif