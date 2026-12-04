#ifndef LAB1_BIT_STREAM_H
#define LAB1_BIT_STREAM_H

#include "transition.h"

/* Читает биты из stdin. На каждый бит вызывает step и печатает выход автомата. */
int run_bit_stream(struct Transition (*step)(int state, int bit));

#endif
