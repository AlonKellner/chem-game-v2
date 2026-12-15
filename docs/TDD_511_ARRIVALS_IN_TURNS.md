# Stage 511: a view come to rest is traced in turns (T-REN-ZOOM-5)

The track's fifth stage (`docs/roadmap/ROADMAP.md`, T-REN-ZOOM). It was planned as *the kept beams in the vessel's own
frame*: a store of beams keyed by vessel, so that a zoom or a pan traces nothing it has already traced. Measured, that
store would have bought one frame of an arrival. What an arrival at a closer view cost was three other things, and the
stage is those. All times are on the M3 Pro, the zoom play (`data/plays/zoom.json`: Le Chatelier's three tubes standing
in their bath, from the fit to 6x).

## 1. What an arrival cost

1. **Every pixel traced in one frame.** A zoom leaves each pixel the picture carried from where it stood, and no beam.
   At rest all of them were traced at once: 254,000 at 6x, a frame of 61 to 102 ms. One frame, whatever is kept.
2. **Records given twice.** The pool of kept beams holds 381,000 records (384 MB). Each rectangle of rays had a record
   for each of its pixels, but a pixel in several rectangles is stepped by the first alone. Three tubes standing in a
   bath asked for 598,000 records for some 254,000 pixels; the rectangles past the pool had none, and 8,000 of their
   pixels were traced again at every frame, for as long as the view stood (the full pass's 4 to 5 ms at 6x).
3. **A budget nobody had asked for.** At rest a view asks for almost nothing, so its frames keep the target at any rays'
   budget, and the governor raised it back to 300,000 points. The next view's first frames then spent all of it: 9 to
   29 ms of corrections a frame at 3.8x.

## 2. The rules (GAME_SPEC §12.3)

- **A view come to rest is traced in turns**: 12,288 pixels a frame, by how many are left. Until its turn a pixel shows the
  picture carried, 32 frames at the most. (`arrived`, `arrived_turn`.)
- **A pixel has one kept record** (`chem_godot::KeptTiles`). The records are given to the tiles of the screen (8 by 8
  pixels) that the rectangles lie over, each tile once. A tile keeps its place while anything lies over it, so a vessel that
  grows or moves no longer moves the records of those after it. **O44.**
- **A budget nobody asks is not raised.** The host reads back what the frame's pixels asked, without waiting for it (some
  frames late). Frames that asked for under four fifths of the budget raise nothing. A budget that holds nothing back
  counts as whole for the limits on the rays (Stage 484): they may be lifted under it.
- **Nothing is judged by a view still arriving.** See §3.
- **The budget's floor is 15,000 points**, from 30,000. At 6x the passes keep the target at some 20,000 to 25,000.

## 3. What the first timing got wrong

With the first four rules the arrivals were quick and the 6x view then settled *worse*: 12.2 ms a frame for 9.3. Frame by
frame: in the arrival's last frames the governor cut the budget, 96,000 points to 67,000. It judges a cut by the frames
after it, and those were the settling's first, dearer by themselves (13 ms where the arrival's took 9). The cut seemed to
have bought nothing, so it was taken back and held for 120 frames, at 67,000 to 120,000 points and 12 to 25 ms a frame.

A view arriving is a load of its own, so its frames may lower the budget, and nothing is judged, held or raised by them.

## 4. Measured

A player's governed frame (`make pass-times PLAY=data/plays/zoom.json GOVERNED=1 TURNS=3 WITH="LAB_ARRIVED_TURNS=0,LAB_RAYS_ASKED=0"`),
the middle of three turns, mean ms over the mark. Both have the new pool and floor; both have Stage 502 (the
composing's cost), without which the CPU's part hides the passes at the middle views. The frames in which the play
takes its picture (some 50 ms, one a "held" mark) are left out.

| Mark | The stage: mean (worst frame) | Neither turns nor asks |
|---|---|---|
| held at the fit | 6.7 (28) | 6.9 (39) |
| arriving at 1.6x | 9.8 (16) | 10.3 (27) |
| settling at 1.6x | 6.4 | 6.1 |
| held at 1.6x | 6.5 | 6.0 |
| arriving at 2.4x | 8.6 (14) | 10.8 (28) |
| settling at 2.4x | 6.7 | 6.2 |
| held at 2.4x | 7.1 | 6.3 |
| arriving at 3.8x | 8.3 (22) | 11.3 (50) |
| settling at 3.8x | 7.8 | 7.9 |
| held at 3.8x | 7.0 | 6.6 |
| arriving at 6x | 9.3 (31) | 19.2 (77) |
| settling at 6x | 8.4 | 9.8 |
| held at 6x | 8.2 | 10.2 |

One of the three turns was slower at 6x (settling 10.2, held 11.0): there the settling began at 64,000 points, and raises
tried late in it were kept for some ten frames before they were taken back.

**The pool**, pass by pass (`FPS=15`, the governor off): a pool of 1,000 MB, large enough for every rectangle's records,
took the full pass at 6x from 4.1–5.1 ms to 0.4, and 8,300 pixels traced again a frame to some 300. One record a pixel
does the same in the 384 MB there are: 0.4 ms, the same 313 to 365 pixels.

**The cost play** (settled, a vessel carried, poured, stirred): the turns and the asks change nothing beyond the turns'
range, but settled 5.1 ms for 4.9. No error of the engine's in any run.

**What it gives up.** A view settles later: until its pixels ask for under 30,000 points, at 3.8x 76 to 104 frames for 42,
at 2.4x 50 to 58 for 42 to 46, at 1.6x as before. The rays are the same; fewer of them are spent a frame. At 6x neither
version comes to that within the play's 214 frames, for the lab changes the bath's contents every half second.

**The picture.** Pictures 1, 7, 15, 30 and 150 frames after the arrival at 6x: the carried picture and the traced pixels
lie beside each other with no seam.
Settled, the screenshots' fifteen views against the truth (O4): 36 pixels visibly off in all, 30 with Stage 496's
tree the same hour, 38 in the record; which of the boiling flask's views hold them changes from run to run, so the
record is over by a pixel or two in some views in both trees.

**A crash, found by the screenshots.** The totals were read back through a pointer to the lab. One freed before they
came was called through it, and the engine crashed; a game closed at that moment would have. They are told by the lab's
id and the method's name now, which the engine looks up when they come (`test_host_smoke.gd`).

## 5. Left out

**The store of beams by vessel.** With an arrival in turns, what it would spare is some ten frames of a share of one pass,
for a second store of records with its own keys, resolutions and eviction. Not built.

## 6. Open

- **Dots on the glass seams seen close.** A pixel on a seam whose corrections have had one or two batches (16 bands of the
  spectrum each) shows them at their whole weight: black, cyan or orange. At the whole budget they are nearly gone after
  150 frames, at the floor's they are plain. They are in Stage 495's and 496's pictures too; with fewer rays a frame they
  stay longer. Proposed as T-REN-ZOOM-8: a first correction shown for what it weighs, judged against the truth.
  (Stage 517: not so. They were two faults of arithmetic, and are mended: `docs/TDD_517_FALSE_LIGHT.md`.)
- **A lone slow frame where what a vessel holds is drawn anew**: 27 to 30 ms at 6x, 15 at 3.8x, once in some 50 frames
  (Stage 496 made them rare; each still colours or traces its pixels in one frame). T-REN-ZOOM-9.
- **An arrival's first frame**: 14 to 31 ms. Every pixel is stepped once to take up the picture carried.

## 7. Tests

- `test_kept_tiles.cpp`: **O44** over random rectangles coming, going and moving, on screens of even and odd size, with a
  pool that holds them, one that does not and one of nothing; its self-test; the tubes at 6x fit the pool where a record a
  rectangle did not, and a rectangle that grows moves no other pixel's record; the shader's tile is the table's.
- `test_governor.cpp` (O34 (g)): a view at rest leaves the budget where its last frames held it (raised unasked, it goes
  back to its ceiling), and the next arrival's first 24 frames are under 0.6 of what they were; asked for or not told, it is
  raised as ever. A cut made while a view arrives is not judged by the settling after it: 9.2 ms a frame on a modelled GPU
  for 11.1 judged across the two.

## 8. Phases

| Phase | What | Outcome |
|---|---|---|
| 1 | An arrival's frames taken apart (§1); the store by vessel weighed and left out (§5) | Done |
| 2 | One record a pixel, O44 | Done |
| 3 | Arrivals in turns; the asks read back; the budget not raised unasked; the floor | Done |
| 4 | Timed; the settling at 6x found worse, its cause, the rule for an arrival (§3) | Done |
| 5 | The user's look and the sign-off (2026-12-15) | Done |
