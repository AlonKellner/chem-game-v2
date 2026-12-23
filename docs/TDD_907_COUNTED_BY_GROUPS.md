# Stage 907: a counted turn by the GPU's groups in their order

GAME_SPEC §12.3 ("A frame's work under one budget"). Roadmap T-REN. The host's model of the pass changes (the reference,
`OpticsFrames`); the GPU's pass and the lab do not. Stacked on Stage 779, whose tests it holds again.

## 1. Why

Stage 779 (inbox q507 A) took the T-REN tests' glass from the bench the game shows: the flask at 2x. Three checks then
failed and were made known wrong (inbox q509, and kept.3 by q507's rule): work.4 (a third of a change waited though the
budget had room), work.6 (the last coloured in the eighth frame) and kept.3. The first two's cause was the host's count, not the GPU: on the GPU a pixel whose turn
is counted (a colouring's, Stage 495; a moved record's, 537; a carried one over another, 583) takes its place from an
atomic counter, in about its groups' order. The host (Stage 534) modelled that as "the k-th of its row times every row",
every row stepped side by side. A change that fills few rows (a vessel seen close) was counted as if every row held as
much of it, three times too many, and waited where the GPU colours it at once.

## 2. The decision (inbox q556 A, on the user's behalf)

The host counts as the GPU does: "an exact model beats a second guess, and the three known-wrong checks come back on with
their limits as written". B (lockstep among the rows a changed body covers) and C (leave them known wrong) were not taken.

## 3. The mechanism (`optics_pixel_host.inc`)

| Part | What |
|---|---|
| The pass | as before, but a pixel whose turn is counted is put by (`Counted`: its column, kind, how long it waited, its history's points, what its look took) once its kind's count has it, its step not yet taken |
| The count | the put-by pixels of each kind sorted by the GPU's order: its groups (`COUNT_GROUP_X` by `COUNT_GROUP_Y`, 2 by 32 screen pixels, `optics_compute.hpp`'s `GROUP_X`, `GROUP_Y`) a row of groups after another, a group's threads in theirs; a pixel's place in that order is how many came before it |
| Their turns | a second pass over the put-by pixels alone (`in_pieces` by rows): the stride by that place, as before by the row's count; a pixel not on its turn waits as before; one on it is stepped by the same code (`finish`, the pass's step past its turn, now a lambda both passes call) |

The GPU's order is not fixed (its job lists are filled by atomics, its groups run side by side); this is its order as
dispatched, which no row-by-row model was.

## 4. Tests

| Test | Result |
|---|---|
| work.4 "changed pixels coloured again in turns ..." (Stage 495) | `turned.waiting() * 20 < all` held again |
| work.6 "a change after a quiet time is coloured within the budget from its first frame ..." (Stage 534) | `turned.changed() == 0` held again |
| kept.3 | still known wrong, unchanged by the count: 11,614 beams traced again of 14,677 (the check half). Its share is the carried flask's flight across more of the screen at 2x, beams and not turns; left for a stage of its own |
| work, kept, pictures, frames (all, the runners) | all but kept.3 pass (run 51264200977) |

## 5. Cost

The host's model alone changes (the GPU's pass does not), so its cost is the reference's: work.4's frames timed on the
runners (Linux, the reference), best of five runs of 16 changed frames, and a frame at rest, on Stage 779 and on 907
(scratch builds, the same runner type):

| | Stage 779 | Stage 907 |
|---|---|---|
| a changed frame (best of 5 x 16) | 5.64 ms | 5.46 ms |
| a frame at rest | 4.92 ms | 5.11 ms |

Within the runners' noise both ways: the sort of a row's counted pixels is a few thousand keys a frame. The game's
frame on the GPU is untouched.

## 6. Known wrong

`data/simplifications.json` `picture_waits_turn`: its Stage 779 clause taken out. kept.3 stays as Stage 779 left it.
