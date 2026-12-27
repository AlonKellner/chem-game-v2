# TDD 1674: the longest picture tests on four threads; a landing told by its files

Tests and tooling only: no behaviour of the lab, no test limit and no record moves, and no test runs less.

## The tests cut at 900 s

Main's gate 52149447566 (2026-12-27) cut `lab_tests.balloon.8` at its 900 s and passed it when it was run again, alone, in
625 s. It takes 550 to 740 s each time, on one thread beside other tests, so a slow runner cuts it. Others stand as near.

These cases draw the pass's own frames over a part of the screen (`lab::OpticsFrames`). Its loops already run on threads,
joined in the rows' order, so a sum is the same however many there are; ctest gives a case one (`LAB_THREADS=1`) unless it
is marked `// ctest: threads N`. Each was run alone on a runner, on one and on four:

| Case | One thread | Four | In main's gates before |
|---|---|---|---|
| `balloon.8` | 381 s | 143 s | 552 to 737 s, cut at 900 once in 7 |
| `drop_body.2` | 348 s | 107 s | 390 to 704 s |
| `drop_body.3` | 546 s | 142 s | 318 to 697 s, cut at 900 once in 8 |
| `next_body.8.2` | 369 s | 194 s | 420 to 806 s; its first part up to 893 s, cut at 900 once in 7 |

`next_body.8`'s three parts run on two threads, not four: the truth it is held to is a third of its work and runs on one, so
two take some 250 s by those two times (worked out, not timed) and hold half the processors.

What each says was compared: every number is the same to its last digit (only a pointer's address printed differs).

Measured and left as they are: `flame_colours.3` (484 to 386 s: most of it is not the pass's) and `drop_body.1` (211 to 100 s,
never near its limit): four processors held for little.

Open, as near their limit: `recorder.1.5` (cut twice in 9) and `puzzle_solutions.1` (up to 884 s) play the lab, step after
step, where threads do nothing. More parts would end them sooner, but the sanitizers run only a case's first part, so they
would play less of it: not done here.

## A landing told by its files

`tools/efficiency.py` and `tools/review_audit.py` told a landing as the game's, a fix or tooling by the words of its merge.
The user, 2026-12-27: stages of tools, documents or tests alone were counted as the game's. `tools/landing_kind.py` (the
Judge's rule, in the repository) tells it by the files the merge changed: with none of the game's own files it is tooling.
Of the 1065 landings of the last 14 days, 104 that were told as the game's (79) or a fix (25) are tooling.

Tests: ctest `landing_kind_self_test`; `tools/review_audit_test.py`.
