#include "sources/ft_malloc.c"
#include <string.h>

static int g_pass, g_fail;
static const char *TYPES[] = {"TINY", "SMALL", "LARGE"};

#define CHECK(cond, msg)                                                                                               \
    do {                                                                                                               \
        if (cond) {                                                                                                    \
            g_pass++;                                                                                                  \
            printf("  [OK]   %s\n", msg);                                                                              \
        } else {                                                                                                       \
            g_fail++;                                                                                                  \
            printf("  [FAIL] %s (line %d)\n", msg, __LINE__);                                                          \
        }                                                                                                              \
    } while (0)
#define TITLE(s) printf("\n========== %s ==========\n", s)

// Prints every zone and block, free ones included. Long zones are truncated.
static void dump(const char *label) {
    printf("\n  --- heap: %s ---\n", label);
    if (!g_heap)
        printf("  (empty)\n");
    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        printf("  [%-5s] %p  total=%zu  used_count=%zu\n", TYPES[z->type], (void *)z, z->total_size, z->used_count);
        int i = 0, hidden = 0;
        for (t_block_hdr *b = (t_block_hdr *)(z + 1); b; b = z->type == LARGE ? NULL : next_block(z, b), i++) {
            if (i < 8 || !next_block(z, b) || z->type == LARGE)
                printf("      #%-3d %p  %-4s  size=%zu\n", i, (void *)(b + 1), b->used ? "USED" : "free", b->size);
            else
                hidden++;
        }
        if (hidden)
            printf("      (%d more blocks hidden)\n", hidden);
    }
}

// Structural invariants: blocks tile the zone, counters match, free blocks are merged.
static bool heap_ok(void) {
    for (t_zone_hdr *z = g_heap; z; z = z->next) {
        char *end = (char *)z + z->total_size;
        size_t used = 0;
        bool prev_free = false;
        t_block_hdr *b = (t_block_hdr *)(z + 1);
        if (z->type == LARGE)
            continue;
        while (b) {
            char *stop = (char *)(b + 1) + ALIGN16(b->size);
            if (stop > end) {
                printf("  !! block %p overflows its zone\n", (void *)(b + 1));
                return false;
            }
            if (!b->used && prev_free) {
                printf("  !! unmerged free blocks at %p\n", (void *)(b + 1));
                return false;
            }
            prev_free = !b->used;
            used += b->used;
            b = next_block(z, b);
        }
        if (used != z->used_count) {
            printf("  !! used_count=%zu but %zu used blocks\n", z->used_count, used);
            return false;
        }
    }
    return true;
}

static int count_zones(t_zone_type t) {
    int n = 0;
    for (t_zone_hdr *z = g_heap; z; z = z->next)
        n += z->type == t;
    return n;
}

static bool filled(const void *p, int c, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (((const unsigned char *)p)[i] != (unsigned char)c)
            return false;
    return true;
}

static void test_basics(void) {
    TITLE("basics and size boundaries");
    size_t sizes[] = {1, 16, 17, 127, 128, 129, 4095, 4096, 4097, 100000};
    int n = sizeof(sizes) / sizeof(*sizes);
    void *p[10];

    CHECK(ft_malloc(0) == NULL, "malloc(0) returns NULL");
    CHECK(ft_malloc(SIZE_MAX) == NULL, "malloc(SIZE_MAX) returns NULL");
    for (int i = 0; i < n; i++) {
        p[i] = ft_malloc(sizes[i]);
        printf("  malloc(%zu) = %p  -> %s\n", sizes[i], p[i], TYPES[get_alloc_type(sizes[i])]);
        CHECK(p[i] && (uintptr_t)p[i] % 16 == 0, "non-NULL and 16-byte aligned");
        if (p[i])
            memset(p[i], 'A' + i, sizes[i]);
    }
    for (int i = 0; i < n; i++)
        CHECK(p[i] && filled(p[i], 'A' + i, sizes[i]), "data intact (no overlap)");
    dump("after boundary allocations");
    printf("\n");
    show_alloc_mem();
    for (int i = 0; i < n; i++)
        ft_free(p[i]);
    dump("after freeing them all");
    CHECK(count_zones(LARGE) == 0, "LARGE zones are unmapped");
    CHECK(heap_ok(), "heap consistent");
}

static void test_zones(t_zone_type type, size_t size) {
    TITLE(type == TINY ? "TINY zone growth and release" : "SMALL zone growth and release");
    enum { N = 400 };
    static void *p[N];
    bool ok = true;

    for (int i = 0; i < N; i++) {
        p[i] = ft_malloc(size);
        if (p[i])
            memset(p[i], i, size);
        else
            ok = false;
        if (i == 99)
            CHECK(count_zones(type) == 1, "first 100 allocations fit in one zone");
    }
    CHECK(ok, "400 allocations succeeded");
    printf("  zones of this type: %d\n", count_zones(type));
    dump("full");
    for (int i = 0; i < N; i++) {
        if (p[i] && !filled(p[i], i, size))
            ok = false;
        ft_free(p[i]);
    }
    CHECK(ok, "data intact");
    dump("all freed");
    CHECK(count_zones(type) == 1, "exactly one empty zone is kept");
    CHECK(heap_ok(), "heap consistent");
}

static void test_coalesce(void) {
    TITLE("free, reuse and coalescing");
    char *a = ft_malloc(32), *b = ft_malloc(32), *c = ft_malloc(32), *d = ft_malloc(32);
    dump("a b c d allocated");
    ft_free(b);
    dump("b freed (hole)");
    char *e = ft_malloc(20);
    CHECK(e == b, "hole is reused");
    ft_free(e);
    ft_free(c);
    dump("b and c freed: should be ONE block");
    CHECK(heap_ok(), "neighbours merged");
    e = ft_malloc(80);
    CHECK(e == b, "80 bytes fit in the merged hole");
    ft_free(a);
    ft_free(d);
    ft_free(e);
    dump("everything freed");
    CHECK(heap_ok(), "heap consistent");
}

static void test_invalid(void) {
    TITLE("invalid and double free");
    int local = 42;
    char *p = ft_malloc(64), *big = ft_malloc(10000);

    ft_free(NULL);
    ft_free(&local);
    ft_free(p + 16);
    ft_free(big + 16);
    CHECK(heap_ok() && count_zones(LARGE) == 1, "bad pointers are ignored");
    CHECK(ft_realloc(&local, 10) == NULL, "realloc(stack pointer) returns NULL");
    CHECK(ft_realloc(p + 16, 10) == NULL, "realloc(middle of block) returns NULL");
    ft_free(p);
    ft_free(p);
    ft_free(big);
    ft_free(big);
    CHECK(heap_ok(), "double free is ignored");
    CHECK(ft_realloc(p, 10) == NULL, "realloc(freed pointer) returns NULL");
}

static void test_realloc(void) {
    TITLE("realloc");
    size_t steps[] = {40, 48, 100, 2000, 4096, 5000, 50000, 200, 8, 1000};
    size_t old = 24;
    char *p = ft_realloc(NULL, old);

    CHECK(p != NULL, "realloc(NULL, n) acts as malloc");
    if (!p)
        return;
    memset(p, 'x', old);
    for (size_t i = 0; i < sizeof(steps) / sizeof(*steps); i++) {
        char *q = ft_realloc(p, steps[i]);
        printf("\n  realloc %zu -> %zu : %p -> %p (%s)\n", old, steps[i], (void *)p, (void *)q,
               p == q ? "in place" : "moved");
        CHECK(q && filled(q, 'x', MIN(old, steps[i])), "content preserved");
        if (!q)
            break;
        p = q;
        old = steps[i];
        memset(p, 'x', old);
        dump("after realloc");
        CHECK(heap_ok(), "heap consistent");
    }
    CHECK(ft_realloc(p, 0) == NULL, "realloc(p, 0) returns NULL");
    CHECK(heap_ok(), "heap consistent");
}

static void test_stress(void) {
    TITLE("random stress (fixed seed)");
    enum { SLOTS = 300, OPS = 20000 };
    static unsigned char *p[SLOTS];
    static size_t len[SLOTS];
    int op;

    srand(42);
    for (op = 0; op < OPS; op++) {
        int i = rand() % SLOTS, r = rand() % 100;
        size_t n = 1 + rand() % (r < 60 ? 128 : r < 95 ? 4096 : 20000);

        if (p[i] && !filled(p[i], i, len[i]))
            break;
        if (p[i] && rand() % 2) {
            ft_free(p[i]);
            p[i] = NULL;
        } else {
            unsigned char *q = ft_realloc(p[i], n);
            if (!q || (p[i] && !filled(q, i, MIN(n, len[i]))))
                break;
            p[i] = q;
            len[i] = n;
            memset(q, i, n);
        }
        if (!heap_ok())
            break;
        if (op % 5000 == 0)
            printf("  op %5d: zones TINY=%d SMALL=%d LARGE=%d\n", op, count_zones(TINY), count_zones(SMALL),
                   count_zones(LARGE));
    }
    printf("  stopped at op %d/%d\n", op, OPS);
    CHECK(op == OPS, "no corruption during stress");
    for (int i = 0; i < SLOTS; i++)
        ft_free(p[i]);
    dump("after stress cleanup");
    CHECK(count_zones(TINY) <= 1 && count_zones(SMALL) <= 1 && count_zones(LARGE) == 0, "no leftover zones");
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0); // keep output visible if something segfaults
    test_basics();
    test_zones(TINY, 128);
    test_zones(SMALL, 1024);
    test_coalesce();
    test_invalid();
    test_realloc();
    test_stress();
    printf("\n");
    show_alloc_mem();
    printf("\nRESULT: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}