# TDD 528: a hand's pour asks its vessel only what its answer reads

Stage 528 (GAME_SPEC §13.1, the pour by hand; R-GPU-5, the 8.33 ms frame; the user's goal of 2026-12-08, "120 fps if
possible"). The gestures timed after Stage 527: pouring by hand was the one everyday gesture well over the budget.

| Phase | What | Status |
|---|---|---|
| 528.1 | The waits and the gestures timed (§1), the cause (§2) | Done |
| 528.2 | A tilt's volumes found as they are asked (§3) | Done |
| 528.3 | A tilt's heaps found as they are asked, a section no further than its answer needs (§4) | Done |
| 528.4 | No digest for a held pour's new tilt (§5) | Done |
| 528.5 | A supply's picture its own, whatever is in hand (§6) | Done |
| 528.6 | The A/B (§7); the tests (§8) | Done |
| 528.7 | The user's sign-off | Not started |

## 1. What was timed

On Stage 527's build (M3 Pro, the governor on). The five heaviest waits of Stage 527's survey, a minute of a person's
play each: boiling_point 8.05 ms a frame on average, fizz 7.88, molar_volume 6.70, heating_curve 5.96, bell_jar 5.95.
Every wait of the census averages within 8.33 ms.

Then the gestures, thirteen plays of `data/plays/`. Two were well over: a pour by hand on the demo's bench (cost.json:
14.3 ms as it runs, 14.9 as it dies away, 8.7 to 9.4 of them the game's own part on the CPU), and two nested vessels seen
close (nested.json, "close": 31 ms, the GPU's; §9).

## 2. The cause

A stack sampled as the acid is poured: 318 of the 366 samples in the game's frame were in `contents::plain_pour`. At each
frame the hand searches for the tilt that lets run what it means (`Lab::pour_tilt`, Stage 207: four or five tilts). Each
tilt is a turn of the vessel not asked before, and was answered from a table built for it: the volume under 129 levels,
each an integral over the glass. The answer reads about nine of them. With a solid in the vessel, each tilt built a table
of 33 trial heaps too, each some fifty sections of the turned vessel.

## 3. The volumes as they are asked

`plain_pour` finds a level's volume when the search of the table first asks for it, and keeps it: a step, which asks one
tilt again and again, still comes to have what it reads. At most nine are found for a fill at a new tilt; a held pour's
frame finds 37 on average, where its tables held some 530. Each volume reads the glass's profile once for both sides of
the section, not twice.

## 4. The heaps as they are asked

With a solid (`contents.cpp`, `settled_made`, `cut_until`):

- A trial heap of the table is found when the search first asks for it: a little sediment reads the lowest few.
- A section's walk keeps to the points that can be inside the glass (between its floor and brim, within its greatest
  radius), not all 385.
- Most of a heap's questions are whether a pile falls short of its peak on a section. A pile no wider than the section
  falls short wherever one as wide as it does, so the width alone often answers, before the section's ends are closed in on
  or its area is found.

A new tilt with a little sediment: 3.3 ms to 0.5.

**Not kept: the search for a heap's section by the secant.** Closed in on in a few sections, then checked at the halvings'
own last two heights, it was twice as fast again, and came to the halvings' height in all but a few dozen of some ten
thousand searches. In those the section's width jumps with the height and the pile stops falling short at more than one
place. Neither answer is the truer one, but the lab's numbers would have moved, and this stage moves none.

## 5. No digest for a held pour's new tilt

A command that changes the lab takes its step back to 1/60 s (Stage 117). Whether it changed it is told by the lab's digest
before and after, wherever the step is longer than that. A hand pouring gives a command every frame. A new tilt always
changes the lab (the digest holds each vessel's tilt), so it is told by the tilt alone; the same tilt given again is told
by the digest, as before.

## 6. A supply's picture its own

Found in this stage's pictures: the cabinet's beaker drawn as a flask. A supply's picture is composed in the cabinet's
first box, from the scene as it stands (Stage 61), and what is in hand is in that scene. A flask just picked up from the
first box was still over it, so the next supply's picture had the flask in it, and the host kept it under that supply's key.
A supply's picture is now composed with nothing in hand. Only a supply with no picture built ahead is captured in play, so
the game's own benches did not show it. This stage changes the renderer's key (`contents.cpp` is in it), so every picture
kept on a machine is made again, the wrong ones too.

## 7. The A/B

To be timed on main as merged (Stages 521 and 526 since this branch began).

## 8. Tests

- `test_contents.cpp`: a tilt's answer is the whole table's, bit for bit, in whatever order the fills come, at most 14 levels
  found for one; a turned vessel's section walked where it can be inside is the whole line walked, bit for bit, in every
  piece of glass (12,870 sections); more and less sediment at one tilt in any order lie as on a thread that kept nothing.
- `test_ui.cpp`: a held pour finds at most 100 levels' volumes a frame on average (Stage 207's case, its tables as before).
- `test_pour.cpp`: a pour by the hand's command and by one that still asks the digest, with long steps between: the same
  guide and the same digest after each.
- `test_flat.cpp`: a beaker's picture with a flask in hand over the first box is the beaker's alone (it fails without §6).
- Outside the suite: 126,360 numbers of seven vessels' pours and sediments, at 25 to 60 tilts and up to 8 fills, the same
  bits before and after.

## 9. Open

- **Decanting off a solid** is still over the budget (§7).
- **The lab's view is made on the screen's thread** once more at each frame of a hand's pour, since its command changed the
  lab: some 1.4 ms.
- **Nested vessels seen close**: 31 ms a frame, the GPU's (§1).
