#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include "chlng.h"

static char *read_fortune_output(void)
{
    FILE *fp = popen("fortune -s", "r");
    if (!fp)
        return NULL;

    char *buf = NULL;
    size_t size = 0;
    ssize_t n = getdelim(&buf, &size, '\0', fp);

    pclose(fp);
    if (n <= 0)
    {
        free(buf);
        return NULL;
    }

    return buf;
}

chlng_t *chlng_new(void)
{
    chlng_t *c = calloc(1, sizeof(chlng_t));
    return c;
}

void chlng_reset(chlng_t *c)
{
    if (!c)
        return;
    free(c->text);
    free(c->word);
    c->text = NULL;
    c->word = NULL;
}

void chlng_del(chlng_t *c)
{
    if (!c)
        return;
    chlng_reset(c);
    free(c);
}

int chlng_fetch_text(chlng_t *c)
{
    if (!c)
        return -1;
    chlng_reset(c);

    c->text = read_fortune_output();
    if (!c->text)
        return -1;

    return 1;
}

int chlng_hide_word(chlng_t *c)
{
    if (!c || !c->text)
        return -1;

    char *text = c->text;

    // Split into words
    char *tmp = strdup(text);
    if (!tmp)
        return -1;

    char *words[256];
    int count = 0;

    char *tok = strtok(tmp, " \t\n");
    while (tok && count < 256)
    {
        words[count++] = tok;
        tok = strtok(NULL, " \t\n");
    }

    if (count == 0)
    {
        free(tmp);
        return -1;
    }

    int idx;
    do
    {
        idx = rand() % count;
    } while (strlen(words[idx]) < 2);

    c->word = strdup(words[idx]);

    char *pos = strstr(text, c->word);
    if (!pos)
    {
        free(tmp);
        free(c->word);
        c->word = NULL;
        return -1;
    }

    memset(pos, '_', strlen(c->word));

    free(tmp);
    return 1;
}
