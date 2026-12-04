#include "detector.h"

struct Transition detector_read(int state, int bit) {
    static const struct Transition table[DETECTOR_STATES][2] = {
            {{0, 0}, {1, 0}}, /* q0: пусто */
            {{0, 0}, {2, 0}}, /* q1: 1 */
            {{3, 0}, {2, 0}}, /* q2: 11 */
            {{4, 0}, {1, 0}}, /* q3: 110 */
            {{0, 1}, {1, 0}}  /* q4: 1100 */
    };

    return table[state][bit];
}
