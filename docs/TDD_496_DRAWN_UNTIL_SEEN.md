# Stage 496: drawn as it was until it moves visibly (T-REN-ZOOM-4)

The track's fourth stage (`docs/roadmap/ROADMAP.md`, T-REN-ZOOM): *keys that do not follow the zoom*. A pixel is
coloured again when the key of what it looks through changes. Until now a key changed when a number changed, by
however little; seen close, more pixels look through the same changing liquid, and a pixel is a smaller length, so a
creeping level crosses its grain more often. Stage 495 made those colourings take turns; this stage asks for fewer.

## 1. What changes, and by how much

The zoom play (`data/plays/zoom.json`: Le Chatelier's three tubes standing in their bath, fitted to 6x), its keys taken
apart frame by frame (`chem_tool study retrace --play data/plays/zoom.json`):

- **The tubes' liquid colour drifts at some two lab steps in three, by 0.012 (1/cm) at the most**: an equilibrium
  following its bath by thousandths of a degree. No index moves. Each change moves the tube's own signature, that of
  the bath it stands in, what its neighbours have behind them, and the tags of the light it sends on: every pixel of the
  bath is coloured again, and half of the beams traced again are the beams that bring that light.
- **The levels creep**, the bath's and each tube's in turn, by a 64th of a pixel (the grain they are drawn to): the
  other half of the beams traced again.

Neither is seen. The whole drift of a hold mark moves the light by less than the eye metric tells apart.

## 2. The rule

**What a vessel holds is drawn as it was last drawn until it has moved visibly from that.** Two things are held, in
the screen's scene alone (`OpticsRoom::held`; the scene the probes read, composed apart, and one made by hand, are as
they are, to the bit):

- **A body's colours** (what its liquid and its gas absorb, a solid's reflectance): until the light's cube root, the
  measure of lightness, would move by more than a 200th at some wavelength over the body's width: 0.2 of L\*, some 0.4
  on the eye metric, where 8 is visible and under 1 is the same picture. All its sets or none. Any other row that moved
  (an index, the glass, a glow, a layered liquid's bands) draws all of it anew.
- **A liquid's surface** (its level, its vortex, its shape): until some part of it has moved a 16th of a pixel, Stage
  445's grain for a thermometer's column (found nearer the truth there than a 64th). All its parts or none; only where the
  vessel stands and is seen as it was; not a layered or a graded liquid's, whose bands are read against its level.

It is held against what is *drawn*, not against the frame before: a drift adds up, and is drawn once it has gone as
far as the limit, however slowly. That is what **O43** says (`lab::check_O43`): a scene composed a thousand times
over with its drawing held lies within the two limits of one composed afresh.

Stage 137 held a body's colour *tag* by 1 % and Stage 431 a heap by a 64th of a pixel in the same way; this is the
same rule for the rest of what lies in a vessel.

**Why not a key in the vessel's own units**, as the track's plan had it: a grain of fixed size in the vessel is
either visible when seen close or no coarser than today's when not. The limit that matters is the eye's, on the
screen; held against what is drawn it needs no grid, so a level that stands on a grid's line does not flicker
between two.

## 3. What it spares

### On the CPU's frames

The zoom play as the GPU steps it (`chem_tool study pass --limits --level 0 --idle --turns --rays 30000 --step 16
--every 1`: the five limits, Stage 495's turns, the governor's lowest budget; every 16th pixel across and down, a mark's
frames summed):

| Mark | Pixels changed: before | the colours held | both held | Walls found again: before | both | Lean steps: before | both |
|---|---|---|---|---|---|---|---|
| held at the fit | 1,268 | 153 | 126 | 16 | 0 | 1,211 | 125 |
| held at 1.6x | 4,957 | 341 | 272 | 0 | 0 | 2,584 | 188 |
| held at 2.4x | 13,769 | 2,303 | 1,785 | 40 | 16 | 3,161 | 1,017 |
| settling at 3.8x | 52,482 | 24,304 | 3,090 | 1,024 | 96 | 8,109 | 1,599 |
| held at 3.8x | 30,706 | 12,079 | 3,151 | 416 | 0 | 4,578 | 1,443 |
| settling at 6x | 107,123 | 71,323 | 9,402 | 4,328 | 800 | 17,104 | 4,960 |
| held at 6x | 61,982 | 46,006 | 10,740 | 2,976 | 400 | 10,059 | 3,626 |

Five changes in six are gone at 6x and nine in ten at 3.8x. Near the fit the colours are most of it; close, the levels
are: a 16th of a pixel is a smaller length there.

**The picture.** Against the same play with nothing held, at the full budget and with no turns: at most 5 of 8,040
sampled pixels are visibly apart at a mark's end (the worst 14.6), all on the rims, where a hair's move of a level
sends a ray elsewhere. Against the truth neither is the better: of the pixels that part by over 1, 24 are nearer it
held and 24 not at 6x, their distances 350.6 and 353.0 in all. A sample four times as dense each way at the fit
(82,944 pixels): 33 nearer held, 30 not, one visible at the most. At the governor's lowest budget, with the turns, as a
player has it: the sampled pixels' distance from the truth in all 338 for 422 held at 2.4x, 315 for 362 at 3.8x, 512 for
558 settling at 6x, 543 for 527 held there: no farther from it, and mostly a little nearer, for the corrections that the
colouring no longer starts again.

### On the GPU

GPU_TABLE

## 4. Measured and left out

**An index held the same way.** Under a bell jar (`bell_jar`, its waiting) the beaker's beams are traced again because
its water's index moves, in 29 of 339 sampled frames: 1.2991 while it boils to 1.3334 once its bubbles have
left, in steps of 1 to 90 ten-thousandths. By estimate (the index's move times the body's width), a ray through a body 300
pixels wide lands within a 16th of a pixel of where it did only for a move under some two ten-thousandths: five of those
steps. The rest are real moves of the picture, so no hold is built; what they cost is spread by the moved pixels' turns
(Stage 464).

## 5. Tests

`native/tests/game/test_rekey.cpp`:

- **a drift over 1,200 steps** (a solution made stronger by a ten-thousandth of itself a step, its level raised by a
  200th of a pixel): O43 at every step; the scene that asks for nothing held is the fresh one to the bit; the signature
  moves 64 times for 227 (44 of them the surface's, 20 the colours', whose strength is stepped already, as its index is); the light at most 0.0008 of its
  cube root from what it is;
- **O43's self-test**: fires on a colour a tenth stronger and on a level a millilitre higher;
- Stage 248's case (a change in a tube of the bath seen close traces only the rays that meet it) now waits for two
  visible changes: its 40 frames met none.

## 6. Phases

| Phase | What | Outcome |
|---|---|---|
| 1 | The keys' causes at 6x, by body and by row (§1) | Done |
| 2 | The colours held; the surface held; the study and the pictures against the truth (§2, §3) | Done |
| 3 | O43, its self-test, the drift (§5) | Done |
| 4 | An index held: measured, left out (§4) | Done |
| 5 | The GPU, turn about with both holds off (§3) | |
| 6 | The user's look and the sign-off | |
