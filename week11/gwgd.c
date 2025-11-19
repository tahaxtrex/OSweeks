#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <netinet/in.h>
#include <event2/event.h>
#include <event2/buffer.h>
#include <event2/bufferevent.h>
#include "player.h"

/* ------------ SIMPLE CLIENT STRUCT ------------ */

typedef struct
{
    struct bufferevent *bev;
    player_t *player;
} client_t;

/* ------------ SEND A MESSAGE HELPER ------------ */

static void send_msg(struct bufferevent *bev, const char *msg)
{
    bufferevent_write(bev, msg, strlen(msg));
}

/* ------------ HANDLE INPUT LINE ------------ */

static void handle_line(client_t *c, const char *line)
{
    char *resp = NULL;

    int rc = player_post_challenge(c->player, (char *)line, &resp);
    if (rc > 0 && resp)
    {
        send_msg(c->bev, resp);
        free(resp);
    }

    if (c->player->finished)
    {
        bufferevent_free(c->bev);
        player_del(c->player);
        free(c);
    }
}

/* ------------ READ CALLBACK ------------ */

static void read_cb(struct bufferevent *bev, void *ctx)
{
    client_t *c = ctx;
    struct evbuffer *input = bufferevent_get_input(bev);

    while (1)
    {
        char *line = evbuffer_readln(input, NULL, EVBUFFER_EOL_LF);
        if (!line)
            break;

        handle_line(c, line);
        free(line);
    }
}

/* ------------ EVENT CALLBACK ------------ */

static void event_cb(struct bufferevent *bev, short events, void *ctx)
{
    client_t *c = ctx;

    if (events & (BEV_EVENT_EOF | BEV_EVENT_ERROR))
    {
        bufferevent_free(bev);
        player_del(c->player);
        free(c);
    }
}

/* ------------ ACCEPT CALLBACK ------------ */

static void accept_cb(evutil_socket_t listener, short event, void *arg)
{
    struct event_base *base = arg;
    int fd = accept(listener, NULL, NULL);
    if (fd < 0)
        return;

    evutil_make_socket_nonblocking(fd);

    client_t *c = calloc(1, sizeof(client_t));
    c->player = player_new();
    c->bev = bufferevent_socket_new(base, fd, BEV_OPT_CLOSE_ON_FREE);

    bufferevent_setcb(c->bev, read_cb, NULL, event_cb, c);
    bufferevent_enable(c->bev, EV_READ | EV_WRITE);

    /* greeting */
    char *msg = NULL;
    if (player_get_greeting(c->player, &msg) > 0)
    {
        send_msg(c->bev, msg);
        free(msg);
    }

    /* first challenge */
    if (player_get_challenge(c->player, &msg) > 0)
    {
        send_msg(c->bev, msg);
        free(msg);
    }
}

/* ------------ MAIN ------------ */

int main(int argc, char **argv)
{
    int port = 8000;
    if (argc == 2)
        port = atoi(argv[1]);

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    evutil_make_socket_nonblocking(listener);

    int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in sin = {0};
    sin.sin_family = AF_INET;
    sin.sin_port = htons(port);
    sin.sin_addr.s_addr = INADDR_ANY;

    bind(listener, (struct sockaddr *)&sin, sizeof(sin));
    listen(listener, 5);

    /* event loop */
    struct event_base *base = event_base_new();
    struct event *ev = event_new(base, listener, EV_READ | EV_PERSIST,
                                 accept_cb, base);
    event_add(ev, NULL);

    event_base_dispatch(base);
    return 0;
}
