#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

static int is_perfect(uint64_t num)
{
    uint64_t i, sum = 1;

    if (num < 2)
    {
        return 0;
    }

    for (int i = 2; i * i <= num; i++)
    {
        if (num % i == 0)
        {
            sum += (i * i == num) ? i : i + num / i;
        }
    }
    return (sum == num);
}

int main(int argc, char *argv[])
{
    int start = 1, end = 10000;
    int opt;

    while ((opt = getopt(argc, argv, "s:e:")) != -1)
    {
        switch (opt)
        {
        case 's':
            start = atoi(optarg);
            if (start <= 0)
            {
                fprintf(stderr, "Start should be greater than 0");
                exit(2);
            }
            break;

        case 'e':
            end = atoi(optarg);
            if (end < start)
            {
                fprintf(stderr, "End should be greater than the start");
                exit(2);
            }
            break;

        default:
            fprintf(stderr, "Usage: [-s start] [-e end]");
            exit(2);
        }
    }

    for (int i = start; i <= end; i++)
    {
        if (is_perfect(i))
        {
            printf("%d\n", i);
        }
    }

    return 0;
}