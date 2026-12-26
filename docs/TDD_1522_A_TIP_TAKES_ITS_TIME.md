# Stage 1522: a tip takes its time (T-REN-ARRIVE, first piece)

Design agreed by Chem and Screen, 2026-12-25; the sound's part with Speed.

## 1. The fault

`tip` moves its solids, and what wets them, between two of the lab's steps. The screen hides it: it draws the heap leaving
and landing over 0.4 s of its own clock (Stage 720). So for 0.4 s the lab and the picture disagree, and what that easing
does not know of jumps.

## 2. The rules

1. **A tip runs in the lab's steps.** The share gone at time t is s(t/T), s(u) = 6u^5 - 15u^4 + 10u^3: one function in the
   lab, read by the picture too. (Not the plain smoothstep 3u^2 - 2u^3: a heap's height goes as the cube root of its
   volume, so its first and last frames would show.)
2. **T** is the longer of 0.4 s (the hand's motion, a design number, today the screen's `TIP_S`) and the heap's bulk volume
   (its solids over a packing of 0.5) over the vessel's `pour_ml_s` (data/glassware.json; a beaker's is 25 mL/s). No new
   number.
3. **Whole quanta.** Each step moves what should be gone by its end less what is gone; the last moves the rest. The masses
   are today's to the quantum. Grain counts may differ by their rounding.
4. **What wets the heap** is worked out once, at the start, by today's law (`wet_with`), and goes by the same s.
5. **Two forms of one command.** `tip` with `"begin": true` (the screen's) starts it and returns; the lab's steps do the
   rest. Without it (a script's) the command waits the tip out, as a pour's does, and every other tip waiting from that
   vessel with it.
6. **A second tip from the same vessel waits.** Its amounts and its refusals are worked out as it begins, from what is
   there then.
7. **Moving either vessel** (or sealing, bursting or binning it) ends the tip under way and drops those that wait. What
   has gone is gone; the rest stays.
8. **The clock.** Paused, a tip runs its own T and the clock stands again. In a bench being authored it waits. A tutorial's
   clock, standing for a gesture, runs while a tip goes, and no step passes until the tip has ended.
9. **The clock goes no faster than the lab's own while a tip goes**, as for a pour by hand: at 60x its 0.4 s would be one
   frame, and the heap would be gone between two pictures.
10. **A step is at most 1/60 s while a tip goes**, and the tip's end is a step's end: at 1x, 10x and 100x it is one tip.
11. **The solid's stream is its own body** (`<id>~grains`, beside the liquid's `<id>~stream`), begun with its tip whatever
    else is in the air. Before this stage it waited until the liquid's tail had landed. That wait is the first of three candidates for
    SM1's row in `sulfate` step 15 (docs/TDD_1425_STREAM_FRONT.md, on Stage 1425's branch): **not confirmed**.

**What a player sees change.** A big heap takes seconds: heating_curve's tray of ice goes at its lip's rate, not in 0.4 s.

Known limits: a wet solid is tipped as a dry one is; the fall itself, from lip to surface, stays the screen's.
Not in this stage: a pour by command, an emptying, a powder tipped by a held tilt.

## 3. The state

`Item::tips`, on the vessel tipped from: a list, the first under way or next to begin. Each holds what was asked (into
what, one solid or all, the mass with the hand's miss drawn as the command is given, whether by hand), and once under way
the tick it began, how long it takes, and of each species all that is to go and what has gone, in quanta.

It decides what the lab does next, so it is saved (key `tips`) and digested. A lab with none writes nothing: older saves
open as they were and no digest moves by it. A save made in mid-tip is refused by an older build, as with every new field.

## 4. Tests and their limits

The limits were set before any run. `native/tests/game/test_timed_tip.cpp`:

| Test | Limit |
|---|---|
| A heap leaves over its time, no quantum lost at any step (10 g, 50 g) | source and target sum to the whole: 0 quanta; no step moves more than 0.08 of it; its length within one step of T |
| A script's tip is waited out | 4 g of 10 g within 1 quantum; the clock at T exactly |
| At 1x, 10x and 100x it ends the same | sand 0 quanta; salt 0.01 g; 0.1 C |
| Saved, or copied, in mid-tip it goes on the same | every digest equal; no `tips` key before or after |
| The source taken away stops it | half gone at half time within 0.02; at most one step's share more by the move; nothing after; the waiting tip dropped |
| A second tip from the same jar waits | the two take 2T, within one step |
| Heard as one rattle | its energy within 3 dB of today's; after 0.75 s, under 1 % of it; no frame of its middle 13 dB under the loudest |
| A tutorial's clock runs for the tip it asked for | its step passes within 60 frames, all of it in |
| A quick player's record right after the tip | the whole tablet's mass within 0.01 g |
| Replayed from the journal | bit for bit |
| Tipped while its liquid pours | the solid's stream drawn within the tip's first three frames, at first at most 0.2 of its greatest height, both streams in one frame |

0.08: s is fastest half way, 1.875 times its mean, and the shortest tip is 24 steps, 1.875 / 24 = 0.078. (The build plan's
0.07 was the plain smoothstep's, 1.5 / 24, written before s was changed.)

**Today's rattle**, `TODAY_DB`: -8.64 dB, the sound test's own case on main at 3efd7b0f8e without `begin`, on a runner
(2026-12-26).

**A hand at a person's pace** (test_smooth_screen.cpp): fizz's first step, its powder tipped into the flask, every frame
walked as a lesson's walk is (SM1). **The clock's pill**: at 60x its figure goes to 1x over some 0.06 s as the tip begins
and back after, no frame more than half of the way.

### Tests whose watching changed

No limit moved. Each judges at least the frames and the same pixels it did, but for the last row.

| Test | Before | Now |
|---|---|---|
| Stage 720's heap | 40 frames after the tip; both piles' heights; the grains' body `jar~stream` | the same frames and heights; the grains' body by its new name |
| Stage 1147's residue | 40 frames, paused; no step may run | the same frames; the clock moves by the tip's 0.4 s, within one frame, and stands again. "No step ran" cannot hold any more: rule 8 |
| Stage 720's wet tray | the first 12 frames, half of the 0.4 s ease; the bed's level, its wetness and what is seen through | every frame of the tip's first half, however long (12 or more); the same three. The most a frame moves is held, as before, against what the first half moved: in 12 frames of a tip of seconds that was 2.5 of the picture's own steps of a quarter pixel, one of them 0.4 of it |
| Stage 764's heap there at once | 40 frames; samples about the beaker; 20 g by a script's command | the same frames and pixels; **40 g**. Now drawn by the 0.3 s ease alone, 20 g moved 6 samples in all where the test asks for 8 to have anything to judge |
| (new beside it) the same heap tipped as the screen tips it | | 120 frames, the same pixels, the same two limits |

**The tests run before the behaviour** (the same run): of 11, 3 pass and 8 fail. Its first run opened no bench at all (a
100 mL beaker, a size the lab has not: 50 mL now), and one test read a view already gone; both were the tests' own faults.
The others fail as they should: today all goes over at once.

Stage 720's test (test_smooth_screen.cpp) tips with `begin` and keeps its limits. Stage 1167's (test_wet_solid.cpp) must
pass unchanged.

## 5. What is expected to move

Read from the code and the data, not measured. A tutorial that tips spends at least 0.4 s more of the lab's time at each
tip, so its digests after it differ. By a search of `data/tutorials` for `panel:tip`, 32: activity_series, alum, ammine,
antacid, buffer, carbonate, copper_cycle, demo, density_column, fizz, freezing_ideal, freezing_point, gravimetric,
heating_curve, hydrate, hydrogen_volume, magnesium_oxide, metal_unknown, molar_volume, oxygen_chlorate, prepare, quota,
rates, seed, separate, size_by_settling, solution_heat, specific_heat, standard, standardise, sulfate, yield. Also the
demo's session.

- For each: its digests and readings, times, pace, its smooth walk; alum's points (the Mac's).
- **No reading is expected to move beyond its resolution.** Those to look at first: rates (timed from the tip),
  solution_heat, specific_heat, freezing_point (temperature curves).
- **Any other experiment that moves is a fault**: with no tip under way the state is silent.
- SM1 finds nothing at any tip of the walks.

**What the hand's walk found**, and only it (fizz's first step, three places at once): each step's share of the powder was
laid one step after it came (the share moves before the settling now); a tip was drawn as its last step had it, so a frame
shorter than a step stood still and then caught up (it is drawn at the frame's own time now, as what flows is: both heaps
and the grains); and the grains passed behind the flask as the hand set its jar back (they stay nearest the eye). Now none.

**Seen so far** (the branch's gate on 31effc3b7, before any record is made again):

- `solution_heat`'s record has 13 entries, not 14: no command is lost (35 gestures, strict and at a person's pace, both
  complete). A step met as it begins gets no entry of its own, and that is step 11 ("the left beaker above 28 C"). Checked, both
  runs side by side: a tip that took no time left the beaker at 20.4 C when step 11 began, and it waited for 79 steps; a
  tip that takes its time has the salt dissolving as it falls, and the beaker stands at 34.9 C there. The lesson's answers move
  within their resolution (0.35 kJ/mol): the white salt's heat -59.67 to -59.76, the blue's 10.00 to 10.01, the hydration's
  -69.67 to -69.77. Its record is made again with the others (below), once Stages 890 and 1476 have landed.
- More steps than the pace's caps allow: `specific_heat` 558 (293), `heating_curve` 2807 (2486), `metal_unknown` 108 (96).
  A tip runs in steps of 1/60 s at any speed, and a big heap takes seconds. For the Inbox to approve, or not.

## 6. The order of work

1. These tests, and the command's key `begin` in its declared format (read by nothing yet).
2. The state, its records and its declaration (read by nothing yet).
3. The tip in the lab's steps, the step's length, what ends a tip.
4. The view, the screen's `begin`, the tutorial's clock and steps; then the picture (Screen reviews) and the sound (Speed
   reviews).
5. The journal's amounts, filled in as the tip ends; GAME_SPEC §13; the records.
