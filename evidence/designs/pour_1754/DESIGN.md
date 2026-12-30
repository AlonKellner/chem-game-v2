# Stage 1754: the 1.5 s pour, on paper (Flow, 2026-12-30; nothing built)

The user (2026-12-28T19:00:59Z, 1.5 s pour; 2026-12-29T17:47:54Z, the last bits): a full pour of any vessel takes about 1.5 s of a hand's pour. This is the design the table below is read for; no code is changed until Judge answers.

## What main does now (52fac10adf, a pour held to its end, 25 s hold against `pour all`, water, probes)

| vessel | water left, g (hold vs `pour all`) | last change at screen s |
| --- | --- | --- |
| beaker | 0.008 | 3.25 |
| conical flask | 0.002 | 3.43 |
| round flask | 0.000 | 3.38 |
| bottle | 0.000 | 3.05 |
| crucible | 0.005 | 3.15 |
| foam cup | 0.22 | 4.88 |
| test tube | 0.23 | 5.3 |
| measuring cylinder | 0.52 | 9.5 |

So today a full pour reads 3.05 to 3.43 s on the usual vessels and 4.9 to 9.5 s on the three slow ones; the target is 1.5 s for all, i.e. about half on the usual ones, a third to a sixth on the slow ones.

Release windows main gives for "pour 10 g" (frames the let-go may fall in and still leave the goal met): beaker 10 %: 2 frames; 50 %: 4 / 3 (60 / 45 fps); 95 %: 47 / 35 frames; cylinder 99 % at 6.95 s, tube 4.98 s, foam cup 3.18 s.

## The design (one law; no special cases per vessel)

1. **One law: the hand turns past full tilt, at most 150 degrees**, so that the stream of any vessel at full tilt empties it in the time asked. The tilt a vessel reaches is a function of what is left (the pour law), not a table by vessel.
2. **No film in this stage.** What clings to the wall is a later stage's.
3. **The lip's rules** (a lip wet or dry holds a stream back when slow or stopped) stay for a slow or stopped pour; they hold nothing back from a pour held to its end.
4. **Layer removal**: a layer taken off the top (oil off water) keeps a window of at least 0.3 s of a let-go in grams and seconds, at 60 and 45 fps; the puzzles' oil step is the check (puzzle 1, the same probes as 1739).
5. **Solids** keep what a hand pours now: at 1.5 s no more left than today's 25 s hold, plus 0.1 g; a miss shows its cause.
6. **`pour all` as is**; a write of 56 to 148 g of slurry or wet salt not poured is found fault, with its numbers, not mended here.
7. **The slow vessels** (cylinder 9.5 s, tube 5.3 s, foam cup 4.9 s): for each, say which rule holds its tail (a narrow mouth: the lip; a cup: the wall) and what 1.5 s needs.
8. **"Pour 10 g" release windows**: main against new for small, half and nearly all, at 60 and 45 fps, as the table above, before any build.
9. **Budget**: runs with a biting budget (4 ms) so a faster pour does not skip lab steps; one CPU-rendered still of the most-turned vessel over its cup, for the user's look.
10. Gentle pouring stays for puzzles 6 and 7 (their hints): a slow hand still pours slow.

## Open before building
- The still of the most-turned vessel (made from a probe, not a build).
- Judge's answer to this table.
- Held-off after this: sink and tap, drips, filter paper (by nature part of this stage: the drips and the last bits, if they belong to the pour).
