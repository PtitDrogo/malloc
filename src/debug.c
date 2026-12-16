#include "internal.h"

void paint(void *p, size_t n, unsigned char c) {
    if (get_env()->scribble)
        ft_memset(p, c, n);
}

void check_canary(const t_block_hdr *b) {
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

void set_canary(t_block_hdr *b) {
    size_t cap = ALIGN16(b->size);
    if (get_env()->canary && cap > b->size)
        ft_memset((char *)(b + 1) + b->size, SCRIBBLE_CANARY, cap - b->size);
}

bool is_intact(const t_block_hdr *block) {
    const unsigned char *p = (const unsigned char *)(block + 1);
    for (size_t i = 0; i < block->size; i++)
        if (p[i] != SCRIBBLE_FREE)
            return false;
    return true;
}

static const char *prog_name(void) {
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__)
    return getprogname();
#else
    extern char *program_invocation_name; /* glibc; declared here so include order never matters */
    return program_invocation_name;
#endif
}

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
    ft_printf(1, "@ %s:[%p] %c  ", prog_name(), e.caller, e.op);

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
