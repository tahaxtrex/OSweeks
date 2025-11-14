#include <unistd.h> // getopt
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
    int opt;
    long repeats = 1;
    int print_newline = 1;

    while ((opt = getopt(argc, argv, "r:n")) != -1)
    {
        switch (opt)
        {
        case 'r':
        {

            repeats = atoi(optarg);
            if (repeats < 0)
            {
                fprintf(stderr, "Invalid count for -r: %s\n", optarg);
                return 1;
            }
            break;
        }
        case 'n':
            print_newline = 0;
            break;
        default:
            fprintf(stderr, "Usaage: %s [-r count] [-n] [msg] ...\n", argv[0]);
            return 1;
        }
    }

    // 2) Build the message from remaining args: argv[optind..argc-1]
    //    Join with single spaces
    size_t msg_len = 0;
    for (int i = optind; i < argc; i++)
    {
        msg_len += strlen(argv[i]);
        if (i + 1 < argc)
            msg_len += 1; // space
    }
    char *msg = malloc(msg_len + 1);
    if (!msg)
    {
        perror("malloc");
        return 1;
    }
    msg[0] = '\0';
    for (int i = optind; i < argc; i++)
    {
        strcat(msg, argv[i]);
        if (i + 1 < argc)
            strcat(msg, " ");
    }

    // 3) Print char by char with putchar
    for (long r = 0; r < repeats; r++)
    {
        for (size_t j = 0; j < strlen(msg); j++)
        {
            if (putchar(msg[j]) == EOF)
            {
                perror("putchar");
                return 1;
            }
        }
        if (print_newline)
        {
            if (putchar('\n') == EOF)
            {
                perror("putchar");
                return 1;
            }
        }
    }

    // 4) Flush
    if (fflush(stdout) == EOF)
    {
        perror("fflush");
        return 1;
    }

    free(msg);
    return 0;
}
