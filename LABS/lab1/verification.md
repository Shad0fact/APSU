# Протокол самопроверки. Вариант 23

Команды ниже рассчитаны на запуск из корня репозитория после сборки в каталоге `build`. В протокол записан фактический вывод программы курса.

## Таблица детектора

```sh
./build/practices/03-synthesis/03-synthesis --table < lab1/machine/detector.fsm
```

```text
          0         1         
q0        q0/0      q1/0      
q1        q0/0      q2/0      
q2        q3/0      q2/0      
q3        q4/0      q1/0      
q4        q0/1      q1/0
```

## Минимизация детектора

```sh
./build/practices/03-synthesis/03-synthesis < lab1/machine/detector.fsm
```

```text
Автомат «detector»: входов 2 (1 разр.), состояний 5 (3 разр.), выходов 2 (1 разр.)

Функции переходов:
  q1(t+1) = !x1 & q2 & q3   [литералов: 3]
  q2(t+1) = q2 & !q3 | x1 & !q2 & q3   [литералов: 5]
  q3(t+1) = !x1 & q2 & !q3 | x1 & !q2 & !q3 | x1 & q2 & q3   [литералов: 9]

Функции выходов:
  y1(t)   = !x1 & q1   [литералов: 2]

Проверка: формулы воспроизводят таблицу переходов на всех
заданных наборах.
```

## Эталонная реализация

```sh
./build/practices/03-synthesis/03-synthesis --code < lab1/machine/detector.fsm
```

```c
/* Порождено практикой лекции 3 по таблице переходов автомата «detector».
   Состояние — 3 разряд(а), выход — 1 разряд(а). */

struct detectorState {
    int q1;
    int q2;
    int q3;
};

void detector_step(struct detectorState *state, int x1, int *y1) {
    int q1 = state->q1;
    int q2 = state->q2;
    int q3 = state->q3;

    *y1 = !x1 && q1;

    state->q1 = !x1 && q2 && q3;
    state->q2 = (q2 && !q3) || (x1 && !q2 && q3);
    state->q3 = (!x1 && q2 && !q3) || (x1 && !q2 && !q3) || (x1 && q2 && q3);
}
```

## Минимизация счётчика

```sh
./build/practices/03-synthesis/03-synthesis < lab1/machine/counter.fsm
```

```text
Автомат «counter»: входов 2 (1 разр.), состояний 5 (3 разр.), выходов 2 (1 разр.)

Функции переходов:
  q1(t+1) = !x1 & q1 | x1 & q2 & q3   [литералов: 5]
  q2(t+1) = !x1 & q2 | x1 & !q2 & q3 | q2 & !q3   [литералов: 7]
  q3(t+1) = !x1 & q3 | x1 & !q1 & !q3   [литералов: 5]

Функции выходов:
  y1(t)   = !x1 & !q1 & !q2 & !q3 | x1 & q1   [литералов: 6]

Проверка: формулы воспроизводят таблицу переходов на всех
заданных наборах.
```

## Проверка двух реализаций

Табличный детектор и порождённая функция получили все двоичные строки длины от 0 до 10 включительно. Перед каждым словом состояние обеих реализаций сбрасывалось в ноль. На каждом такте проверялись выход и код следующего состояния.

```text
2047 input words, 18434 steps, all outputs and states match.
```

Для повторения проверки сохраните следующий код в `build/compare.c`.

```c
#include "detector.h"
#include "reference.c"
#include <stdio.h>

int main(void) {
    int length, word, shift, bit, state, y, words = 0, steps = 0;
    for (length = 0; length <= 10; ++length) {
        for (word = 0; word < (1 << length); ++word) {
            struct detectorState ref = {0, 0, 0};
            state = 0;
            for (shift = length - 1; shift >= 0; --shift) {
                struct Transition step;
                bit = (word >> shift) & 1;
                step = detector_read(state, bit);
                detector_step(&ref, bit, &y);
                if (step.output != y || step.next != 4 * ref.q1 + 2 * ref.q2 + ref.q3)
                    return 1;
                state = step.next;
                ++steps;
            }
            ++words;
        }
    }
    printf("%d input words, %d steps, all outputs and states match.\n", words, steps);
    return 0;
}
```

```sh
./build/practices/03-synthesis/03-synthesis --code < lab1/machine/detector.fsm > build/reference.c
clang -std=c90 -Wall -Wextra -Werror -pedantic -I lab1/detector -I lab1/common build/compare.c lab1/detector/detector.c -o build/compare
./build/compare
```

## Проверка счётчика из доп задания

```sh
cmake --build build --target lab1-counter lab1-tests
./build/lab1/lab1-tests "Counter modulo 5*"
printf '0111110111110\n' | ./build/lab1/lab1-counter
```

Ожидаемый выход — `1000011000011`. Тесты проверяют следующее состояние и выход во всех 10 клетках по правилу остатка, а затем прогоняют последовательность через два полных цикла.

Проверка со сгенерированным эталоном из `counter.fsm` охватила все 2047 двоичных строк длиной от 0 до 10. На каждом из 18 434 тактов совпали выход и новое состояние.

## Сборка, тесты и оформление

Детектор и счётчик собираются в строгом режиме ISO C90. Общая цель `lab1-tests` включает тесты двух автоматов на Catch2. Для запуска в настроенном каталоге сборки:

```sh
ctest --test-dir build -R '^lab1-tests$' --output-on-failure
./scripts/check-style.sh --require-clang-format lab1
```

В Debug и Release CTest успешно запустил `lab1-tests`. В Debug Catch2 выполнил 116 проверок в трёх сценариях: 94 проверки детектора и 22 проверки счётчика. Скрипт оформления проверил все девять файлов C и заголовков.
