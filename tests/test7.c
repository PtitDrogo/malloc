
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define THREAD_COUNT 8
#define ITERATIONS 10000

static void *thread_test(void *arg)
{
    uintptr_t id = (uintptr_t)arg;

    for (int i = 0; i < ITERATIONS; i++)
    {
        size_t size = 32 + (i % 400);

        // Allocate
        unsigned char *ptr = malloc(size);
        if (!ptr)
        {
            printf("Thread %lu: malloc failed\n", (unsigned long)id);
            return NULL;
        }

        // Write to allocated memory
        memset(ptr, (int)id, size);

        // Verify written data
        for (size_t j = 0; j < size; j++)
        {
            if (ptr[j] != (unsigned char)id)
            {
                printf("Thread %lu: memory corruption after malloc\n",
                    (unsigned long)id);
                free(ptr);
                return NULL;
            }
        }

        // Reallocate
        size_t new_size = size + 500;
        unsigned char *new_ptr = realloc(ptr, new_size);
        if (!new_ptr)
        {
            free(ptr);
            printf("Thread %lu: realloc failed\n", (unsigned long)id);
            return NULL;
        }

        // Check that realloc preserved old data
        for (size_t j = 0; j < size; j++)
        {
            if (new_ptr[j] != (unsigned char)id)
            {
                printf("Thread %lu: memory corruption after realloc\n",
                    (unsigned long)id);
                free(new_ptr);
                return NULL;
            }
        }

        // Write to the newly allocated memory
        memset(new_ptr + size, (int)id, new_size - size);

        // Free
        free(new_ptr);
    }

    printf("Thread %lu: OK\n", (unsigned long)id);
    return NULL;
}

int main(void)
{
    pthread_t threads[THREAD_COUNT];

    for (uintptr_t i = 0; i < THREAD_COUNT; i++)
    {
        if (pthread_create(&threads[i], NULL, thread_test, (void *)i) != 0)
        {
            perror("pthread_create");
            return 1;
        }
    }

    for (int i = 0; i < THREAD_COUNT; i++)
        pthread_join(threads[i], NULL);

    printf("All threads finished.\n");
    return 0;
}
