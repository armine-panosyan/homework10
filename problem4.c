#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#define N 5

sem_t turn[3];  // 0 = A, 1 = B, 2 = C

void check(int result)
{
    if (result == 0) return;
    if (result > 0) errno = result;
    perror("Thread or semaphore error");
    exit(EXIT_FAILURE);
}

void *print_turn(void *arg)
{
    int id = *(int *)arg;
    int next = (id + 1) % 3;

    for (int i = 0; i < N; i++) {
        check(sem_wait(&turn[id]));
        printf("%c %d%c", "ABC"[id], i, id == 2 ? '\n' : ' ');
        check(sem_post(&turn[next]));
    }
    return NULL;
}

int main(void)
{
    pthread_t thread_A, thread_B, thread_C;
    int a = 0, b = 1, c = 2;

    check(sem_init(&turn[a], 0, 1));
    check(sem_init(&turn[b], 0, 0));
    check(sem_init(&turn[c], 0, 0));

    check(pthread_create(&thread_C, NULL, print_turn, &c));
    check(pthread_create(&thread_B, NULL, print_turn, &b));
    check(pthread_create(&thread_A, NULL, print_turn, &a));

    check(pthread_join(thread_A, NULL));
    check(pthread_join(thread_B, NULL));
    check(pthread_join(thread_C, NULL));

    for (int i = 0; i < 3; i++)
        check(sem_destroy(&turn[i]));

    return 0;
}
