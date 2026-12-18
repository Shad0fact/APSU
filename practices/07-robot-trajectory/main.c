#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "simulation.h"

int main(int argc, char **argv) {
    if (argc == 1) {
        return robot_demo("normal");
    }
    if (argc == 2 && strcmp(argv[1], "--verify") == 0) {
        return robot_verify();
    }
    if (argc == 2) {
        return robot_demo(argv[1]);
    }
    fprintf(stderr, "Usage: %s [scenario | --verify]\n", argv[0]);
    return EXIT_FAILURE;
}
