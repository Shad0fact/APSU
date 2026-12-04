/** @file Переход двоичного автомата лабораторной работы 1. */
#ifndef LAB1_TRANSITION_H
#define LAB1_TRANSITION_H

/** Состояние после такта и бит, выданный в этом такте. */
struct Transition {
    int next;
    int output;
};

#endif
