#include <catch2/catch.hpp>
#include "counter.h"
#include <string>

TEST_CASE("Counter modulo 5: every transition") {
    for (int state = 0; state < COUNTER_STATES; ++state) {
        for (int bit = 0; bit <= 1; ++bit) {
            INFO("state = " << state << ", bit = " << bit);
            const int remainder = (state + bit) % 5;
            const Transition step = counter_read(state, bit);
            REQUIRE(step.next == remainder);
            REQUIRE(step.output == (remainder == 0));
        }
    }
}

TEST_CASE("Counter modulo 5: zeroes before and after complete cycles") {
    const std::string input = "0111110111110";
    std::string output;
    int state = 0;
    for (char ch : input) {
        const Transition step = counter_read(state, ch - '0');
        output += static_cast<char>('0' + step.output);
        state = step.next;
    }
    REQUIRE(output == "1000011000011");
    REQUIRE(state == 0);
}
