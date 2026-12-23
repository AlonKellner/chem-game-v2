# TDD 1041: A field-ordered column is one cell with its sedimentation profile, not split; the cell-count invariant CC1

GAME_SPEC §6 "A front kept inside a layer" and "A solution's gradient", §18 CC1. Track T-SEP. Stacked on Stage 909, because the code needs it: 909's link ages and its removed step-splitting.

## Why (the user, 2026-12-23, through the inbox: request after 779, question 884)

The user saw seven cells between two liquids and restated the rule:

> nothing may create many cells to simulate the interaction of two; one cell with a profile, or two layers with a gradient on their link.

Stage 909 cured the fronts between layers. The field split remains (Stages 444 and 508): a layer that its field orders is halved, `SPLIT_ABOVE` on `field_contrast`, until a spun CsCl tube is the top cell plus 32 layers. The inbox answered question 884 with A: the profile of Stage 546, made general.

## What is there

**Stage 546's fronts** (`Simulation::Fronts`, `chem/lamm.hpp`) hold one solute's whole in a column as `lamm::PARTS` (512) shares of equal volume. They are carried by Lamm's equation (Scharfetter–Gummel flux, two implicit stages, L-stable), are saved, and are checked by FR1. The column's layers hold the whole numbers; a front only says where within them the solute lies. They are limited to neutral aqueous solutes under `DILUTE` (1 %) of the liquid's mass, ordered past `FRONT_ORDER`.

**The field split** has these parts:
- `strata.cpp` 3636–3680: the worst layer halved; `front_share = lower_halves`; their link `SETTLED`.
- `grow_columns` (1274, its test at 1323–1338).
- `ordered_as_one` (2292–2303) keeps the halves from merging by likeness.
- `drift_holds` (2304–2318) keeps them from merging by overturn.
- `CellMeta`'s `held_*` fields hold a field's state between steps.

## The design (A)

1. **Every dissolved species keeps a profile.** In a field-ordered column, every dissolved species takes a front, not only neutral dilute ones.
   - **A salt** drifts as its neutral pair. The cation's and the anion's fronts are carried as one, with the pair's buoyant mass, M₊ + M₋ − (v̄₊ + v̄₋)ρ, and the pair's diffusion coefficient, Nernst–Hartley's 2D₊D₋/(D₊ + D₋), so the zero current holds. The sedimentation potential is read from the two, as Stage 444's is.
   - **Liquids** that mix (ethanol in water) take a front the same way.
2. **Concentrated solutes.** Each part's density, activity and partial volume come from the profile:
   - each part's composition is the layer's whole, scaled by each species' share in that part;
   - its density comes from `liquid_density`, its rest exponent σ from `rest_exponents`.
   σ is taken per gap from the step's start (lagged one step, as the column's other fields are). This makes CsCl's gradient form itself (Ifft, Voet and Vinograd 1961), and a dilute solute stays as Stage 546's.
3. **No split.** The field split is removed (`SPLIT_ABOVE`'s field path, `lower_halves` as a split's, `ordered_as_one`, `drift_holds`, and the `held_*` state where nothing else reads it). A column's layers are made by pours, new phases and partings only, and a field-ordered layer stays one cell.
4. **What reads by height reads the profile:**
   - `draw_at` and `Simulation::profile`;
   - the scanner (`lab_centrifuge.cpp`);
   - `graded_of` (the bands drawn graded);
   - `held_by_height`;
   - a bead's isopycnic height, which is the local density's from the profile (T-SEP-11's banding).
5. **CC1 (§18).** A column's cell count changes only by a pour landing, a new phase, a parting or an overturn's merge, never by a front or a field.
   - The step trace gets `Layered{top, cells_before, cells_after, why}` for each change, and CC1 holds each column's count against the entries.
   - Self-test: a corrupted trace in which a count rises with no entry, or with the entry `why = field`.
   - Before 1041.4's removal, CC1 fires on today's field split; that run is the proof.

## The census (1041.0)

**The probe** (a scratch hook, not committed, as 909.0's): a counter at the field split in `stratify` (`strata.cpp`, the
`if (at < n)` block), and after its last `close_up` the most layer cells (the cells under the top that hold anything) any
column reached, printed at exit under `CHEM_CC_PROBE`. Every experiment's strict run (`chem_tool verify ID`), all 113, on
GitHub's runners (`run/stage-1041/7217e8601`, 112 runner-minutes; 2665 s the longest shard).

| Experiment | Most layer cells under the top | Field splits |
|---|---|---|
| isopycnic | 32 | 192 |
| spin_a_solution | 32 | 192 |
| ethanol_rises | 32 | 192 |
| soap | 5 | 0 |
| emulsion | 4 | 0 |
| separating_funnel | 4 | 0 |
| density_column | 3 | 0 |
| divider | 3 | 0 |
| extraction | 3 | 0 |
| oil_and_water | 3 | 0 |
| triiodide | 3 | 0 |
| battery | 2 | 0 |
| electroplating | 1 | 0 |
| iodide_electrolysis | 1 | 0 |
| sedimentation_velocity, sedimentation_equilibrium, settle_or_spin, spin_law and the 95 others | 0 | 0 |

- **Three experiments split by field, and all three run to the cap.** isopycnic, spin_a_solution and ethanol_rises each
  reach `MOST_LAYERS` (32) under the top, made by 192 field splits. Those are the records 1041.4 moves.
- **The other centrifuge experiments do not.** sedimentation_velocity, sedimentation_equilibrium, settle_or_spin and
  spin_law reach no layer cell under the top: each column stays one layer, in its top. They are not expected to
  move by the split's removal, only by 1041.2–1041.3's profiles where their column is field-ordered.
- **Every other column's cells come from pours and partings.** soap, emulsion and the funnels part liquids;
  density_column's are its pours. Their counts are their own, and they split none.
- titration's verify exited 1 in this run; it has no layer cell and no split, and the failure was not looked into here.

## Phases

| Phase | What | Test |
|---|---|---|
| 1041.0 | Census: the benches and experiments that split by field today, with their cell counts; the records expected to move | done ("The census" above) |
| 1041.1 | CC1: the trace's `Layered`, the check, its self-test | done: `test_sedimentation.cpp`, CC1 fires on a corrupted trace and is quiet on a parting; it fires on main's split (below) |
| 1041.2 | Fronts for every dissolved species of a field-ordered column; salts as neutral pairs | the pair's zero current; the Lamm limit at 4,000 g; Mason–Weaver's transient |
| 1041.3 | Per-part density and σ from the profile | CsCl's self-formed gradient against Ifft's (3 %, the source's own limit); a dilute solute as Stage 546's, bit for bit where nothing is concentrated |
| 1041.4 | The field split removed | CC1 green on every sweep; a spun CsCl tube stays one layer |
| 1041.5 | Readers by height read the profile | beads band at their isopycnic height (`test_isopycnic`); drops drawn at a height |
| 1041.6 | The layer-count tests (≥2, ≥16, ≥8 layers) become profile tests at the same sources' limits, written before the runs | as named |
| 1041.7 | Records, pace, docs (GAME_SPEC §6, §18 CC1, §20), CHANGELOG, ARCHITECTURE | `make records` |

## CC1 as built (1041.1)

- **The record.** `StepTrace::layered`, a `Layered{top, cells_before, cells_after, why}` for each change of a column's
  count of layer cells. `strata.cpp`'s `stratify` notes one at the end of each of its parts, and `split_vessel` notes
  one too. So does the lab's gentle pour (`push_surface`, through `Simulation::layers_changed`).
- **Kept between steps.** The record is cleared as a step's trace is taken, not as the next step begins. A command made
  between the steps (a pour laid on, a divider put in) is so in the next step's trace, as its ledger is.
- **A sixth cause, `Divided`.** A vessel split by a partition, each layer sharing with the one beside it (Stage 112).
  The first test run found it, and the lab's gentle pour (a `Pour`), firing CC1 unrecorded.
- **The diffusion part is noted as `Front`.** A layer that diffused away whole lowers the count, which CC1 allows; a
  layer made there would fire.
- **`check_all` passes over the field split until 1041.4.** It runs CC1 with a field's entries allowed
  (`FIELD_SPLIT_KEPT`), so every checked run stays green meanwhile. `check_CC1` itself fires on them.
- **The proof.** A salt column at 4,000 g: CC1 fired once in 200 steps, on the field's split, and on nothing else.

## Records expected to move

These move: isopycnic, spin_a_solution and ethanol_rises (1041.0: the three that split by field); sedimentation_velocity and sedimentation_equilibrium only where 1041.2–1041.3's profiles reach them. Readings beyond resolution go to the approvals list (land first, approve after; Stage 597).
