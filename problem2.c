#define _DEFAULT_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PAIRS 2
#define OPERATIONS 10000

long long balance = 0;
static pthread_mutex_t mutex;
static pthread_spinlock_t spin;
static int use_mutex;
static int long_section;

static void check(int error)
{
    if (error != 0) {
        fprintf(stderr, "pthread error: %s\n", strerror(error));
        exit(EXIT_FAILURE);
    }
}

static void *worker(void *arg)
{
    int deposit = *(int *)arg;

    for (int i = 0; i < OPERATIONS; i++) {
        if (use_mutex)
            check(pthread_mutex_lock(&mutex));
        else
            check(pthread_spin_lock(&spin));

        if (deposit)
            balance++;
        else
            balance--;

        if (long_section)
            usleep(100);

        if (use_mutex)
            check(pthread_mutex_unlock(&mutex));
        else
            check(pthread_spin_unlock(&spin));
    }

    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 3 ||
        (strcmp(argv[1], "mutex") != 0 && strcmp(argv[1], "spin") != 0) ||
        (strcmp(argv[2], "short") != 0 && strcmp(argv[2], "long") != 0)) {
        fprintf(stderr, "Usage: %s mutex|spin short|long\n", argv[0]);
        return EXIT_FAILURE;
    }

    use_mutex = strcmp(argv[1], "mutex") == 0;
    long_section = strcmp(argv[2], "long") == 0;

    if (use_mutex)
        check(pthread_mutex_init(&mutex, NULL));
    else
        check(pthread_spin_init(&spin, PTHREAD_PROCESS_PRIVATE));

    pthread_t depositors[PAIRS], withdrawers[PAIRS];
    int deposit = 1, withdraw = 0;

    for (int i = 0; i < PAIRS; i++) {
        check(pthread_create(&depositors[i], NULL, worker, &deposit));
        check(pthread_create(&withdrawers[i], NULL, worker, &withdraw));
    }

    for (int i = 0; i < PAIRS; i++) {
        check(pthread_join(depositors[i], NULL));
        check(pthread_join(withdrawers[i], NULL));
    }

    if (use_mutex)
        check(pthread_mutex_destroy(&mutex));
    else
        check(pthread_spin_destroy(&spin));

    printf("%s + %s | Final balance: %lld\n", argv[1], argv[2], balance);
    return balance == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
