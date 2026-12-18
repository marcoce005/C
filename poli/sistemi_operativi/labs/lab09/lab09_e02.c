#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>

#define N_THREADS 4
#define N_COMPUTER (N_THREADS - 1)
#define BYTES_IN_ROW 12

#define READ_PIPE 0
#define WRITE_PIPE 1

typedef struct computer_S
{
    int fp,
        position,
        *fp_pipe;
    sem_t *sem;
} computer_t;

typedef struct adder_args_s
{
    int **fp_pipes;
    sem_t **sem;
} adder_args_t;

void *compute_triplet(void *args);
float cal_polynomial(float c, float x, int n);
void *adder(void *args);

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "Error: must be %s [file_input]", argv[0]);
        return -1;
    }

    int fp[N_COMPUTER];

    for (int i = 0; i < N_COMPUTER; i++)
        if ((fp[i] = open(argv[1], O_RDONLY, S_IRUSR)) == -1)
        {
            fprintf(stderr, "Error opening the file %s", argv[1]);
            return -1;
        }

    pthread_t tids[N_THREADS];
    computer_t c_args[N_COMPUTER];

    sem_t **sem = (sem_t **)malloc(sizeof(sem_t *) * N_COMPUTER);
    int **fp_pipes = (int **)malloc(sizeof(int *) * N_COMPUTER);

    for (int i = 0; i < N_COMPUTER; i++)
    {
        sem[i] = (sem_t *)malloc(sizeof(sem_t));
        if (sem_init(sem[i], 0, 1) == -1)
        {
            fprintf(stderr, "Error creating semaphore");
            return -1;
        }

        fp_pipes[i] = (int *)malloc(sizeof(int) * 2);
        if (pipe(fp_pipes[i]))
        {
            fprintf(stderr, "Error opening pipe");
            return -1;
        }
    }

    adder_args_t a_args;

    a_args.fp_pipes = fp_pipes;
    a_args.sem = sem;

    pthread_create(&(tids[N_COMPUTER]), NULL, adder, (void *)&(a_args));

    for (int i = 0; i < N_COMPUTER; i++)
    {
        c_args[i].fp = fp[i];
        c_args[i].position = i;
        c_args[i].fp_pipe = fp_pipes[i];
        c_args[i].sem = sem[i];
        pthread_create(&(tids[i]), NULL, compute_triplet, (void *)&(c_args[i]));
    }

    for (int i = 0; i < N_COMPUTER; i++)
        pthread_join(tids[i], NULL);

    pthread_join(tids[N_COMPUTER], NULL);

    for (int i = 0; i < N_COMPUTER; i++)
    {
        close(fp[i]);
        free(fp_pipes[i]);
        sem_destroy(sem[i]);
        free(sem[i]);
    }
    free(fp_pipes);
    free(sem);

    return 0;
}

void *adder(void *args)
{
    adder_args_t *params = (adder_args_t *)args;

    float results[N_COMPUTER], tot;
    int one_is_negative;

    while (1)
    {
        tot = 0;
        one_is_negative = 0;
        for (int i = 0; i < N_COMPUTER; i++)
        {
            read(params->fp_pipes[i][READ_PIPE], (void *)&(results[i]), sizeof(float));

            if (results[i] >= 0)
                tot += results[i];
            else
                one_is_negative = 1;

            sem_post(params->sem[i]);
        }

        printf("%f\n", tot);

        if (one_is_negative)
            pthread_exit(NULL);
    }
}

float cal_polynomial(float c, float x, int n)
{
    float r = 1;
    for (int i = 0; i < n; r *= x, i++)
        ;
    return c * r;
}

void *compute_triplet(void *args)
{
    computer_t *params = (computer_t *)args;

    float c, x, res;
    int n, read_bytes[3];

    lseek(params->fp, params->position * BYTES_IN_ROW, SEEK_CUR);

    while (1)
    {
        sem_wait(params->sem);

        read_bytes[0] = read(params->fp, (void *)&c, sizeof(c));
        read_bytes[1] = read(params->fp, (void *)&x, sizeof(x));
        read_bytes[2] = read(params->fp, (void *)&n, sizeof(n));

        if (read_bytes[0] == read_bytes[1] && read_bytes[1] == read_bytes[2] && read_bytes[2] == 0)
        {
            res = -1.0F;
            write(params->fp_pipe[WRITE_PIPE], (void *)&res, sizeof(res));
            pthread_exit(NULL);
        }

        res = cal_polynomial(c, x, n);
        write(params->fp_pipe[WRITE_PIPE], (void *)&res, sizeof(res));

        lseek(params->fp, (N_COMPUTER - 1) * BYTES_IN_ROW, SEEK_CUR);
    }
}