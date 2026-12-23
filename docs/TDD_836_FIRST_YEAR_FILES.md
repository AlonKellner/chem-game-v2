# Stage 836: each first-year experiment's tests in a file of its own

Tooling only: no behaviour of the lab, no record moves. (Inbox q439: (b), landed after the signed stages 752, 759,
803 and 828, which it does not touch.)

## Why

Every first-year stage (track T-Y1) appended its tests to `native/tests/game/test_first_year.cpp`, so any two of them
conflicted there and landed one after another. Now each experiment's tests are in `test_first_year_<id>.cpp`. The
four helpers they share (`completed`, `value_of`, `worked_out`, `report`) are in `first_year.hpp`, in `namespace
first_year`. `lab_tests` globs `tests/game/*.cpp` and makes a ctest entry for each file, so the new files need no
build change, and each experiment's tests are now an entry of their own (`make quick` reruns only the one it reaches).

`test_first_year.cpp` keeps what no one experiment holds (the strict tutorial's test across experiments).

## How

A script split the file: a `TEST_CASE("experiment ID: ...")` goes to `test_first_year_ID.cpp`, and every other test
stays. When main has merged the four signed stages, the split runs again on main's whole file, so their tests
(metal_unknown, henry, standard_addition, alkaline_earths) move too. From then on, a first-year stage adds a file.

## Phases

| # | Phase | State |
|---|-------|-------|
| 1 | Split, the tests passed on the runners (run 51194559526) | done |
| 2 | Main merged after 752, 759, 803 and 828; split again (24 tests: 23 moved into nine files, 1 stays) | done |
| 3 | Sign-off | |
