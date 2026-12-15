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

The zoom play pass by pass (`make pass-times PLAY=data/plays/zoom.json TURNS=3 FPS=15`: the governor off, each pass ended
and waited for, the frames held to 15 a second; the M3 Pro; the passes' sum, ms, with the lean pass and the corrections
of it), the holds against none:

| Mark | Held: the sum (lean, corrections) | None held |
|---|---|---|
| held at the fit | 6.2 (0.9, 0.2) | 7.6 (1.3, 1.0) |
| held at 1.6x | 7.4 (0.9, 0.9) | 9.3 (1.6, 1.4) |
| held at 2.4x | 6.8 (0.8, 0.2) | 14.1 (5.3, 1.0) |
| settling at 3.8x | 8.6 (1.1, 1.0) | 20.4 (10.9, 6.5) |
| held at 3.8x | 8.4 (1.0, 1.0) | 19.9 (11.0, 5.0) |
| arriving at 6x | 22.0 (1.4, 13.1) | 24.3 (9.1, 5.3) |
| settling at 6x | 16.4 (1.2, 2.6) | 24.3 (9.1, 5.0) |
| held at 6x | 19.2 (1.3, 7.0) | 24.6 (9.1, 4.5) |

The lean pass, the colouring that was a close view's frame (TDD 495 §1), is a millisecond at every view. What is left at
6x is the corrections (the rims settle now, where they were started again) and the full pass's 4 to 5 ms (8,000 pixels
past the records' pool traced again a frame: the next stage's).

### The governor at an arrival

The first governed run held its gain at the marks that hold and lost it where a view arrives: 21.6 ms a frame over the
first 24 at 6x for 14.1, 21.8 for 18.0 at 3.8x, in all three turns. A settled view asks for little now, so its frames keep
the target at any budget and the rays' budget climbs back whole; the closer view, every pixel asking, spent all of it,
and the governor halves it once in ten frames (a cut is judged before the next). It had not shown because the views
before had never let the budget climb.

So **a load grown by a quarter or more begins with as much less of the budget as it is more** (`Governor::frame`'s
`load`: the pixels read by rays, which the host tells already for the limits' levels, Stage 484), and is raised as its
frames keep the target. While the limits are lifted the load is followed by the frames that keep it (`Governor::lifted`),
so that a zoom of several steps counts its last one alone: counted from the fit, a still bottle had its finer picture
back later at 2.4x and 3.8x (found by the levels of the first timing).

A player's governed frame (`GOVERNED=1 TURNS=3`, mean ms over a mark, the middle of three turns; other sessions' builds on
the machine, a load of 11 to 14), the stage against neither rule:

| Mark (tubes in their bath) | The stage | As before |
|---|---|---|
| settling at the fit | 8.5 (the limits' level 2.2) | 8.7 (0.1) |
| held at the fit | 9.7 (1.4) | 8.8 (0) |
| arriving at 1.6x | 13.0 | 15.7 |
| settling at 1.6x | 9.7 | 10.6 |
| arriving at 2.4x | 14.7 | 14.0 |
| settling at 2.4x | 9.8 | 11.6 |
| held at 2.4x | 10.9 | 12.4 |
| arriving at 3.8x | 16.2 | 16.3 |
| settling at 3.8x | 10.1 | 11.5 |
| held at 3.8x | 10.1 | 11.8 |
| arriving at 6x | 14.9 | 14.8 |
| settling at 6x | 12.5 | 13.1 |
| held at 6x | 13.6 | 14.1 |

A tenth to a fifth off the frame from 1.6x to 3.8x, some 4 % at 6x, where the governor spends what the colouring leaves on
the corrections. At the fit the room goes to the picture: the five limits on a ray are lifted there most of the time,
where they never could be (the level in brackets), for a frame up to a millisecond longer. The tubes play (timed before
`lifted`): its close view 12.6 from 15.9, the rest within the turns. The cost play, the nested vessels and the still
bottle (its levels as before): within the turns. No error of the engine's in any run.

The views still over 8.33 ms are not held by the colouring any more: at 3.8x the passes take 8.4 ms at the whole budget
and the player's frame 10.1.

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
- **a view come closer begins with less** (`test_governor.cpp`, O34 (f)): an arrival's first 24 frames 10.5 ms for 12.9 on
  a modelled GPU, a light bench's budget whole again after 40 frames, a load grown by less than a quarter nothing, and
  the growth counted from the last frame kept while the limits are lifted;
- Stage 495's case of the tubes in their bath (`test_work.cpp`) asked for under half the lean steps with the turns: far
  fewer pixels change now (116,000 waits from a million), and it asks for fewer;
- Stage 248's case (a change in a tube of the bath seen close traces only the rays that meet it) now waits for two
  visible changes: its 40 frames met none.

## 6. Phases

| Phase | What | Outcome |
|---|---|---|
| 1 | The keys' causes at 6x, by body and by row (§1) | Done |
| 2 | The colours held; the surface held; the study and the pictures against the truth (§2, §3) | Done |
| 3 | O43, its self-test, the drift (§5) | Done |
| 4 | An index held: measured, left out (§4) | Done |
| 5 | The GPU, turn about with both holds off; the governor at an arrival (§3) | Done |
| 6 | The user's look and the sign-off (2026-12-15) | Done |
