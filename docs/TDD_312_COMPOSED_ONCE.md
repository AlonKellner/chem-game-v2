# TDD 312: the scene composed only where something changed

GAME_SPEC §19 (the performance budget, R-GPU-5: 120 fps); the roadmap's T-GPU-5. Stage 311's census (TDD 311 §4 (a),
§5 (1)) found the scene's composing, on the CPU, the whole frame in eight experiments: ksp, redox_titration, Le
Chatelier, activity_series, dumas, vinegar, titration and titration_curve (4 to 12 ms a frame, 11.0 in ksp). This
stage finds where composing's time goes and takes away what was made again with nothing changed.

The scene is the same to the bit (§4): every answer kept is the answer asked afresh, held by tests that compose on a
thread that kept nothing. Two things change that are not the scene's numbers: a stream lands where the scene draws
the liquid's surface (its capillary length stepped as the scene steps it, Stage 165), and a vessel's colour named
for a screen reader (Stage 273) stops sending rays once its name has settled, until anything it looks through
changes. Every digest, record and golden is as it was (§5).

## 1. Where composing's time went

`chem_tool study compose --play FILE` (`make compose-study PLAY=`, new): a census play (`build/census/plays/`, Stage
311) played on the CPU alone, each frame's scene composed as the host asks for it (`Ui::optics`), its milliseconds and
its work (instructions, `lab/work.hpp`) by mark. The screen's clock is the play's frames and this machine's time
within a frame, as the host's; `--still` stands it within a frame, so work compares between versions (what reads for a
share of a frame, the colour reader, reads to its most).

Sampled on ksp's census play (macOS `sample`, 25 s from 40 s in), the base's composing, by what it called:

| Share of composing | What | Why it was made again |
|---|---|---|
| 28 % | `contents::lying`, its `footing_of` (a liquid's edge along the glass: hundreds of arcs) | kept answers for the last 1 to 8 questions; a bench asks round a dozen vessels each frame, and where a stream lands (`lands_at`) asked with the raw capillary length, moving by parts in 10⁵ each step |
| ~20 % | FNV over each body's rows (16 KB of spectra and 12 KB long-wave), for its tags | hashed byte by byte every frame, changed or not |
| 6 % | `Vessel::widest()` | some 65 places along each piece of the outline, several times a vessel a frame |
| 6 % | `Vessel::level()` | a 70-step bisection, its volume table built each time |
| ~30 % | `read_colour` (Stage 273: the vessel pointed at, its colour named) | a 401-ray sweep and up to 1 ms more of rays every frame, settled or not |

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
- **The images made once** (`optics_scene.cpp`): with no screen, sensor display or flame field, the scene's images
  are one empty place, never empty; asked whether there were none as they were empty, they were made again at every
  frame and their revision moved, so a host uploaded them again at every frame. They are made when their key moves,
  or never were.

## 3. What it gained

FILL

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

FILL

## 6. Open

FILL

## 7. Phases

| Phase | What | State |
|---|---|---|
| 312.1 | `chem_tool study compose`, `make compose-study`: composing's ms and work by a play's mark | built |
| 312.2 | Where composing's time goes (ksp sampled) | done (§1) |
| 312.3 | Kept answers, replayed searches, kept hashes, the colour reader at rest, the images once | built (§2) |
| 312.4 | The scene the same to the bit (tests); records unchanged | FILL |
| 312.5 | The gain: composing's work and ms, eight experiments; their census on the GPU against 311's | FILL |
| 312.6 | The user's look | awaiting |
