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

(filled as the phases close)

## Open

(filled as the phases close)

## What was done

| Phase | Work | State |
|-------|------|-------|
| 264.1 | The kernel: `brim`, `spill_to`, `overflow()`, V2, save; `chem_tests` (and under the sanitizers) | |
| 264.2 | The lab: the hold's law, `set_brims`, the coat, the rivulet's run and where it ends; data rows and gate tests | |
| 264.3 | The screen: the bulge, the rivulet, the foot's drops; the smoothness sweep's rows | |
| 264.4 | Records; docs; the commit gate; play-ready; the pre-land; the user's look | |
