#include <catch2/catch.hpp>
#include "detector.h"
#include <string>

TEST_CASE("Detector 10111: outputs and transition coverage") {
    struct Example {
        const char *input;
        const char *output;
    };
    const Example examples[] = {
            {"", ""},                   /* пустой вход */
            {"001100", "000000"},       /* нет вхождений */
            {"1011", "0000"},           /* префикс без последнего бита */
            {"1010111", "0000001"},     /* возврат из q3 к префиксу 10 */
            {"10110111", "00000001"},   /* возврат из q4 к префиксу 10 */
            {"101110111", "000010001"}, /* два вхождения с общей единицей */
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
