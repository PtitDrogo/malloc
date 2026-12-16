#ifndef FT_MALLOC_ENV_H
#define FT_MALLOC_ENV_H

#include "libft.h"

typedef struct s_env_vars {
    bool initialized;
    bool scribble;
    bool verbose;
    bool show_at_exit;
    bool check_uaf;
    bool canary;
    bool check_double_free;

    size_t fail_at; // 0 = ignore
    size_t alloc_count;

    size_t page_size;
} t_env_vars;

const t_env_vars *get_env(void);
void increment_alloc_count();

#endif