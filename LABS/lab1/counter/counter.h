/** @file Счётчик единиц по модулю 4 для лабораторной работы 1. */
#ifndef LAB1_COUNTER_H
#define LAB1_COUNTER_H

#include "transition.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { COUNTER_STATES = 4 };

/**
 * Обновляет остаток от деления числа прочитанных единиц на 4.
 * @param state Остаток перед чтением бита (от 0 до 3).
 * @param bit Входной бит (0 или 1).
 * @return Переход с выходом 1, если новый остаток равен нулю.
 */
struct Transition counter_read(int state, int bit);

#ifdef __cplusplus
}
#endif

#endif
