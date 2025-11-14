#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "quiz.h"

int play(quiz_t *quiz) {
    char url[] = "https://opentdb.com/api.php?amount=1&category=18&type=multiple";
    char *response = fetch(url);
    if (!response) return -1;

    if (parse(quiz, response) == -1) {
        free(response);
        return -1;
    }
    free(response);

    quiz->n++;
    int points = 8;
    char input[16];
    while (points > 0) {
        printf("%s\n", quiz->question);
        for (int i = 0; i < 4; i++) {
            printf("[%c] %s\n", 'a'+i, quiz->choices[i]);
        }
        printf("(%dpt) > ", points);
        fflush(stdout);

        if (!fgets(input, sizeof(input), stdin)) break;

        char answer = input[0];
        int idx = answer - 'a';
        if (idx < 0 || idx > 3) {
            printf("Invalid choice.\n");
            continue;
        }

        if (strcmp(quiz->choices[idx], quiz->answer) == 0) {
            quiz->score += points;
            quiz->max += 8;
            printf("Congratulation, answer [%c] is correct. Your current score is %u/%u points.\n",
                   answer, quiz->score, quiz->max);
            return 0;
        } else {
            printf("Answer [%c] is wrong, try again.\n", answer);
            points /= 2;
        }
    }

    quiz->max += 8;
    return 0;
}
