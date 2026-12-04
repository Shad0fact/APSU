/** @file Детектор слова 10111 для лабораторной работы 1. */
#ifndef LAB1_DETECTOR_H
#define LAB1_DETECTOR_H

#include "transition.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { DETECTOR_STATES = 5 };

/**
 * Обрабатывает очередной бит потока.
 * @param state Длина совпавшего собственного префикса (от 0 до 4).
 * @param bit Входной бит (0 или 1).
 * @return Переход с выходом 1, если на этом бите завершилось слово 10111.
 */
struct Transition detector_read(int state, int bit);

#ifdef __cplusplus
}
#endif

#endif
