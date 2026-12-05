#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#define BUFFER_SIZE 8
#define P 2
#define C 2
#define K 10

int buffer[BUFFER_SIZE];
int in_pos = 0, out_pos = 0;
int produced = 0, consumed = 0;
sem_t empty_slots, full_slots;
pthread_mutex_t buffer_mutex;

void check(int result)
{
    if (result == 0) return;
    if (result > 0) errno = result;
    perror("Thread or semaphore error");
    exit(EXIT_FAILURE);
}

void *producer(void *arg)
{
    (void)arg;
    for (int i = 0; i < K; i++) {
        check(sem_wait(&empty_slots));
        check(pthread_mutex_lock(&buffer_mutex));

        buffer[in_pos] = ++produced;
        in_pos = (in_pos + 1) % BUFFER_SIZE;

        check(pthread_mutex_unlock(&buffer_mutex));
        check(sem_post(&full_slots));
    }
    return NULL;
}

void *consumer(void *arg)
{
    int count = *(int *)arg;
    for (int i = 0; i < count; i++) {
        check(sem_wait(&full_slots));
        check(pthread_mutex_lock(&buffer_mutex));

        int item = buffer[out_pos];
        out_pos = (out_pos + 1) % BUFFER_SIZE;
        consumed++;
        printf(" %d", item);

        check(pthread_mutex_unlock(&buffer_mutex));
        check(sem_post(&empty_slots));
    }
    return NULL;
}

int main(void)
{
    pthread_t producers[P], consumers[C];
    int count[C], total = P * K;

    check(sem_init(&empty_slots, 0, BUFFER_SIZE));
    check(sem_init(&full_slots, 0, 0));
    check(pthread_mutex_init(&buffer_mutex, NULL));

    printf("Items consumed:");
    for (int i = 0; i < P; i++)
        check(pthread_create(&producers[i], NULL, producer, NULL));

    for (int i = 0; i < C; i++) {
        count[i] = total / C + (i < total % C);
        check(pthread_create(&consumers[i], NULL, consumer, &count[i]));
    }

    for (int i = 0; i < P; i++)
        check(pthread_join(producers[i], NULL));
    for (int i = 0; i < C; i++)
        check(pthread_join(consumers[i], NULL));

    printf("\nProduced: %d\nConsumed: %d\n", produced, consumed);

    check(sem_destroy(&empty_slots));
    check(sem_destroy(&full_slots));
    check(pthread_mutex_destroy(&buffer_mutex));
    return 0;
}
