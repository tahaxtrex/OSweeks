#include <unistd.h> // getopt
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[])
{
    int opt;
    long repeats = 1;
    int print_newline = 1;
    int bufsize = 1;

    enum BufferMode
    {
        BUF_DEFAULT,
        BUF_UN,
        BUF_LINE,
        BUF_BLOCK
    };
    enum BufferMode mode;

    while ((opt = getopt(argc, argv, "r:nul:b:")) != -1)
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
        case 'u':
            mode = BUF_UN;
            break;
        case 'l':
            mode = BUF_LINE;
            bufsize = atoi(optarg);
            if (bufsize <= 0)
            {
                fprintf(stderr, "buffer size must be > 0\n");
                return 1;
            }
            break;
        case 'b':
            mode = BUF_BLOCK;
            bufsize = atoi(optarg);
            if (bufsize <= 0)
            {
                fprintf(stderr, "buffer size must be > 0\n");
                return 1;
            }
            break;
        default:
            fprintf(stderr, "Usage: %s [-r count] [-n] [-u] [-l size] [-b size] [msg]...\n", argv[0]);
            return 1;
        }
    }

    if (mode == BUF_UN)
    {
        setvbuf(stdout, NULL, _IONBF, 0);
    }
    else if (mode == BUF_LINE)
    {
        char *buf = malloc((size_t)bufsize);
        if (!buf)
        {
            perror("malloc");
            return 1;
        }
        setvbuf(stdout, buf, _IOLBF, (size_t)bufsize);
        // do not free(buf); stdout uses it until exit
    }
    else if (mode == BUF_BLOCK)
    {
        char *buf = malloc((size_t)bufsize);
        if (!buf)
        {
            perror("malloc");
            return 1;
        }
        setvbuf(stdout, buf, _IOFBF, (size_t)bufsize);
    }

    for (int i = 0; i < repeats; i++)
    {
        for (int j = optind; j < argc; j++)
        {
            for (int k = 0; argv[j][k] != '\0'; k++)
            {
                putchar(argv[j][k]);
            }
            if (j + 1 < argc)
            {
                putchar(' ');
            }
        }
        if (print_newline == 1)
        {
            putchar('\n');
        }
    }

    if (fflush(stdout) == EOF)
    {
        perror("fflush");
        return 1;
    }

    return 0;
}
