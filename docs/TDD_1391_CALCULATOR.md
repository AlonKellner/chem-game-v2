# TDD 1391: the calculator: what two substances do, asked of the engine itself

GAME_SPEC §13.32, §18 CP1. The user's item 51: "a chemistry calculator, which given two molecules tells me their
reaction". The design the inbox approved as recommended (q1384), with its conditions: (a) off the frame, its cost
measured; (c) held equal to the bench over many pairs gathered from the data, a tolerance fixed before any number; (d)
only what was met is asked; (e) a bench's or puzzle's `"tools": ["calculator"]`, off by default in puzzles. This stage
is the prediction alone; a later stage draws it.

| Phase | What | Test |
|---|---|---|
| 1 | `Lab::keep_totals`, `Lab::kept`: every step's extents kept over a whole run, joined into net processes as the signs are (`signs_of`, what `signs_into` calls) | `test_predict.cpp` (lab_tests) |
| 2 | `lab/predict.hpp`: the hidden tube, its processes, the three kinds of none, the met, the sources, `to_json` | `test_predict.cpp` |
| 3 | `Job` (a worker of its own), `calculator_allowed` and the bench's `tools` | `test_predict.cpp`, `test_schema.cpp` |
| 4 | CP1 and the pairs the data mixes | `test_predict.cpp` |
| 5 | The C API (`cg_predict_*`), `chem_tool predict` | `tests/capi/smoke.c` (ctest `capi_c_smoke`) |
| N | Sign-off | |

## The hidden tube

A fresh `Lab`, opened from a bench as any bench is (`Lab::open` on the tables given: the bench's own), with no path of
its own and no table of rules:

- a beaker (the least the glassware table offers that holds its water half again: a 2 L beaker for 1 kg) holding the
  first substance (and the acid or base added where asked: `hydrochloric_acid_aq`, `sodium_hydroxide_aq`) in the water,
  in a room at the asked temperature;
- a carrier beside it holding the second: dissolved, in a tenth of the water (the tube the rest); a solid or a liquid,
  as it is;
- poured in (`pour all`, then `tip all` for what solid stays) or tipped (`tip all`) at once, and the lab run to the
  asked time from its opening.

**Why the second is added by a command.** A bench's contents are set out at their fast equilibria (`build_settled`,
Stage 64): silver nitrate and sodium chloride given in one vessel are silver chloride before the first step, and no
step's extents hold it. The first build did so and called the pair "back" (K 5.6e9 against a Q that the setting-out
had already met). Given by a command, the two meet in the steps, which are the bench's own.

**What is read.** `Lab::keep_totals(true)` as the tube opens; every step's `StepFlows::extent` is then added to a sum
of the whole run beside the signs' quarter-seconds (`Lab::Impl::sign_total`, derived: no save, digest or copy's state
holds it; the steps are the same kept or not, checked: same digest, same save). `Lab::kept(items)` joins the sum into
net processes by the signs' own code (§13.24: union by shared species but the hubs, the hub reactions shared, the
equation in least whole numbers, in ions and in formula units, the heat), over the cells of the items named. RS1 holds of
it over the whole run (tested).

**Each process** (`lab::predict::Process`): its equations; its reactions; each species' change in mol; its key (the
formulas it takes and forms, terms of at least 5 % of its largest: `KEY_SHARE`); how far it went: of each reactant of
its key, what it took over what it took and what is left of it (or what was there at the start, the more), the largest
of these, named (`scarcer`, `share`); its heat in kJ per mole of its equation (none: not known, as a sign's); what it
forms (each product of its key: a solid "falls out", a gas "leaves as a gas", and whether the player has met it).
**Seen**: at least 1 % of its scarcer reactant and a micromole (`SEEN_SHARE`, `SEEN_MOL`).

The first build took the scarcer reactant among every species a process took; zinc in iron(II) sulfate then named the
hydrogen ions the zinc's own trace of acid took on the way (under the equation's 2 %), and called a process that went
15 % of the iron "not seen". The scarcer is now a term of the process's key.

**The tube's colour**: daylight through its liquid as the tube opens and at the end, named as the readout names it
(`lab::colour_named`, §13.5): the view's own spectrum, no optical pass, so it is cheap and given (potassium iodide and
persulfate: "white" to "reddish brown"). "white" is the name of daylight through a clear liquid.

## Joining, and the three kinds of none

**A substance's family**: itself, a retired unit's ions (`SpeciesTable::as_species`), and, again and again, what any
reaction of the lab makes whose one side it holds alone; water and its ions (the hubs) are free on a side and never
added (every substance's water has them). A process **joins** the two where it takes of one family and not the other,
and of the other and not the first. A joining process seen: **reacts**. Otherwise the reactions that could join them
are those with a side made of the two families and the hubs, with a member of each family that is not the other's:

- **(a) none**: "the lab knows no process that joins them: none of its N reactions (data/reactions.json, and each
  salt's dissolving in data/species.json) takes of both ..., or of what each makes in water. That is the engine's reach,
  not a claim about nature." Its sources: `reactions.json`, `species.json`.
- **(b) slow**: one with a rate law that goes forward (its K at least 1, or not known). The tube is run again an hour
  at 25 °C and an hour at 80 °C, and how far the joining processes go in each is said. **Run, not evaluated**: the rate
  law's value at the start would miss what the hour does to its own terms (a surface shrinking as a solid dissolves, the
  driver used or held by a buffer, the heat it gives), and the bench does all of them; a quiet tube-hour costs a few
  milliseconds to a few hundred. Its sources: the law's numbers (`reactions.json/reactions/<id>/kinetics/prefactor`,
  `.../activation_kj`; a salt's dissolving, `species.json/species/<salt>/dissolves`).
- **(c) back**: none goes forward: of those that would join them, the nearest to going (its K over its Q the most),
  its K at the asked temperature from its terms' standard Gibbs energies (Σ ν (hf − T s0), as `calc::log10_k_dissolving`
  for the compendium's solubility product), against its Q in the tube at the end (molalities for what is dissolved,
  water's ions at least 1e-7, 1 for a solid or a liquid). Its sources: each term's `thermo/hf_kj` and `thermo/s0` (a salt
  whose thermo the build makes from its dissolving: `dissolves`).

Each source is a path as `data/sources.json` names values; given the sources (`chemdata::Sources`), each with its
entry's class and words.

## What may be asked; the job; the tools

- Refused, with why: a name the tables have not; an ion alone; a gas (ask for it dissolved); water (the tube's own); one
  twice; amounts or time not above nought, a temperature where the water is not liquid; an `add` other than acid or
  base. Given a `compendium::Memory`, a substance not met is refused and named (`Result::unmet`); a product not met is
  returned with `met` false.
- `Job` starts `predict` on a thread of its own (POSIX: 8 MB of stack, as the stepper's; on Apple of the utility class,
  under the screen's; Windows: `os::thread_start`), `done` polls it, `result` waits for it. Tested beside a bench stepped
  on the test's thread: the bench's digest is the same as with no job, and the job's result is the pure function's.
- `calculator_allowed(bench, where)`: the bench's `"tools"` where it says (the calculator among them), else on but in a
  puzzle. `chem-bench/2` gains `tools` (an array of `"calculator"`; `data/schema/chem-bench-2.json` written again). No
  puzzle of `data/puzzles/` offers it (tested). `docs/roadmap/PUZZLE_WALKTHROUGHS.md` is on no branch this stage could
  read, so no puzzle is flagged by its walkthrough.

## CP1: the calculator's prediction is the bench's own

**The tolerance, fixed before any pair was run**: a process seen on either side (1 % of its scarcer reactant and a
micromole) is on the other by its key, and the two shares of their scarcer reactants are within 5 points, or a tenth of
the larger, whichever is wider (`CP1_POINTS`, `CP1_SHARE`). Why that wide: the bench's two beakers are poured over a
few seconds against the calculator's tenth poured in less, so a rated process starts a few seconds apart in 600, under
2 % of its extent; the rest is room for the rounding of the shares of a process whose terms move by a trace.

**The bench's side**: two beakers a player would take, the water split as the calculator splits it (a tenth with a
dissolved second substance, none with a solid or a liquid), in the sizes it takes (2 L, 250 mL, 50 mL dry), at places
of the bench's own; the second poured into the first (a solid tipped), run to the same 600 s; every invariant checked
on its steps (the tube runs unchecked: its state is the same checked or not, §18 D1).

**The pairs, gathered from the data** (`lab::predict::pairs_mixed`): every tutorial of `data/tutorials/` (the puzzles'
walkthrough tutorials among them) on its bench, and every bench of `data/puzzles/`: a vessel's own contents given
together; and, walking a tutorial's play, each drag of one vessel onto another (a pour, a pipette's taking or giving):
what each may hold then meets the other's, and both hold both after. Water pairs with nothing. What is not gathered: a
pour made by clicks alone (pick up, then a press on the target) and a bench's own setup commands; overcounted, a drag
of a vessel onto another that only stands it there (as many pairs as the two hold: more to check, none missed).

**What it found, first**: the bench's side was built twice before it was the tube's. (1) Each substance in a beaker of
half the water: 6 pairs apart in the processes that join them, 74 in what goes on beside them (the room's carbon
dioxide taken up, water evaporating, a salt's own dissolving): a bench's contents are set out at their fast equilibria
as it opens (Stage 64), so 0.1 mol of iron(III) nitrate in 500 g of water is not as hydrolysed as in 900 g, and starts
elsewhere. (2) The calculator's split, but a 1000 mL second beaker: 4 pairs apart, each a process at a surface whose
share follows how the second goes in (copper(II) sulfate pentahydrate in sodium hydroxide 39 % against 4.8 %; copper
in silver nitrate 12 % against 6.7 %; and two traces from the air, barium carbonate and hydrogen sulfate). That is the
lab's own behaviour, not the calculator's: what a reagent does depends on how it is added, and the screen that draws
a prediction should say how it was added (as given: poured, a tenth of the water; a solid tipped).

**Held**: with the same glassware, 219 pairs compared, 0 apart, and 0 apart in what goes on beside the reaction: the
tube is a player's bench, step for step. Gathered: 242 pairs (each tutorial's bench and play, each puzzle's bench).
Not asked, 23, each with why: 21 with an ion alone (`tutorials/isopycnic.json`'s caesium and chloride ions,
`soap.json`'s dodecyl sulfate and sodium ions, `triiodide.json`'s iodide and potassium ions: given as ions in their
benches; the calculator asks for a substance), 2 with pink rock salt (`puzzles/pink_saved.json`: 0.1 mol of its unit is
32 L of solid, more than any beaker holds). Of the 219: 52 react, 23 slow, 24 back, 120 the lab knows no process that
joins them (most of the data's mixtures are of a substance and a density or solvent partner: plastics, oils, ice).

## Cost

Measured in `lab_tests` on this Mac (Apple Silicon, under other sessions' load), a prediction by the pure function,
over the 219 pairs: **92 ms on average, 3.0 s the most** (copper(II) sulfate pentahydrate into sodium hydroxide: a solid
dissolving into a base takes short steps for the whole 10 minutes). By kind: (a) a few ms when no tube is needed beyond
the first (the tube runs before the kind is known: about 5 to 30 ms quiet); (b) three tubes, two of them an hour long,
some 0.5 s; reacts 0.1 to 0.3 s. The first build, under heavier load, 143 to 322 ms on average. On a worker of its own
it costs the frame nothing (the job test: the bench's digest is the same with it running).

## Records

None moved. The lab's steps are as they were: `tally_signs` adds one test of `sign_total` (empty unless asked), and
nothing reads the kept sums but the calculator. No bench experiment runs a prediction, so no pace and no frame time
moves.

## Found on the way

- A sum over a whole run of the signs' own flows (`Lab::kept`) is what the calculator reads; a lab's contents set out at
  their fast equilibria are why the second substance must go in by a command (above).
- The scarcer reactant is a term of the process's key: the first build took it among every species a process touched,
  and zinc in iron(II) sulfate read as 15 % "of the hydrogen ions" (a trace), where it goes 0.04 % of the iron(II) in an
  hour at 25 C and 0.29 % at 80 C.
- `calc::equation`'s written forms (Stage 1173) are each reaction's as written in `data/reactions.json`; a net process
  of several needs its own (hydrochloric acid and sodium hydroxide read "H2SO4(aq) + 2 NaOH(aq) ..."), so the calculator
  writes its equation from the process's terms (formula units by spectator pairing, as the signs do).
- On the way, a bench of dodecane and mercury, each with water in its own beaker (the first bench side), stopped on
  §18 T1 at its second step ("transform 30 settles a cell to less entropy, by 2.33e-08 J/K"): a kernel finding, not
  this stage's (the calculator's tube puts mercury in dry, and that bench holds). Told to the launching session.
- `docs/roadmap/PUZZLE_WALKTHROUGHS.md` is on neither this branch nor main: no puzzle is flagged as one whose
  walkthrough would want the calculator.

## Tests (lab_tests, `test_predict.cpp`)

All named "... (Stage 1391)", in `native/tests/game/test_predict.cpp`: silver nitrate and salt (silver chloride falls
out, all of it, its heat); an acid and a base (water made, the neutralisation's heat); (a) plastics, two acids; (b)
zinc in iron(II) sulfate (its rate law's numbers as sources); (c) salt and saltpetre (potassium chloride would go back,
K from its Gibbs energy); the met (an unmet substance refused, an unmet product flagged); the refusals; the conditions
(warmer goes further; acid added); the job (off the frame, the bench as it was, the same result); kept totals are no
state (same digest and save, RS1 over the run); tools and `calculator_allowed` (the schema's field, every puzzle off);
CP1's self-test (fires on a share moved, a process dropped either way, a product added; holds within tolerance); the
pairs gathered; CP1 over every pair (`// ctest: parts 8`). With `test_reaction_signs.cpp`, `test_schema.cpp`,
`test_state.cpp` (the signs' code refactored, the bench format's `tools`, the lab's state declared): 32 cases. The C
API's smoke (`tests/capi/smoke.c`, ctest `capi_c_smoke`) runs a prediction and a refusal.
