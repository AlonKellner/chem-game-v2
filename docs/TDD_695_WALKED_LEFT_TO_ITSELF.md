# Stage 695: the smooth walk watches a bench with no tutorial, and names what it does not walk

**Stage:** 695 (2026-12-22; the inbox, question 172, on the user's behalf). GAME_SPEC §12.8 (`SM1`). No behaviour of the
lab and no picture moves. The walk gains nine experiments, and their first records are new `SM1` goldens.

## 1. Why

`chem_tool smooth` plays an experiment through `lab::Pupil`, which needs a tutorial. `tools/smooth_record.py` listed
only experiments with one, and said nothing of the rest. Ten experiments with a bench have no tutorial (complexes,
mercury, iodine, cold_finger, cold_flask, dew, round_flask, layers, sides, free_lab), so no `SM1` walk ever checked them.
A walk asked for one of them by name stopped (Pack's run 50910839852). Most of them do their work over time with no
hand: vapour that deposits, dew and frost, layers that blur.

## 2. What changes

- **A bench with no tutorial is watched left to itself** (`lab::Pupil::watching_tutorial`). It has one step, "Left to
  itself": a person's gesture speeds the clock to 60x, then the step waits out the experiment's `watch_s` of the lab's
  time, 600 s where its catalogue entry names none. That is ten seconds of the screen after the gesture. Its rows go
  under that step.
- **Every experiment with a bench is walked**, except the free lab: the demo's bench with no steps, supplies alone.
- **What is not walked is named with why** (`smooth_record.py not-walked`), at a full walk and in `smooth.yml`'s log:
  the free lab, and the two scenes of the optics alone (prism, tubes), which have no bench.
- The hand-made gestures such experiments may want (lifting cold_flask's flask to see its floor) wait for T-UI-4, when
  they get tutorials.

## 3. The first records

The inbox's condition: these nine records are new `SM1` goldens. Before they are written, every row their first walk
finds goes to the user through the inbox, because a row there is a jump on main today, not a baseline.

## 4. What the first walk found (run 50998516654, 10 runner-minutes)

Each of the nine played to its end: one gesture, 12.2 s of the screen's, nothing unresolved. Seven hold `SM1` with no
row: complexes, mercury, iodine, cold_finger, cold_flask, round_flask, layers. Two have a row, each a jump on main
today, sent to the user through the inbox (question 175) with pictures of before and after
(`~/Library/Caches/chem-game-v2/evidence/stage695/`). The user, 2026-12-22: "all as recommended": both recorded as
standing, sides owned by Sep and dew's heap by Pack, so the daily walk holds all nine from now on:

| Experiment | Row | When | How much | What it is |
|---|---|---|---|---|
| sides | step 1 (Left to itself), split | the lab's 0 s, as the clock first runs | eye 5.9, 20 tiles, 1 frame | the split beaker's clear half turns pale blue at once: the horizontal gradient's first step tints the whole side, with no front moving across it |
| dew | step 1 (Left to itself), frosted | the lab's 0.02 s and 239 s | eye 17.2 and 6.5, 1 tile, 2 frames | the ice and salt's heap: its peak drops at once, twice, instead of slumping |

## Checks

- `lab_tests`: `verify: a bench with no tutorial watched left to itself ... (Stage 695)`: cold_finger played strict to
  its end with one gesture, the clock at 60x, 120 s of the lab's waited in under ten of the screen's.
- `smooth_record_self_test`: one with no tutorial walked; what is not walked named; every experiment of the catalogue
  either walked or named.
- By hand: `chem_tool smooth cold_finger` walks it in 12.2 s of the screen's (one gesture), and holds `SM1`.

## Phases

| Phase | Status |
|---|---|
| The watched step and the walk's list | done |
| The nine walked on the runners, their rows listed for the user | done: two rows (§4), inbox question 175 |
| Walked again on the tip merged with main (run 51006816734, 8 runner-minutes) | done: all nine held to their records |
| Their records written | done: the user, 2026-12-22 (question 175), "all as recommended": the two rows standing, sides owned by Sep, dew's heap by Pack |
