#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>

#define MAX_RAN 20

float random_float(void);

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "Error, must be: %s [number of triplets] [file_output]", argv[0]);
        return -1;
    }

    srand(time(NULL));

    int fp = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);

    if (fp == -1)
    {
        fprintf(stderr, "Error during opening the file %s.", argv[2]);
        return -1;
    }

    for (int i = 0; i < atoi(argv[1]); i++)
    {
        float c = random_float() * (rand() % MAX_RAN),
              x = random_float() * (rand() % MAX_RAN);
        int n = rand() % MAX_RAN;

        printf("%f %f %d\n", c, x, n);
        write(fp, &c, sizeof(float));
        write(fp, &x, sizeof(float));
        write(fp, &n, sizeof(int));
    }

    close(fp);

    return 0;
}

float random_float(void)
{
    return (float)rand() / ((float)RAND_MAX + 1.0f);
}