# TDD 302: the shadow lab, part 3: experiments that compare a pair (T-KNOB-3)

The user's plan (2026-12-08): "a live shadow lab: measure the gaps first", in two modes (Stages 300 and 301), then
experiments that use it. Stage 300 measured the gaps (`docs/TDD_300_SHADOW_LAB.md` §1). This stage builds three
showcases on them: combustion (a fourfold gap), freezing (supercooling, there or not) and the thermometer's lag.

The user's choices for this stage (2026-12-08):

- **The exhaust knob: "Cooled to the flask".** With it off, a spirit burner's gases give their heat to the vessel over
  it, cooled to its floor's temperature, before they leave. This is a kernel change, conducted hot to cold, so the
  second law holds. The steam's heat of vaporisation still leaves (1235 against 1367 kJ/mol).
- **"New entries".** Three new experiments, each a pair from the start and shown side by side. Their tutorials and
  reports read both labs. The experiments they pair, and those experiments' golden records, are as they were.

**A lab that is set no new knob behaves as before.** Every session, golden record and digest is the same. Nothing
changes unless H10 is off or a bench says `"show"`. The burner's account is saved but never digested.

## 1. What it adds

- **The exhaust** (GAME_SPEC §6; `Edge::exhaust`, `World::set_exhaust`, `Simulation::exhaust`).
  - A mouth may name an edge from its `a` to a colder cell. A gas that leaves `a` across the mouth first gives that cell
    the heat its enthalpy carries over that cell's temperature, along the edge, as heat alone. The gas may leave by the
    exchange (`exchange_gases`) or by the gas tree's equalising (`equalize`). It then leaves with the rest.
  - The energy out of `a` is what it was. T1 holds the heat to hot-to-cold; the gas's own enthalpy is unchanged by
    where it went.
  - It does nothing where:
    - the cell is no colder than `a`;
    - the cell is a reservoir;
    - the edge is held off for the process at work (K0).
  - Between steps it is set. An edge that does not meet `a`, or the mouth itself, is refused.
- **H10 `burner.exhaust`** (GAME_SPEC §13.19; `data/knobs.json`; joined to the presets `no_losses` and `textbook`).
  - Off, a spirit burner's air edge exhausts along its edge to the vessel's floor (`set_exhausts`, in `set_knobs`).
  - Where that vessel's wall is massless (H2 off), it exhausts along the massless wall's edge from the zone to the
    vessel's column that has the most conductance. The ring is held off for Heat, so heat given to it would stay
    there. That was the first build's mistake: the ideal water took no more than before.
- **A spirit burner's account** (GAME_SPEC §13, A spirit burner; `follow_spirits`). Since the burner was made, it
  keeps:
  - what its burning released (the table's heat of its vapour burnt to steam, from its zone's extents);
  - what crossed to the vessel over it (along every edge from its zone to a cell of that vessel);
  - its plume's and its light's.

  These are the quantities `released_kj`, `vessel_kj`, `plume_kj` and `light_kj`. They are saved as `spirit_heat` and
  never digested.
- **Reports read both labs** (GAME_SPEC §13.20; `LabView::ideal`, `notebook.cpp`).
  - `ideal.flask.celsius` reads the ideal lab's quantity.
  - A notebook function on `ideal.x.y` reads the ideal lab's notebook. Each call reads one lab's notebook.
  - With no pair, the quantity "has none now", as a quantity not there yet is, so a tutorial's check at load passes.
  - An item named "ideal" is read as itself.
  - The report's picker offers the ideal lab's items after the real lab's, as `ideal.flask` (D21's reach:
    `test_report_goals.cpp` reads `ideal.` names as such).
- **A bench opens as its pair says**: the bench's `shadow` `"show": "ideal" | "both"`. It is applied at `Ui::open` and
  at `begin`; a resume point's own choice comes after it.
- **The experiments**, each played to its end by keys alone (`chem_tool verify ... --modes strict,person,free,keys`):

| Experiment | The pair | What the report reads (strict run) |
|---|---|---|
| `combustion_ideal` | `no_losses` | Of what each burner released: the real flame gives the flask 23.9 %, its plume 32.4 %, its light 22.2 %, and the rest (its gases, its wick, its own parts) 21.5 %. The ideal flame gives the flask 91.0 %. The ideal water gets 84.1 % of the table's 1367 kJ/mol. The steam's vaporisation (9.7 %) is the largest part of what it lacks; boiling the fuel at the wick and warming the burner take the rest |
| `freezing_ideal` | K3 off | The real water's lowest is −9.8 °C (its first crystal is random: −4.4 °C in `freezing_point`'s run); the ideal water's lowest is 0.00 °C, and it freezes there |
| `thermometer_ideal` | H8 off | Ten seconds in water at 60 °C, the real thermometer reads 49.1 °C and the ideal one 59.8 °C (in its first second, the real one even dips as its glass widens first) |

## 2. Tests

- `chem_tests`:
  - `test_exchange.cpp`: the exhaust against its closed form. Gas by gas, the cold cell gains the enthalpy each gas
    carried at the zone's temperature less at its own. The zone gives what it gave without an exhaust; the air takes
    the rest. A colder zone gives nothing. The setter's refusals.
  - `test_sweeps.cpp`: the masked sweep draws random exhausts. Over 2000 worlds, 538 transfers of exhaust heat, and every
    invariant holds.
- `lab_tests`:
  - `test_knobs_heat.cpp` (H10). With no losses the flask takes all but a tenth of what the burner released: 90.8 %,
    against 77.4 % with the exhaust hot and 23.8 % as it is. The account adds up and is saved and loaded with the lab.
    H10 set on is a lab with none, digest for digest.
  - `test_shadow.cpp`: the ideal lab in an expression and in its notebook, refused mixed; "has none now" with no pair;
    "show".
  - `test_settings.cpp`: the presets' heat count (six in `no_losses`).

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | The user's choices (the exhaust, new entries) | done |
| 2 | GAME_SPEC §6, §13 (the account), §13.7, §13.19 (H10), §13.20 | done |
| 3 | The kernel's exhaust, its closed form, the sweep | done |
| 4 | H10, the account, `ideal.` in reports, `show` | done |
| 5 | The three experiments, played in every mode; their records and times | done |
| 6 | Docs, the gate, chem_tests under ASan | done |
| 7 | The user's look | open |

## 4. Open

- Seeding (supersaturated acetate under K3) was measured in Stage 300 and is not made a pair here: the user's
  choice was three new entries, and freezing shows the same barrier.
- Each reason's share across every experiment (the roadmap's attribution, R-KNOB-5) waits for T-KNOB-4.
