# TDD 386: instant and inert reactions, the salt effect off (Stage 386)

The roadmap's T-KNOB-2, part 3 (R-KNOB-1; `docs/roadmap/FEATURE_KNOBS.md` K1 and K6,
`docs/roadmap/research/R5_knobs.md` §3.K). It follows Stage 362's model knobs (`docs/TDD_362_MODEL_KNOBS.md`) and
Stage 370's ideal volumes (`docs/TDD_370_IDEAL_VOLUMES.md`): a change between steps, the bench's, warned of where it
breaks something, never refused.

The user's choices (2026-12-10):

- **K1: one knob, plus a law for each reaction.** `kinetics.instant` makes every crystallization and dissolution
  instant (the textbook preset holds it). A list sets any reaction's law: rated, instant or inert.
- **Inert: offered, and warned of.** Where it stops something that matters, a warning names it; the player decides.
- **K6: a vessel's.** A process knob as H1-M8 are: an item's, an area's or the bench's.

**Bit:** a lab with no knob and no law set is as it was. Every digest, golden record and session is unchanged. The
textbook, instant equilibrium and ideal solution presets gain knobs, so each experiment's shares, measured over the
textbook preset's knobs, are measured again.

| Phase | What | Status |
|---|---|---|
| 386.1 | The core: `Simulation::remap_rated` (the lists changed between steps, by id); `Ideal::Concentrations` and the rates' `salt_effect`; `chem_tests.instant_reactions` | Done |
| 386.2 | The lab: K1 and K6 in the catalogue and the presets; `Lab::Impl::laws`, `law`, the bench's and the save's `laws`; inert warned of; `lab_tests.instant_reactions` | Done |
| 386.3 | The screen: the settings' kinetics tab, "each reaction's law" (a search, a page, a row each); `lab_tests.settings` | Done |
| 386.4 | Shares measured again on the runners (all 85: K1 a subject of copper cycle, freezing point, rates and seed; K6 of crystal violet and the iodine clock); the user's look (signed off 2026-12-10) | Done |

## 1. The core

**K1 needs nothing new in the step.** A reaction given to `Simulation` with the equilibrium law is a fast one: the
step takes it to its affinity's zero with the cell's other fast ones (Stage 152's one solve). 32 equilibrium-law
reactions already make a solid where there is none (the hydroxides), so a crystallization made fast is the same case.
Inert is a reaction not given at all: neither list holds it, so it never runs and P1 never checks it.

**What is new is the change of lists between steps.** `Simulation::retable` (Stage 362) re-sorts the reactions into
rated and fast. The per-cell state kept for each rated reaction is indexed by its place in the rated list:

- `reaction_remainder_` and `nucleation_remainder_` (cells × rated), and `tally_` (cells × rated);
- the last step's flows (`StepFlows`), whose extents are by reaction.

`remap_rated` carries each by the reaction's id. One made instant or inert leaves its own behind, and one rated again
starts from none. The flows are dropped (they are the last step's, read by the readouts and the guide, and made again
by the next step). With the lists as they were (same ids, same order) it returns before touching anything, so a
retable of the table alone (S1-V3) is as it was to the bit.

**K6** is a cell's ideal bit, `Ideal::Concentrations` (`CellMeta::ideal`, §4.7), the seventh. `solution_rate` and
`solution_extent` take `salt_effect`: off, the activity factor `exp(rate_activity)` is 1. The step reads the cell's
bit at both of its calls, and the lab's "how fast" text (`lab_report.cpp`) reads it too. It follows S1 in what it
removes: an ideal table already gives `ln γ = 0`. K6 removes only the rate's factor, so a vessel may keep its real
activities in every equilibrium and read its rates ideally.

Tests (`native/tests/test_instant_reactions.cpp`):

- 5.6 mol/kg of potassium chloride (supersaturated, its affinity 667 J/mol): instant, at its solubility in one step
  (affinity 4e-10 J/mol, 0.54 mol of crystals); rated, still supersaturated. Both conserve.
- Inert (the crystallization and water's vaporisation): 30 steps, no crystal, the invariants hold.
- The remap: each rated reaction's remainder where it was, by id; the lists unchanged, every remainder to the bit.
- K6: persulfate and iodide in half-molal sodium nitrate. The rate with the factor is the rate without it times
  `exp(rate_activity)`, to 1e-12. Over 20 steps the real cell uses 9.7 times the ideal cell's persulfate, and the cell
  beside it is as on a world with no bit set.

## 2. The lab

**The knobs.** `kinetics.instant` (K1) is a process knob acting on the world: the simulation's lists are one for the
bench, so it is the bench's alone, as a model knob is. `knobs::is_model` now reads "the model's, or acting on the
world", so every rule for the model's (refused on an item or an area: `model_knob_bench`; a preset on an item leaves
it) holds for K1. It is in the kinetics group by its code. `kinetics.salt_effect` (K6) is a vessel's, mapped to
`Ideal::Concentrations` in `set_knobs`' table of limits.

**Which reactions K1 makes instant.** The surface law with `dissolves_by_transport` or a nucleation rate: 20 salts'
crystallizations and dissolutions, water's freezing, and copper oxide's from its hydroxide
(`Lab::Impl::crystallizes`). R5's textbook preset names these ("K1 instant for dissolution and precipitation"). Its
instant equilibrium preset proposed every rated reaction with a reverse. That makes decompositions go the moment their
affinity is positive (malachite at its Ellingham temperature, R5 Open 4), so the group knob is the crystallizations
alone, and any other reaction is made instant by its own law.

**A reaction's law** (`Lab::Impl::laws`, by id): rated, instant or inert, over K1 and its table's.

- The command `law {reaction, law}`. "table" takes the reaction's own away, back to its table's (K1's over it).
- A bench's `"laws": {"<id>": "rated" | "instant" | "inert"}`, read before the bench is built, so it is built and
  settled at its laws, as a model knob's bench is.
- Refused: no such reaction (`no_such_reaction`); "rated" for a reaction its table makes a fast equilibrium
  (`law_has_no_rate`: it has no rate to hold); an unknown law (the strict format's `command_format`, `no_such_law`
  past it).
- Saved and digested where set (`laws`, `.since(386)`). A lab whose laws are all set back to "table" saves and digests
  as one with none.
- A level's rules hold them (`rules_taken` writes the bench's `laws`), as its knobs.

**`retable(ideal, instant, warn)`** gives the simulation each reaction at its law. For each of the tables' reactions
it writes a letter: `.` its table's, `i` instant, `x` inert (`own_laws`; empty where every one is `.`, as a lab before
this stage). Where the table and the letters are as they were it returns. Otherwise it makes the list again
(`given`: an instant one remade with the equilibrium law over the model's table, an inert one left out) and calls
`Simulation::retable`. A load reads `laws` before its retable and restores the remainders after it, so the save's
remainders, indexed by the saved lists, are read into the same lists.

**Inert, warned of.** Setting a reaction inert where a vessel holds every species of one of its sides (it would run,
one way or the other) notes a Warning naming those vessels: "the reaction \"...\" made inert: it no longer runs where
it would (salt), held as it is however far from its equilibrium. Set it to \"table\" to undo it". Where no vessel
holds a side, nothing is said.

**The view.** `LabView::laws` (those set) and `reaction_laws` (each of the tables' reactions: its law as it runs,
what "table" gives it, whether it has a rate).

Tests (`native/tests/game/test_instant_reactions.cpp`):

- The catalogue: K1 and K6 in the kinetics group, K1 the bench's alone (an item's refused), K6 an item's; the presets.
- 10 g of potassium chloride's crystals in 100 g of water at 20 C: under K1 dissolved in the first second; rated,
  9.9999 g left; "rated" over K1 as rated; "table" again, instant.
- The refusals; inert where nothing holds persulfate, no warning; inert on the salt's crystallization, a warning,
  and its crystals never dissolve.
- Saved mid-run with K1 and two laws, loaded: equal digests, and again after 2 s; a law set and set back, a lab with
  none.
- A bench's bad laws refused.
- K6 on one beaker of two (persulfate and iodide in half-molal salt): its iodide used 9.7 times slower over 30 s, its
  neighbour's as on a bench with none; the bench's K6 slows both.

## 3. The screen

The settings' knobs panel already has six tabs across its width, so the list is not a seventh tab. The kinetics tab
gains a row, "each reaction's law" ("as its table", or how many are set), and pressing it shows the list in the
knobs' place (`knob_group` "laws", the kinetics tab lit):

- a search (pressed, then typed; each word of a reaction's id, the game's one search, `lab/search.hpp`);
- a page button ("page 1 of 4"), and two columns of rows filling the panel's height;
- a row a reaction, those set first, then the rated, then the fast, each in the tables' order. Its button shows the
  law it runs at, lit where its own is set. A press moves it on: rated, instant, inert, rated (a fast one: instant,
  inert). The one "table" gives is set as "table", so a reaction cycled round is a lab with none set again.
- Held in a published level, as the knobs are; the kinetics tab counts the laws set with its knobs.

Test (`test_settings.cpp`, at a person's pace): the kinetics tab, the list, a search typed, a row pressed through
instant, inert and back; K1 set, the crystallization instant by it, then inert, then "rated" its own; the journal's
five `law` commands replay to every record; a reset keeps them.

## 4. Shares

The textbook preset gains K1 and K6, so every experiment's shares are measured again on the runners (`make
shares-record`). `lab_tests.shares.5`: freezing point's subjects gain K1. Water's freezing made instant leaves no
supercooling, so its tutorial no longer plays, as with K3's barrier off.

## Open

- **The reactions' laws in the author mode's inspector.** The inspector's bench rows show K1 and K6 (the catalogue),
  but no reaction's law. An author sets them in an open bench from the settings' list, and the level's rules keep
  them (`rules_taken`).
- **A per-cell law.** R5 §3.K1 (e): P1 would need each cell's own lists. Not proposed.
