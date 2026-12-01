#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>

#define MAX_STR_LEN 20
#define N 2

int atomicIncrement(int *var);
void init();
void lock(int i);
void unlock(int i);

void *critial_section_A(void *arg);
void *critial_section_B(void *arg);

int *ticket_number, turn_number;

int main(void)
{
    pthread_t t1, t2;

    char *dest = (char *)malloc(sizeof(char) * MAX_STR_LEN);

    init();

    pthread_create(&t1, NULL, critial_section_A, (void *)dest);
    pthread_create(&t2, NULL, critial_section_B, (void *)dest);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    free(dest);
    free(ticket_number);

    return 0;
}

void *critial_section_A(void *arg)
{
    char *dest = (char *)arg;
    char *s = "Critical Section A";

    int i = 0;
    lock(i);

    // Critical Section
    strcpy(dest, s);
    printf("%s\n", dest);

    unlock(i);
}

void *critial_section_B(void *arg)
{
    char *dest = (char *)arg;
    char *s = "Critical Section B";

    int i = 1;
    lock(i);

    // Critical Section
    strcpy(dest, s);
    printf("%s\n", dest);

    unlock(i);
}

void unlock(int i) {
    int j = (i + 1) % N;
    
    while ((j != i) && (ticket_number[j] == 0))
        j = (j + 1) % N;

    if (j == i)
        turn_number = 0;
    else
        ticket_number[j] = 0;
}

void lock(int i)
{
    ticket_number[i] = 1;
    while (ticket_number[i] && atomicIncrement(&turn_number))
        ;
    ticket_number[i] = 0;
}

void init()
{
    ticket_number = (int *)calloc(2, sizeof(int));
    turn_number = 0;
}

int atomicIncrement(int *var)
{
    int tmp = *var;
    *var = tmp + 1;
    return (tmp);
}