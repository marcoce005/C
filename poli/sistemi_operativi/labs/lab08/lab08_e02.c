#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define N_PROCESS 9
#define N_SEMAPHORES 6

#define A 0
#define BCD 1
#define EF 2
#define G 3
#define H 4
#define I 5

int main(void)
{
    pid_t pids[N_PROCESS];

    char *process = "ABCDEFGHI";

    int fp[N_SEMAPHORES][2];
    for (int i = 0; i < N_SEMAPHORES; i++)
    {
        if (pipe(fp[i]))
        {
            fprintf(stderr, "Pipe error.\n");
            return -1;
        }
    }

    void *buf = (void *)malloc(1);

    int j = 0;
    while (j++ < 10)
    {
        for (int i = 0; i < N_PROCESS; i++)
        {
            if ((pids[i] = fork()))
            {
                // father
                if (i == 0 && !fork())
                {
                    close(fp[A][0]);
                    write(fp[A][1], &(char){'x'}, sizeof(char));
                    exit(0);
                }
            }
            else
            {
                // children
                switch (process[i])
                {
                case 'A':
                    printf("\n\n");
                    close(fp[A][1]);
                    read(fp[A][0], buf, sizeof(char));

                    close(fp[BCD][0]);
                    write(fp[BCD][1], "xxx", sizeof(char) * 3);
                    break;

                case 'B':
                    close(fp[BCD][1]);
                    read(fp[BCD][0], buf, sizeof(char));

                    close(fp[I][0]);
                    write(fp[I][1], &(char){'x'}, sizeof(char));
                    break;

                case 'C':
                    close(fp[BCD][1]);
                    read(fp[BCD][0], buf, sizeof(char));

                    sleep(2);

                    close(fp[EF][0]);
                    write(fp[EF][1], "xx", sizeof(char) * 2);
                    break;

                case 'D':
                    close(fp[BCD][1]);
                    read(fp[BCD][0], buf, sizeof(char));

                    close(fp[H][0]);
                    write(fp[H][1], &(char){'x'}, sizeof(char));
                    break;

                case 'E':
                case 'F':
                    close(fp[EF][1]);
                    read(fp[EF][0], buf, sizeof(char));

                    close(fp[G][0]);
                    write(fp[G][1], &(char){'x'}, sizeof(char));
                    break;

                case 'G':
                    close(fp[G][1]);
                    read(fp[G][0], buf, sizeof(char));
                    read(fp[G][0], buf, sizeof(char));

                    close(fp[I][0]);
                    write(fp[I][1], &(char){'x'}, sizeof(char));
                    break;

                case 'H':
                    close(fp[H][1]);
                    read(fp[H][0], buf, sizeof(char));

                    close(fp[I][0]);
                    write(fp[I][1], &(char){'x'}, sizeof(char));
                    break;

                case 'I':
                    close(fp[I][1]);
                    read(fp[I][0], buf, sizeof(char));
                    read(fp[I][0], buf, sizeof(char));
                    read(fp[I][0], buf, sizeof(char));

                    close(fp[A][0]);
                    write(fp[A][1], &(char){'x'}, sizeof(char));
                    break;
                }

                printf("%c\n", process[i]);
                exit(0);
            }
        }

        waitpid(pids[N_PROCESS - 1], NULL, 0);
    }

    free(buf);

    return 0;
}