# TDD 926: the data's sources checked by looking up, not scanning

Tooling only: no behaviour of the lab, no limit and no record moves.

A gate of a tooling change runs the 86 self-tests in two shapes (Stage 396), one after the other: 197 s and 234 s of build
jobs of 359 s and 440 s (runs 51265288382, 51265547738). A shape takes as long as its longest self-test:
`check_sources.py --self-test`, 118 s, which checks the whole data 18 times, each time every pattern of
`data/sources.json` (1,162) by a regular expression on every value (14,915).

| Phase | What | Test |
|---|---|---|
| 1 | `Values`: a value looked up by its name, or its parent's for `*` and `**`; a test's name by bisection | `check_sources.py --self-test` (its 16 corruptions as before) |

Held to the code before it: 253 patterns match the same values, and a registry corrupted four ways gives the same 18 errors.
On this Mac the self-test takes 8 s (118 s), the check itself 0.35 s of CPU (6.3 s).

On the runner, in this stage's own gate (run 51272955441, passed): the two shapes took 128 s. What is longest now is
`slots.py --self-test` (60 s on this Mac), which waits in real time on purpose.
