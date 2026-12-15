#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>
#include <ctype.h>

#define MAX_ROW_LEN 100
#define END "__end"

typedef struct node_s *link;
typedef struct node_s
{
    char *str;
    link next;
} node_t;

typedef struct queue_s
{
    link head, tail;
    int n;
} queue_t;

typedef struct params_s
{
    FILE *fp;
    queue_t *queue_in, *queue_out;
} params_t;

void *read_file(void *args);
void *elaborate_str(void *args);
void *write_file(void *args);

void queue_init(queue_t *q);
link new_node(char *s, link next);
void queue_push(queue_t *q, char *s);
char *queue_pop(queue_t *q);

sem_t empty_raw, full_raw, empty_out, full_out;

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "Must be: %s [file_input] [file_output]", argv[0]);
        return -1;
    }

    FILE *fp_in = fopen(argv[1], "r"),
         *fp_out = fopen(argv[2], "w");

    pthread_t tids[3];
    params_t reader_args, elaborator_args, writer_args;

    sem_init(&empty_raw, 0, 1);
    sem_init(&full_raw, 0, 0);
    sem_init(&empty_out, 0, 1);
    sem_init(&full_out, 0, 0);

    queue_t raw_data, output_data;

    queue_init(&raw_data);
    queue_init(&output_data);

    // reader
    reader_args.fp = fp_in;
    reader_args.queue_in = &raw_data;

    // elaborator
    elaborator_args.queue_in = &raw_data;
    elaborator_args.queue_out = &output_data;

    // writer
    writer_args.fp = fp_out;
    writer_args.queue_out = &output_data;

    pthread_create(&(tids[0]), NULL, read_file, &reader_args);
    pthread_create(&(tids[1]), NULL, elaborate_str, &elaborator_args);
    pthread_create(&(tids[2]), NULL, write_file, &writer_args);

    for (int i = 0; i < 3; i++)
    {
        pthread_join(tids[i], NULL);
    }

    fclose(fp_in);
    fclose(fp_out);

    return 0;
}

char *queue_pop(queue_t *q)
{
    link t = q->head;
    char *tmp;

    if (t == NULL)
        return NULL;
    tmp = t->str;
    q->head = t->next;
    (q->n)--;

    // free(t->str);        // TODO : decomment
    // free(t);
    return tmp;
}

void queue_push(queue_t *q, char *s)
{
    if (q->head == NULL)
        q->head = q->tail = new_node(s, NULL);
    else
    {
        q->tail->next = new_node(s, NULL);
        q->tail = q->tail->next;
    }
    (q->n)++;
}

link new_node(char *s, link next)
{
    link x = malloc(sizeof(*x));
    if (x == NULL)
        return NULL;
    else
    {
        x->str = s;
        x->next = next;
    }
    return x;
}

void queue_init(queue_t *q)
{
    q->n = 0;
    q->head = q->tail = NULL;
}

void *write_file(void *args)
{
    params_t *params = (params_t *)args;

    while (1)
    {
        sem_wait(&full_out);
        char *s = queue_pop(params->queue_out);
        sem_post(&empty_out);

        if (strcmp(s, END) == 0)
            pthread_exit(NULL);

        fprintf(params->fp, "%s\n", s);
        // fflush(params->fp);
        // fprintf(stdout, "%s\n", s);
    }
}

void *elaborate_str(void *args)
{
    params_t *params = (params_t *)args;

    while (1)
    {
        sem_wait(&full_raw);
        char *s = queue_pop(params->queue_in);
        sem_post(&empty_raw);

        if (strcmp(s, END) == 0)
        {
            sem_wait(&empty_out);
            queue_push(params->queue_out, s);
            sem_post(&full_out);
            pthread_exit(NULL);
        }

        char *out = (char *)malloc(sizeof(char) * strlen(s));
        out[0] = '\0';
        for (int i = strlen(s) - 2, j = 0; i >= 0; i--, j++)
            out[j] = toupper(s[i]);

        sem_wait(&empty_out);
        queue_push(params->queue_out, out);
        sem_post(&full_out);
    }
}

void *read_file(void *args)
{
    params_t *params = (params_t *)args;
    char *end = (char *)malloc(sizeof(char) * MAX_ROW_LEN);
    strcpy(end, END);

    while (1)
    {
        char *s = (char *)malloc(sizeof(char) * MAX_ROW_LEN);

        if (fgets(s, MAX_ROW_LEN, params->fp) == NULL)
        {
            sem_wait(&empty_raw);
            queue_push(params->queue_in, end);
            sem_post(&full_raw);
            pthread_exit(NULL);
        }

        sem_wait(&empty_raw);
        queue_push(params->queue_in, s);
        sem_post(&full_raw);
    }
}