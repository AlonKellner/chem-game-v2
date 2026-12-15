# TDD 494: a pixel's kept record carried through a change of what lies elsewhere in its vessel: built, measured, dropped

Stage 494 (GAME_SPEC §12.3; R-GPU-5, the 8.33 ms frame; the user's goal of 2026-12-08, "120 fps if possible"). The user
asked for the next heaviest mark (2026-12-14): bell_jar's waiting, 59 frames a second.

**Outcome.** Built (§3), it took bell_jar's waiting from 16.8 to 12.6 ms on its own base (§4), and the user signed it off.
Merged with main's later stages before its land, it gained a player nothing (§4, "The A/B again"): those stages had
made the marks lighter without it. The user dropped the code (2026-12-15). The game is as it was; what lands is this
document and one test's bound (§5). The code as last measured: commit 0bfe3c3ef. §3 describes what is not in the tree.

| Phase | What | Status |
|---|---|---|
| 494.1 | The census's heaviest experiments again on main after Stage 464 (5fabc1e6) | Done (§1) |
| 494.2 | The heaviest mark's cause: bell_jar's waiting, its pixels' keys moved by its boiling beaker (§2) | Done |
| 494.3 | A pixel's record carried where its rays cross none of the change (§3) | Done |
| 494.4 | What lies in a vessel out of its signature, and out of the signature of what stands behind (§3) | Done |
| 494.5 | The A/B, the carry on and off in one build (§4); the test (§5) | Done |
| 494.6 | The user's look | Signed off (2026-12-15), on §4's first table |
| 494.7 | Main merged (Stages 465 to 495), timed again | No gain for a player (§4) |
| 494.8 | The code dropped, the findings and the test's bound landed | The user's choice (2026-12-15) |

## 1. The census

`tools/census.py --seconds 60` on main 5fabc1e6 (Stage 489's merge) over the twelve experiments that were heaviest
before Stage 464, a player's mean frame by mark (the governor on, M3 Pro):

| Experiment | Mark | Mean | fps | Rays' budget (median) |
|---|---|---|---|---|
| bell_jar | waiting | 17.08 ms | 59 | 84k |
| siphon | waiting | 15.35 ms | 65 | 150k |
| freezing_ideal | waiting | 14.62 ms | 68 | 259k |
| boiling_point | waiting | 13.76 ms | 73 | 109k |
| freezing_point | waiting | 12.54 ms | 80 | 300k |
| thermometer_ideal | waiting | 11.53 ms | 87 | 300k |
| fizz | waiting | 10.76 ms | 93 | 73k |

Stage 464 took freezing_point from the top; bell_jar's waiting is the heaviest mark now.

## 2. The cause: bell_jar's waiting

Each pass waited for (`make pass-times`, the governor off), the means of the mark's frames: screen 0.63, corners 2.20,
lean 5.02, full 4.56, **apart 12.38** (the parts of kept beams read apart and their corrections, Stage 221), meter 0.48;
some 122,000 parts a frame. Siphon's waiting the same: apart 16.24 of 26.0.

`chem_tool study retrace --experiment bell_jar` (every 8th pixel): 1,182 pixels read a frame in the waiting (some
75,000 on the screen), against 599 in the acting. A count of the sampled pixels whose key moved (a TEMP probe, not
kept): 977 a frame, every one by its key's w alone. The beaker boils under the pumped jar: its surface moves at two
frames in three (`b0[52..57]`, the surface's foot and edges), its level at one in four. Three ways that moved every key
under the jar and the beaker:

- **The content tag** (Stage 33), in the key of a pixel whose view a vessel bends: what lies in the bodies it looks
  through. The pixel's record is held where the rows that changed are none its rays pass (the zone, `beam_means`), but
  the pixel is read to learn so: its fixed estimate read again (eight bands, each put apart), every such frame.
- **The beaker's signature** (`IDS.y`), in every pixel's key through it: it hashed how the beaker lies, its level,
  vortex, sediment and surface too (Stage 30, before the content tag).
- **The jar's signature of what stands behind it** (`SET.z`, Stage 78): the beaker's signature, and its form's surface
  row and heap (FORM z, w).

The content tag holds all of those (its liquid's level and vortex, sediment, pile, strata, surface, heap and surface
row), with the rows they changed on. The signatures held them again with no rows: any change anywhere re-read every
pixel. TEMP switches leaving the lie and the room's wall out of the signature alone moved nothing (the content tag still
moved every key); the content tag carried alone moved nothing either (the signatures still did). Together:

| Experiment (waiting) | Pixels read a frame (sampled) before | After |
|---|---|---|
| bell_jar | 1,182 | 660 (−44 %) |
| siphon | 399 | 190 (−52 %) |
| boiling_point | 670 | 454 (−32 %) |

What is read still is mostly what is traced again: the water's index follows its temperature (Stage 460), so its
shape tag moves (Stage 464's ground), and the young pixels after it.

## 3. The rule

- **What lies in a vessel is its content tag's alone.** A vessel's signature (`IDS.y`) keeps how it lies (its turn,
  `lie[2..3]`, `lie[12..13]`) and no longer its level, vortex, sediment or surface; the signature of what stands behind
  a body hashes each one's form and scale (FORM x, y), not its surface row and heap. A pixel no vessel bends has the
  content tag in its key as one a vessel bends has it (`content_keyed`), so a flat pixel still sees a level change.
- **A pixel whose key moved by its content tag alone is carried** (`content_carried`, the per-pixel source; the GPU's
  beams' pass, where it finds the pixel's record, and the CPU's frames, before `done`): its key's x, y, z as they were,
  its w the frame before's rest with the frame before's content (`key_rest`, `content_keyed`); its own record (the
  shape it was kept for) kept for the frame before's content; every beam of it going one way (a beam whose rays part
  starts its history again at any change of what lies where it looks, Stage 248, and is read); no light it brought
  changed (its guards, Stage 281); its rays' rows, a row and a quarter of their spread beside, clear of the rows that
  changed (as `beam_means` holds a record). Its record is written for what lies there now, its key with it (stored at
  once on the GPU: a lean step that misses leaves the full pass the pixel as carried), and one that asks for nothing is
  settled as it was. One skipped a frame (in turns) is read as ever: the carry is the frame before's record's alone.
- `LAB_CONTENT_CARRY=0` (the GPU's host): none carried, for timing. `OpticsFrames::carry(false)`: the CPU's frames
  without, for holding the two to each other; `carried()` counts them (and the retrace study, "carried").

## 4. The A/B

The carry on and off in one build (the signatures as §3 in both), turn about, a player's mean frame over 60 s. First
with the carry where the beams' pass finds a pixel's record (after its ownership), then as built (before `done`, so one
place shows a pixel: the first put a second call of `shown()` in each beams' pass, 11,000 lines written out more,
`shader_compiles`):

| Mark | Off | On (first) | Off | On (as built) |
|---|---|---|---|---|
| bell_jar waiting | 16.92 / 16.78 ms | 12.60 / 12.77 ms | 16.67 / 16.76 ms | 13.08 / 12.13 ms (79 fps) |
| bell_jar acting | 9.08 / 8.92 ms | 7.70 / 7.84 ms | 9.21 / 9.84 ms | 9.48 / 9.26 ms |
| siphon waiting | 15.40 / 15.41 ms | 14.14 / 14.11 ms | 15.30 / 15.32 ms | 14.05 / 14.04 ms |
| boiling_point waiting | 12.92 / 12.59 ms | 11.95 / 13.27 ms | | |

(Bell_jar's acting: as it was, the first run's gain within the spread of a machine loaded 4 to 7. Boiling_point's
waiting: as it was.) Bell_jar's waiting, each pass waited for: lean 5.75 → 2.04 ms, apart 15.98 → 11.55; the parts a
frame as they were (118,000): they are the pixels traced again and their batches, not the carried ones'.

### On main's later stages

Merged with Stages 465 to 487 and 495 after the sign-off (the A/B above is from before them):

- **The sediment's strata** (Stages 473, 476, 487). Their table of colours stays in the vessel's signature: a change of
  it is read on every row. The heap's level (MORE w) was counted in the rows that changed and not in the content tag:
  it was put in the tag here (dropped with the rest; Open).
- **The turns** (Stage 495). A pixel is carried first (its key and its record), then its idle step is judged
  (`step_idle`), then its colouring's turn (`colour_waits`). One that has waited a turn has a key older than the frame
  before's, so it is not carried here: `colour_waits` gives its record the new tag by the same rule of rows, and it is
  coloured on its turn. A step that spent points is stamped a half more, so the carry reads the stamp whole.

### The A/B again on main's later stages (2026-12-15)

The table above is from 5fabc1e6. On main with Stages 465 to 495 (and the Mac restarted that morning: the two not told
apart) the marks are lighter before this stage: siphon's waiting, all of Stage 495's rules and the carry off, 7.5 ms
governed, where it was 15.4. The stage whole against Stage 495's tree without it, its own extension; three turns, turn
about; the waiting mark's mean, ms:

| Mark | Governed, 495 | Governed, with 494 | Governor off, 495 | Governor off, with 494 | the carry alone off |
|---|---|---|---|---|---|
| bell_jar | 8.31 (7.2 to 9.2) | 8.88 (7.8 to 9.5) | 10.79, 10.64 | 9.84, 9.82 | 10.39 |
| siphon | 7.09 (6.9 to 7.4) | 6.79 (6.6 to 7.2) | 11.68, 11.70 | 13.16, 13.11 | 11.65 |
| boiling_point | 9.78 (9.3 to 10.7) | 9.18 (8.8 to 9.7) | 12.11 | 12.58 | |

(Two figures: two runs of three turns.) **A player's frame is as it was without the stage**, within the turns' spread:
main's later stages had taken the time this stage was built to spare (which of them, or the restart, was not told
apart; with Stage 495's rules and the carry all off, bell_jar's waiting read 10.4 ms in one run). With the governor off bell_jar keeps 8 %; siphon is
12 % longer, by the carry alone. Pass by pass (waited) siphon's lean and full passes are no longer than before (5.5 and
1.5 ms against 5.6 and 1.6); it is the corrections that grew (a frame's jobs 66,000 against 55,000 to 63,000): a
carried pixel is not counted among the changed ones, so the colouring's part of the budget (`colour_points`) goes to
the corrections. The governor takes that back.

## 5. Tests

- The stage's own case (dropped with its code): bell_jar's census play, 240 waiting frames, carried and not. O12 held at
  every frame; 24,552 pixel-frames carried; settled pixels within 0.88 on the eye metric, the worst of all 4.7.
- After the merge, `kept: through the play ... (Stage 33)` failed on the Mac (6.75 against its bound of 4), with the carry
  and without it alike, and on Stage 495's tree without this stage; CI, which samples its frames more sparsely, passed
  it. One pixel, two frames: its estimate the same bit for bit in both pictures, its first four points come a turn
  earlier in one. The case now holds pixels with as many points in both (or settled in both) to the old bound (the
  worst 1.14), and every pixel to what an eye sees.

## Open

- **Measure on the merged base before the look.** The sign-off rested on an A/B against 5fabc1e6, a day and nine renderer
  stages behind the main it was to land on.
- The marks still over 8.33 ms governed, on main with Stage 495 (the mean; one census, `--seconds 60`): freezing_ideal's
  waiting 13.5 ms, with a frame of some 32 ms about one in ten; thermometer_ideal's 10.2; freezing_point's and
  boiling_point's 8.8. Siphon 7.2, bell_jar 7.7, fizz 7.4. Stage 502 takes freezing_ideal.
- Stage 473's heap level (MORE w) counts in the rows that changed (the zone) and is not in the content tag. No pixel was
  seen wrong by it (its sediment's level, in the vessel's signature, moves with it).
