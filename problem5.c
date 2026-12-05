#define _DEFAULT_SOURCE
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

#define K 3
#define N 6

sem_t printers;
pthread_mutex_t mutex;
int active = 0, peak = 0;

void check(int result)
{
    if (result == 0) return;
    if (result > 0) errno = result;
    perror("Printer pool error");
    exit(EXIT_FAILURE);
}

void *print_job(void *arg)
{
    int id = *(int *)arg;
    check(sem_wait(&printers));

    check(pthread_mutex_lock(&mutex));
    active++;
    if (active > peak) peak = active;
    printf("Job %d printing | Active: %d/%d\n", id, active, K);
    check(pthread_mutex_unlock(&mutex));

    usleep(200000);  // Keep the printer for 0.2 seconds.

    check(pthread_mutex_lock(&mutex));
    active--;
    printf("Job %d finished | Active: %d/%d\n", id, active, K);
    check(pthread_mutex_unlock(&mutex));

    check(sem_post(&printers));
    return NULL;
}

int main(void)
{
    pthread_t jobs[N];
    int ids[N];

    check(sem_init(&printers, 0, K));
    check(pthread_mutex_init(&mutex, NULL));

    for (int i = 0; i < N; i++) {
        ids[i] = i + 1;
        check(pthread_create(&jobs[i], NULL, print_job, &ids[i]));
    }

    for (int i = 0; i < N; i++)
        check(pthread_join(jobs[i], NULL));

    printf("Jobs completed: %d | Peak active: %d/%d\n", N, peak, K);

    check(sem_destroy(&printers));
    check(pthread_mutex_destroy(&mutex));
    return 0;
}
