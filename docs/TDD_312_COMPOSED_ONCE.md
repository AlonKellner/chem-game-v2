# TDD 312: the scene composed only where something changed

GAME_SPEC §19 (the performance budget, R-GPU-5: 120 fps); the roadmap's T-GPU-5. Stage 311's census (TDD 311 §4 (a),
§5 (1)) found the scene's composing, on the CPU, the whole frame in eight experiments: ksp, redox_titration, Le
Chatelier, activity_series, dumas, vinegar, titration and titration_curve (4 to 12 ms a frame, 11.0 in ksp). This
stage finds where composing's time goes and takes away what was made again with nothing changed.

The scene is the same to the bit (§4): every answer kept is the answer asked afresh, held by tests that compose on a
thread that kept nothing. Two things change that are not the scene's numbers: a stream lands where the scene draws
the liquid's surface (its capillary length stepped as the scene steps it, Stage 165), and a vessel's colour named
for a screen reader (Stage 273) is read within its millisecond a frame and rests once its name has settled, until
anything it looks through changes. Every digest, record and golden is as it was (§5).

## 1. Where composing's time went

`chem_tool study compose --play FILE` (`make compose-study PLAY=`, new): a census play (`build/census/plays/`, Stage
311) played on the CPU alone, each frame's scene composed as the host asks for it (`Ui::optics`), its milliseconds and
its work (instructions, `lab/work.hpp`) by mark. The screen's clock is the play's frames and this machine's time
within a frame, as the host's; `--still` stands it within a frame, so work compares between versions (what reads for a
share of a frame, the colour reader, reads to its most).

Sampled on ksp's census play (macOS `sample`, 25 s from 40 s in; the base, d8e09766), composing's 14,072 samples by
what it called (a call's own and what it called):

| Share | What | Why it was made again |
|---|---|---|
| 44 % | `contents::lying` (40 % from the scene, 4 % from where a stream lands); of it, `footing_of` 25 % (a liquid's edge along the glass: hundreds of arcs) | each kept the last 1 to 8 answers on a thread, and a bench asks round a dozen vessels each frame; where a stream lands asked with the raw capillary length and contact cosines, which move by parts in 10⁵ at every step |
| 18 % | FNV over each body's rows (16 KB of spectra, 12 KB long-wave) for its tags | hashed byte by byte every frame, changed or not |
| 7 % | the things' spectral sets, by what they are made of | a flame's metals' light (3 KB) hashed into the name every frame |
| 6 % | `Vessel::widest()` | some 65 places along each piece of the outline, several times a vessel a frame |
| 5 % | `Vessel::level()` | a 70-step bisection, its volume table made each time |
| 14 % | `read_probes`; of it, `read_colour` 9 % (Stage 273: the vessel pointed at, its colour named) | a 401-ray sweep and up to 1 ms more of rays every frame, settled or not |

## 2. What was changed

- **Kept answers a bench's size** (`contents.cpp`, `KEPT` = 32): `lying`, `footing_of`, `below`, `settled`, the peak
  tables and the tilt tables kept 1 to 8 answers on each thread; a bench asks each of its vessels in turn, so a
  bench of more vessels than that missed every time. `lying`'s key gains `runs` (a lip a stream runs over), which its
  answer reads.
- **One liquid for the scene and the stream** (`optics_liquid`, `lab/optics_scene.hpp`): where a stream lands asks
  for the vessel's liquid as the scene draws it, its capillary length and its angles' cosines to a part in a thousand,
  so its answer is the scene's own, kept between steps.
- **A long run's hash kept** (`optics_scene.cpp`, `fnv`): a run of 1 KB or more is kept with its bytes and the hash
  it went on from; asked again of the same place, the same bytes and the same hash it is the answer made then. The
  bytes are compared (`memcmp`, many a cycle) where hashing them took several cycles each. Kept to 16 MB a thread;
  what was not asked since the store last filled is let go when it fills again.
- **A vessel's widest kept** (`glass::Vessel::widest`, `widest_made`): by its outline, piece for piece (a vessel made
  in a loop may stand where the last one stood: its address says nothing).
- **A level's search replayed** (`glass::Vessel::level`): its last search kept for each inside (piece for piece, its
  floor and height): its capacity, and each step's midpoint with the volume under it. A volume near the last (a liquid
  evaporating, asked every step and every frame) takes the same first turns at the same midpoints; their volumes are
  read back, and computed from where it turns otherwise. The same turns, the same level (Stage 68's `s_along` keeps
  its points the same way).
- **The colour reader rests when settled** (`ui_readout.cpp`): settled, and nothing it looks through changed since
  (`Spectrometer::aim` restarts it at any move or any change of the scene's key under its disc), it sends no ray
  more until something does. Its name is the one it settled on, as before.
- **The colour reader within its millisecond** (`COLOUR_RAYS_FRAME`): it read every nanometre (401 rays) at every
  frame whatever the time, then its millisecond. Where what it looks through changes (dumas' flask heating), the
  reading scene is made again up to ten times a second (`READING_EVERY_MS`), and each time the reader started again
  and never settled: 401 rays through dumas' flask were some 4.5 ms of every frame. It now reads its millisecond, and
  at least 64 rays (a slow machine's frames still come to a name). Nothing of it is drawn at a frame (a probe's
  spectrum is, and keeps its sweep); its name is the one it read last until a whole sweep reads again, a few frames
  later than before.
- **The images made once** (`optics_scene.cpp`): with no screen, sensor display or flame field, the scene's images
  are one empty place, never empty; asked whether there were none as they were empty, they were made again at every
  frame and their revision moved, so a host uploaded them again at every frame. They are made when their key moves,
  or never were.

## 3. What it gained

`make compose-study` on the eight experiments' census plays, 6,000 frames (50 s of the screen) each, the base (d8e09766
with the study alone) and the branch one after the other, the screen's clock the host's. Composing a frame, every mark:
its milliseconds (mean, 95th percentile) and its work (millions of instructions; the machine shared with other
sessions' runs, so the work compares where milliseconds wander):

| Experiment | Base ms | Branch ms | Base work | Branch work | Its person's waiting frames, mean ms |
|---|---|---|---|---|---|
| ksp | 8.4 / 12.6 | 1.9 / 4.4 | 86 | 23 | 11.7 → 3.2 |
| redox_titration | 7.8 / 12.4 | 1.9 / 3.5 | 80 | 25 | 10.1 → 2.6 |
| lechatelier | 5.7 / 9.3 | 0.85 / 1.8 | 58 | 11 | (none) |
| activity_series | 6.2 / 9.4 | 1.1 / 2.2 | 56 | 15 | 10.0 → 5.0 |
| dumas | 5.1 / 9.1 | 0.94 / 2.1 | 45 | 11 | 9.0 → 1.8 |
| vinegar | 6.6 / 11.5 | 2.0 / 4.4 | 65 | 26 | 7.6 → 2.5 |
| titration | 6.3 / 10.8 | 1.9 / 4.1 | 63 | 25 | 7.3 → 2.4 |
| titration_curve | 6.3 / 10.8 | 1.9 / 3.9 | 63 | 25 | 7.3 → 2.4 |

(dumas' branch row is after the colour reader's millisecond, §2; before it, dumas' waiting frames were 6.3 ms, its
reader 86 % of composing. The base's milliseconds here are under the census's 4 to 12 ms: the census's are a
window's, beside the GPU's work and the host's own.)

Composing is a third to a seventh of what it was. In ksp, the census's worst, the scene now takes 1.9 ms of the
8.33, where it took all of it.

**On the GPU, as a player has it**: the eight experiments' census again (`make census ONLY=...`, Apple M3 Pro,
1920×1080, 2026-12-09, the branch at 54e7f038; each played as in Stage 311, the same frames), against Stage 311's:

| Experiment | Mean ms | Over 8.33 | CPU's part alone over | Composed, mean ms | Its person's waiting frames, mean ms |
|---|---|---|---|---|---|
| ksp | 15.6 → 8.9 | 84 → 48 % | 74 → 0 % | 11.0 → 2.2 | 18.3 → 9.3 |
| redox_titration | 13.7 → 6.3 | 66 → 27 % | 41 → 0 % | 8.8 → 1.5 | 13.9 → 7.9 |
| lechatelier | 9.7 → 6.7 | 59 → 34 % | 43 → 0 % | 6.0 → 0.9 | 14.6 → 10.3 |
| activity_series | 12.4 → 9.1 | 75 → 63 % | 32 → 0 % | 6.5 → 2.3 | 14.5 → 10.5 |
| dumas | 12.6 → 12.2 | 83 → 74 % | 30 → 0 % | 5.7 → 1.5 | 14.4 → 14.5 |
| vinegar | 10.2 → 8.0 | 54 → 42 % | 12 → 0 % | 5.2 → 1.6 | 10.9 → 8.5 |
| titration | 9.7 → 7.8 | 63 → 41 % | 10 → 0 % | 4.5 → 1.5 | 10.1 → 8.5 |
| titration_curve | 9.1 → 6.6 | 43 → 28 % | 10 → 0 % | 4.3 → 1.2 | 9.8 → 8.0 |
| all eight (100,730 frames) | 11.9 → 8.4 | 67 → 46 % | 33 → 0 % | 6.7 → 1.6 | |

In none of the eight is the CPU's part alone over the budget in any frame now. Of TDD 311 §4 (a)'s question (the CPU's
and the GPU's parts in series or overlapped), the answer is between: the frames over fell by a third (67 → 46 %),
more than the 14 % the overlapped reading gave and less than the 56 % in series. What is over now is the GPU's: dumas'
waiting frames are as long as before (14.5 ms) with composing 1.5, the cause (b) of TDD 311 §4, the next stage's.

## 4. Invariants and tests

No invariant changes. New tests:

- `test_play_person.cpp`, "compose: the scene composed with every answer kept from the frames before is the scene
  composed afresh on a thread that kept nothing, bit for bit, through experiments a person plays": ksp, titration and
  boiling_point (a burner's flame) by their person for 40 s of the screen, every 160th frame composed again on the
  same thread and on a new one (nothing kept), the two scenes' every number the same (`scene_file::write`); the
  screen's clock the frame's (a flame's field moves by it). Three ctest parts. (No bench with an instrument's screen:
  its reading goes on by rays at every call, and its picture with it: a spectroscope's screen is a new picture at
  every call, by design.)
- `test_glassware.cpp`, "a level asked near the last one, of vessels in turn, and of vessels made one after another
  where the last stood, is the level a thread that kept nothing finds, to the bit; so is the widest".
- `test_contents.cpp`, "lying: answers kept for several vessels asked in turn are each the answer asked afresh, bit
  for bit, and a lip a stream runs over is another question".

## 5. Records

None made again. Every session reproduces its record digest for digest (`make sessions-check`); the goldens are
unchanged (`make gate`); every experiment holds its golden record (`make verify-check` on GitHub's runners). One,
`thermometer_ideal`, holds it with a digest moved, every reading within 3.2e-7 of its resolution: main's own build
(3cbfe6d6) moves it the same, so it is not this stage's (a merge's, re-made on a train within resolution, Stage
277). Every ctest entry passed on the runners, the long tier and the new equivalence test's three parts with it.

## 6. Open

- **A liquid evaporating is asked again at every step.** `lying`'s search is by false position: its midpoints follow
  the volume, so a volume a hair from the last one's takes other turns from the first, and none can be replayed as
  the level's bisection is. What it holds of the scene's 1.9 ms in the titrations was not split. Drawn to a
  sixty-fourth of a pixel already (Stage 33), a volume stepped to what that shows would keep its answer: a change of
  bits (and of how often a pixel's history starts again), not made here.
- **activity_series' waiting frames** are 5.0 ms of composing (from 10.0), the most left in the eight: not looked
  into.
- **A probe's sweep**: the spectral viewer's probe still reads every nanometre at every frame whatever the time (its
  spectrum is drawn at every frame, Stage 42); in a scene as costly to read as dumas' flask that is milliseconds.
  None of the eight has a probe on its bench.
- The GPU's fixed work (TDD 311 §5 (2)) is the next stage.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 312.1 | `chem_tool study compose`, `make compose-study`: composing's ms and work by a play's mark | built |
| 312.2 | Where composing's time goes (ksp sampled) | done (§1) |
| 312.3 | Kept answers, replayed searches, kept hashes, the colour reader at rest, the images once | built (§2) |
| 312.4 | The scene the same to the bit (tests); records unchanged | done (§4, §5) |
| 312.5 | The gain: composing's work and ms, eight experiments; their census on the GPU against 311's | done (§3) |
| 312.6 | The user's look | signed off (2026-12-09) |
