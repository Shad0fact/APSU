# Протокол самопроверки. Вариант 22

Команды выполняются из корня репозитория. Предварительно соберите
`03-synthesis`, `lab1-detector`, `lab1-counter` и `lab1-tests`.
В командах ниже каталог сборки называется `build`.

## Детектор 10111

### Таблица переходов

```sh
./build/practices/03-synthesis/03-synthesis --table < LABS/lab1/machine/detector.fsm
```

```text
          0         1
q0        q0/0      q1/0
q1        q2/0      q1/0
q2        q0/0      q3/0
q3        q2/0      q4/0
q4        q2/0      q1/1
```

### Минимизация

```sh
./build/practices/03-synthesis/03-synthesis < LABS/lab1/machine/detector.fsm
```

```text
Автомат «detector»: входов 2 (1 разр.), состояний 5 (3 разр.), выходов 2 (1 разр.)

Функции переходов:
  q1(t+1) = x1 & q2 & q3   [литералов: 3]
  q2(t+1) = !x1 & q3 | !x1 & q1 | x1 & q2 & !q3   [литералов: 7]
  q3(t+1) = x1 & !q2 | x1 & !q3   [литералов: 4]

Функции выходов:
  y1(t)   = x1 & q1   [литералов: 2]

Проверка: формулы воспроизводят таблицу переходов на всех
заданных наборах.
```

### Генерация кода

```sh
./build/practices/03-synthesis/03-synthesis --code < LABS/lab1/machine/detector.fsm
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

    *y1 = x1 && q1;

    state->q1 = x1 && q2 && q3;
    state->q2 = (!x1 && q3) || (!x1 && q1) || (x1 && q2 && !q3);
    state->q3 = (x1 && !q2) || (x1 && !q3);
}
```

## Счётчик по модулю 4

### Таблица переходов

```sh
./build/practices/03-synthesis/03-synthesis --table < LABS/lab1/machine/counter.fsm
```

```text
          0         1
r0        r0/1      r1/0
r1        r1/0      r2/0
r2        r2/0      r3/0
r3        r3/0      r0/1
```

### Минимизация

```sh
./build/practices/03-synthesis/03-synthesis < LABS/lab1/machine/counter.fsm
```

```text
Автомат «counter»: входов 2 (1 разр.), состояний 4 (2 разр.), выходов 2 (1 разр.)

Функции переходов:
  q1(t+1) = !x1 & q1 | x1 & !q1 & q2 | q1 & !q2   [литералов: 7]
  q2(t+1) = !x1 & q2 | x1 & !q2   [литералов: 4]

Функции выходов:
  y1(t)   = !x1 & !q1 & !q2 | x1 & q1 & q2   [литералов: 6]

Проверка: формулы воспроизводят таблицу переходов на всех
заданных наборах.
```

### Генерация кода

```sh
./build/practices/03-synthesis/03-synthesis --code < LABS/lab1/machine/counter.fsm
```

```c
/* Порождено практикой лекции 3 по таблице переходов автомата «counter».
   Состояние — 2 разряд(а), выход — 1 разряд(а). */

struct counterState {
    int q1;
    int q2;
};

void counter_step(struct counterState *state, int x1, int *y1) {
    int q1 = state->q1;
    int q2 = state->q2;

    *y1 = (!x1 && !q1 && !q2) || (x1 && q1 && q2);

    state->q1 = (!x1 && q1) || (x1 && !q1 && q2) || (q1 && !q2);
    state->q2 = (!x1 && q2) || (x1 && !q2);
}
```

## Сравнение реализаций

Ручная таблица и порождённый код обработали все двоичные слова длины от 0
до 10 включительно. Перед каждым словом оба состояния сбрасывались в ноль.
На каждом такте сравнивались выход и новое состояние. Выход дополнительно
сверялся с условием задачи по уже прочитанным битам.

```text
detector: 2047 words, 18434 steps, 10 transitions; match
counter: 2047 words, 18434 steps, 8 transitions; match
```

Для повторения сохраните блок ниже в файл `compare.sh` и выполните
`bash compare.sh build`.

```sh
set -eu
build="${1:-build}"
synthesis="$build/practices/03-synthesis/03-synthesis"
lab=LABS/lab1
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

for name in detector counter; do
    "$synthesis" --code < "$lab/machine/$name.fsm" > "$work/$name-reference.c"
    cc -std=c90 -Wall -Wextra -Werror -pedantic -shared -fPIC \
        -I "$lab/common" "$lab/$name/$name.c" "$work/$name-reference.c" \
        -o "$work/$name.so"
done

python3 - "$work" <<'PY'
import ctypes as c
from itertools import product
from pathlib import Path
import sys


class Transition(c.Structure):
    _fields_ = [("next", c.c_int), ("output", c.c_int)]


for name, width in (("detector", 3), ("counter", 2)):
    library = c.CDLL(str(Path(sys.argv[1]) / f"{name}.so"))
    read = getattr(library, f"{name}_read")
    read.argtypes = (c.c_int, c.c_int)
    read.restype = Transition
    ref_step = getattr(library, f"{name}_step")
    class ReferenceState(c.Structure):
        _fields_ = [(f"q{i + 1}", c.c_int) for i in range(width)]

    ref_step.argtypes = (c.POINTER(ReferenceState), c.c_int, c.POINTER(c.c_int))
    ref_step.restype = None
    visited = set()
    words = steps = 0
    for length in range(11):
        for word in product((0, 1), repeat=length):
            state = 0
            ref = ReferenceState()
            output = c.c_int()
            for index, bit in enumerate(word, 1):
                visited.add((state, bit))
                step = read(state, bit)
                ref_step(c.byref(ref), bit, c.byref(output))
                ref_state = sum(
                    getattr(ref, f"q{i + 1}") << (width - i - 1) for i in range(width)
                )
                if name == "detector":
                    expected = word[max(0, index - 5):index] == (1, 0, 1, 1, 1)
                else:
                    expected = sum(word[:index]) % 4 == 0
                assert step.next == ref_state, (name, word, index, step.next, ref_state)
                assert step.output == output.value == expected, (name, word, index)
                state = step.next
                steps += 1
            words += 1
    assert len(visited) == (10 if name == "detector" else 8), (name, visited)
    print(f"{name}: {words} words, {steps} steps, {len(visited)} transitions; match")
PY
```

## Сборка и тесты

В строгих сборках Debug и Release прошли все 27 зарегистрированных тестов
CTest, включая `lab1-tests`. Скрипт оформления проверил C-код и заголовки
практикума и лабораторной. В командной строке отдельно проверены перекрытие,
два оборота счётчика и отказ на символе вне двоичного алфавита.
