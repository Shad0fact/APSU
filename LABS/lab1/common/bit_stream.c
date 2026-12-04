#include "bit_stream.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

int run_bit_stream(struct Transition (*step)(int state, int bit)) {
    int state = 0;
    int ch;
    struct Transition transition;

    while ((ch = getchar()) != EOF) {
        if (isspace(ch)) {
            continue;
        }
        if (ch != '0' && ch != '1') {
            fputs("Expected a binary digit (0 or 1).\n", stderr);
            return EXIT_FAILURE;
        }
        transition = step(state, ch - '0');
        if (putchar('0' + transition.output) == EOF) {
            return EXIT_FAILURE;
        }
        state = transition.next;
    }
    if (ferror(stdin) || putchar('\n') == EOF || fflush(stdout) == EOF) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
