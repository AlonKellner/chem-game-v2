# TDD 269: the physics knobs, part A (T-KNOB-1)

GAME_SPEC §13.19. The first of the physics knobs' stages (the roadmap's T-KNOB-1, R-KNOB-1..3;
`docs/roadmap/FEATURE_KNOBS.md`), on the foundation T-CORE-8 laid:
- 266: the step's parts and masks along edges and in cells;
- 267: links by kind;
- 268: cells by role.

The user's choices (2026-12-06):
- all of T-CORE-8 first;
- rows in the inspector and the settings, held in a published level and open in the free lab and the player's own;
- the plan, approved: part A the pipeline and the first knobs, B kinetics and mixing, C walls, heaters and presets.

**A lab with no knob set behaves as before.** Every session and every golden record but two is the same, digest for
digest. bell_jar's and torricelli's digests moved, with every reading within its resolution. Their records were made
again, because of a fix to the pump's work (§3).

## 1. What this stage adds

- **The catalogue**: `data/knobs.json` (`chem-knobs/1`, its schema `data/schema/chem-knobs-1.json`), embedded at
  build, read by `lab/knobs.hpp`.
  - Each knob has an id, a code, a kind, when it may change, what it acts on, a label, and what off means.
  - It holds no numbers, so no `data/sources.json` entry is needed.
- **The six knobs**:
  - H1 `loss.room`;
  - H7 `stir.heat`;
  - M4 `exchange.diffusion`;
  - M5 `exchange.buoyancy`;
  - W2 `pump.efficiency`;
  - W3 `safety.burst`.
- **Where a knob is set**:
  - a bench's `knobs` and an item's `knobs`, in the strict format;
  - the `knob {id, on, item?}` command, journalled like any command.
- **The resolver** (`Lab::Impl::set_knobs`) runs last at the step's head, after every pass that sets the world.
- **The screen**:
  - the inspector: the bench's knob rows under its rules, and a chosen item's own rows behind its "knobs" button;
  - the settings: the lab's knob rows under its rules, held in a published challenge.

## 2. Decisions

**A knob never writes state.**
- Off is either:
  - a process held off along an edge, using Stage 266's masks (H1 holds Heat, H7 holds Work); or
  - a value the lab already sets each step, at its limit: the mouth's diffusion coefficient 0 (M4), its buoyant flow 0
    (M5), a running pump's efficiency 1 (W2), the glass's burst at infinity (W3).
- So every invariant reads what it read before. H1 and H7 also fall under K0, since their masks are in the trace.

**Resolution: the item's own knob, then its bench's, then on.**
- What is kept is what differs from on:
  - a bench keeps only the knobs that are off;
  - an item never keeps an "on" where its bench is on too.
- So "every knob set on" saves and digests as no knob at all, whether set at the bench, at an item or by the command
  (tested).
- An item's "on" under a bench's "off" is kept: one beaker can lose heat while the rest of the bench is adiabatic. A
  bench knob set on again drops its items' "on" for that knob, which now say nothing.

**The masks are resolved at the step's head, never in the command.**
- A command may run while the world is mid-step (after a pour, say), and the world refuses a mask then.
- So the command marks the lab `knobbed` and bumps the knobs' revision. The next step's head sets the masks for the
  edges as they stand. It sets them again only when the world's topology, its edge count or a knob changes
  (`knobs_were`).
- `knobbed` is not saved. It starts true, so a built or loaded lab's first step resolves once. With no knob set, that
  changes nothing.
- So a lab saved between "knob on" and its next step, then loaded, takes the masks off at the same step as the lab it
  came from (D2, tested).
- The lab owns every mask. The resolver sets each edge to exactly what the knobs ask, so a mask left over from a knob
  set on again is cleared.

**H1 is a vessel's edges to the room and the air, whatever they are.**
- A vessel's cells (its column, its layers, its rings) and each cell's own edges (Stage 267's `edges_of`).
- Every edge whose other end is the room or the room's air is held off for Heat: its rings' outsides, its mouth's
  conduction, a bare vessel's loss.
- What stands in a bath, or on a hotplate, still meets them: those are not the room.
- The burner's own losses are H9's (part C), not this knob's.

**M4 and M5 set the mouth's two coefficients to nought.**
- They do not mask Exchange, because a suction flask's pump draws air through its cake along the same convection, and
  that is no buoyancy.
- A boil's bulk flow (Settle) still leaves, as the catalogue says.

**W2: a running pump takes the efficiency its knob says; a stopped pump keeps its glassware's.**
- A stopped pump's edge holds the same value whether a knob was ever set or not.

**W3: the glass's burst is infinite.**
- A stopper still pops at its own hold.
- The readout and the report say "its glass unbreakable" instead of printing an infinite pressure.

## 3. The ideal pump, and a fix to the pump's work

W2 off at first broke T2. A bell jar pumped by an ideal pump lowered the world's entropy by 4.8e-6 J/K in one step.

- **The cause.** The pump's work was the isothermal compression priced at the jar's gas temperature:
  `n R T_a ln(P_b / P_left) / e`, its heat delivered into the air at `T_b`.
  - A jar pumped down cools, so `T_a < T_b`.
  - The heat over `T_b` then falls short of the gas's fall in entropy, `n R ln(P_b / P_left)`, by the factor
    `T_a / T_b`.
  - At the glassware's efficiency (a quarter) the margin hid it. Stage 101's comment claimed T2 held "even at e = 1",
    which was untrue whenever the jar was the colder.
- **The fix.** The compression is priced at the warmer of the two, `max(T_a, T_b)`.
  - Its heat over `T_b` is then at least `n R ln(P_b / P_left)`.
  - The gas's coming to `b`'s temperature and its mixing there only add entropy.
  - So T2 holds at any efficiency.
  - The trace's `Pumped` carries `to_kelvin`, and U1 checks the work at the same temperature.
  - Pumps whose jar was the warmer are unchanged.
- **What moved.** bell_jar's and torricelli's digests moved, with every reading within its resolution:

| Experiment | Reading | Recorded | Now | Of its resolution |
|---|---|---|---|---|
| torricelli | step 3: the jar's temperature, C | 56.3047082 | 56.3067392 | 0.020 |
| torricelli | the jar's nitrogen, g | 2.25634475 | 2.25633084 | 0.0014 |
| torricelli | the jar's oxygen, g | 0.685086437 | 0.685082213 | 0.00042 |
| torricelli | seven more (the dish's temperature and gases, the jar's CO2, the report's column) | | | under 2e-5 |
| bell_jar | none moved | | | 0 |

  The two records were made again (`chem_tool verify NAME --record bench/verify`). No session pumps a jar.

## 3a. What was measured

| Check | Result |
|---|---|
| `test_knobs.cpp`: the catalogue | `data/knobs.json` is `KNOB_IDS`, in order; each is a process knob, "anytime" |
| `test_knobs.cpp`: refusals | An unknown id at the bench, at an item or in the command; a value not true or false; an unknown item |
| `test_knobs.cpp`: on is none | Every knob set on at the bench, at an item and by the command, and every knob set off and on again before a step: the save's world and the digest equal a lab with none, after a stirred 20 s |
| `test_knobs.cpp`: H1 + M4 + M5 | A beaker of water and glass at 80 C for an hour: 80 C to 80 C, 100.0677 g to 100.0677 g, its wall at its water's temperature (on: 78.9 C to 35.8 C, 0.58 g gone). Set at the bench and by the command: no heat flows to the room or its air, and the cold beaker's water stays |
| `test_knobs.cpp`: H7 | A stirred beaker: no work into it (0.01 W into one whose stirrer may warm it), its swirl the same; set on again: 0.01 W |
| `test_knobs.cpp`: W2 | A bell jar pumped 10 s: its pump at efficiency 1 (0.25 otherwise), the jar at the same pressure, 15.83 kPa; on again: 0.25 at the next step; stopped: 0.25 |
| `test_knobs.cpp`: W3 | A capped bottle heated: held to 493 kPa (its glass bursts past 401 kPa); set on again, it bursts at the next step |
| `test_knobs.cpp`: D2 | Saved mid-run with knobs and masks, loaded: the same digest, through a knob set on again, saved between the command and its step |
| `chem_tests` under ASan and UBSan (Linux's runners); `test_knobs.cpp` and the inspector's case under ASan | Every shard passed |
| `make verify-check`, `make sessions-check` (this Mac) | Every golden record (74) and session the same, digest for digest, bell_jar's and torricelli's as made again |
| `make pre-land` | Main merged, CI's full gate ok |
| `test_room.cpp`: an ideal pump on a colder jar | Efficiency 1, a jar at 0 C pumped into air at 25 C: every invariant on every step (T2 fired before the fix), the work priced at the air's temperature |

## Open

- An area of the bench as a knob's scope ("vessel or area" in the catalogue) waits for a later stage. A knob here is
  the bench's or an item's.
- `when` other than "anytime" (open only, build only) is in the format, but no knob of this stage uses it. The
  command's refusal for it comes with the first knob that needs it.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | GAME_SPEC §13.19, the bell jar's work (§13) | done |
| 2 | The catalogue, its schema, the bench's and an item's keys, the command, the resolver, the six knobs | done |
| 3 | The pump's work at the warmer temperature (T2 at an ideal pump), U1 with it | done |
| 4 | Tests: `test_knobs.cpp`, `test_room.cpp`'s ideal pump | done |
| 5 | The screen: the inspector's and the settings' rows | done |
| 6 | Records: bell_jar and torricelli made again within resolution; every other record and session the same | done |
| 7 | The user's sign-off | signed off 2026-12-07 ("Approved, land 269"); next, Stage 270: kinetics and mixing |
