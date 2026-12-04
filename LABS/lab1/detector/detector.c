#include "detector.h"

struct Transition detector_read(int state, int bit) {
    static const struct Transition table[DETECTOR_STATES][2] = {
            {{0, 0}, {1, 0}}, /* q0: пусто */
            {{2, 0}, {1, 0}}, /* q1: 1 */
            {{0, 0}, {3, 0}}, /* q2: 10 */
            {{2, 0}, {4, 0}}, /* q3: 101 */
            {{2, 0}, {1, 1}}  /* q4: 1011 */
    };

    return table[state][bit];
}
