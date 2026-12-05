#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 4
#define M 1000000

long long counter = 0;
static pthread_mutex_t mutex;
static pthread_spinlock_t spin;

static void check(int error)
{
    if (error != 0) {
        fprintf(stderr, "pthread error: %s\n", strerror(error));
        exit(EXIT_FAILURE);
    }
}

static void *increment(void *arg)
{
    const char *mode = arg;

    if (strcmp(mode, "race") == 0) {
        // A: deliberately leave the shared counter unprotected.
        for (int i = 0; i < M; i++) {
            counter++;
        }
    } else if (strcmp(mode, "mutex") == 0) {
        // B: hold the mutex for one increment at a time.
        for (int i = 0; i < M; i++) {
            check(pthread_mutex_lock(&mutex));
            counter++;
            check(pthread_mutex_unlock(&mutex));
        }
    } else {
        // C: use the same spinlock in every thread.
        for (int i = 0; i < M; i++) {
            check(pthread_spin_lock(&spin));
            counter++;
            check(pthread_spin_unlock(&spin));
        }
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 2 || (strcmp(argv[1], "race") != 0 &&
                      strcmp(argv[1], "mutex") != 0 &&
                      strcmp(argv[1], "spin") != 0)) {
        fprintf(stderr, "Usage: %s race|mutex|spin\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *mode = argv[1];
    pthread_t threads[N];

    if (strcmp(mode, "mutex") == 0) {
        check(pthread_mutex_init(&mutex, NULL));
    } else if (strcmp(mode, "spin") == 0) {
        check(pthread_spin_init(&spin, PTHREAD_PROCESS_PRIVATE));
    }

    for (int i = 0; i < N; i++) {
        check(pthread_create(&threads[i], NULL, increment, mode));
    }
    for (int i = 0; i < N; i++) {
        check(pthread_join(threads[i], NULL));
    }

    if (strcmp(mode, "mutex") == 0) {
        check(pthread_mutex_destroy(&mutex));
    } else if (strcmp(mode, "spin") == 0) {
        check(pthread_spin_destroy(&spin));
    }

    printf("Mode: %s   Threads: %d   Increments per thread: %d\n", mode, N, M);
    printf("Expected: %lld\n", (long long) N * M);
    printf("Actual:   %lld\n", counter);
    return EXIT_SUCCESS;
}
