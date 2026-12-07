# TDD 293: the governor where the CPU's part is over the target

GAME_SPEC §12.2 (the budget is held to what a frame costs), §18 O34. The roadmap's T-GPU-4 (the governor), after
T-REN-LEAN-4's first part (Stage 287, which found it). One change to `lab::Governor`'s rule; the hosts, the pass and
every digest as they were. A behaviour change on the GPU only: what a player's frames come to where the CPU's part of
a frame is itself over the target.

## 1. What was wrong

Stage 187's governor lowers the rays' budget while frames miss the target (a refresh at 120 Hz, 8.33 ms, a tenth
over), and it lowers nothing for a frame "whose CPU's part is over the target": fewer rays shorten nothing there. The
rule assumed such a frame is the CPU's. It need not be: Stage 287 found the stood tubes seen close at 60 to 100 ms a
frame with the governor on, the budget at its ceiling (300,000 points) every frame, because the scene's composing on
that bench takes 9 to 10 ms of the CPU at every mark. The frame was the GPU's; the rule read it as the CPU's.

The play's frames, governed, Stage 287's build (`LAB_PLAY_SERIES=1`, the close mark's 360 frames): every frame's CPU
parts 0/10/0/0 ms (the game's frame, the scene composed, the pass sent, the list painted; 17 to 19 ms one frame in
eleven), the frames alternating some 95 and 60 ms, the budget 300 thousand points throughout.

## 2. What a lower budget buys there

The tubes' play with the budget fixed (`LAB_RAY_POINTS`, the governor off, nothing waited for: `tools/pass_times.py
--plain --rays N`), the close mark's 360 frames:

| Budget (points) | Median frame | Mean frame |
|---|---|---|
| 30,000 (the floor) | 23.7 | 32.7 |
| 75,000 | 42.2 | 40.3 |
| 150,000 | 54.2 | 53.5 |
| 300,000 (the ceiling, governed: never lowered) | 72.4 | 74.6 |

The mean is near a line, 28 ms + 0.155 ms a thousand points (32.4, 39.6, 51.3, 74.5 at the four). The other marks
(settled, whole, carried, set down) are 11 to 14 ms at every budget: the CPU's.

## 3. The design

A frame comes down to its CPU's part at best. So the governor's target for a frame is the longer of the target and
that frame's CPU's part (`reach`): a miss is a frame over `reach` (a tenth over), a cut aims at it
(`reach / frame`, within a half and nine tenths, as before), and a cut is judged by the frames after it against the
`reach` it was made for. A frame its CPU's part explains (the GPU's under it) is not a miss and lowers nothing, which
is what Stage 187's rule meant. Where the CPU's part is under the target nothing changes: `reach` is the target.

One rule for both cases, no case kept for the CPU: a frame the CPU explains is kept (`frame <= reach * 1.1`), so it
counts toward a raise as any kept frame does, where Stage 187 counted it neither way.

## 4. Invariants and tests

O34 (GAME_SPEC §18), restated:

- (a) and (b) are held to `reach` (the CPU's part where longer), where they were skipped for a CPU's part over the
  target.
- (c) "a frame whose CPU's part is over the target lowers nothing" becomes "a frame its CPU's part explains lowers
  nothing" (the CPU's part over the target and the GPU's under it).
- (d), new: a steady load whose rays cost something and whose ceiling misses: its mean frame is within a quarter of
  the frame at the most budget that keeps the target, the floor's where none does. Stage 187's rule kept the tubes'
  frames at 74.5 ms where the floor gives 32.6; (d) is what says so.

`native/tests/game/test_governor.cpp`:

- The stood tubes seen close (28 ms + 0.155 a thousand points, the CPU 10 ms), a load whose floor keeps the CPU's
  part (2 + 0.1, the CPU 10), a GPU a little over a CPU over the target (6 + 0.02, the CPU 10) and a CPU far over
  (4 + 0.03, the CPU 20): O34 holds. The tubes under half the ceiling within 240 frames; the second lowered to at least
  six tenths of what keeps 11 ms; the last at its ceiling.
- Self-test: Stage 187's rule (`Rules::cpu_blocks`) under the tubes: O34 fires on (d) ("a mean frame of 74.5 ms where
  30000 points give 32.6").
- Stage 187's self-test of a governor blind to the CPU (`cpu_holds` false) moved to a CPU's part of 15 ms: at 12 ms
  the GPU's 13 ms at the ceiling was the longer, and a cut there is now the governor's to make.
