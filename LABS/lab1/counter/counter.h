#ifndef LAB1_COUNTER_H
#define LAB1_COUNTER_H

#include "transition.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { COUNTER_STATES = 5 };

/* state — остаток от 0 до 4 перед тактом, bit — входной бит (0 или 1). */
struct Transition counter_read(int state, int bit);

#ifdef __cplusplus
}
#endif

#endif
