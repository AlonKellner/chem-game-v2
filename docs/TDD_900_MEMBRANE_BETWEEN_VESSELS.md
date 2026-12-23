# TDD 900: a membrane between two vessels: the thistle-funnel osmometer (Stage 900)

T-Y1-3, part 4. Stacked on Stage 882 (a membrane's own solutes, Visking) and 785 (the membrane in a split vessel). The
inbox's q518 (2026-12-23), provisionally on the user's behalf: Q1 C, one mechanism, a vessel whose mouth is a membrane
set into another vessel's liquid, the funnel first and the bag on the same link later. Sucrose's own activity is Stage
850's (its Pitzer terms): merged in once it lands.

## 1. The link in the World

- `CellMeta::Mouth { int32_t into = -1; double height, area; Divider membrane; }` on the inner vessel's top: the outer
  column's top, the mouth's height over the outer's floor (m) and area (m²), its membrane (785/882's terms). On the top,
  not the layers: L2 holds a layer's divider to a split vessel.
- `Edge::membrane`, `LinkKind::Membrane`: PHASES_LIQUID, never a gas path. `World::set_mouth`, `connect_mouth`,
  `untie_mouth`; `set_age` takes a membrane edge.
- Every inner cell joined to every outer cell ahead of time, as `link_sides` does (at most 33 × 33): `find_columns`
  builds `Mouths` from `links(LinkKind::Membrane)`; `link_mouths()` from `grow_columns` (before the step's flows) and
  `tie_mouth`.
- Each consumer: closure none (conduits alone); circuit.cpp's column-path test skips a membrane edge (no current this
  stage); heat only on the facing pair (A over the two half-layers and the membrane's slab); L2 unchanged; the lab's
  `face()` skips it (not PHASES_NONE); `split_vessel` refuses a linked vessel; the save: `membrane` on an edge and
  `mouth` on a top, each `.when(...)` and since 900.

## 2. The crossing

`Simulation::across_mouths()` at the end of `stratify()`, after `sideways()`, under `Process::Column` (K0: held off in
either column or the edge, nothing). The per-pair crossing pulled out of `sideways` into `native/core/src/membrane.cpp`,
each piece a verbatim lift (the split vessel's bits pinned by a test written before the move): the sums, σ_eff, the
half-way and room caps, the water's parcel with its drag, the solutes (slab, P_s, held).

- The facing pair: the inner's lowest wet cell; the outer's cell whose span holds the mouth's height (above its surface:
  dry, nothing).
- dp = p_out − p_in: the outer's head over the mouth's height to its surface, the inner's over its own floor (the
  membrane) to its surface, each by its own top's field and gradient, plus each top's pressure (the room's when open).
- Its stiffness by each column's own area at its surface (a funnel's stem, not its bell's mean).
- The weight: each column's potential before and after, booked to gravity's reservoir (T2 then checks the direction).
- Knobs: `Ideal::Osmosis` on the inner's top, σ 0 (water by dp alone); `Ideal::Diffusion`, no solute.

## 3. Invariants (§18)

- **L3** (structure): an open membrane edge joins a linked inner's cell to its outer's; never a column or side edge;
  PHASES_LIQUID alone; two different tops, neither split nor frozen; height within the outer, area and L_p above
  nought. Self-tests: one within a vessel, one to a third vessel, one left open after an untie.
- **OS1** (direction): every crossing recorded (`MouthCrossing`), its activities the before-state's, its drive above
  nought the way the water went, within half the way. Self-tests: a reversed crossing, a falsified activity.

## 4. The lab

- `thistle_funnel` glassware (a bell at its base, a long narrow stem; its source), standing stem up, its floor the open
  bell (a token lip).
- `{"do": "tie", "item", "membrane"}` and `untie` (`Item::membrane`, saved); a bench item's `"membrane"`. `stand` gains
  `at_mm` (`Item::lift_cm`, clamped): the mouth under the outer's surface. Lift 0 keeps every lab computation as it was.
- `set_mouths()` after `set_heights()` each step ties the kernel's link when anything changed.
- A new bench `data/benches/osmosis.json` (not the cabinet's menus: no session moves).

## 5. Phases

| Phase | What | Test |
|---|---|---|
| 900.1 | the pinning test, then `membrane.cpp` out of `sideways` | split vessels' bits over N steps, BW30 and Visking |
| 900.2 | Edge, LinkKind, Mouth, the World calls, the save | `test_links.cpp`; a save round trip |
| 900.3 | Mouths, link_mouths, tie_mouth; circuit, refusals, heat | |
| 900.4 | across_mouths: the pressures, the weighing | |
| 900.5 | L3 and OS1, self-tests | |
| 900.6 | kernel tests: at rest ρgΔh = (RT/V_w)Δln a within 2 % (σ 1); Visking rises and falls back; the knob off | |
| 900.7 | the lab: glassware, tie, at_mm, set_mouths, the bench, the schema | |
| 900.8 | GAME_SPEC §6 and §18, DATA_SOURCES, records (none should move) | |
