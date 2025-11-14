#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

void *worker(void *arg)
{
    printf("Thread done!\n");
    return NULL;
}

int main(void)
{
    pthread_t t[5];
    for (int i = 0; i < 5; i++)
        pthread_create(&t[i], NULL, worker, NULL);

    for (int i = 0; i < 5; i++)
        pthread_join(t[i], NULL);

    printf("All threads done!\n");

    return 0;
}
