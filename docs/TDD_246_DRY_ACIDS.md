# TDD 246: A dry supply an acid or a base (Stage 246)

The user's choice of the next stage after 241 (2026-12-06): "Dry acids and bases in tabs". A dry solid is an acid or a
base by the pH of a little of it dissolved in water. That pH is worked out once per supply when the bench opens, never
during play, so potassium hydrogen phthalate shows under acids and sodium carbonate under bases. GAME_SPEC §13.1
(Supplies: its tabs).

**Bit:** no lab behaviour moves: every digest and session record stays as it was. The cabinet's acids and bases tabs
alone take more supplies.

## 1. What was there (Stage 241)

- `themes::of` put a vessel holding something under acids at `ItemView::ph` <= 5 and under bases at >= 9. Past the
  activity model's range it used the free `hydrogen_ion` against `hydroxide_ion`.
- A dry powder has no liquid, so no `ph` and no free ions: KHP, sodium carbonate and chalk were materials alone.
- Dissolving a salt's crystals is a rated reaction (§7 surface law, `dissolves_by_transport`, Stage 57), not a fast
  one. So the step's speciation of a solid in water dissolves nothing until time passes.
- A supply's view is its template's item (`Lab::view`, Stage 61). A template is built once and shared by every lab of
  the process holding the same supply on the same tables (Stage 188), behind its own `viewing` lock.

## 2. Design

- **The flask** (`Lab::Impl::ph_in_water`, `lab_views.cpp`):
  - A supply that holds no liquid and no dissolved species, but some solid, has its solids scaled together to 1 g.
  - They go into 100 g of liquid water, the cell's energy its enthalpy at 298.15 K (`chem::energy_at`).
  - That cell is solved by `chem::equilibrium_open` over the lab's reactions of the equilibrium law, plus each surface
    reaction whose solid dissolves by transport (a crystal's dissolving: at its balance in a flask left to stand).
  - Its pH is `chem::ph` of the answer's quanta at the answer's temperature (1 g of sodium carbonate warms the flask by
    0.6 K).
  - None where the solve does not converge or the pH cannot be read.
- **Why 1 g in 100 g**: a supplier's safety sheet states a solid's pH at 10 g/L (20 to 25 C). That is the number a
  chemist checks, and it is dilute enough to sit inside the activity model's range.
- **Once**: `in_water`, by the item's cell's revision, beside Stage 161's `speciated`.
  - `Lab::view` asks it where it makes a supply's view from its template, under the template's lock.
  - A template's cell never moves, so this is once for each supply in the process. A second lab of the same bench
    finds it already worked out (Stage 188's shared templates).
  - `lab::dry_ph_solves()` counts the solves, so a test holds the "once".
- **The view**: `ItemView::ph_in_water`, only on a supply without `ph`. It is not state: no save, digest or record
  reads it.
- **The tabs**: `themes::of(item, ph)` takes `ph` where the liquid has none, with the same thresholds (5 and 9).
- **Withheld pH**: where the open file's limits withhold pH (§13.10, Stage 214), the tabs would tell what the readout
  hides. So `of(item, false)` gives no acid and no base, and those tabs are not shown. This holds for Stage 241's liquids
  too.

## 3. What it gives (the free lab's dry supplies, and the author's palette)

Each beside a supplier's sheet value at 10 g/L as commonly quoted. These are typical figures recalled for comparison,
**not fetched or verified against a source**, and no data or code was changed by them. The test's ranges are
deliberately wide: they hold the model's answer where it is, and the tab, not the digit, is what matters.

| Supply | pH in water | Sheet | Tab |
|---|---|---|---|
| potassium hydrogen phthalate (`khp`) | 3.99 | 4.0 | acids |
| potassium alum | 3.90 | 3.0 to 3.5 | acids |
| copper sulfate pentahydrate | 4.90 | 3.5 to 4.5 | acids |
| ammonium chloride (`ammonium`) | 5.13 | 4.5 to 5.5 | neither |
| sodium chloride (`salt`) | 6.99 | 7 | neither |
| sodium bicarbonate | 8.11 | 8.3 | neither |
| sodium acetate (`acetate`) | 8.80 | 7.5 to 9.0 | neither |
| tetraamminecopper sulfate | 9.40 | (ammonia given off) | bases |
| calcium carbonate (`chalk`) | 9.91 | 9.5 to 10.2 | bases |
| magnesium hydroxide | 10.38 | 10.3 | bases |
| sodium carbonate (`soda`) | 11.30 | 11.3 to 11.6 | bases |
| calcium hydroxide | 12.47 | 12.4 | bases |
| malachite, metals, copper oxide | 7.00 | (insoluble) | neither |

Ammonium chloride and sodium acetate land just inside the "neither" band: a weak base's and a weak acid's salts. The
thresholds stay Stage 241's.

## 4. Tests (`native/tests/game/test_cabinet_tabs.cpp`)

| Test | Holds |
|---|---|
| a dry supply is an acid or a base by 1 g in 100 g of water (Stage 246) | each free-lab dry supply's pH inside its sheet's range; KHP an acid; soda and chalk bases; salt, bicarbonate, acetate, ammonium chloride and malachite neither; no supply has both `ph` and `ph_in_water` |
| worked out once (Stage 246) | 20 frames and views solve nothing again; a second lab of the same bench solves nothing |
| withheld pH (Stage 246) | `tab:acids` and `tab:bases` shown on the free lab, not shown with `{"instruments": {"ph": false}}`; no supply an acid or a base |
| the palette (Stage 241, widened) | an acid or a base by a dry pH is outside 5 to 9 as a liquid's is |

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | `ph_in_water`, its cache and count; `ItemView::ph_in_water` from a supply's template | done |
| 2 | `themes::of` by it; withheld pH: no acid or base | done |
| 3 | tests; docs (GAME_SPEC §13.1, CHANGELOG, ARCHITECTURE) | done |
| 4 | records unchanged (sessions, golden records, times); gate; play-ready, pre-land | |

## 6. Open

- **A slaking that is rated, not a dissolving**: magnesium oxide and magnesium nitride react with water to the
  hydroxide (pH about 10.3 on a sheet), but those reactions are rated (`magnesium_nitride_hydrolysis`). So they read
  7.0 and are neither. Taking every rated reaction into the flask would let a metal's corrosion and a malachite's
  decomposition run too. A reaction would need to say it belongs to a sheet's flask.
