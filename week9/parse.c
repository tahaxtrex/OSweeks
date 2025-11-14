#include "quiz.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <jansson.h>


int parse(quiz_t *quiz, char *msg) {
    json_error_t error;
    json_t *root = json_loads(msg, 0, &error);
    if (!root) return -1;

    json_t *results = json_object_get(root, "results");
    if (!results || !json_array_size(results)) {
        json_decref(root);
        return -1;
    }

    json_t *question_obj = json_array_get(results, 0);
    if (!question_obj) {
        json_decref(root);
        return -1;
    }

    const char *q = json_string_value(json_object_get(question_obj, "question"));
    const char *a = json_string_value(json_object_get(question_obj, "correct_answer"));
    json_t *wrong_answers = json_object_get(question_obj, "incorrect_answers");

    if (!q || !a || !wrong_answers) {
        json_decref(root);
        return -1;
    }

    quiz->question = strdup(q);
    quiz->answer = strdup(a);

    for (int i = 0; i < 3; i++) {
        quiz->choices[i] = strdup(json_string_value(json_array_get(wrong_answers, i)));
    }
    quiz->choices[3] = strdup(a);

    // Shuffle choices
    for (int i = 3; i > 0; i--) {
        int j = rand() % (i + 1);
        char *tmp = quiz->choices[i];
        quiz->choices[i] = quiz->choices[j];
        quiz->choices[j] = tmp;
    }

    json_decref(root);
    return 0;
}
