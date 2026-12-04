#include <catch2/catch.hpp>
#include "detector.h"
#include <string>

TEST_CASE("Detector 11000: outputs and transition coverage") {
    struct Example {
        const char *input;
        const char *output;
    };
    const Example examples[] = {
            {"", ""},                    /* пустой вход */
            {"010100", "000000"},        /* нет вхождений */
            {"1100", "0000"},            /* префикс без последнего бита */
            {"111000", "000001"},        /* лишняя единица перед словом */
            {"11011000", "00000001"},    /* новая попытка из q3 */
            {"110011000", "000000001"},  /* новая попытка из q4 */
            {"1100011000", "0000100001"} /* два слова подряд */
    };
    bool visited[DETECTOR_STATES][2] = {};
    int covered = 0;

    for (const Example &example : examples) {
        int state = 0;
        std::string output;
        INFO("input = " << example.input);
        for (const char *p = example.input; *p; ++p) {
            int bit = *p - '0';
            visited[state][bit] = true;
            Transition step = detector_read(state, bit);
            REQUIRE(step.next >= 0);
            REQUIRE(step.next < DETECTOR_STATES);
            output += static_cast<char>('0' + step.output);
            state = step.next;
        }
        REQUIRE(output == example.output);
    }
    for (int state = 0; state < DETECTOR_STATES; ++state) {
        for (int bit = 0; bit < 2; ++bit) {
            if (visited[state][bit]) {
                ++covered;
            }
        }
    }
    REQUIRE(covered == 10);
}
