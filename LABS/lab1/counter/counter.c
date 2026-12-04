#include "counter.h"

struct Transition counter_read(int state, int bit) {
    static const struct Transition table[COUNTER_STATES][2] = {
            {{0, 1}, {1, 0}}, /* r0 */
            {{1, 0}, {2, 0}}, /* r1 */
            {{2, 0}, {3, 0}}, /* r2 */
            {{3, 0}, {0, 1}}  /* r3 */
    };

    return table[state][bit];
}
