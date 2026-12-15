#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define N_PROCESS 9
#define N_SEMAPHORES 6

typedef enum
{
    A,
    BCD,
    EF,
    G,
    H,
    I
} pipe_name;

void semaphore_init(int *s);
void semaphore_signal(int *s);
void semaphore_wait(int *s);
void semaphore_destroy(int *s);

int main(void)
{
    pid_t pids[N_PROCESS];

    char *process = "ABCDEFGHI";

    int **fp = (int **)malloc(sizeof(int *) * N_SEMAPHORES);
    for (int i = 0; i < N_SEMAPHORES; i++)
    {
        fp[i] = (int *)malloc(sizeof(int) * 2);
        semaphore_init(fp[i]);
    }

    setbuf(stdout, 0);

    int j = 0;
    while ( j++ < 10000 )
    {
        for (int i = 0; i < N_PROCESS; i++)
        {
            if ((pids[i] = fork()))
            {
                // father
                if (i == 0 && !fork())
                {
                    semaphore_signal(fp[A]);
                    exit(0);
                }
            }
            else
            {
                // children
                switch (process[i])
                {
                case 'A':
                    printf("\n");

                    semaphore_wait(fp[A]);

                    printf("%c --> ", process[i]);

                    semaphore_signal(fp[BCD]);
                    semaphore_signal(fp[BCD]);
                    semaphore_signal(fp[BCD]);

                    exit(0);
                    break;

                case 'B':
                    semaphore_wait(fp[BCD]);

                    printf("%c --> ", process[i]);

                    semaphore_signal(fp[I]);

                    exit(0);
                    break;

                case 'C':
                    semaphore_wait(fp[BCD]);

                    // sleep(1);
                    printf("%c --> ", process[i]);

                    semaphore_signal(fp[EF]);
                    semaphore_signal(fp[EF]);

                    exit(0);
                    break;

                case 'D':
                    semaphore_wait(fp[BCD]);

                    printf("%c --> ", process[i]);

                    semaphore_signal(fp[H]);

                    exit(0);
                    break;

                case 'E':
                case 'F':
                    semaphore_wait(fp[EF]);

                    printf("%c --> ", process[i]);

                    semaphore_signal(fp[G]);

                    exit(0);
                    break;

                case 'G':
                    semaphore_wait(fp[G]);
                    semaphore_wait(fp[G]);

                    printf("%c --> ", process[i]);

                    semaphore_signal(fp[I]);

                    exit(0);
                    break;

                case 'H':
                    semaphore_wait(fp[H]);

                    printf("%c --> ", process[i]);

                    semaphore_signal(fp[I]);

                    exit(0);
                    break;

                case 'I':
                    semaphore_wait(fp[I]);
                    semaphore_wait(fp[I]);
                    semaphore_wait(fp[I]);

                    printf("%c --> ", process[i]);

                    // semaphore_signal(fp[A]);

                    exit(0);
                    break;
                }
            }
        }

        for (int i = 0; i < N_PROCESS; i++)
            waitpid(pids[i], NULL, 0);
    }

    for (int i = 0; i < N_SEMAPHORES; semaphore_destroy(fp[i]), free(fp[i]), i++)
        ;
    free(fp);

    return 0;
}

void semaphore_wait(int *s)
{
    char c;
    if (read(s[0], &c, sizeof(char)) != 1)
    {
        fprintf(stderr, "Read Pipe error.\n");
        exit(-1);
    }
    return;
}

void semaphore_signal(int *s)
{
    if (write(s[1], &(char){'x'}, sizeof(char)) != 1)
    {
        fprintf(stderr, "Write Pipe error.\n");
        exit(-1);
    }
    return;
}

void semaphore_destroy(int *s)
{
    close(s[0]);
    close(s[1]);
    return;
}

void semaphore_init(int *s)
{
    if (pipe(s) == -1)
    {
        fprintf(stderr, "Pipe Error.\n");
        exit(-1);
    }
    return;
}