# Stage 264: over the brim and down the wall (T-LIQ-4)

GAME_SPEC §6 (Overflow), §11 (Over the brim); the roadmap's T-LIQ-4, R-LIQ-4 and R-LIQ-8.

The user asked for this on 2026-12-03: "a thin layer holds above the brim, a low arc; when tension fails, a thin coat runs down the outside until it joins a liquid, or gathers at the vessel's bottom and pours or drips to the next surface".

The user decided on 2026-12-06, after Stage 261:
- Two stages: this one, and Stage 265 for the tray, drawn as puddles on the bench.
- The coat is one rivulet under the spout or the low side, not a sheet all around.

Until this stage, an overflow went at once to an unseen tray. The world had one spill cell, and nothing stood over a brim.

## 1. What changes

### The kernel

`CellMeta` gains two fields:
- `brim` (m³): what an open rigid cell, or a column's top, may hold over its volume. The lab sets it before each step, from the liquid the vessel holds. It is derived, as `stirring` is.
- `spill_to`: the cell's own spill, which is its vessel's coat. When it is −1, the world's spill is used.

`overflow()` changes in two ways:
- It spills what is past `volume + brim` (for a column, `column_volume + brim`).
- It spills to the cell's own spill, or to the world's when the cell has none.

V2 holds a rigid open cell to its volume and its brim. A lab that never goes over a brim saves and digests as before.

### The lab

`lab/surface.hpp` gains the brim's hold: Gibbs' edge with Laplace's first integral (§11).
- `set_brims()` sets each vessel's hold before the step, and lowers it with its turn toward the lip's puddle (Stage 172).
- A vessel's coat (`<vessel>~coat`, a passing cell) is made the first time it lets go.
- Its lengths run down the outside wall at the rivulet's speed (`lab/rivulet.hpp`).
- Each length lands where the rivulet ends:
  - a bath's liquid, when the vessel stands in one;
  - the tray, when the vessel is on the bench;
  - the vessel it stands on;
  - otherwise, the drops or stream from its foot, by Stage 174's `aired`.

### The screen

- The bulge over the brim is drawn as the surface's shape.
- The rivulet is drawn on the outside wall at its width.
- A raised foot's drops are drawn as a lip's are.

## 2. Sources

All three are theory. No measured height of a liquid over a brim was found, and Towell and Rothfeld's and Ataki and Bart's tables were not readable, so the rows are marked design or theory in `data/sources.json` and `docs/DATA_SOURCES.md`.

| What | Source | Held by |
|---|---|---|
| The hold's edge: pinned while `ψ ≤ θ + 90°` | Gibbs; Oliver, Huh and Mason, J. Colloid Interface Sci. 59 (1977) 568, doi:10.1016/0021-9797(77)90052-2 | `test_brim.cpp`: `h = l sqrt(2(1 + sin θ))`, water at 20 °C 3.86 mm |
| A rivulet's flux | Duffy and Moffatt, Chem. Eng. J. 60 (1995) 141; Wilson and Duffy, J. Eng. Math. 42 (2002) 359, eqs. 55-60 | `test_rivulet.cpp`: the small-flux limit against the full `F(ma)` at an upright wall |
| A falling film's speeds (the sheet a rivulet as wide as its wall becomes) | Nusselt; Bird, Stewart and Lightfoot §2.2 | `test_rivulet.cpp`: surface speed 1.5 times the mean |

## 3. What was measured

**The hold.**
- Water stands 3.86 mm over a wide brim.
- A 50 mL beaker (the specific heat bench's dish) holds 6.02 mL over its 74.55 mL to the brim. That 74.55 mL counts its glass, which is in its cell: 11.1 mL.
- `over the brim: a dish filled past its brim ...`: 100 mL poured into it at once leaves 80.57 mL in the cell, its capacity and its hold. The other 30.5 mL runs onto the bench within ten seconds, every quantum accounted for.

**The rivulet's run.** Down a 250 mL beaker's outside it takes 0.54 s at 0.1 mL/s and 0.14 s at 10 mL/s.
- Without the fall's bound, 30 mL/s ran down a 50 mL beaker's 8 cm way in 0.02 s, faster than a fall. With it, the same takes 0.10 s.
- The way first ran across the flat base to the axis. It now ends at the base's edge, the outside's lowest place.

**On the screen** (`over the brim: what runs down a dish's outside as a hand pours past its brim ...`): a bottle held over the dish pours at up to 180 mL/s, falling to 8 mL/s by the sixth second.
- The rivulet is drawn in 842 of 960 frames, 4.9 px wide at the bench's scale, from the dish's brim to its foot.
- Its front moves at most 6.0 px a frame and never goes back up.
- After the pour stops, the pour's stretch runs off in 0.1 s.
- Two findings along the way:
  - A pour lands by bursts, leaving a few steps with nothing over the brim. A length now takes in what comes within a quarter second, so the rivulet is not cut into stretches.
  - The dish's water, warming, lets a few nanolitres over every other step. That is one length, about 50 µm wide, drawn at the least width anything is drawn at (§12.3), creeping down over some 170 s.

**Notices.** Before, the tray's notice ("spilled into the tray") fired every time the tray gained 0.01 g. A rivulet brings it its liquid over seconds, so in dumas it fired 340 times. Now there is one notice as a vessel runs over ("ran over its brim"), and the tray's notice is silent while a coat runs to it.

**Records** (on main after Stages 257, 260, 262 and 266; every session and 75 golden records the same, digest for
digest):
- separate, yield and quota moved within resolution (the most by 3e-5 of one), re-made.
- **dumas** beyond: its water bath stands at its brim, and now holds some 35 g over it (743.7 to 778.4 g of water) that
  before spilled at once; its warming lets a trickle over from then on.
- **ksp** beyond: "Fill it again" fills the burette some 3 mL past its brim. 0.4 mL stands over it; the rest runs
  down its outside and, the burette over flask B, drips from its tip into the flask. "To 10 mL more" waits on flask
  B's volume, so it ends 11 s sooner, the burette having given 2.7 mL less.
- The user approved both re-recorded (2026-12-07).
- **ksp's tutorial** (found by the pre-land: `lab_tests.experiments_e.1`). "Fill it again" said "type 30" with some
  35 mL still in the burette. The 4.5 mL past its top ran down its outside and dripped into flask B, acid that the
  scale never counted: the student's [OH-] in calcium chloride came out 17 % low (13.23 mL titrated for 15.96).
  Before this stage the tray took that excess, unseen. The step now says "type 20": the burette refills to some
  55 mL, as at its first fill, nothing runs over, and the titration gives 15.98 mL. ksp re-recorded again with the
  user's approval (2026-12-07): the refilled burette 53.9 g of water for 62.1, the overflow's notice gone; its
  person-paced time the same (19 min).
- **dumas's pace** (`data/pace.json`, ctest `pace_dumas`): 5043 steps for 4525, the most in a sample 473 for 269.
  Without this stage its worst sample, as the flask dries, is 269 steps (75x), bound by the flask held to its own
  share (`pinned`). With it, two samples there are bound instead by the heat its last acetone takes as it boils
  (`hidden`), the worst 473 steps (46x). The bath stands 35 g fuller, over its brim, so the flask sits deeper in it;
  that it is heated faster there is the likely cause, not shown. Re-made from three surveys of it, the slowest kept.

**L1.** A column's top (a burette's, ksp) may now hold over its column's volume within its brim. L1 had not been told and stopped ksp's strict run. L1 now holds it to `column_volume + brim`, with a self-test.

## Open

- **The bulge is not drawn.** What stands over the brim is in the cell, but the pass draws a vessel's liquid inside its glass: `trace::Inside` is cut by the inside's profile up to the brim. A body over the mouth needs:
  - an edge piece pinned at the brim's outer edge, at the law's arc;
  - its join with the inside's surface.

  For a later stage.
- **Where it lets go.** It always lets go on the screen's right. A beaker's spout, and a turned vessel's low side, where a real one lets go first, are not modelled. A turned vessel's coat is not drawn.
- **A balance's pan.** A vessel standing on a balance lets its coat go to the tray, not the pan, so the balance does not read what runs down.
- **A bulged vessel sealed.** Its hold is then nothing, and what stood over it spills at the step's end.
- **The sheet and the rivulet.** A rivulet as wide as half its wall's round becomes that wall's sheet (Nusselt), and their speeds do not meet at the width where they change over. Only flows of tens of millilitres a second reach it, and the fall's bound binds there first.
- **A trickle drawn at the least width.** A nanolitre-a-step trickle is drawn as thick as anything is (half a pixel and a little, Stage 172), not at its own tenth of a pixel.

## What was done

| Phase | Work | State |
|-------|------|-------|
| 264.1 | The kernel: `brim`, `spill_to`, `overflow()`, V1, V2, L1 (a column's top), save; `chem_tests` (and under the sanitizers) | done (the sanitizers' run at the close) |
| 264.2 | The lab: the hold's law, `set_brims`, the coat, the rivulet's run (no faster than a fall) and where it ends (the outside's lowest place); one notice as a vessel runs over; data rows and gate tests | done |
| 264.3 | The screen: the rivulet and the foot's drops; a person-paced test (a hand's pour past the brim, frame by frame). The bulge: Open | done |
| 264.4 | Records; docs; the commit gate; play-ready; the pre-land; the user's look | |
