#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include <stdbool.h>
#include "player.h"

player_t *player_new(void)
{
    player_t *p = calloc(1, sizeof(player_t));
    if (!p)
        return NULL;

    p->chlng = chlng_new();
    if (!p->chlng)
    {
        free(p);
        return NULL;
    }

    p->finished = false;
    p->solved = 0;
    p->total = 0;

    return p;
}

void player_reset(player_t *p)
{
    p->finished = false;
    p->solved = 0;
    p->total = 0;
    chlng_reset(p->chlng);
}

void player_del(player_t *p)
{
    if (!p)
        return;
    chlng_del(p->chlng);
    free(p);
}

static char *mkmsg(const char *prefix, const char *body)
{
    size_t n = strlen(prefix) + strlen(body) + 4;
    char *msg = malloc(n);
    snprintf(msg, n, "%s%s\r\n", prefix, body);
    return msg;
}

int player_fetch_chlng(player_t *p)
{
    if (!p)
        return -1;
    if (chlng_fetch_text(p->chlng) <= 0)
        return -1;
    if (chlng_hide_word(p->chlng) <= 0)
        return -1;
    return 1;
}

int player_get_greeting(player_t *p, char **msg)
{
    *msg = mkmsg("M: ", "Guess the missing ____!\r\nM: Send your guess in the form 'R: word\\r\\n'.");
    return 1;
}

int player_get_challenge(player_t *p, char **msg)
{
    if (player_fetch_chlng(p) <= 0)
        return -1;

    p->total++;

    *msg = mkmsg("C: ", p->chlng->text);
    return 1;
}

int player_post_challenge(player_t *p, char *line, char **msg)
{
    if (!p || !line)
        return -1;

    if (strncmp(line, "Q:", 2) == 0)
    {
        p->finished = true;

        char buf[256];
        snprintf(buf, sizeof(buf),
                 "You mastered %d/%d challenges. Good bye!",
                 p->solved, p->total);

        *msg = mkmsg("M: ", buf);
        return 1;
    }

    if (strncmp(line, "R:", 2) != 0)
    {
        *msg = mkmsg("M: ", "Protocol error – use R: word or Q:");
        return 1;
    }

    char *guess = line + 2;
    while (*guess == ' ' || *guess == '\t')
        guess++;

    size_t len = strlen(guess);
    if (len > 0 && guess[len - 1] == '\n')
        guess[len - 1] = '\0';
    if (len > 1 && guess[len - 2] == '\r')
        guess[len - 2] = '\0';

    if (strcasecmp(guess, p->chlng->word) == 0)
    {
        p->solved++;
        *msg = mkmsg("O: ", "Congratulation - challenge passed!");
        return 1;
    }

    char buf[256];
    snprintf(buf, sizeof(buf),
             "Wrong guess '%s' - expected '%s'",
             guess, p->chlng->word);

    *msg = mkmsg("F: ", buf);
    return 1;
}
