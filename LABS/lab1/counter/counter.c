#include "counter.h"

struct Transition counter_read(int state, int bit) {
    static const struct Transition table[COUNTER_STATES][2] = {
            {{0, 1}, {1, 0}}, /* r0 */
            {{1, 0}, {2, 0}}, /* r1 */
            {{2, 0}, {3, 0}}, /* r2 */
            {{3, 0}, {4, 0}}, /* r3 */
            {{4, 0}, {0, 1}}  /* r4 */
    };

    return table[state][bit];
}
