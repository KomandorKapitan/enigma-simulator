# Enigma simulator

A configurable Enigma machine simulator in C++. It supports any alphabet size,
any number of rotors and reflectors, multiple notches per rotor, and the
double-stepping of the second rotor.

Rotors and reflectors are stored as circular singly linked lists, so turning a
rotor is a single pointer move.

With the historical Enigma I wiring (rotors I, II, III and reflector B) the
program reproduces the well-known test vectors, for example `AAAAA` → `BDZGO`.

## Build

Requires CMake 3.16+ and a C++17 compiler.

```sh
cmake -S . -B build
cmake --build build
```

## Test

```sh
ctest --test-dir build --output-on-failure
```

Each test pipes `tests/<name>.in` into the program and compares the output
with `tests/<name>.expected`.

| Test | What it checks |
|---|---|
| `enigma_i_aaaaa` | Enigma I, rotors I-II-III at AAA: `AAAAA` → `BDZGO` |
| `enigma_i_helloworld` | Same machine: `HELLOWORLD` → `ILBDAAMTAZ` |
| `enigma_i_double_step` | 120 key presses, crossing the notches of the first two rotors |
| `multiple_tasks` | Encrypting, decrypting back, and a two-rotor machine in one run |

## Input format

The program reads whitespace-separated integers from standard input.
Symbols are numbered `1..N`.

```
N                         alphabet size
R                         number of rotor definitions
  R times:
    w1 ... wN             wiring: a permutation of 1..N
    K p1 ... pK           notch count, then K notch positions
F                         number of reflector definitions
  F times:
    w1 ... wN             wiring: a permutation of 1..N
T                         number of tasks
  T times:
    M                     number of rotors in this machine
    i1 s1 ... iM sM       rotor index (0-based) and start position (1-based),
                          fastest rotor first
    f                     reflector index (0-based)
    m1 m2 ... 0           message symbols, terminated by 0
```

A notch position `p` means that the next rotor turns when this rotor moves
into position `p`. For the historical rotor I, whose turnover is Q → R, the
notch position is 18.

## Output

One line per task with the encoded symbols.

## Example

A four-symbol alphabet with one rotor and one reflector:

```
4
1
2 1 4 3
0
1
2 1 4 3
1
1 0 1
0
1 2 3 4 0
```

Output:

```
2  1  4  3
```
