/** @file Потоковый ввод и вывод двоичного автомата лабораторной работы 1. */
#ifndef LAB1_BIT_STREAM_H
#define LAB1_BIT_STREAM_H

#include "transition.h"

/**
 * Начинает с состояния 0 и печатает по выходному биту на каждый входной.
 * @param step Функция перехода с контрактом: состояние 0 допустимо, вход — 0 или 1.
 * @return EXIT_SUCCESS после EOF или EXIT_FAILURE при неверном символе либо ошибке ввода-вывода.
 */
int run_bit_stream(struct Transition (*step)(int state, int bit));

#endif
