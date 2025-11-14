#include <stdio.h>
#include <stdlib.h>
#include "quiz.h"

int main() {
    quiz_t quiz = {0, 0, 0, NULL, NULL, {NULL}};
    printf("Answer multiple choice questions about computer science.\n");
    printf("You score points for each correctly answered question.\n");

    while (1) {
        if (play(&quiz) == -1) break;
    }

    printf("Your final score is %u/%u points.\n", quiz.score, quiz.max);
    printf("Thanks for playing today.\n");

    return 0;
}
