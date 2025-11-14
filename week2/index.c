#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>

static double now_sec(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
    {
        perror("clock_gettime");
        exit(1);
    }
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static int run_once(char *const cmd[], double *elapsed_out)
{
    double t0 = now_sec();
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return -1;
    }
    if (pid == 0)
    { // child
        execvp(cmd[0], cmd);
        perror("execvp"); // only reached on failure
        _exit(127);
    }
    int status;
    if (waitpid(pid, &status, 0) < 0)
    {
        perror("waitpid");
        return -1;
    }
    double t1 = now_sec();
    *elapsed_out = t1 - t0;

    if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
        return 0; // success
    return 1;     // failure
}

int main(int argc, char *argv[])
{
    int opt;
    long warmups = 0;
    double duration = 5.0; // default 5s
    // Parse options: -w N, -d seconds
    while ((opt = getopt(argc, argv, "w:d:")) != -1)
    {
        switch (opt)
        {
        case 'w':
            warmups = strtol(optarg, NULL, 10);
            break;
        case 'd':
            duration = strtod(optarg, NULL);
            break;
        default:
            fprintf(stderr, "Usage: %s [-w warmups] [-d seconds] -- cmd [args...]\n", argv[0]);
            return 2;
        }
    }

    if (optind >= argc)
    {
        fprintf(stderr, "bench: no command specified\n");
        return 2;
    }
    char **cmd = &argv[optind];

    // Warmups
    long fails = 0;
    for (long i = 0; i < warmups; i++)
    {
        double e = 0.0;
        int rc = run_once(cmd, &e);
        if (rc != 0)
            fails++;
    }

    // Measured runs
    double total = 0.0, sum = 0.0;
    double min = 1e300, max = 0.0;
    long runs = 0;

    while (total < duration)
    {
        double e = 0.0;
        int rc = run_once(cmd, &e);
        total += e; // progress toward -d seconds
        if (rc != 0)
        {
            fails++;
            continue;
        } // count failure; skip stats
        if (e < min)
            min = e;
        if (e > max)
            max = e;
        sum += e;
        runs++;
    }

    double avg = runs ? (sum / runs) : 0.0;

    // Print like the examples (6 decimals is fine)
    printf("Min:   %.6f seconds        Warmups: %ld\n", (runs ? min : 0.0), warmups);
    printf("Avg:   %.6f seconds        Runs:    %ld\n", avg, runs);
    printf("Max:   %.6f seconds        Fails:   %ld\n", (runs ? max : 0.0), fails);
    printf("Total: %.6f seconds\n", total);

    // Return non-zero if any failure occurred
    return (fails == 0) ? 0 : 1;
}
