#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>

#define THREAD_NUM 3

sem_t s1, s2;

void *a(void *arg)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    printf("the ");
    sem_post(&s1);

    sem_wait(&s2);
    printf("tastes ");
    sem_post(&s1);

    sem_wait(&s2);
    printf("good ");
    sem_post(&s1);
    return NULL;
}

void *b(void *arg)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    sem_wait(&s1);
    printf("coffee ");
    sem_post(&s2);

    sem_wait(&s1);
    printf("here\n");
    return NULL;
}

void *c(void *arg)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    sem_wait(&s1);
    printf("so ");
    sem_post(&s2);
    return NULL;
}

int main(int argc, char *argv[])
{

    pthread_t t[THREAD_NUM];
    sem_init(&s1, 0, 0);
    sem_init(&s2, 0, 0);

    pthread_create(&t[0], NULL, &a, NULL);
    pthread_create(&t[1], NULL, &b, NULL);
    pthread_create(&t[2], NULL, &c, NULL);

    pthread_join(t[0], NULL);
    pthread_join(t[1], NULL);
    pthread_join(t[2], NULL);

    sem_destroy(&s1);
    sem_destroy(&s2);

    return 0;
}