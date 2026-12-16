#ifndef FT_MALLOC_ENV_H
#define FT_MALLOC_ENV_H

#include "libft.h"

typedef struct s_env_vars {
    bool initialized;
    bool scribble;          // FT_MALLOC_SCRIBBLE
    bool verbose;           // FT_MALLOC_VERBOSE
    bool show_at_exit;      // FT_MALLOC_SHOW_AT_EXIT
    bool check_uaf;         // FT_MALLOC_CHECK_UAF
    bool canary;            // FT_MALLOC_CANARY
    bool check_double_free; // FT_MALLOC_CHECK_DOUBLE_FREE

    size_t fail_at;         // FT_MALLOC_FAIL_AT=N (0 = disabled)
    size_t alloc_count;     // runtime counter for fail_at

    size_t page_size;
} t_env_vars;

const t_env_vars *get_env(void);
void increment_alloc_count();

#endif