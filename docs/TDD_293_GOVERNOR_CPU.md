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
is what Stage 187's rule meant. Where the CPU's part is under the target, `reach` is the target.

That alone (measured in §5) took the tubes close from some 74 ms to 41 and left three faults, each
found on the GPU and each answered by a general rule, not a case:

1. **A frame is longer than its measured CPU's part** by 1 to 3 ms (Godot's own work, which the host does not time).
   On the tubes' bench after the close (13 ms frames, the CPU's part 10) every frame was a miss; at the floor a miss
   can cut nothing, and only kept frames raised, so the budget stayed at the floor for the rest of the play.
   **Frames no cut answers count toward a raise** (kept frames, and misses at the floor or during a hold), and where
   any of them missed, the raise is a probe: judged by the frames after it, taken back (its wait doubled) where they
   grow by an eighth of what the raise would cost a frame that is all rays (half the cut's measure: a raise buys only
   a quicker settling). The probe reads what each frame takes past its own CPU's part, so the composing's spikes (18
   ms one frame in eleven on the tubes' bench) do not judge it. A cut judged futile resets the probes' wait: the rays
   cost little there.
2. **Kept and missed by turns.** The viewer's carry (11 ms frames about a CPU's 10) kept and missed alternately;
   counting the two apart, neither count reached its eight and the budget stayed wherever it was (150,000 points in
   the second version). One count for both (point 1) answers it.
3. **The judgement was a coin toss on the tubes.** The close's frames swing between 14 and 100 ms, and the GPU runs a
   frame or two behind: the frames just after a change are still the budget's before it. Stage 216 judged a cut on
   the four frames after it; good cuts were taken back by chance and held 120 frames at the ceiling, once on frames
   of the zoom straddling the close. **A judgement skips two frames and reads eight**, and **a hold ends** where the
   last four frames' mean grows half again over the frames that judged it (a new load).

## 4. Invariants and tests

O34 (GAME_SPEC §18), restated:

- (a) and (b) are held to `reach` (the CPU's part where longer), where they were skipped for a CPU's part over the
  target.
- (c) "a frame whose CPU's part is over the target lowers nothing" becomes "a frame its CPU's part explains lowers
  nothing" (the CPU's part over the target and the GPU's under it).
- (d), new: a steady load whose rays cost something and whose ceiling misses: its mean frame is within a quarter of
  the frame at the most budget that keeps the target, the floor's where none does. Stage 187's rule kept the tubes'
  frames at 74.5 ms where the floor gives 32.6; (d) is what says so.

`native/tests/game/test_governor.cpp` (the governor's cases: 8, all passing; every earlier case as it was but the
blind self-test's load, below):

- The stood tubes seen close (28 ms + 0.155 a thousand points, the CPU 10 ms), a load whose floor keeps the CPU's
  part (2 + 0.1, the CPU 10), a GPU a little over a CPU over the target (6 + 0.02, the CPU 10) and a CPU far over
  (4 + 0.03, the CPU 20): O34 holds. The tubes under half the ceiling within 240 frames; the second lowered to at least
  six tenths of what keeps 11 ms; the last at its ceiling. A hold made on a bench no budget shortens ends at the
  tubes' first frame (it would have waited some 110).
- After the tubes (the governor near the floor): the bench seen whole (13 ms whatever the budget, the CPU's 10), the
  same with a little in its rays, a bench of 10 ms with a CPU's 3, the zoomed bath: O34 holds; back at the ceiling in
  216 frames (under three seconds). A governor a stir left lowered, under frames kept and missed by turns (10.5 and
  11.5 ms about a CPU's 10): O34 holds.
- Self-tests: Stage 187's rule (`Rules::cpu_blocks`) under the tubes fires (d) ("a mean frame of 74.5 ms where 30000
  points give 32.6"); a governor without probes (`Rules::probes` false) after the tubes fires (b) ("a mean budget of
  37250 where 300000 keeps the target").
- Stage 187's self-test of a governor blind to the CPU (`cpu_holds` false) moved to a CPU's part of 15 ms: at 12 ms
  the GPU's 13 ms at the ceiling was the longer, and a cut there is now the governor's to make.
- The zoomed bath's way back to the ceiling once settled: 88 frames, as it was.

## 5. Measured on the GPU

M3 Pro, windowed, the governor on, nothing waited for (`tools/pass_times.py --governed`, `LAB_PLAY_SERIES=1`). The
old rule against the new on one build (a temporary switch, `LAB_GOVERNOR_187`, not kept: as Stage 216 measured),
turn about; the final version's runs after. Medians of each mark's frames, ms:

| The tubes (`data/plays/tubes.json`) | close | restart | whole | carried | set down |
|---|---|---|---|---|---|
| Stage 187's rule, six runs | 71.9 to 75.2 | 34.0 to 35.0 | 13.5 to 14.4 | 13.6 to 14.2 | 12.5 to 13.2 |
| First version (`reach` alone), three runs | 40.2 to 60.1 | 29.3 to 34.4 | 13.4 to 14.3 | 13.6 to 14.1 | 12.3 to 13.2 |
| **This stage, three runs** | **37.0, 37.4, 37.8** | 25.0 to 33.2 | 13.5 to 14.1 | 13.8 to 14.2 | 12.5 to 13.1 |

The close's mean frame 74.3 to 75.8 ms (three of the old rule's runs read) to 36.0 to 37.5; its budget 300,000 points
every frame to a median of 38,000 to 47,000. In one of the four runs of the version with `reach` and no probes, the
bench after the close stayed at the floor (the whole, carried and set down marks at 30,000 points to the play's end;
fault 1 of §3); this stage's climbs back over the set down (a median of 143,000 to 283,000
there), the whole and carried marks still low (30,000 to 140,000) for their 150 frames.

The other plays, this stage against the old rule (one run each; the old rule's two runs):

| Play | Marks within a run's noise | Moved |
|---|---|---|
| The bench (`cost.json`) | settled, carry, pour, rest, stir, fast | infrared's budget 264,000 mean (old 298,000), its frame the same (9.4) |
| The viewer (`viewer.json`) | settled, carry, reading, zoom, tenth, whole | rest: 14.9 ms mean (old 13.1, 13.4), its budget 122,000 to 234,000 (old 300,000): §6 |
| The tubing (`tubing.json`) | all | |

## 6. Open

- **A cut judged during a change of load** (Stage 216's judgement, now reached where the CPU's part is over the
  target). The viewer's rest: the view arrives with frames of 26 to 44 ms and falls to 13 on its own; the CPU's part is
  9 to 10 ms, so Stage 187's rule cut nothing there. This stage cuts at the first misses and the judgement credits the
  cut with the fall that was coming: the budget held at 122,000 to 234,000 through 13 ms frames no budget shortens,
  and the pixels settle in some 48 frames where they took 31 (about 0.2 s). Where the CPU's part is under the target
  the same was so before this stage. A fix wants a judgement that tells a cut's effect from a load's own trend (a cut
  tried and taken back by turns, say).
- **After the tubes close** the bench's whole and carried marks stay near the floor for some 150 frames before the
  probes bring the budget back: the probes wait for frames no cut answers, and climb a quarter at a time.
- The tubes close at the floor's budget is still 33 ms a frame (28 of it no budget shortens): the parts' pass and the
  re-keyed frames (T-REN-LEAN-4, Stage 221's open items).

## 7. Phases

| Phase | What | State |
|---|---|---|
| 293.1 | The tubes' frames measured: the CPU's parts by frame, the close at four fixed budgets | done (§1, §2) |
| 293.2 | `reach`; O34 restated, (d); the tubes' load and self-tests | built |
| 293.3 | Measured on the GPU against Stage 187's rule; three faults found and answered (probes, one count, the judgement's skip and length, a hold's end) | built (§3, §5) |
| 293.4 | The user's look | signed off by the user (2026-12-08) |

## 8. For the user's look

`cd /Users/alonkellner/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/stage-242 && make run`: the stood tubes
(Le Chatelier's) seen close: some 37 ms a frame where it was 73, the tubes settling over more frames; then the
bench seen whole again. Every other bench as it was, but the viewer's rest settling a little later (§6).
