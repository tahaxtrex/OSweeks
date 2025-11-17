#define _POSIX_C_SOURCE 200809L
#include <sys/select.h>
#include <sys/time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#include "player.h"

typedef enum
{
    MODE_BLOCKING,
    MODE_FORK,
    MODE_THREAD
} server_mode_t;

static void handle_client(int fd)
{
    player_t *p = player_new();
    if (!p)
    {
        close(fd);
        return;
    }

    FILE *f = fdopen(fd, "r+");
    if (!f)
    {
        close(fd);
        player_del(p);
        return;
    }

    char *msg = NULL;
    int rc;

    /* Send greeting */
    rc = player_get_greeting(p, &msg);
    if (rc > 0)
    {
        fputs(msg, f);
        free(msg);
    }

    while (!p->finished)
    {
        rc = player_get_challenge(p, &msg);
        if (rc > 0)
        {
            fputs(msg, f);
            free(msg);
        }

        char *line = NULL;
        size_t cap = 0;
        if (getline(&line, &cap, f) <= 0)
        {
            rc = player_post_challenge(p, "Q:", &msg);
            if (rc > 0)
            {
                fputs(msg, f);
                free(msg);
            }
            free(line);
            break;
        }

        rc = player_post_challenge(p, line, &msg);
        if (rc > 0)
        {
            fputs(msg, f);
            free(msg);
        }
        free(line);
    }

    fclose(f);
    player_del(p);
}

static void *thread_entry(void *arg)
{
    int fd = *(int *)arg;
    free(arg);
    handle_client(fd);
    return NULL;
}

static int create_listener(const char *port, int family)
{
    struct addrinfo hints, *res;
    int fd, yes = 1;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = family; /* AF_INET or AF_INET6 */
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(NULL, port, &hints, &res) != 0)
        return -1;

    fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd == -1)
    {
        freeaddrinfo(res);
        return -1;
    }

    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    if (bind(fd, res->ai_addr, res->ai_addrlen) == -1 ||
        listen(fd, 10) == -1)
    {
        close(fd);
        freeaddrinfo(res);
        return -1;
    }

    freeaddrinfo(res);
    return fd;
}

int main(int argc, char *argv[])
{
    server_mode_t mode = MODE_BLOCKING;
    const char *port = "8000";

    int opt;
    while ((opt = getopt(argc, argv, "tfp:")) != -1)
    {
        if (opt == 't')
            mode = MODE_THREAD;
        else if (opt == 'f')
            mode = MODE_FORK;
        else if (opt == 'p')
            port = optarg;
    }

    /* Prevent zombie processes in fork mode */
    signal(SIGCHLD, SIG_IGN);

    int fd4 = create_listener(port, AF_INET);
    int fd6 = create_listener(port, AF_INET6);

    if (fd4 == -1 && fd6 == -1)
    {
        fprintf(stderr, "Failed to create any listening socket\n");
        return 1;
    }

    printf("Server on port %s (mode=%s)\n", port,
           mode == MODE_BLOCKING ? "blocking" : mode == MODE_FORK ? "fork"
                                                                  : "thread");

    for (;;)
    {
        fd_set fds;
        FD_ZERO(&fds);

        int maxfd = -1;

        if (fd4 != -1)
        {
            FD_SET(fd4, &fds);
            if (fd4 > maxfd)
                maxfd = fd4;
        }
        if (fd6 != -1)
        {
            FD_SET(fd6, &fds);
            if (fd6 > maxfd)
                maxfd = fd6;
        }

        if (select(maxfd + 1, &fds, NULL, NULL, NULL) < 0)
            continue;

        int newfd = -1;

        if (fd4 != -1 && FD_ISSET(fd4, &fds))
            newfd = accept(fd4, NULL, NULL);

        if (fd6 != -1 && FD_ISSET(fd6, &fds))
            newfd = accept(fd6, NULL, NULL);

        if (newfd < 0)
            continue;

        if (mode == MODE_BLOCKING)
        {
            handle_client(newfd);
        }
        else if (mode == MODE_FORK)
        {
            if (fork() == 0)
            {
                close(fd4);
                close(fd6);
                handle_client(newfd);
                exit(0);
            }
            close(newfd);
        }
        else
        { /* MODE_THREAD */
            pthread_t tid;
            int *arg = malloc(sizeof(int));
            *arg = newfd;
            pthread_create(&tid, NULL, thread_entry, arg);
            pthread_detach(tid);
        }
    }

    return 0;
}
