# TDD 287: a place read once, not once a wavelength

GAME_SPEC §12.2 ("A place read once") and §12.3 ("A kept beam's parts are read apart"); the roadmap's T-REN-LEAN-4,
its first part. Two changes:

- **The per-pixel source** (`native/game/shader/optics_pixel.glsl`): what a band reads of a layer that is its
  place's is found once. **No behaviour: the pass's digest as it was**, in double and in single precision, at every
  mark of every play of the study (class A of the track: the same bits).
- **The Godot host's parts' lists** (`native/hosts/godot/optics_compute.cpp`, `.hpp`): a list has room for 393,216
  parts, from 131,072. Found while the first was measured (§4): with bodies close together a frame asked more parts
  than a list held, and the rest were read in place, serially, on their pixels' lanes: the cost Stage 221 made the
  lists to end. The same parts read by another pass (`O37`: a part read apart is the part read in place); the CPU's
  frames and every digest are untouched. The stood tubes seen close: 126 ms of passes to 73.

Stage 272 found where a frame can be gained at all: code a frame does not reach is free, so a smaller source gains
no frame, and what a frame pays for is what its pixels do. Stage 247's profile on the CPU says what they do: a
pixel's band reads the same places again at each wavelength. A beam's 16 to 64 bands a frame, and a flat pixel's,
each asked every layer where its liquid's band lies, how warm it is there and whether it has bubbles, though none
of that is the wavelength's.

## 1. What is found once

Of what a band reads of a layer at its point, only the spectra's rows depend on the wavelength. The rest is the
place's:

| The place's | Was read | Now |
|---|---|---|
| Which band of a layered or split vessel's liquid lies there: the side of a split, its profile's share, the search down the column, a tube's length along its path, the narrow lines' count (`liquid_place`, a `Wet`) | once a wavelength a layer (`liquid_at`) | once a layer; a wavelength reads its rows by it (`liquid_read`) |
| Its contents' and its wall's temperatures there, and whether its lists are read at all (`heat_place`, a `Warm`) | once a wavelength a layer (`heat_of`) | once a layer (`heat_read`: Planck's share at the wavelength) |
| Whether it has a haze along a path, and bubbles at all (`spot_at`, a `Spot`) | once a wavelength a layer, the bubbles' lattice asked of a body with none | once a layer; a body with no bubbles is not asked (none are its mean, none are drawn) |
| The wall behind a pixel no vessel bends (`flat_wall`) | once a band | once a batch of bands |
| A group's member's frame for a place and a way (`group_frames`, a `FramePair`) | the root's frame and the member's read for the place, again for the way | once for both |
| A group's member's media at a step of its walk (`e_media`) | at the crossing, on the way to the surface, before and after | once a step |
| What a beam says of a correction's place (`band_said`) | read by the band, and again by its correction | the band's reading, kept for its correction |

A pixel's layers' places are a `Spots` (four `Spot`s): `path_spots` for a pixel no vessel bends, `beam_spots` for a
beam. The entries a part read apart goes by keep their arguments (`beam_band`, `beam_correction`, `flat_band`,
`shade_of`, `liquid_at`, `heat_of`) beside the functions that take a place (`beam_band_by`, `beam_correction_by`,
`flat_band_by`, `shade_by`), so the hosts' wrapper and the CPU's host compile with this source and with main's alike
(`make pass-times BASE=main` plays both through one extension).

Where a band is read in place a pixel pays for its places once: `beam_read` finds its beam's spots at the first
band it reads in place (a beam whose bands are all put apart finds none), `batch` and `truth` a flat pixel's once
before their loops. **A band read alone builds no spots** (a part put apart as a job, under
`OPTICS_CORRECTIONS_APART`: a job is one band): `beam_shade` takes `found`, and where it is false finds each
layer's place as it reads it, as before the stage. The first cut of the stage built a job's four spots first and
the parts' pass ran 3 to 5 % slower for it (§6): four spots filled and picked from for one reading of each.

**A correction takes what its band just read** (`band_said`): what a beam says of a correction's place at the
band's point is what the band's own reading asked of it a moment before, where the band was read in one step (its nodes
part, or its bend over the band needs no more: a band swept in several steps read other wavelengths, and its
correction reads the beam itself, as before). The band leaves its two numbers and its
wavelength in a per-thread value; the correction that follows takes them where the wavelength is its own, and
clears them. Not while a pixel's bubbly body is being noted (`tap_on`): there each asking is counted.

**The same arithmetic in the same order.** Every expression a wavelength's value comes by stands as it was; what
moved is which call computes its operands. What a read leaves behind is kept as it was: the bubbles' cache and the
tap's count (`bubbles_seen`), the image's glow, and the range the pass is read in (`band_range`), which decides
whether a place's temperatures are read at all (the long-wave camera's, or a wavelength past 7000 nm).

## 2. The work, on the CPU

`make pass-ab BASE=main` (Stage 242): the study's 13 plays, 230 marks, the per-pixel source against main's
(f96cc6b38), in double and in single precision. **The same bits at every mark, both ways.** The pass's work in
instructions, this source's over main's:

| Play | Double | Single |
|---|---|---|
| viewer (the room's view, zoomed and at rest) | 0.895 | 0.881 |
| thermal (the long-wave camera) | 0.949 | 0.945 |
| tubes (stood tubes, close) | 0.952 | 0.954 |
| tubing | 0.968 | 0.966 |
| barometer | 0.970 | 0.969 |
| iodide | 0.981 | 0.977 |
| nested | 0.983 | 0.991 |
| free | 0.987 | 0.978 |
| mercury | 0.988 | 0.976 |
| lamps | 0.988 | 0.985 |
| prism | 0.988 | 0.971 |
| layers | 0.990 | 0.983 |
| bench (the cost play) | (not played in double) | 0.990 |
| **All** | **0.963** | **0.957** |

A twenty-fifth of the pass's work overall, a ninth of the room's view's. The bench's frames are their rays; a place
read once is little of them.

## 3. The frames, on the GPU

`make pass-times PLAY=... BASE=main` (Stage 272): a play in a window, the governor off, each pass ended and waited
for; main's source and this one through the same extension, turn about, three turns each. A mark's change is said
only where the turns' ranges lie apart. And `PLAIN=1`: the frame's own milliseconds, nothing waited for (what a
player's frame is made of, the governor aside). All of it with the lists' room of §4, so the source alone is
compared.

Waited, a mark's passes summed (ms), main's source to this one:

| Play | Marks apart | The rest |
|---|---|---|
| cost (the bench) | none | 8 marks overlap (settled 5.01 to 5.31, pour 16.35 to 15.78, rest 52.66 to 49.07, stir 23.18 to 22.52) |
| viewer (the room's view) | restart 12.68 to 11.87 (-6 %); rest 5.83 to 6.21 (+7 %) | 6 marks overlap |
| tubing | none | 7 marks overlap (settling 35.04 to 34.37, restart 54.62 to 54.24) |
| tubes (stood tubes, close) | none | 7 marks overlap (close 72.79 to 73.84) |

Unwaited, a mark's mean frame (ms):

| Play, mark | Main's source | This one | |
|---|---|---|---|
| viewer, rest | 12.87 (12.58 to 14.20) | 11.31 (10.64 to 11.37) | -12 %, apart |
| viewer, tenth | 12.03 (11.76 to 12.37) | 10.35 (10.23 to 10.51) | -14 %, apart |
| viewer, restart | 11.94 (11.79 to 12.08) | 11.00 (10.92 to 11.01) | -8 %, apart |
| viewer, the other five | | | overlap (within 4 %) |
| tubes, close | 70.88 (70.66 to 71.04) | 72.75 (72.22 to 72.80) | +3 %, apart |
| tubes, restart | 32.83 (32.71 to 33.14) | 32.58 (32.19 to 32.69) | -1 %, apart |
| tubes, the other five | | | overlap (within 3 %) |

- **Where several bands are read in place the gain shows**: the screen's pass and the lean beams' (the room's view:
  the first cut of the stage, by pass: the screen's pass with a vessel carried 1.49 to 1.10 ms, at a reading 1.84
  to 1.38, at a restart 2.12 to 1.61; the lean beams' a tenth less at every mark of the tubes, 5.17 to 4.61 ms
  close). These are small passes: the frames they move are the room's view's.
- **Where a frame is its parts read apart, a part is one band and has nothing to share**: the bench's stir, a
  tubing settling and the tubes close are within their turns' ranges of main's, and the tubes' close frame is 1.9 ms
  of 71 slower (unwaited, apart; waited, the parts' pass 56.08 to 58.20 within the turns' range). Not the tracing's side of the stage: this
  source without the group's frames and media found once, against it, reads 72.35 to 72.16 ms at the mark (their
  gain, 0.2 ms, the turns apart). So it is a band's shading read alone, where the work is no more than main's
  (§9).
- The waited rest mark of the viewer reads 7 % slower here and 9 % faster in the first cut's run (4.42 to 4.00, the
  screen's pass): a waited mark's milliseconds belong to their run (Stage 272 §9); unwaited it is 12 % faster.
- On the CPU the same source is a twenty-fifth less work (§2). The GPU reads a place's rows from buffers at little
  cost beside its rays, and what the CPU saves in instructions it mostly does not: Stage 272's finding (tracing is
  55 to 90 % of a heavy mark's passes) stands after this stage.

## 4. A list's room

Stage 221 put a kept beam's bands' parts in two lists (the passes without groups and with them), read a thread a
part by the parts' pass, so that no pixel reads its sixteen corrections' rays serially on one lane. A list held
131,072 parts; **a part past its room is read in place**, in the full pass, as before the lists. Nothing said how
often that happened. Stage 272's tables show it once one knows to look: the tubes' close mark had 250,000 jobs a
frame listed and the full pass at 80 ms over 17,000 pixels (4.8 microseconds a pixel against 1.1 on the bench).

What a frame asks of a list, read from the host's lines (`LAB_PASS_TIMES`: asked, not held), the rays' budget the
host's 300,000:

| Play, mark | Frames | Most asked of a list | Frames over 131,072 | Over 262,144 | Over 393,216 |
|---|---|---|---|---|---|
| cost, every mark | 1,801 | 129,136 | 0 | 0 | 0 |
| cost, its restart and between marks | 275 | 179,824 | 46 | 0 | 0 |
| viewer, every frame | 670 | 110,208 | 0 | 0 | 0 |
| tubing, settling | 240 | 272,864 | 239 | 4 | 0 |
| tubing, laid | 120 | 229,392 | 21 | 0 | 0 |
| tubing, its restart and between marks | 65 | 1,058,592 | 34 | 1 | 1 |
| tubes, close | 360 | 280,816 | 292 | 40 | 0 |
| tubes, whole and set down | 420 | 173,718 | 9 | 0 | 0 |
| tubes, its restart and between marks | 90 | 279,497 | 23 | 1 | 0 |

A frame's parts follow the rays' budget (a part is a band of a kept beam, its correction's ray with it): the most
a list was asked in any mark's frames is 281,000, at a budget of 300,000. So the room is by the budget: 393,216, three times
what it was, holds every frame of the four plays but one (a laid tubing's first frame after a restart: every pixel
of the tubing's length starting again at once, a million parts; it is read in place, as it was).

The tubes play, waited (ms a frame, a mark's median), this stage's source through both hosts:

| Mark | Room | Screen | Corners | Lean | Full | Apart | Meter | Sum | Frame |
|---|---|---|---|---|---|---|---|---|---|
| close | 131,072 | 0.53 | 0.33 | 4.61 | 79.74 | 37.98 | 0.54 | 126.11 | 147.88 |
| close | 262,144 | 0.52 | 0.34 | 4.68 | 16.94 | 58.57 | 0.55 | 78.51 | 95.44 |
| close | 393,216 | 0.53 | 0.34 | 7.03 | 1.58 | 58.20 | 0.53 | 73.84 | 94.29 |
| restart | 131,072 | 1.07 | 0.25 | 3.16 | 34.59 | 21.30 | 0.44 | 58.80 | 79.08 |
| restart | 262,144 | 1.10 | 0.26 | 3.30 | 1.68 | 27.46 | 0.45 | 33.75 | 54.01 |
| restart | 393,216 | 1.10 | 0.27 | 3.23 | 2.28 | 32.41 | 0.45 | 39.50 | 62.41 |

(The restart at 393,216 is the run of that room alone; in the run against main's source it read 33.3 in one turn
and 108.8 in two, §9.) The other marks are as they were (settled 7.0, whole 9.7 to 11.8, carried 14.2 to 18.7, set
down 9.9 to 10.3).
Unwaited, the close mark's mean frame is 70.9 to 72.8 ms where Stage 272 read 117 to 126 on main; the restart's
32.6.

The tubing play, against Stage 272's table (main's host and source; the source moves it by under 2 %, §3):

| Mark | Room | Lean | Full | Apart | Sum |
|---|---|---|---|---|---|
| settling | 131,072 | 3.06 | 24.93 | 16.86 | 46.07 |
| settling | 393,216 | 3.05 | 1.34 | 28.52 | 34.37 |
| restart | 131,072 | 10.58 | 55.91 | 19.84 | 88.84 |
| restart | 393,216 | 11.53 | 3.54 | 37.82 | 54.24 |

- **The full pass is its listed pixels' tracing again** (1.6 ms where it was 80): the parts it read in place were
  all but 2 ms of it.
- **The parts' pass takes them at a quarter of the cost**: 107,000 parts more a frame for 20 ms more, where in
  place they took 78.
- **The buffer is 76 MB, from 25** (two lists of 393,216 parts, six vec4s each, and the pending pixels'), made once
  for the pass at any rung that runs it. It is the cost of the change, and the user's to accept (§10).
- The picture: `O37` holds a part read apart to the part read in place on the CPU (1e-12 relative), and the GPU's
  settled pass against the truth is as it was (`make screenshots`, O4, the stage's source and main's through the
  stage's extension: the fifteen shots' largest differences the same, 5 to 14 on the eye metric at the same pixels;
  25 pixels visibly off in nine shots against main's 26 in the same nine, two shots a pixel or two apart at the
  threshold. O4's standing failure at those nine shots is main's; a record of each shot's allowed pixels is still
  owed from the track's first stage).

## 5. What the source came to

The ratchet (`tools/shader_budget.json`, ctest `shader_budget`) is written again, and **rises** in two counts, said
here as its rule asks:

| | Main (f96cc6b38) | Stage 287 |
|---|---|---|
| Lines of code | 7,072 | 7,266 |
| Functions | 282 | 300 |
| Per-thread globals | 55 | 56 (`band_said`) |
| `liquid_at`'s call sites | 4 | 2 |
| A pixel's step written out (`step_pixel`) | 540,443 | 538,695 |
| A corner's (`corner_step`) | 39,316 | 38,976 |
| The relay's (`relay_step`) | 50,232 | 49,077 |

The lines are the places' structs and the entries kept beside the functions that take a place. Stage 272 measured
what such lines cost a frame: nothing where no pixel runs them, and these are run in place of what they replace.
The written-out sizes (what the device compiles) fell a little.

The passes as compiled off the GPU (`tools/pass_budget.json`, ctest `shader_compiles`: glslang, spirv-opt) are
written again too: five passes' instructions **rise** past the ratchet's 2 % (the pre-land's full gate on CI said
so; the entry is the long tier's, not the commit gate's):

| Pass | Instructions | Written out as the device meets it | Functions |
|---|---|---|---|
| SCREEN | 43,611 to 44,660 (+2.4 %) | 467,002 to 433,275 (-7.2 %) | 247 to 261 |
| BEAMS | 43,771 to 44,786 (+2.3 %) | 1,563,096 to 1,567,569 (+0.3 %) | 246 to 259 |
| BEAMS_GROUPS | 49,233 to 50,271 (+2.1 %) | 2,030,157 to 2,007,638 (-1.1 %) | 264 to 279 |
| BEAMS_LEAN | 43,541 to 44,556 (+2.3 %) | 265,601 to 266,208 (+0.2 %) | 245 to 258 |
| BEAMS_GROUPS_LEAN | 49,003 to 50,041 (+2.1 %) | 265,604 to 266,211 (+0.2 %) | 263 to 278 |
| CORRECT | 32,631 to 33,255 (+1.9 %) | 397,033 to 398,865 (+0.5 %) | 178 to 188 |
| CORRECT_GROUPS | 38,093 to 38,740 (+1.7 %) | 513,798 to 508,882 (-1.0 %) | 196 to 208 |
| CORNERS | 28,191 to 28,356 (+0.6 %) | 171,902 to 172,531 (+0.4 %) | 155 to 159 |
| CORNERS_GROUPS | 33,653 to 33,841 (+0.6 %) | 288,667 to 282,548 (-2.1 %) | 173 to 179 |
| EXPOSE, FINISH, METER, RESAMPLE | one more each (`band_said`) | one more each | as they were |

The instructions are each function once (the places' functions beside the entries); written out, the screen's
pass is a fourteenth smaller (a flat pixel's wall and places once a batch) and the passes with groups a hundredth.
The parts' passes without groups are 0.5 % larger written out: the one place the stage's source is slower (§9).

The first compile on the device (`make compile-cost BASE=main`, cold, two runs): this source 219 and 192 s on the
clock, main's 193 and 196 (the two full beams' passes 148 and 117 s against 112 and 115; with groups 180 and 156
against 157 and 160). As it was, within the fifth of noise a shared machine gives a run (Stage 259).

**After Stage 281 landed** (01adc3ec4, merged at the sign-off; it changes the same source: a later branch's next
body kept as geometry). The source merged with no conflict; both budgets are written again on the merged source,
and the stage's rises over main's are what they were over main's before:

| | Main with Stage 281 | Merged |
|---|---|---|
| Lines of code | 7,198 | 7,392 |
| Functions | 289 | 307 |
| Per-thread globals | 55 | 56 |
| `step_pixel` written out | 541,586 | 539,838 |
| Instructions: SCREEN, BEAMS, BEAMS_LEAN | 44,566, 44,726, 44,496 | 45,615, 45,741, 45,511 (+2.4, +2.3, +2.3 %) |
| Instructions: BEAMS_GROUPS, BEAMS_GROUPS_LEAN | 50,188, 49,958 | 51,226, 50,996 (+2.1 %) |
| SCREEN written out | 468,029 | 434,302 (-7.2 %) |

On the merge the pass's digest is again the same bits as main's (`make pass-ab BASE=origin/main`, main at
01adc3ec4: 230 marks of 13 plays, in double and in single precision), and the commit gate passes. The frames on the
GPU (§3, §4) were measured against main before Stage 281 and are not measured again on the merge: Stage 281 found
its own frames' cost within the shared GPU's noise.

## 6. Tried and not kept

- **A beam's four spots built for one band.** The stage's first cut had every reading of a beam take its spots:
  a part read apart (one band) found four places, filled a `Spots` and picked one. The parts' pass ran 3 to 5 %
  slower (the tubes close: 37.65 to 38.69 ms, the mark's sum 124.90 to 127.01, the turns apart). Now a band read
  alone finds each place as it reads it (`found` false).
- **The hosts' wrapper changed to call the new functions.** The first cut changed the Godot host's wrapper and the
  CPU's host with the source, so main's source no longer compiled through the stage's extension and no A/B could be
  played. The entries are kept in the source instead; the wrapper is as it was.
- **A list's room of 262,144.** It leaves 40 of the tubes' close mark's 360 frames past the room and 17 ms in the
  full pass (§4). Half as much again holds them all.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 287.1 | A layer's place once for the bands read there (`Wet`, `Warm`, `Spot`, `Spots`); a group's member's frames once for a place and a way; the wall behind a flat pixel once a batch; a member's media once a step: the same bits | built |
| 287.2 | Measured: the work on the CPU (13 plays), the frames on the GPU (four plays against main's, turn about; unwaited frames) | done (§2, §3) |
| 287.3 | A parts' list's room by the rays' budget (393,216): what the plays ask of a list, the tubes and the tubing timed | built (§4) |
| 287.4 | The user's look | signed off 2026-12-07 ("Sign off and land 287"); main merged with Stage 281 first, the same bits held again |

## 8. Tests

- `pass_digest` (ctest; Stage 242): the study's plays' digests as recorded, double and single. Unchanged records.
- `make pass-ab BASE=main`: the same bits at 230 marks, both precisions (§2).
- `shader_budget`, `shader_compiles` (the passes compile off the GPU; both ratchets written again and their rises
  said, §5).
- `O37` (`lab::check_O37`, Stage 221): a part read apart is the part read in place; the lists' room changes only
  which of the two a part past 131,072 gets.
- On the GPU: `make screenshots` (O4, the settled pass against the truth) and the Godot host's suite with the
  larger lists; `make pass-times` for §3 and §4.
- `static_assert` in the host: a list's room is no less than the rays' budget (`CG_OPTICS_RAY_POINTS`), so a budget
  raised without the room fails the build.
- The optics tests of the fast tier in `make gate`; the long tier on GitHub's runners (`make remote-check`).

## 9. Open

- **A list's room is a constant.** It is by the host's budget of 300,000 rays; a frame that asks more (a laid
  tubing's first frame after a restart: a million parts of one list, and 96,025 pixels pending where 65,536 have
  room) reads the rest in place, as before. A room sized when the budget is set, or parts past the room carried to
  the next frame, would end it; one frame of the four plays does not ask for either yet.
- **The tubes' close frame is now its parts' pass**: 58 of 73 ms, a quarter of a million parts a frame, each a
  correction's ray through a group. What remains is the tracing itself.
- **The governor lowers nothing with the tubes close**: a player's frame there is 72.6 to 73.5 ms (`GOVERNED=1`, two
  turns), the ungoverned frame, and the budget stays at 300,000 in every frame of the mark (`LAB_PLAY_SERIES=1`).
  The scene's composing takes 8 to 9 ms of the CPU a frame there (16 to 17 every dozen frames), over the target of
  8.3, and a frame whose CPU's part is over the target lowers nothing (Stage 187's rule, `cpu_holds`), though the
  other 64 ms are the GPU's and fall with the rays (Stage 272: 30 ms at the budget's floor on main's lists). On main
  the same mark read 94 and 98 ms governed against 117 to 126 ungoverned. The rule wants the CPU's part weighed
  against the frame, not against the target alone: a change of the governor's behaviour (`O34`), not this stage's;
  put to the user (§10).
- **A part read apart is 2 to 3 % slower than main's** (the tubes close, unwaited: 70.9 to 72.8 ms, the turns apart;
  the first cut 3 to 5 %, §6). Ruled out by a run: the tracing's side (§3). What is left is `beam_shade` with
  `found` false: a layer's place found as a `Spot` (`spot_at`) and read by it, where main read `liquid_at`,
  `heat_of` and `haze_along` in turn. The operations are main's or fewer (the same bits; a body without bubbles is
  asked less); what the device makes of a struct filled and read at once in place of three calls is not known
  without its compiler's output (the offline Metal compiler, still the user's to install). A second copy of
  `beam_shade` as main has it, for a band read alone, would say and would mend it, at 60 lines of a large body
  twice: not taken for 2 ms of 73 at one mark.
- **The rest of T-REN-LEAN-4 is not in this stage**: one "what a body does at a wavelength" in place of four
  (`shade_layer`, `body_does`, `slot_does`, `relay_through`), and a pixel's path found once a frame in place of
  once in each of three passes. Both touch what Stage 281 is changing (the kept record, `ray_met`'s later branch);
  after it lands.
- **A waited restart of the tubes read 105 to 109 ms in two turns of three and 33 in the third**, main's source and
  this one alike in each turn (the parts' pass 88 to 91 ms against 27 to 32). Unwaited it is 32.6 to 32.8 in every
  turn. A waited mark's milliseconds belong to their run's frames (Stage 272 §9); not explained further.

## 10. For the user's look

- The memory: the parts' buffer is 76 MB on the GPU where it was 25.
- The stood tubes seen close, and a tubing as it settles: `make run`, the picture as it was, the frames shorter.
- The governor with the tubes close (§9): whether a stage for it comes next.
