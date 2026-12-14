# Course scheduling (COUNT / ROOMS / ENROLLMENTS)

**Team:** _<full name 1>_, _<full name 2>_, _<full name 3>_

C++ project for assignment 1.1.3. One program reads a list of courses for a single day and solves three problems:

| Part | Question | Method |
|---|---|---|
| COUNT | max number of non-overlapping courses in one room | greedy, earliest finish first |
| ROOMS | put every course in a room, using as few rooms as possible | greedy by start time, reuse the room that freed up earliest |
| ENROLLMENTS | max total enrollments in one room | dynamic programming over courses sorted by finish |

Sorting is our own recursive merge sort (no library sort).

## Files

| File | What it has |
|---|---|
| `Course.h` | the `Course` struct |
| `Algorithms.h` | all function signatures (required ones + helpers) |
| `Algorithms.cpp` | merge sort (two orders), COUNT, ROOMS, DP (+ binary search extension), the three exhaustive checks. No `main`. |
| `main.cpp` | reads input, runs the algorithms, prints COUNT, ROOMS, ENROLLMENTS |
| `tests.cpp` | doctest tests (doctest provides `main` for the tests) |
| `doctest.h` | doctest 2.5.0 single header, MIT license kept inside the file |
| `testdata/` | input/output pairs |

`testdata/` has the three cases from the assignment (`sample`, `empty`, `ties`) and two of ours:
`dp_example` (the DP table example from the report) and `prev_bug` (the example where the wrong `p[j]` rule fails).

## Build and run

Tested with **g++ 13.3.0** (Ubuntu 24.04). Plain `g++ -Wall -Wextra` as in the assignment works; we also built with `-std=c++17 -pedantic` and got no warnings.

Main program:

```bash
g++ -Wall -Wextra main.cpp Algorithms.cpp -o courses
./courses < testdata/sample.in
```

Compare with the expected output (no output from `diff` means they match):

```bash
for t in sample empty ties dp_example prev_bug; do
  ./courses < testdata/$t.in | diff - testdata/$t.out && echo "$t OK"
done
```

On Windows (Command Prompt, not PowerShell):

```
g++ -Wall -Wextra main.cpp Algorithms.cpp -o courses.exe
courses.exe < testdata\sample.in
```

Tests:

```bash
g++ -Wall -Wextra tests.cpp Algorithms.cpp -o tests
./tests
```

Do not add `main.cpp` to the test build, it has its own `main`.

Result on our machine:

```
[doctest] test cases:    22 |    22 passed | 0 failed | 0 skipped
[doctest] assertions: 57183 | 57183 passed | 0 failed |
[doctest] Status: SUCCESS!
```

Exit code is 0 when everything passes and 1 if any check fails.

## Input format

```
n
<id> <start> <finish> <enrollments>
...
```

Times are minutes from midnight (09:00 = 540). Ids are English with no spaces (`Operating_Systems`).

## About the random tests

* Small: 5000 inputs, seed `20261209`, 0 to 5 courses each, starts on a 30-minute grid between 480 and 750, lengths 30 to 120 minutes, enrollments 1 to 6. Each one is compared to the exhaustive functions.
* Large: 300 inputs, seed `4242`, 6 to 200 courses, starts on a 5-minute grid between 480 and 1225, lengths 5 to 180 minutes, enrollments 1 to 500. Legality checks plus cross checks only (no exhaustive).
* We use `std::mt19937` with our own range function, not `std::uniform_int_distribution`, so the same seed gives the same inputs with any compiler.
* If a check fails, doctest prints the full input in the same format as the `.in` files, so it can be saved to `testdata/` and run again.

## External dependencies

Only `doctest.h` (included in the repo). Source: https://github.com/doctest/doctest
