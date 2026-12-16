#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ft_malloc.h"

static void *churn(void *arg) {
    (void)arg;
    for (;;)
        free(malloc(64));
    return NULL;
}

int main(void) {
    pthread_t t;
    pthread_create(&t, NULL, churn, NULL);
    for (int i = 0; i < 2000; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            alarm(2);
            free(malloc(64));
            _exit(0);
        }
        int status;
        waitpid(pid, &status, 0);
        if (WIFSIGNALED(status)) {
            fprintf(stderr, "BUG: child deadlocked on fork #%d\n", i);
            return 1;
        }
    }
    fprintf(stderr, "OK\n");
    return 0;
}