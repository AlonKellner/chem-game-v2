# TDD 134: A taller bench (Stage 134)

GAME_SPEC §13 ("A taller bench"). The user, 2026-12-01, during Stage 102: "The scale of the bench should be larger,
at least 100 cm in height, preferably more"; asked which benches, "Every bench"; "Perhaps some experiments are
allowed different scales, I'll allow it"; "Specific benches are allowed to be smaller, but it's never the default";
"The bench must always have the same width/height ratio which fits the screen. Higher means wider as well". Chosen
next after Stage 102 landed.

## Design

- **The default bench is 56 x 30 squares** (191 x 102 cm; a square stays 3.4 cm), the screen's bench of 1120 x 600 px
  filled at 20 px a square: everything on it drawn at half the old scale, by Stage 102's scale that follows the
  bench (`Ui::Impl::px_scale`).
- **Its shape is the screen's**: a bench's columns are its rows times 28/15, rounded (40 rows: 75 columns). The check
  `bench_shape` (a ctest over `data/benches`) holds every bench to it and to 30 rows at least, unless it says why it
  is smaller (`"smaller": "..."`). The lab itself takes any grid (a test's own small bench), as before.
- **Every bench moves once** (`tools/taller_bench.py`): its grid to 56 x 30 (or its rows' shape); each item's square
  by `(dc, dr)`, `dr` the rows it gained (it keeps its place by the bench's foot: heights are from the foot), `dc` half
  the columns it gained (it stands in the middle); its setup's commands' squares and tubing paths (`x` by `dc`
  squares; `z` is from the foot, unchanged); its tutorial's and plays' `square:c,r` and commands' `at`. A move's
  `by` is relative: unchanged. Stage 102's two benches are made by `tools/columns_benches.py`, which gives them their
  new grids itself.
- **Everything drawn on the bench at its scale**: the small fixed sizes Stage 102 left (a cap, a stopcock's handle,
  a lamp, a plunger's handle, a flame, the readout's marks over an item) scaled by `px_scale`.
- **Signal parts** (asked during the stage, the user chose "One square, big clicks"): a part stays one square, 14 px on
  the screen, drawn small; its ports keep their 12 px click areas, which may overlap a neighbour's (the tests lay parts
  a square apart where they clicked between neighbours).
- **What moves with it**: the session records (the demo's and the pressure's: their commands' squares) are a
  behaviour change of positions, re-recorded with the user's approval and the evidence; the supplies' pictures are
  captured again (their renderer key); the screen's comparisons (O4) and costs measured again.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 134.1 | The migration tool, every bench, tutorial and play moved; the lab's default 56 x 30; `bench_shape`; the tests that name squares | Done |
| 134.2 | Everything drawn on the bench at its scale | Done |
| 134.3 | The sessions (unchanged: no re-recording), the pictures, `make screenshots` | Done |
| 134.4 | Documents, the commit gate and the pre-land, the user's sign-off (2026-12-02: "Approved, land and proceed") | Done |

## Measured

- The sessions (the demo's, the pressure's) reproduce their records digest for digest: positions are not physics.
- The commit gate's fast tier: 378 entries, 590 s summed, 59 s of wall time; none over 10 s.
- `make screenshots`: the demo played through by the host's script on the 56 x 30 bench; O4 on its pictures, at
  most 5 visible pixels in about 20,000 in bodies (Open).

## Found

- **A part's click areas cover most of it.** At 14 px a part's port area (12 px, and the 4 px every handle is
  widened by) holds its middle, and its sensing port's area overlaps its port's. So a press takes the handle whose
  area's centre is nearest the pointer (a sensing port, an outlet, a port; ties as before), the handles of what is in
  hand take no press, and a handle pressed and let go where it was (within 4 px) is a click on the item under it,
  with the same buttons as any click (the right button chooses it; Shift adds it; else it is taken up). Only a drag
  draws a line from a handle. Under a tutorial a handle's press is as before.
- **The bench's centimetres on the screen** (`bench_px_x/y`, `bench_cm_x/z`: where tubing is laid and a carried
  thermometer's stem is drawn) were still at the fixed 11.75 px a centimetre and the stand's unscaled height: now at
  the bench's scale, as Stage 102 made everything else.
- **The tutorials' and plays' `tubing-point:x,z`** are centimetres from the bench's left edge: moved by `dc` squares
  too (`tools/taller_bench.py`, `moved_points`; the siphon's).
- **O9 on a thin tube.** O9 allows one ray in fifty that grazes a rim to land within a thousandth of a pixel of the
  truth's, rather than a millionth. A 6 mm tube's free stretch drawn 3 px across at the half scale is nearly all rim:
  2.2 % of its rays graze (66 of 2964), each still within that thousandth. The tubing sections' test keeps a bench
  of its own of 28 x 15, the scale the allowance was set at.
- **What the screen's tests count shrinks with the glass**: at half scale a body covers a quarter of its pixels, so
  the counts the tests ask for are a quarter (the beams kept over the screen, O12: 354 held, over 250), or sampled
  twice as densely (the next body's bath, the room's cube through a flask). A kept beam saves 18.4 rays a pixel in a
  change of colour where it saved 20: more of the glass is its edges, whose spectra are read in more stretches than
  a record holds.
- **Beams kept by zone while a bottle pours and a flask is stirred** (`kept.2`) save 12.3 % of those traced again at
  the half scale (30,233 against 34,463), where Stage 135 held them to 15 %: the user's choice (2026-12-02), a floor
  of 10 %; Stage 133, landed before, holds it to no more spent (a clear vessel's colour in its shape: a pour's mixing
  reads its pixels again), which stands. Held beams over the screen and the pixels a test samples moved with the glass's area as above (`kept.1`,
  the upside-down bottle's `pour.9`); the divider's tint profile (1.2 mm, a pixel at half scale) is held in pixels on
  a bench of its own at 28 x 15 (`sides_optics.3`). A grab's margin about an item is at the bench's scale (6 px at 15
  rows; a part's a fixed 6): fixed, the margin of a test tube standing in a bath took the bath's middle, and a second
  tube was dropped onto the first (`freezing_point`).
- With Stage 133 merged: the demo's flask read at a pixel's middle against its area (`optics.11`) differs by 1.6 b*
  (held under 1.0 before): a pixel spans twice the glass at half scale, and a later reflection is walked within it;
  held under 2.0. `immiscible_lab.4` fails on main itself (Stage 133's colour tag: a layer cooling by thousandths of a
  degree changes its shape's tag), left to Stage 133's author.
- The full run (every entry, the long tier too): entries over a minute were Stage 130's `alum_lab` (up to 490 s), and
  `controller.4`, `experiments.20`–`22`, `walls.4`, `ghost.1` (90 to 181 s, every entry side by side).
- **The plunger's handle** was drawn at the bench's scale but read at the old one (`plunger_ml_at`): a handle dragged
  to 50 mL set 47.5. Both now at the bench's scale.

## Open

- **O4 at half scale: a few edge pixels settle short of the truth** (`make screenshots`, 2026-12-01, `LAB_O4_PRINT=1`).
  At the demo's pictures 1 to 5 pixels in about 20,000 in bodies are visibly off on the eye metric (at most 14). They
  lie on edges: a flask's foot over the tripod's ring, the stand's rod beside the flask. For each, the CPU's own
  frames in double and in single precision come to the GPU's picture within a few thousandths. The pass is
  faithful to its frames: those pixels, which cover several surfaces at the half scale, stop settling before their
  frames' noise is under what the eye sees. The fix is in the settling (a pixel's history by its own variance, or
  more frames for a pixel of many surfaces): a renderer stage's (Stage 132 is the simulation's speed, not the pass's). One pixel differs otherwise: in the
  infrared picture (4_infrared, (751, 654), the flame's foot) the GPU shows 0.97 0.34 0 where its frames come to
  2.46, a value past the picture's range in one tracer and not the other: to be found.
