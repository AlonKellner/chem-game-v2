# TDD 1676: the recorder's legs and the puzzles' solutions, two at a time

No behaviour of the lab, no test limit, no part of a test and no record moves. Everything played before is played now, under
the sanitizers too.

`lab_tests.recorder.1.5` was cut at its limit of 900 s in two of nine full gates, `recorder.1.4` took up to 786 s and
`puzzle_solutions.1` up to 884 s. More parts would have shortened them, but the sanitizers play a case's first part alone, so
they would have played less. Each leg and each puzzle has a screen of its own, so the loop is dealt between two threads.

| What | Where |
|---|---|
| `dealt(n, does)`: a loop's items to whichever of the case's threads (`LAB_THREADS`) is free; a `REQUIRE`'s throw ends the loop and is thrown again on the case's own thread | `native/tests/support/part.hpp` |
| A recorder part's legs, the dearest first; which leg is in which part is as it was | `test_recorder.cpp`, `// ctest: threads 2` |
| Every way of every puzzle | `test_puzzle_solutions.cpp`, `// ctest: threads 2` |
| Each leg and puzzle says its seconds, for the next one who asks where the time goes | both |

Measured on GitHub's runners at the gate's sampling (run 52170582706), every item on a runner with nothing or little beside it:

| Entry | s, on two threads | In main's last five full gates, on one, others beside it |
|---|---|---|
| puzzle_solutions.1 | 285 | 457 to 854 |
| recorder.1.0 to 1.7 | 216, 58, 47, 60, 84, 279, 99, 167 | 1.4: 491 to 786; 1.5: 300 to 583; the others 139 to 513 |

The two columns are not the same conditions: a gate's shard runs other entries at the same time, so a gate will not see all of
the difference. The longest single item is now the floor: solubility 216 s, the puzzle "Past the white" 61 s.

## Two tables shared between threads

Before a case had two screens at once, the game's state shared between threads was read for guards. Two had none:

- `flame.cpp`, `kept_at`: a table is made at its first use, and a plain flag said that it was. A second thread could see the
  flag before the table. Now `std::call_once`.
- `ui_impl.hpp`, `BenchText::next`: a counter, now atomic.

The game itself has a lab on a second thread, where the recorder plays a recording back (Stage 234), so the first could be met
by a player in principle. No failure is known to come from it. The numbers made are the same.

## Under the thread sanitizer

Run 52170561220 (Linux, `LAB_SPARSE=30`, two threads): the puzzles whole (22713 checks) and the recorder's part 1 of 8 (822),
both passed to their end. The recorder's other seven parts were not played under it. The recorder's part had no report. The
puzzles had one, at the control block of a `weak_ptr` that `pattern_of` (`lab_items.cpp`) keeps:
`expired()` read on one thread under the table's lock, the block freed on the other when its last `shared_ptr` goes.

It is a false report, by this evidence:

- The table is read and changed only under its lock, and a `shared_ptr` may be let go on any thread beside another's `weak_ptr`.
- Thirty lines with that shape and none of the game's code (a map of `weak_ptr` under a mutex, its expired ones erased, the
  `shared_ptr` let go outside) give the same report, frame for frame, on the same runner and compiler with libc++, and none with
  GNU's library (run 52179485277).
- The reason, as we read it: libc++'s count of weak owners is let go inside `libc++.so`, which is not built with the sanitizer,
  so it does not see the two threads meet there.

Nothing was changed for it. No standing run of ours uses this sanitizer; the next one by hand will meet the same report.
