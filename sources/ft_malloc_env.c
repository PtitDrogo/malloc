#include "ft_malloc_env.h"

static t_env_vars g_env;

static void init_env(void) {
    g_env.scribble = getenv("FT_MALLOC_SCRIBBLE") != NULL;
    g_env.verbose = getenv("FT_MALLOC_VERBOSE") != NULL;
    g_env.show_at_exit = getenv("FT_MALLOC_SHOW_AT_EXIT") != NULL;
    g_env.check_uaf = getenv("FT_MALLOC_CHECK_UAF") != NULL;
    g_env.canary = getenv("FT_MALLOC_CANARY") != NULL;
    g_env.check_double_free = getenv("FT_MALLOC_CHECK_DOUBLE_FREE") != NULL;

    const char *v = getenv("FT_MALLOC_FAIL_AT");
    g_env.fail_at = v ? (size_t)ft_atoi(v) : 0;
    g_env.alloc_count = 0;

    if (g_env.check_uaf)
        g_env.scribble = true;

    g_env.page_size = (size_t)sysconf(_SC_PAGESIZE);

    g_env.initialized = true;
}

const t_env_vars *get_env(void) {
    if (!g_env.initialized)
        init_env();
    return &g_env;
}

void increment_alloc_count() { g_env.alloc_count++; }
