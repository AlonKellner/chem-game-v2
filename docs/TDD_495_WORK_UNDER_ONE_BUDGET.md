# Stage 495: a frame's work under one budget (T-REN-ZOOM-3)

The track's third stage (`docs/roadmap/ROADMAP.md`, T-REN-ZOOM; the plan the user approved 2026-12-14, its second
decision: *behind its budget, a changing vessel's pixels update a few frames late instead of the frame running
long*). Stage 465 left the tubes in their bath at 20 ms a frame at 6x with the five limits, and said why: what is
left is the changing picture's own, and the rays' budget, the governor's one lever, reaches the corrections alone.
Stage 484 lifts the limits where a frame has room; it takes nothing off a frame that has none.

## 1. Where a frame's time goes at the five limits

`make pass-times PLAY=...` (each pass ended and waited for, the governor off, two turns; ms on the M3 Pro), on Stage
484's branch:

| Mark | Screen | Corners | Lean | Full | Corrections | Meter | Sum | Listed for the full pass | Correction jobs |
|---|---|---|---|---|---|---|---|---|---|
| Tubes in a bath, held at the fit | 1.2 | 0.5 | 1.0 | 0.3 | 0.8 | 0.5 | 4.7 | 5 | 103 |
| held at 1.6x | 1.3 | 0.5 | 1.5 | 0.3 | 1.1 | 0.4 | 5.3 | 15 | 5,390 |
| held at 2.4x | 1.1 | 0.4 | 5.0 | 0.3 | 1.0 | 0.4 | 8.1 | 236 | 49,278 |
| held at 3.8x | 1.7 | 0.5 | 10.2 | 0.3 | 3.0 | 0.5 | 15.3 | 600 | 93,135 |
| held at 6x | 2.2 | 0.6 | 14.4 | 3.0 | 11.3 | 0.6 | 24.4 | 11,419 | 100,964 |
| arriving at 6x | 2.2 | 0.6 | 15.6 | 3.0 | 12.9 | 0.6 | 25.3 | 10,282 | 116,618 |
| Nested vessels, seen close | 1.2 | 1.0 | 2.6 | 6.5 | 0.6 | 0.6 | 12.5 | 22,443 | 4,433 |
| carried | 0.6 | 0.6 | 1.4 | 4.7 | 0.2 | 0.5 | 8.0 | 22,568 | 2,209 |
| The cost play, stirred | 0.8 | 0.6 | 1.1 | 1.5 | 3.0 | 0.5 | 7.6 | 881 | 23,767 |
| poured by hand | 0.7 | 1.8 | 1.0 | 3.7 | 0.2 | 0.5 | 8.3 | 4,213 | 0 |

On the CPU at the same limits (`chem_tool study pass --limits --level 0`, every 16th pixel across and down), the
tubes held at 6x: 924 sampled pixels a frame coloured again from their kept beams (some 237,000 on the screen), 117
rays, no corrections.

What it says:

- **The lean pass is the frame at a close view of a changing vessel**: 14.4 of 24.4 ms at 6x, 10.2 of 15.3 at 3.8x. It
  is the bath's pixels coloured again at each step of the lab (its steam, its temperature: every row of its sets is
  in its tag), some 60 ns a pixel. Nothing budgets it.
- **The corrections are next** (11.3 ms at 6x: the rims', their histories started again as the bath's tag moves), and
  they are the rays' budget's: governed, the frame is 20 ms where 24.
- **The beams traced again** are 3 ms there (the pixels with no record in the pool, in turns since Stage 382) and
  the frame of nested vessels seen close and carried (6.5 and 4.7 ms: 22,000 pixels listed a frame).
- **The pour's 19 ms of a player's frame is not the pass** (8.3 ms of passes): its frame is the CPU's. Not this
  track's.

## 2. A first measure: changed pixels coloured again one frame in n

`LAB_LEAN_STRIDE=n` (a study's switch in the host's lean main, gone with phase 3): a pixel whose content changed
while its kept record is its own waits for its turn, one frame in n.

**The turn each pixel's own (Stage 464's `turn_of`): nothing gained.** The passes' sum, ms (the turns no other
session's GPU work disturbed):

| Mark | Every frame | n = 2 | n = 4 | n = 8 |
|---|---|---|---|---|
| Tubes held at 3.8x, the passes' sum | 15.3 to 15.9 | 15.9 | 17.5 | 13.7 |
| its lean pass | 10.3 | 9.9 | 9.0 | 6.8 |
| held at 6x, the passes' sum | 24.4 | 31 | 27.4 | 20.4 |

Half the pixels waiting took nothing off the pass. A pass runs in groups of 2 by 32 pixels, and a group runs as
long as its slowest pixel: with the turns scattered pixel by pixel every group still holds one that is coloured.
Stage 33 met the same with the corrections' batches and gave them to tiles (`BATCH_TILE`, the per-pixel source: "a
budget that halves the batches halves nothing").

**What a waiting pixel costs: nearly nothing** (`build/study/zoom_paused.json`: the zoom play to its hold at 6x, then
the lab paused; `LAB_LEAN_STRIDE=1000000`, no changed pixel ever coloured again; three turns, each pass's ms):

| Mark | Lean, the tree | Lean, none coloured again | Corrections, the tree | none coloured again |
|---|---|---|---|---|
| held at the fit | 0.95 | 0.94 | 0.8 | 0.2 |
| held at 3.8x | 10.2 | 1.2 | 3.0 | 0.2 |
| arriving at 6x | 15.6 | 0.9 | 13.1 | 0.2 |
| settling at 6x | 15.4 | 1.0 | 15.2 | 0.2 |
| the lab paused at 6x | 2.5 | 1.3 | 1.4 | 0.2 |

So the pass's 14 ms at 6x is the colouring itself (the step from the kept beams, 60 ns a pixel), not the finding of
a pixel's path nor its key: a pixel that waits costs a hundredth of one that is coloured, where its whole group
waits. And the corrections follow the colouring (a pixel coloured again asks again): fewer coloured a frame, fewer
asked.

(In that run the tree's hold at 6x read 54 ms in all three turns, every pass 2.2 times its 24.4 of §1, the screen's
too; its arrival and settling were §1's. Not explained; the turn-about of §3's runs holds the comparison.)

**The turn each tile's** (`LAB_LEAN_TILE=1`: a tile the pass's group of 2 by 32 pixels; three turns, turn about;
the passes' sum and a player's governed frame, ms):

| Mark | Every frame | The same again (the turn's own spread) | A tile one frame in 2 | A pixel one frame in 4 |
|---|---|---|---|---|
| Tubes held at 2.4x, the passes | 8.7 | 8.5 | 6.8 | 8.4 |
| held at 3.8x, the passes | 15.8 | 15.8 | 11.7 | 17.6 |
| arriving at 6x, the passes | 26.0 | 25.6 | 24.3 | 28.2 |
| held at 3.8x, governed | 15.1 | 15.0 | 13.2 | 17.1 |
| settling at 6x, governed | 18.1 | 18.4 | 14.9 | 20.7 |
| held at 6x, governed | 19.2 | 19.4 | 15.9 | 21.6 |

A tile's turn takes a quarter off the passes at 3.8x and a sixth off a player's frame at 6x, at a stride of two; a
pixel's turn at a stride of four costs more than no turns at all (its misses listed for the full pass in every
group).

**At 6x the colouring is not most of the pass.** The passes at 6x barely moved with half the tiles waiting (26.0 to
24.3), though the pass with none coloured is 1.0 ms. The rest is the pixels *waiting for their corrections*: seen
close, the rays' budget holds a batch for a few of them a frame (step_pixel gives the batches to tiles in turn,
Stage 33), and every one of the others was stepped all the same, to find that this frame was not its tile's turn:
the estimate read from the kept beam again, the history as it was, nothing stored that was not there. A step that
does nothing, at the price of one that colours.

**Two things about the timing itself**, for whoever measures next:

- The marks at 6x read 2.2 times their usual in some runs of every version (the tree 56.0, 60.9, 24.7 over its three
  turns; the same tree under another name 25.0, 25.3, 56.7), every pass alike, the screen's too. Not a version's:
  the runs are judged by the turns that agree. Not explained (the lab's time is the frame's: a run whose frames are
  longer has its bath further on at the same mark; or the device's own state).
- A pass's median by itself misleads at the heavy marks: the lean pass's and the corrections' frames alternate
  (TDD 449), so the columns of §1 do not add to its sum. The sum and the frame's mean are the measures.


## 3. The rule

Three things, all in the beams' passes of the GPU and mirrored by the CPU's frames (`OpticsFrames::idle`, `turns`)
so that they are held natively:

**1. An idle step is not taken (exact).** A pixel whose content is as it was, which asks under a whole batch at the
budget's scale, on a frame that is not its tile's turn (`step_idle`, the per-pixel source: step_pixel's own rule read
before the step) is left as it is; what it asks is still summed into the frame's asks. Its step would have stored
what was there: the same frames, value for value (O41). One condition makes that so: what a pixel asks is worked out
before its batch is taken, so after a batch it is stepped once more for what it asks now (on the GPU its stamp is a
half more where the step spent points; on the CPU the points spent are in its state). Skipped whatever came since,
a pixel goes on asking what it no longer needs, and the budget is shared with pixels that need nothing: O41's
self-test.

**2. A changed pixel is coloured again on its tile's turn (late by seven frames at most).** One whose content
changed while its kept record is its own for the shape it looks through (`colour_waits`: its rays as they were; not
a history starting again, a pixel newly covered, a new exposure, a sensor's display, nor one whose shape moved:
those are stepped at once) is counted, and coloured on the turn of its tile (`colour_turn`, BATCH_TILE: 2 by 32
pixels). The stride is the budget's (`colour_stride`): the changed pixels kept in count from frame to frame, two
points each (60 ns against a point's 38), against three quarters of the rays' budget; a power of two, eight at most.
A turn at the longest stride is a turn at every shorter one, so whatever the stride does from frame to frame no
pixel waits eight frames (O42). The count is kept as the most of a frame's and seven eighths of what was kept (the
exposure's pass, which runs once at a frame's end): a lab that steps one frame in a few leaves frames with none
changed between, and a stride by the last frame's count alone would colour every pixel at each step. The first
frame of a change colours all of them, as before; the stride follows from the next.

**3. One budget.** The corrections' budget is the rays' less the beams traced (Stage 33) and less what the
colouring takes at its stride (`colour_points`): the corrections keep a quarter at the least. The governor's one
number, the rays' budget, now reaches the colouring too: a frame that runs long lengthens the stride.

And two things that follow:

- **The passes' groups lie on the screen's tiles.** A rectangle's groups started at its corner, so a tile's turn
  (a batch's since Stage 33, a colouring's now) fell across four groups. The beams' passes are dispatched from the
  tile the corner is in, and their main passes by what is outside the rectangle: a group is a tile, has a turn or
  has none, and one with none costs a hundredth of one with.
- **A waiting pixel carries its record.** A kept record stands through a change of what lies in its vessel only as
  the change is met: it is held by the scene's tag before this one and the rows this change touched (Stage 33,
  248). A pixel that waited through two changes lost its record and was traced again: the first build of the turns
  followed 40 % more rays in the zoom play at 6x and found seven times the walls, the pixels late by far more than
  seven frames (found on the CPU's frames before any look; O12 fails on it). So `colour_waits` does what the step
  would: where the rows the pixel's rays pass are untouched its record takes the new tag, and it waits; where they
  are touched (its rays moved), where a change was missed, or where a beam's rays part (held, such a beam is taken
  as traced and its history starts again: its step's to do), nothing is written and the pixel is stepped now. With
  it the tubes seen close trace fewer beams than with no turns (53,890 against 62,310 over 729 frames).
- **Moved rays after a colouring's turn.** A pixel whose own record no longer holds is found so only in its step,
  after its colouring's turn; its turn to be traced again (Stage 464's `moved_turn`) is then counted among the
  colouring's turns it has had, so the two strides neither multiply nor fall out of step.

A waiting pixel that looks through bubbles is shown again at the frame's phase from its state as it stands, at the
main's one place where a pixel is shown (a second place was a second copy of all it calls: the lean pass 16 %
larger written out).

**What it gives up.** A changing vessel's pixels show its content up to seven frames behind where the budget cannot
hold them (the plan's second decision), tile by tile: a liquid whose colour changes fast while the view is close
may show its tiles a frame or a few apart. `LAB_COLOUR_TURNS=0` and `LAB_IDLE_SKIP=0` turn each off (a timing's).
The CPU's frames take neither unless asked: no digest or golden moves.

### On the GPU

`make pass-times PLAY=data/plays/zoom.json GOVERNED=1 TURNS=3 WITH="LAB_IDLE_SKIP=0,LAB_COLOUR_TURNS=0"` (a player's
frame, the governor on; its mean over a mark, ms; the M3 Pro, no other window; three turns, turn about, the middle
one given and the three where they part):

| Mark (tubes in their bath) | The stage | Neither rule (as before) |
|---|---|---|
| held at the fit | 7.9 | 7.9 |
| held at 1.6x | 9.6 | 9.5 |
| held at 2.4x | 11.7 | 11.8 |
| arriving at 3.8x | 15.9 (15.9, 19.4, 15.9) | 20.4 (20.9, 20.4, 16.1) |
| settling at 3.8x | 10.6 | 15.6 |
| held at 3.8x | 10.3 | 16.3 |
| arriving at 6x | 12.3 (12.1, 14.7, 12.3) | 20.0 |
| settling at 6x | 11.4 (11.4, 14.0, 11.4) | 21.2 (21.3, 21.2, 18.3) |
| held at 6x | 12.3 (12.3, 13.9, 12.3) | 20.2 |
| every history starting again | 22.4 | 24.4 |

Each rule alone, timed before a waiting pixel carried its record (the same play, the same three turns; the stage then
read 11.0 held at 3.8x and 12.6 held at 6x: against 10.3 and 12.3 above, another day's run, the carry is at most a
few tenths on the device at the governor's budget; what it saves is the CPU's count below, beams not traced again):

| Mark | The stage | Idle steps taken | No turns | Neither |
|---|---|---|---|---|
| settling at 3.8x | 12.8 | 12.9 | 14.5 | 15.1 |
| held at 3.8x | 11.0 | 11.9 | 14.7 | 15.3 |
| arriving at 6x | 12.5 | 12.9 | 19.2 | 19.1 |
| settling at 6x | 11.4 | 11.3 | 17.9 | 18.8 |
| held at 6x | 12.6 | 12.9 | 18.8 | 19.9 |

The colouring's turns are the gain (two fifths off the frame at 6x, a third at 3.8x); the idle steps add a few tenths
where the governor has already cut the budget, and more where it has not (below). Up to 2.4x the frame is not the
pass's rays (the same with and without).

Pass by pass, the governor off and the rays' budget at its ceiling (each pass ended and waited for, the frames held
to 15 a second so that every version's lab is as far on at a mark: with that, the turns agree and no run reads 2.2
times the others; a held rate runs the device slower, so these sums are not §1's):

| Mark | The stage: the sum (lean, full, corrections) | Neither |
|---|---|---|
| arriving at 3.8x | 18.8 (10.6, 0.5, 5.4) | 23.3 (10.4, 0.5, 14.3) |
| held at 3.8x | 18.4 to 20.3 (10.5, 0.5, 4.0) | 17.3 to 20.3 (10.7, 0.5, 3.2) |
| arriving at 6x | 21.0 to 23.3 (8.8, 3.1, 4.4) | 26.5 (16.0, 3.0, 13.2) |
| settling at 6x | 20.7 (8.7, 3.1, 3.9) | 25.1 (15.7, 3.0, 11.3) |
| held at 6x | 22.4 (8.7, 3.1, 3.6) | 25.2 (14.7, 3.1, 11.5) |

At the ceiling the budget has room for 112,500 pixels coloured a frame: at 3.8x they fit and the stride is one (the
lean pass as it was); at 6x the 237,000 take a stride of four, and the corrections they no longer start fall from
11 ms to 4.

The other plays, governed, the stage against neither rule (three turns; nested vessels five):

| Mark | The stage | Neither |
|---|---|---|
| The cost play settled | 5.0 | 5.0 |
| carried | 7.2 | 7.2 |
| poured by hand | 18.1 | 18.1 |
| stirred | 6.4 (6.4 to 6.9) | 7.1 (6.4 to 7.1) |
| the infrared view | 7.9 | 7.9 |
| every history starting again | 8.7 | 8.7 |
| Nested vessels seen close (before the carry) | 11.0 (10.5 to 11.7) | 10.6 (8.8 to 12.2) |
| carried (before the carry) | 6.2 | 6.4 |
| The tubes play, seen close | 14.7 (12.6 to 14.8) | 19.3 (19.2 to 20.9) |
| its zoom | 9.1 | 9.9 |
| every history starting again | 14.4 | 15.4 |

Nothing lost where the view is not close; no error of the engine's in any run.

**The screenshots' `O4`** (`make screenshots`: the GPU's settled picture against the truth, fifteen shots; the game
paused at each, so no pixel waits a turn in what is compared) is the base's. The stage and Stage 484 as landed, turn
about on a quiet machine, three runs each, main merged into both: pixels visibly off in all 36, 32, 31 against 36, 26,
30; the pour panel 12, 12, 9 against 12, 9, 12 (16 recorded); the boiling flask 7, 7, 8 against 7, 5, 5 (2 recorded).
The boiling flask has passed its record on main since before Stage 465 (TDD 465 §7, §10: not by the limits; open
there), so the check fails on both trees and by the same shot. (Five earlier runs of the stage before main was
merged, each rule off in turn, read the pour panel at 13 to 20 with the rules off as with them on: a batch's
spread, not a rule's; the base's two runs beside them were taken under a build and are not compared.)

### On the CPU's frames

`chem_tool study pass --limits --level 0 --play data/plays/zoom.json --step 16 --every 1 --rays 30000` (every frame
of the zoom play, every 16th pixel across and down, the five limits, the governor's lowest budget), with `--idle
--turns` against without (`--against`), a mark's frames summed:

| Mark | Lean steps, without | with | Rays, without | with | Pixel-waits | The longest wait | Visibly apart at the mark's end (of 8,040) |
|---|---|---|---|---|---|---|---|
| held at the fit | 1,268 | 1,211 | 39 | 473 | 79 | 1 | 0 |
| held at 1.6x | 3,559 | 2,584 | 3,546 | 3,422 | 2,557 | 3 | 0 |
| held at 2.4x | 10,173 | 3,161 | 5,862 | 3,807 | 11,581 | 7 | 2 |
| held at 3.8x | 16,699 | 4,578 | 2,337 | 2,334 | 26,611 | 7 | 0 |
| settling at 6x | 61,215 | 17,104 | 9,600 | 4,432 | 92,837 | 7 | 13 |
| held at 6x | 35,461 | 10,059 | 5,391 | 2,607 | 53,732 | 7 | 5 |

A third of the lean steps at the close views, no wall found that was not found without, and at most 13 of 8,040
pixels (0.16 %) visibly apart from the frames without, at a mark's end while the bath changes: rims, whose
corrections the colouring's part of the budget makes fewer (2,672 for 7,840 settling at 6x). `--idle` alone: the
same bits at every mark of the play (O41 on the limits' build, in single precision).



## 4. Tests

`native/tests/game/test_work.cpp` (six cases):

- the stride's arithmetic: a power of two, the budget's; what the colouring takes is three quarters at most; a turn
  at eight is a turn at four and at two, a tile's pixels share it, each tile has one turn in eight frames, and a
  quarter of the tiles have theirs in a frame at a stride of four;
- **O41**: under a tight budget (a fifth of what the settled bench asks), frames whose idle steps are not taken are
  the frames with every step taken, value for value, settling (7,756 of 13,999 steps not taken), through a change
  of colour and through the cost play carried, poured and stirred; **its self-test** fires on steps skipped whether
  a batch came since or not;
- **O42**: the bench's colours changed at every frame under a budget with room for a third of its 347 changed
  pixels: 86 coloured a frame, the longest wait 3 frames, within the room; changed one frame in three, not every one
  at each change; at rest none waits within eight frames and every pixel's estimate is, value for value, the one it
  has with no turns; **its self-test** fires on turns that never move on.

- **a waiting pixel keeps its record**: Le Chatelier's tubes in their bath seen close at the governor's lowest
  budget, 729 frames: O42 at every frame and O12 at every fifteenth (kept beams are the beams traced afresh), a
  million pixel-waits, the longest 7 frames, a third of the lean steps, and no more beams traced again than with no
  turns (fewer). Without the carry the case fails on O12.

`chem_tool study pass --idle --turns --rays POINTS` plays any play with them and prints each mark's steps not taken,
pixels changed and waiting, and the longest wait.


## 5. Phases

| Phase | What | Outcome |
|---|---|---|
| 1 | The frame's split by pass at the five limits (§1) | Done |
| 2 | A first measure: the lean step in turns at a fixed stride, by pixel and by tile; what a waiting pixel costs (§2) | Done |
| 3 | The rule: idle steps not taken, changed pixels in turns, one budget; the CPU's mirror, O41 and O42 (§3, §4) | Done |
| 4 | The GPU: the plays governed and pass by pass; the screenshots' O4 turn about with the base (§3 "On the GPU") | Done |
| 5 | The user's look and the sign-off (2026-12-15) | Done |
