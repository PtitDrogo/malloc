#include "ft_malloc.h"
#include "ft_malloc_env.h"
#include "debug.h"

static const char *realloc_tag(t_event e) {
    if (!e.ptr_in)
        return "malloc";
    if (e.size == 0)
        return "freed";
    if (!e.ptr_out)
        return "failed";
    if (e.ptr_out == e.ptr_in)
        return "in place";
    return "moved";
}

static void print_event(t_event e) {
    ft_printf(1, "@ %s:[%p] %c  ", program_invocation_name, e.caller, e.op);

    if (e.op == '+') {
        ft_printf(1, "%p size=%zu%s\n", e.ptr_out, e.size, e.ptr_out ? "" : "   (failed)");
    } else if (e.op == '-') {
        ft_printf(1, "%p\n", e.ptr_in);
    } else if (e.op == '>') {
        ft_printf(1, "%p -> %p size=%zu   (%s)\n", e.ptr_in, e.ptr_out, e.size, realloc_tag(e));
    }
}

static t_event history[HISTORY_LENGTH];
static size_t count = 0;

void record(t_event e) {
    history[count++ % HISTORY_LENGTH] = e;
    if (get_env()->verbose)
        print_event(e);
}

void show_alloc_mem_ex(void) {
    pthread_mutex_lock(&g_lock);
    size_t n = count < HISTORY_LENGTH ? count : HISTORY_LENGTH;

    ft_printf(1, "= Start\n");
    for (size_t i = count - n; i < count; i++)
        print_event(history[i % HISTORY_LENGTH]);
    pthread_mutex_unlock(&g_lock);
}
