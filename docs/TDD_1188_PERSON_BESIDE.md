# TDD 1188: the longest golden checks play the person's pace beside

Tests' registration only: no behaviour of the lab, no limit and no record moves.

`verify_golden.ethanol_rises` was cut at its 900 s on main (51563015996, 2026-12-24) beside other work, and passed in 618 s alone. The
entry plays the experiment twice, strictly and at a person's pace, one after the other.

**Why it is so long.** Not the game: played plainly on a runner, today's main takes 123 s strict and 124 s at a person's pace. Since
Stage 923 gave the four spun experiments a pace record, the strict play also takes pace's samples (Stage 399). Each entry against
the keyboard's play of the same experiment on the same runner, so that the runner's speed is left out (one run each; runs
51578457759, 51580094288):

| Entry | without the pace record | with it |
|---|---|---|
| `verify_golden.isopycnic` | 1.57 | 3.18 |
| `verify_golden.ethanol_rises` | 1.74 | 4.24 |

On GitHub's runners the samples hold the steps alone (their instructions are not counted there), and that check stays.

| Phase | What | Test |
|---|---|---|
| 1 | `native/CMakeLists.txt`: where the pace record has 5,000 steps or more and the experiment is not in parts, `verify_golden.ID` is the strict play with its samples and `verify_golden.ID.person` the person's play and its time: the split that Stage 299 gave the experiments in parts. Fifteen entries more | the entries themselves, both trees |

Nothing that was held is left out. `ethanol_rises` keeps the longer half, the strict play with its samples: by the figures above some
440 s where both took 585.
