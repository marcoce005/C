#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <semaphore.h>

#define N_THREADS 9
#define N_SEMAPHORES 6

typedef enum
{
    A,
    BCD,
    EF,
    G,
    H,
    I
} semaphore_name;

typedef struct data_s
{
    sem_t *sem_in, *sem_out;
    int n_wait, n_post;
    char *thread_char;
} data_t;

void *func(void *arg);

int main(void)
{
    char *s[] = {"\nA", "B", "C", "D", "E", "F", "G", "H", "I"};
    int sem_in[] = {A, BCD, BCD, BCD, EF, EF, G, H, I};
    int wait_n_times[] = {1, 1, 1, 1, 1, 1, 2, 1, 3};
    int sem_out[] = {BCD, I, EF, H, G, G, I, I, A};
    int post_n_times[] = {3, 1, 2, 1, 1, 1, 1, 1, 1};

    pthread_t *tids = (pthread_t *)malloc(sizeof(pthread_t) * N_THREADS);
    sem_t *semaphores = (sem_t *)malloc(sizeof(sem_t) * N_SEMAPHORES);
    data_t *data = (data_t *)malloc(sizeof(data_t) * N_THREADS);

    for (int i = 0; i < N_SEMAPHORES; sem_init(&(semaphores[i]), 0, 0), i++)
        ;

    // int j = 0;
    while (1 /* j++ < 1000 */)
    {

        for (int i = 0; i < N_THREADS; i++)
        {
            data[i].sem_in = &(semaphores[sem_in[i]]);
            data[i].n_wait = wait_n_times[i];
            data[i].sem_out = &(semaphores[sem_out[i]]);
            data[i].n_post = post_n_times[i];
            data[i].thread_char = s[i];
            pthread_create(&(tids[i]), NULL, func, &(data[i]));
        }

        sem_post(&(semaphores[0]));

        for (int i = 0; i < N_THREADS; pthread_join(tids[i], NULL), i++)
            ;

        for (int i = 0; i < N_SEMAPHORES; sem_destroy(&(semaphores[i])), i++)
            ;
    }

    free(tids);
    free(semaphores);
    free(data);

    return 0;
}

void *func(void *arg)
{
    data_t *data = (data_t *)arg;

    for (int i = 0; i < data->n_wait; i++)
        sem_wait(data->sem_in);

    // critical section
    printf("%s --> ", data->thread_char);

    for (int i = 0; i < data->n_post; i++)
        sem_post(data->sem_out);
}