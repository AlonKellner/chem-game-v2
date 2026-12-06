# TDD 246: A dry supply an acid or a base; the cabinet as the bench shows it; what each thing is (Stage 246)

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

## 4b. The user's addition: the cabinet as the bench shows it, and what each thing is

The user, at the first look (2026-12-06): "Each element should look exactly like it would when placed on the lab grid,
including parts. Right clicking a supply cabinet element should show the details of it, but also a description, for
example right clicking a monitor in the supply cabinet should show an explanation about what monitors are and how to
use them."

**What was there**: a supply's box was already its picture by the optical pass at the bench's size (Stage 61, built
ahead by `make pictures`, Stage 93). The parts' boxes (Stage 241) were flat: a swatch of the part's colour and a
letter. The tubing's was a flat line.

**Design**:
- **A part as the bench draws it**: the bench's part code is one lambda, `part_bodies` (`ui_compose.cpp`): its face, the
  timer's strip and time, its lamp, its port and sense port, in the bench's order. The cabinet's boxes call it with
  the part standing on the box's floor, its ports inside the box. Its bodies carry `PANEL_BIT`, as the supplies'.
- **Its size**: 64 px (`part_side()`, the box less 36), all its bodies scaled alike by `ks`. A bench's own square is
  20 px on a 56 by 30 bench: drawn at that size, its face is 14 px and its lamp and ports a few pixels, too small to
  read. A supply is drawn at the bench's size because it is tens of pixels there already. The test holds the
  proportions: the same bodies as a placed part's, each times one scale.
- **The tubing's box**: a `TubingView` of the stock bore (id `cabinet/tubing`) across the box at 55 % of its height,
  wall and glass as laid tubing's.
- **Pictures, as the supplies'**: tracing each box's bodies every frame would cost the pass 11 bodies and their
  spectra's rows. Each part's box is a picture keyed by the renderer, the part and its size (`part_picture_key`).
  `picture_keys` lists `part:<kind>` and `part:tubing`, so `make pictures` (play-ready) builds them ahead.
  `capture_picture`, `capture_pictures` and `follow_pictures` take them as they take a supply's. Until a box has one,
  its bodies are traced live. `paint_parts` paints the part's name under its box alone (and "tubing N mm" while
  laying).
- **What it is**: `data/about.json` (`chem-about/1`, its schema in `schema_tables.cpp`, embedded at build as
  `lab/about_data.hpp`):
  - one text by an item's kind (`kind:monitor`), a vessel's by its glassware (`glassware:burette`), a burner holding a
    lamp's (`kind:lamp`), a condenser's (`kind:condenser`; `about::key_of`);
  - each says what the thing is and how it is used on this screen (the texts checked against GAME_SPEC: leads from
    a jack to an electrode's top, the supply's "set volts" and "set amps", a lamp's power in its readout).
- **The right button**: on a supply it chooses it, as it did (§13.1: no hand), and sets `about_of`. On a part's box or
  the tubing's it now chooses nothing and takes nothing in hand. The readout adds a "what it is" row and the text,
  wrapped. `about_of` is cleared by any press. The idle readout names the gesture.

**Bit**: the screen alone. No digest, record or session moves; the optical scene gains the cabinet's bodies only
where a part's picture is missing.

**Tests** (`test_cabinet_tabs.cpp`):

| Test | Holds |
|---|---|
| about: every thing a cabinet can hold has a description (Stage 246) | every palette entry, every bench's item, every part and the tubing have a text; `kind:vessel` (the fallback); no entry names nothing |
| about: the right button on a cabinet's part, its tubing or a supply shows what it is (Stage 246) | the monitor's text in the readout and nothing in hand; the tubing's; a supply's details and its text; a left press clears it |
| cabinet: each part's box holds the part as the bench shows a fresh one (Stage 246) | timer, monitor, alarm, controller: the same bodies as a placed one's, each times one scale over 2; the tubing's box a body; every part listed in `picture_keys`; captured, no body and one picture |
| schema (Stage 143, extended) | `data/about.json` against `chem-about/1` |

Tests moved by the cabinet's bodies (each now counts the bench's alone): `test_tubing.cpp` (sections right of the
cabinet), `test_thermometer_lab.cpp`, `test_syringe_lab.cpp`; `capi_c_smoke`: the cup is body 0 and the first
rectangle, the cabinet's after it. Capturing every picture there would cost about 13 s of the CPU, past the fast tier.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | `ph_in_water`, its cache and count; `ItemView::ph_in_water` from a supply's template | done |
| 2 | `themes::of` by it; withheld pH: no acid or base | done |
| 3 | tests; docs (GAME_SPEC §13.1, CHANGELOG, ARCHITECTURE) | done |
| 4 | the user's addition: parts and tubing drawn by the pass as pictures; `data/about.json` and the right button; tests; docs | done |
| 5 | records unchanged (sessions, golden records, times); gate; play-ready, pre-land | |

## 6. Open

- **A slaking that is rated, not a dissolving**: magnesium oxide and magnesium nitride react with water to the
  hydroxide (pH about 10.3 on a sheet), but those reactions are rated (`magnesium_nitride_hydrolysis`). So they read
  7.0 and are neither. Taking every rated reaction into the flask would let a metal's corrosion and a malachite's
  decomposition run too. A reaction would need to say it belongs to a sheet's flask.
