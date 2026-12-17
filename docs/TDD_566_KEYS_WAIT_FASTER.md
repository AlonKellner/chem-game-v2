# TDD 566: the keyboard plays speed up their long waits (Stage 566)

Main's verification at 4d06e0805 (Stage 514) failed under the sanitizers: `verify_keys.solubility` and
`verify_keys.ammine` passed their 900 s. No memory error was found.

| Phase | What | Status |
|---|---|---|
| 566.1 | The cause | done (§1) |
| 566.2 | A long wait's clock sped up by keys | done (§2) |
| 566.3 | Every experiment's keyboard play on the runners | done: all 87 pass (2026-12-17) |

## 1. The cause

**`solubility`** plays 4,476 s of the lab's time where it played 672. Its tutorial set the old burner's valve to 0.005 to
0.01. The slider's keys move it by 0.05, so the keyboard play gave it 0.05, up to ten times the heat, and each lot of salt
dissolved in some two minutes. Stage 514's micro-burner is set to 0.3 to 0.9, which the keys reach closely: each lot takes
some 20 minutes, as in a person's run (`data/times.json`: 4,280 s). So the play is right now, and was not before. But it
waited at 1x, sixty steps to the lab's second: 268,577 steps.

**`ammine`** is 3 % dearer since Stage 514 (779 and 802 thousand million instructions) and took 668 s of the 900 before it:
it was near the limit, on a slower runner past it. It waits at 10x already, half an hour while its crystals dry.

## 2. The change

In the keyboard play alone (`play_by_keys`), a wait past a minute of the lab's sets the clock to 10x by keys, one past five
minutes to 60x, and once the step passes the clock is set back. Never slower than the tutorial's own speed, and no faster
than the level allows.

| Play, in release | Before | After |
|---|---|---|
| `solubility` | 1,516 thousand million instructions, 146 s | 221, 24 s |
| `ammine` | 802, 79 s | 643, 84 s on a busier machine |

Under the sanitizers on GitHub's runners, where they passed 900 s: `solubility` 99 s, `ammine` 324 s.
