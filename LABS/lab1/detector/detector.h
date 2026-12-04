#ifndef LAB1_DETECTOR_H
#define LAB1_DETECTOR_H

#include "transition.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { DETECTOR_STATES = 5 };

/* state — длина совпавшего префикса (0..4), bit — входной бит (0 или 1). */
struct Transition detector_read(int state, int bit);

#ifdef __cplusplus
}
#endif

#endif
