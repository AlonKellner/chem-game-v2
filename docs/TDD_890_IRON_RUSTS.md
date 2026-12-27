# TDD 890: iron rusts in water that holds oxygen

On Stage 830's dissolved oxygen. Inbox request 430 gives the metal's rate.

## 1. The metal: 2 Fe + O2 + 2 H2O -> 2 Fe2+ + 4 OH-

- The kernel's surface law with dissolved oxygen its driver, first order. No new kernel law.
- Its surface rate: NISTIR 90-4266 (Escalante, Oka and Bertocci 1990), Fig. 15, p. 29: 7.6 to 10 uA/cm2 in still aerated NaCl solution at
  23 C. By 4 F a reaction: 1.97e-7 to 2.59e-7 mol/(m2 s).
- The law puts the surface in series with transport, not the lesser of the two: half where they are equal.
- To be said in `simplifications.json`: no temperature dependence known; no effect of salt; a surface months old; the gate is at the
  conditions the constant came from, so it checks the carry-over and is no independent validation.

## 2. Iron(II) in solution: 4 Fe2+ + O2 + 10 H2O -> 4 Fe(OH)3 + 8 H+

Request 532 (A) takes the sum below. Request 430 took -d[Fe(II)]/dt = k [Fe(II)][O2][OH-]^2 with the constants of Pham and Waite 2008 (*Geochim. Cosmochim. Acta* 72, 3616), Table 5
(25 C, 0.1 M NaCl). **Table 5 does not follow that law over its own range.** Its apparent constant, 1/(M s):

| pH | 6.0 | 6.5 | 7.0 | 7.5 | 8.0 |
|---|---|---|---|---|---|
| measured | 0.154 | 0.295 | 0.885 | 2.54 | 15.3 |

A hundredfold from pH 6 to 8, where [OH-]^2 gives ten thousand. A constant set at pH 8 would be a hundred times too slow at pH 6.

Their own law (Table 4, p. 3621, read as a picture: the text layer loses the minus signs) sums over iron(II)'s dissolved forms, 25 C, I = 0.1,
log k1 in 1/(M s): Fe2+ -0.9, FeOH+ 1.6, Fe(OH)2 (dissolved) 5.4; the apparent constant is twice that (their note b). In alkaline
water the last leads, which is the [OH-]^2 law. King 1998 there: -6.40, 0.48, 5.58; Santana-Casiano et al. 2004: -2.35, 1.05, 7.24:
the three sets differ by up to 70 times in Fe(OH)2's, and the authors say the approach is hard to apply.

- FeOH+ is in the tables already (`iron_ii_hydroxo_ion`); dissolved Fe(OH)2 is not: its share by the hydrolysis constant the paper uses.
- Its carbonate forms left out (to be said).
- Temperature: Millero, Sotolongo and Izaguirre 1987, 29 +/- 2 kJ/mol (their abstract alone read).
- Held to Table 5 at its own conditions: the constants are the authors' own reading of these same measurements, so this too is a carry-over check.
- **The independent check** (inbox request 532; written 2026-12-23, before any such set was looked for or read): iron(II)'s half life or apparent
  constant from another group's measurements over at least one unit of pH between 6 and 8.5, at their own temperature, salt and
  oxygen, in a solution with little carbonate (the carbonate forms are left out). Held within a factor of 3 at every point they give.
  A point past it is written as known wrong, and neither the limit nor a constant is moved for it.

### The constants must be a micromolar set (2026-12-23, read on the page after request 532)

Santana-Casiano, Gonzalez-Davila and Millero 2005 (*Environ. Sci. Technol.* 39, 2073), Fig. 1: under pH 7 iron(II) at nanomolar levels is
oxidised far faster than at micromolar ones, up to a hundred times near pH 6; from pH 7.5 up they agree within a few times. Pham and
Waite's constants, and Table 5 above, are for 25 to 100 nM. The lab's rusty water holds micromoles to millimoles in a kilogram. So:

- the law stays the sum over dissolved forms (request 532, A);
- its constants are to be a set made for micromolar iron: King 1998's (Table 4 above, whose caption to Fig. 2 says so), chosen for its
  concentrations and before any of it was tried against a measurement;
- held within the factor of 3 set above, at every point of both: Santana-Casiano et al. 2005, Table 1, p. 2074, 20 uM Fe(II) in 0.7 M NaCl
  and 2 mM NaHCO3 under air at 25 C (pH 7.39, 7.60, 7.98, 8.05: log k' -1.854, -1.194, -0.201, -0.114, k' in 1/min; read as a
  picture); and Mundra, Tits, Wieland and Angst 2023 (*Chemosphere* 335, 138955), p. 5, 20 uM under air, 1 mM HEPES, no carbonate added:
  half lives of about 58 min at pH 7 and 4.5 min at pH 8 (their temperature for these runs not found stated).
- Nanomolar iron, and the superoxide that speeds it, are left out: to be said in `simplifications.json`.

## 3. What came out (2026-12-23, the first run; nothing moved after it)

- The metal: 8.80 uA/cm2 at its surface (its own source: 7.6 to 10). One lump of 2.8 g in a closed flask loses 3.6 umol in a day under air, none without.
- Iron(II), against the limit of a factor of 3 set beforehand:

| Points at 20 uM | pH | Ours, 1/min | Measured | Ours over theirs |
|---|---|---|---|---|
| Santana-Casiano 2005 | 7.39 | 0.00272 | 0.0140 | 0.19 |
| | 7.60 | 0.00692 | 0.0640 | 0.11 |
| | 7.98 | 0.0383 | 0.630 | 0.061 |
| | 8.05 | 0.0526 | 0.769 | 0.068 |
| Mundra 2023 | 7.0 | 0.00151 | 0.0120 | 0.13 |
| | 8.0 | 0.131 | 0.154 | 0.85 |

**Five of six miss, all too slow.** They are written known wrong and not held. No bug found: at pH 8 with no salt the constants by hand give 0.135.
The likely cause for the first four, not shown: they hold 2 mM bicarbonate, against this document's own condition of little carbonate. In
King's set the dicarbonate form (log k 3.68) would carry most of the rate there by a rough estimate, and it is left out. For pH 7 without
carbonate no cause is known; that paper calls its own pH 5 value far above others'.

### With the carbonate forms (request 535, A)

King's routes by Fe(CO3)2 2- and Fe(CO3)(OH)-, from the same two tables, nothing tuned; the 2 mM of bicarbonate put in the check. FeHCO3+
and FeCO3 have upper bounds alone there and are left out. **This comparison is not blind**: the routes went in after the misses above were
seen. The limit is the same.

| Points at 20 uM | pH | Ours over theirs, before | with them |
|---|---|---|---|
| Santana-Casiano 2005 | 7.39 | 0.19 | 1.18 |
| | 7.60 | 0.11 | 0.69 |
| | 7.98 | 0.061 | 0.40 |
| | 8.05 | 0.068 | 0.45 |
| Mundra 2023 | 7.0 | 0.13 | 0.13, known wrong |
| | 8.0 | 0.85 | 0.85 |

Iron that carbonate and chloride hold in slower forms is counted as free here, which makes ours too fast in such water, by a factor not
worked out: the four would then stand lower than the table says.

| Phase | State |
|---|---|
| The metal; iron(II)'s five routes; their tests | done |
| The step's length where oxygen has nothing to take | done |
| The experiments' records (seven with iron) | done |
| The pace, the gate, the sign-off | done; the pace held again 2026-12-24 (below) |

### On the experiments

Against Stage 830's records, on the same main (101 experiments, 119,515 readings; made again 2026-12-23), 8 move beyond their resolution, pH readings in two, by one
effect, a bottle of iron(II) sulfate a little more acid: oxygen makes iron(III) hydroxide of a little of it, and that gives acid.

| Experiment | Beyond | Furthest | Before → after | Times its resolution |
|---|---|---|---|---|
| `metal_unknown` | 1 | step 12: Iron comes out, iron_sulfate pH | 5.708 → 5.649 | 5.9 |
| `activity_series` | 7 | step 7: What comes out, iron_sulfate pH; tube d2's, filled from it, alike | 5.719 → 5.687 | 3.1 |

No conductivity moves beyond its resolution, which is 0.5 % of it: the furthest is 2.44 uS/cm in 327,001. (This said until 2026-12-24 that 19 did, against 0.005 uS/cm: misread.)

In `activity_series` it is 4.7 ug of the hydroxide by step 4, in `metal_unknown` 9.6 ug by step 12. These bottles are near 1 mol/L of iron, far past the micromolar iron the
constants were measured with: the law is stretched there, its error unknown.

The step's limit for a dissolved gas (Stage 830) holds only where something there could take it: `capillary` keeps Stage 830's 375 steps.

### Its cost, and a drying film (2026-12-24)

Its land's hold refused it: `metal_unknown` at 1.26 of its record's instructions in all, 1.30 in its worst step, 1.32 and 1.41 at 100x (limit 1.25). Nothing of the chemistry is left out for it; the readings and
the steps are the same, digest for digest.

| | Stage 830 | before | now |
|---|---|---|---|
| in all | 1.04 | 1.26 | 1.15 |
| its worst step | 1.03 | 1.30 | 1.16 |
| in all, at 100x | 1.04 | 1.32 | 1.18 |
| its worst step, at 100x | 1.04 | 1.41 | 1.24 |

- **A mixture's activities once**: each rated reaction of a cell worked out the whole solution's activities for itself, as the step began, as it ran and as it closed. This stage kept them (`KeptActivities`) until
  main had the same of Stage 1202 (`ExcessRest`): main's is kept, and given the solution as the step began too.
- **A metal that would not melt** (`settled_reach`): 19,841 whole solves in one play asked whether zinc melts at room temperature. Where no fast equilibrium names a reaction's species, its affinity after the least
  of it answers. Held beside the solve at every call of four experiments: the same answer each time.
- **A drying film rusted at once**: the solve of a drying film's crystals took in every reaction that makes a solid of the solution, and so this stage's five oxidations, to their balance. Now those at a crystal's
  surface alone. Held by `rusting: a film drying at the edge ...`: 441 nmol of rust in 300 s before, none now.

## Made again on the main of 2026-12-25

Every record made again with today's main (7317ed816: Stages 712, 1041, 1205, 1252, 1303 and the rest) and with Stage 830's film solved once
(`TDD_830`). Of 113,983 readings 135 pass their resolution against that main, none a report's; 51 traces are gone. By experiment:

| Experiment | Readings | The most, of its resolution | |
|---|---|---|---|
| henry | 16 | 497 | the flask's pressure, 790.6 to 740.9 kPa: Stage 830's, the air's oxygen dissolves |
| triiodide | 64 | 41 | the drained funnel, 0.147 to 0.116 mL: Stage 712 had moved main's from 0.117; with 890 it is as it was before 712 |
| ammine | 32 | 4.0 | the ice bath under the suction flask, 0.04 g of 170 |
| activity_series | 7 | 3.1 | two pH readings, 5.719 to 5.687 |
| separate | 4 | 7.3 | water in the flask, 0.07 g of 41 |
| freezing_point 4, alum 2, antacid 2, ksp 2, syringes 2 | 12 | 2.1 | ice, ethanol run through, pH, water |

Pace: `spin_law`'s total at the ordinary step is written at 11.95 G instructions (9.43 before): 19 % is Stage 1041's rotor (accepted in
request 1227), 4 % this stage's dissolved oxygen (the inbox, question 1317).

`charles` and `combustion_ideal` were at the edge of the 25 % margin (1.243 and 1.244 of their records on the Mac, just over it on
GitHub's runner). Main of that night was at 1.145 and 1.108; this stage adds 16 % to the worst step of `charles` (30 % at 100x) and
12 % to that of `combustion_ideal`, whose steps are as many and each dearer: water holds one more gas in each equilibrium solve.
Both records are written at this stage's cost (the inbox, question 1349, A). They were inside the margin on the Mac, so
`make pace-work` left them as they were: the figures are `make pace-hold`'s of this build, put in by hand. **Owed to the speed
work: the dissolved gas in the equilibrium solver.** Every other short experiment is held.

## The room's oxygen over a wet vessel (2026-12-25)

A train of ten stages failed on `test_crucible_lab.cpp`'s wet flask (Stage 548, its rule Stage 721's): 0.005227 g of its hydrogen left after 10 s, expected 0.005569 within 3 %. Stage 721 weighs the gas at a wet vessel's mouth
without its liquid's own vapours, and takes as one any gas whose dissolved form lies in the liquid. It was written when ammonia, carbon dioxide and iodine alone had one. With `oxygen_aq` (Stage 830) the room's own oxygen was left out,
the rest weighed less than it does, and the exchange was too fast.

**The mend** (`lab_vessels.cpp`): by its dissolved form a gas is the liquid's vapour only where there is more of it than the room's air holds, by the measure 721 has for a vessel's own gases (more than twice its share). The flask keeps
0.005583 g, 0.2 % over. The test and its limit are as they were. Neither of this stage's gates of that day ran the test: Stage 721 landed between them and the train.

The same mistake hid the fourth warning of `copper_cycle` ("funnel's glass is strained: 59 % of what cracks it", 253.35 s, there since Stage 721); mended, it is back. The warning itself is false: the drained funnel's glass is at 52 °C, what
is in it at 60 °C, its strain 4 %; 0.02 s after it is tipped empty, 3 mg left, 59 % is read. It is Mishap's (Stage 714's strain), in Watch's ledger. Stage 1167, wet solids, loses the warning too.

Seven records were made again on main of 14:53 (a01ebe8a8) with the mend. Against main's own, two move a reading beyond its instrument's resolution: ice melted in a bath, `alum` step 19 (22.527 g of ice, now 22.500; 2.7 resolutions) and
`freezing_point` step 14 (22.667, now 22.653; 1.4). `copper_cycle`, `extraction`, `flames`, `freezing_ideal` and `specific_heat` are within theirs: what they moved by against this branch's old records was main's.

## The mystery's answer (2026-12-25)

Stage 1292 landed after 890's gate: a mystery's answer lists what its vessel held as the bench was opened (`test_label_actions.cpp`: "no air: what the bench put in it"). 830 gives the water its air's oxygen in the same place, so the answer
listed O2 too, on the train 2cc83b55a. The oxygen the air gave is left out of that list; the vessel holds it as before. The same train's Z1 in a stirred column was no fault of 890's (Stage 1420).

## Made again with 1420 and 1364 (2026-12-25)

Main of 19:11 (da959a7ec) merged, and two signed stages still queued: 1420 (Z1 in a stirred column, which this stage alone sets off) and 1364 (sal ammoniac heated: both rewrite `settled.jsonl`; 63 of its lines made again on the merged
kernel, from the same cells). Every record made again on the runners. Against main, 164 readings pass their resolution, none a report's. 35 of them are 1364's own, already listed there (`copper_cycle` 31, `antacid` 2,
`lechatelier` and `sulfate` 1 each). This stage's 129:

| Experiment | Readings | The most, of its resolution | |
|---|---|---|---|
| henry | 16 | 497 | the flask's pressure, 790.6 to 740.9 kPa: the air's oxygen dissolves |
| triiodide | 64 | 41 | the drained funnel's conductivity, 177 to 140 uS/cm |
| ammine | 30 | 2.1 | the ice bath, 0.02 g of 170 |
| activity_series | 7 | 3.1 | pH, 5.719 to 5.687 |
| freezing_point 6, alum 2, syringes 2, ksp 2 | 12 | 2.6 | ice and water in a bath, pH |

`separate`, `heating_curve` and `gravimetric` had moved far from this branch's older records; against main they pass no resolution: that was Stage 1167's wet solids.

### A drying film whose acid can leave (2026-12-25; question 1500, approved by the user: "Recommendations approved")

With 1364 in it, `rusting: a film drying at the edge ...` fails: 167 nmol of rust, its limit 1. Run apart, from the same film: with no reaction of hydrogen chloride's gas, no rust, as before; with it 2.9 umol of the gas leaves in 300 s, the
film grows less acid, and rust comes from about 150 s on. It is not the old fault (a film taken to its balance at once). The iron oxidised, beside the rate law summed over the same film a second at a time:

| 300 s | oxidised, nmol | the law, nmol |
|---|---|---|
| no hydrogen chloride gas | 305.3 | 304.7 |
| with it | 345.9 | 683.2 |
| with it, Fe2+'s route alone | 293.6 | 293.1 |
| with it, FeOH+'s route alone | 1.3 | 398.1 |

So one route stops as the film reaches an ionic strength of 20, at any step from 0.05 to 4 s. Read from the code, not traced: no reaction may strengthen a solution past the activity model's range (Stages 85, 130); FeOH+'s takes water and
leaves as many charges as it found, so it strengthens the film; Fe2+'s lowers its charges. A known limit: at the range's edge iron rusts too slowly, never faster than its law.

The tests, as approved (question 1500, A, by the inbox, 2026-12-25): the guard keeps its limit of 1 nmol and is run without hydrogen chloride's gas (0 nmol); a second case, with the gas, holds the iron oxidised to no more than 1.05 of
the law (one-sided; the readings were seen before the 5 % was written). In the known limits as `iron_rust_at_range_edge`.

## Tests and sessions on the merged tip (2026-12-25)

Every test file this stage and 1364 change or reach, run by name (3b211d86b, https://github.com/AlonKellner/chem-game-v2/actions/runs/51847227390): 297 of 297 pass. An earlier run of this stage's (14:10) had run no test at all: its
filter named two kinds at once, which until Stage 1453 selects nothing and says "passed" (Watch's finding). The first true one failed ten of 293: the drying film above, and the demo's record with the eight saves held to it, which was from
before Stage 1167. The sessions were made again from main's records: `demo` within its instruments' resolution (the most 0.24 of one), `pressure` with one reading beyond, the bottle's temperature just after it bursts, 104.71 to 104.51 °C
(1.99).

## The calculator's word on how far (2026-12-25)

The gate on 693389d28 (run 51852692185) failed two things, both this stage's.

1. `lab_tests.predict.4` (Stage 1391): zinc in iron(II) sulfate "would go, but slowly", 63 % in an hour at 25 °C where it had been 0.04 %. The bench was right, the measure was not: how far a process went was told by whichever of its reactants was used up the most,
   and with the air's oxygen rusting the iron(II) the tube's one process takes hydroxide and oxygen too, each used up as fast as it comes. The rule now (`predict.cpp`, `processes_of`): a reactant tells how far by what the vessels held of it at the start, in every form
   a fast equilibrium with water and its ions alone makes of it (Fe2+ with FeOH+; `forms_in_water`), and only if that was enough for what it took. Where none was, each by itself, as before. A first form of the rule, by species and not by forms, told it by FeOH+
   (29 %) and is not kept. Now 0.056 % at 25 °C and 0.8 % at 80 °C. Its test asks zinc in iron(II) sulfate and iron in hydrochloric acid; all the calculator's cases pass (run 51858767429, on the runners).
2. `qualitative`'s dearest frame at 100x, 1.29 of its record's instructions. Paid by the larger memory of a solution's excess, which 1364 brings (its TDD, section 8): on this branch it takes `qualitative` from 1.30 to 1.18 and `rates` from 1.29 to 1.18
   (the Mac's counts), the steps the same.

## A fresh reading, before the last ask (2026-12-26)

Two faults of this stage, found by reading and mended, each with a test:

- **The guide's tables** (which dissolved gas only follows its gas, by what each reaction of it needs) were made once and
  kept when a run's reactions changed (the `law` command), so a running lab and the same lab saved and loaded could hold
  their steps by different tables (D2). They are made again. main's narrower tables had the same fault (Stage 256).
- **The calculator's scarcer reactant.** This stage's rule tells how far by what the vessels held at the start; the hydrogen
  ions an acid holds back were not counted as held, so magnesium with acetic acid was not told by the acid. The rule for
  it is Stage 1544's, applied here to what this stage gathers of each substance's forms. One thing is
  wider: an acid counts as having held more where the ions taken and those still free are more than were free at the start
  (1544 asked it of the taken alone), so little zinc in tartaric acid is told by the acid too, not by its free ions.

## Merged with Stage 1345 (2026-12-27): what its solver rules meet in this stage

Main merged with 1345 (and Chem's 1589, 1593, 1600) in it. The corpus sample stays this stage's own (harvested with Stage
830's dissolved oxygen, 1608 lines; main's has none); its 38 lines of alum and ammine that 1600 re-made on main are made
again from the same cells on the merged kernel. Three entries are red, each where 1345's rules meet the dissolved oxygen
(run 52066858117):

- `residue_dries.4` (830's invariant): alum's acid liquor at 447 C in nitrogen never dries. Before the merge it was dry at
  357 to 364 s, its last acid gone with the dried alum as 2 KAl(SO4)2 + H2SO4 -> 2 KHSO4 + Al2(SO4)3 (every hydrogen kept:
  real chemistry, no acid lost). After it, from 351 s the film stands at 8.14e6 quanta of water, losing some 200 a step.
  Bisected by switching 1345's rules off one at a time: the speck skip, the passes' floor, both, the step to the edge: still
  wet. The slope share (stiff = 1): dry at 359 s, but 170 solves given up (the fault the share cured in yield, 120 of 169).
  One plateau step's full solve (355 s, 400 K): from round 40 each round moves 5 to 8 quanta, none better than the best,
  to the round limit. The last speck stands for a second reason: the step's own settling leaves it at ionic strength 19.95
  to 19.98, a hair under DRY_EDGE (19.98), so its dry solve never runs, and boiled_out refuses a film its gas outnumbers ten
  thousand to one (Stage 563).
- `film_settle.1` (1345's): the reference, the full solve of separate's dried dish, gives no answer once oxygen dissolves in
  the speck: by round 4 the step drives the hydroxide to 1e-89, then crawls at 3e-8 of a step past the release. The
  simulation's own settling of the dish is as before (0 species moved).
- `equilibrium_solve.1` and `.3` (1589's): two of this stage's cells (separating_funnel step 14, a film and a beaker) have no
  answer: "what was dissolved has no solid to be", "no rest in 64 rounds".

The inbox's answers (2026-12-27): no known wrongs (the user's word alone); the test's reference keeps its dissolved gas; the
mend is in the solve itself, the slope share's credit near the edge first, the same family as the speck's overshoot. The
acid's vapour (H2SO4 and SO3 gases, NIST-JANAF) is a stage of its own after this one, not this test's cause.

### The mend's design (proposed 2026-12-27; the inbox's word asked on its three parts)

The bisect's first reading (the slope share) was wrong: the slope share only exposed it. Traced round by round, all three
red entries are one rule, **a dissolved trace's room measured against a mixture larger than its own solvent**:

- `open()` (equilibrium.cpp) counts a species a trace, and lets it grow, against the whole cell's matter. Separate's dried
  dish holds 11 quanta of water under 6e-4 mol of air: in one round copper_ion grew to exactly 1e-4 of the cell (6.34e-8
  mol, 6,000 times its film), and from there the hydroxide went to 1e-89 and the rounds crawled.
- Stage 1589's solve counts a major against its mixture already, but a trace's room against the whole solution. In
  separating_funnel's step 14 a water film merges into cyclohexane, and five solutes grew to exactly 2e-4 of the oil-led
  solution (Stage 1593's cap), 16 times their water, and the rounds diverged (441 K). Main's corpus has no separating_funnel
  line; these two cells are this stage's harvest, true states of the game (one holds no dissolved oxygen).

**The rule, one for both solves:** a dissolved species is a trace or not, and grows as one, against its solvent (the sum its
own activity is over), by its share of it: its change less its solvent's (1589's `turn`, the mixture's own growth apart).
A liquid and a gas keep the cell's matter: a liquid forming from its seed is its own mixture's whole, and measured so it
could grow only e^2 a round (Stage 152's steam coming down as water stood). With it (scratch switch): film_settle.1 passes,
its reference unchanged; equilibrium_solve answers every open cell (0 of 1416; the most rounds 65 to 26 in a beaker, 66 to
26 in a film); equilibrium, corpus, rusting and alum pass.

**Two guards whose reason the rule takes away:**

- Stage 563's `FILM_BESIDE_GAS` keeps a film's last solvent where its gas outnumbers it ten thousand to one, because "the
  solver gives up on a trace of acid under much gas" (TDD_563): this fault.
- Stage 1345's speck rule skips the solve of a speck with ions in it, because the full solve gave a speck no answer: this
  fault too. With both gone the alum film boils out with its salt, and the last speck (378 quanta at 520 K) is solved and
  answers, at rest at the edge.

**And the edge to the cell's numbers:** `at_edge` asks for the ionic strength within DRY_EDGE (0.1 %) of the range's edge;
one quantum of a 378-quanta film is 0.26 %, so the whole-number cell can stand just under it for good (19.97 against
19.98).
Allowed to a quantum of the liquid (as X3 has allowed since Stage 563), every run dries, the acid gone as KHSO4 and
Al2(SO4)3. A film of more than a thousand quanta reads as before. Owed: the dry time is two-valued (near 365 s or 708 s, by
whether the last speck goes before the liquor's second portion), and the invariant's 5 % between gases fails in two of six.

### The mend as built (the inbox's word, 2026-12-27: all three parts, on conditions)

- **The rule** is in both solves: `open()` (equilibrium.cpp, a dissolved species' `mixture` its solvent's sum and its
  change `by_share` less its solvent's) and Stage 1589's (`of_mixture`: an aqueous species' `sums.solvent`).
- **The two guards are gone, and each one's own case is a test:**
  - 1345's speck: film_settle's first case. With the rule taken back out (main's solve) and the skip gone, separate's dried
    dish has no answer ("the rounds take next to nothing of their steps") and its settling gives up 1 of 1 solves, so with
    2000 more quanta of water; with the rule, every speck answers and none is given up.
  - Stage 563's: film_settle's third case, 4,000 and 40,000 quanta of water as 10 mol/kg sulfuric acid under 1.4e10 of air.
    It answers with the rule and without it, at 298, 330, 373, 420 and 450 K: its stated reason ("the solver gives up on a
    trace of acid under much gas") had gone before this stage. What the guard still did was keep the alum film's last
    solvent from boiled_out, the one thing residue_dries.4 needed undone.
- **film_settle's rule check** (it asked that a speck with ions take no solve) now asks what replaced it, more strictly:
  every speck is solved, ions in it or not, none given up, under GUIDE_QUANTA and with 2000 more quanta of water.
- **The edge to a quantum:** `at_edge` holds at `min(DRY_EDGE, 1 - 1/liquid) * MOST_IONIC_STRENGTH`, the liquid in
  quanta. Over 1000 quanta 1 - 1/liquid > 0.999 = DRY_EDGE, and a film reads as before; under it the tolerance is a
  quantum of its water (378 quanta: 0.26 %, the speck's 19.97 at the edge), the same allowance X3 has made since 563.

### residue_dries.4's two dry times (a question for the user, through the inbox)

With the mend every run dries, none giving up a solve: by nitrogen, air and oxygen, 0.7 times the liquor 707, 362 and 710
s; 1.0 times 361, 389 and 389; 1.3 times 366, 710 and 367. The invariant takes the first step with no liquid, and its 5 %
(unchanged) fails where the two of a pair part. Each run is one of two paths of the same process:

- At 400 K the alum dehydrates and feeds the edge film in bursts (130e6 quanta of alum to burnt alum in one step, the film
  2.43e6 to 4.50e6 quanta, T down 4.7 K), and boiled_out empties it between them.
- **A** (361 to 389 s): a boil-out takes the whole film in a gap, where that whole extent gains entropy; a hair decides it
  (1.0 times: taken whole in nitrogen at 2.498e6 quanta, in part in air at 2.436e6, then refilled).
- **B** (707 to 710 s): none does; the alum is gone by 440 s, and the acid film dries by its own evaporation at the edge,
  2.9e6 to 553 to 3 to none quanta as it warms from 405 to 494 K. A hot bisulfate film keeping its water is the nearer the
  bench.

### The two paths' cause, traced (2026-12-27), and the user's word

Neither a "dry for good" measure (it reads as the first dry step does) nor a boiled_out rule that leaves a film its own
step's reactions feed (it never fires: the dehydration gives its water off as steam) changes the two paths: measured, the
latter's runs read 356, 355, 355 / 354, 712, 355 / 710, 713 s. Traced step by step at 1.3 times, nitrogen against air,
they part at 350 to 355 s and 125 C, where each has crystallised KHSO4 out of a 112 to 115 ug acid film. In air the film
goes at 355 s; in nitrogen it stays at the edge, and at 372 s and 131 C the 668 umol of alum still solid dissolve into
it in one step (59.7 mg of water), which then dehydrates and dries by 710 s. With no film the same alum stays solid from
355 s to past 460 s at 125 to 149 C, going slowly to the trihydrate, its water off as steam.

The physics missing: potassium alum melts in its own crystal water at 92.5 C, and the kernel melts it only into a liquid
already there, so whether a film happens to last to 131 C decides it. That is C-14's (hydrates that melt in their own
water, under T-CORE-5, Chem's). The comparison of dry times is a known wrong, warned, by the user's word of 2026-12-27
to the Inbox (`alum_melts_only_into_a_film`, owner Chem, until C-14); the case's other checks, the 5 % and the first
step with no liquid, are as they were.

## Records on the merged tip (2026-12-27, main a2a0311b2 with Stage 1626)

- alum: 23 lines of readings beyond their resolution, listed for the user (`make approvals`); cause: the trace judged against its
  own solvent in both solves (the acid film's water held as the kernel holds it), on 1626's drained tutorial. Its points
  cut again; its whole cheaper (16848 to 16777 steps, its busiest 1718 to 1691); its second part's busiest sample at 100
  times 24 steps over the 18 owed, recorded under Stage 1376's debt, for the inbox's word.
- emulsion, extraction, separating_funnel, soap, triiodide: digests only, no reading moved; cause: the swirl a shaken
  vessel can hold kept while it is shaken (`set_stirring`).

## Every record against main (2026-12-27: main f54c9a60f, the merge base, against 6888d6925)

The branch changes 205 record files: 198 in `bench/verify` of 98 experiments, `shares_pending.txt`, and the sessions' six files,
`demo` and `pressure` (made again on 12-25, `demo` within its instruments' resolution, `pressure` one reading beyond).
Of the 98, 86 move their digests and readings within their resolution only: alkaline_earths, antacid, batch_settling, battery, beer, bell_jar, boiling, boiling_point, buffer, calorimeter, capillary, carbonate_curve, charles, combustion, combustion_ideal, conductivity, crystal_violet, density_column, dilution, divider, dumas, electroplating, emulsion, entropy, ethanol_rises, extraction, fizz, flames, freezing_ideal, galvanic_cell, glassware, gravimetric, hardness, heating_curve, hydrogen_volume, iodide_electrolysis, iodine_clock, isopycnic, job, kc, lechatelier, magnesium_oxide, metal_unknown, mixtures, molar_volume, mountain, nernst, neutralisation, oil_and_water, partial_molar_volume, peroxide, precipitate, prepare, qualitative, quota, rate, rates, redox_titration, salts_ph, sedimentation_equilibrium, sedimentation_velocity, seed, separate, separating_funnel, settle_or_spin, siphon, size_by_settling, soap, solubility, solution_heat, specific_heat, spin_a_solution, spin_law, standard, standard_addition, standardise, sulfate, tap, thermometer, thermometer_ideal, titration, titration_curve, torricelli, vacuum, vapour, vinegar.

Twelve move readings beyond it (`make approvals` lists them). Traced: where this document or 830's names the cause.
Otherwise the stage's own changes, not separated experiment by experiment: 830's dissolved oxygen in every aqueous
liquid, iron(II) oxidised by it, and the trace solved against its own solvent with its film dried to a quantum.

| Experiment | Beyond | The most, of its resolution | The reading | Cause |
|---|---|---|---|---|
| henry | 16 | 497 | step 1, co2 kPa 790.6 to 740.9 (and ctrl kPa) | traced: the air's oxygen dissolves (830's TDD) |
| triiodide | 64 | 41 | step 22, funnel_2 uS/cm 176.8 to 140.3 (and its water, beaker_b's) | the drained funnel holds as before Stage 712 (above); not traced further |
| yield | 33 | 27 | step 21 "Until it is dry", beaker 36.74 to 34.00 C (funnel, flask water, nitrogen) | not traced: a drying funnel's film |
| demo | 34 | 24 | step 34 "Let it cool", bath water 213.32 to 213.09 g (and its ice) | not traced: the ice bath |
| copper_ore | 39 | 6.0 | step 20 "Until it has drained", funnel_2 water 1.226 to 1.286 g (its pH, uS/cm) | not traced: a draining funnel's film |
| copper_cycle | 16 | 5.6 | step 16 "Until it has drained", funnel 27.98 to 27.42 C (dish, beaker) | not traced: a draining funnel's film |
| activity_series | 7 | 3.1 | step 7, iron_sulfate pH 5.719 to 5.687 (tube d2 alike) | traced: iron(II) oxidised by the oxygen (above) |
| alum | 32 | 2.2 | step 20, bath ice 124.029 to 124.052 g (its water, the dish, three warnings' times) | traced: the acid film against its own water (above); the bath not traced |
| ammine | 30 | 1.5 | step 23, bath water 167.511 to 167.495 g (and its ice) | not traced: the ice bath |
| syringes | 2 | 1.4 | step 5, water_b water 56.4999 to 56.514 g | listed in 830's TDD: its dissolved oxygen |
| freezing_point | 6 | 1.4 | step 14, bath water 102.346 to 102.360 g (and its ice) | not traced: the ice bath |
| ksp | 2 | 1.3 | step 25, flask_b pH 5.160 to 5.147 | listed in 830's TDD: its dissolved oxygen |

## Pace on the merged tip (2026-12-27): two rises accepted by the inbox

- demo: the gate's ARM pace (run 52097602372) found it dearer than main beside it. Counted on the Mac at the gate's main
  (8948845f4) and at 5a903d2d1: work_most 2.762 to 2.900 G instructions (+5.0 %, step 39, "The liquor through"), work_all
  91.5 to 95.6 G (+4.5 %), at 100 times 2.557 to 2.684 G and 34.8 to 36.4 G; its steps the same (10279 and 10273, the
  busiest 374). Each step's solves do more: the trace is solved against its own solvent. Accepted by the inbox (2026-12-27)
  as owed under Stage 1167's debt; a cheaper solve is optimization work.
- alum: its second part's busiest sample at 100 times 18 to 24 steps (its points cut again), its whole cheaper (16848 to
  16777 steps); accepted by the inbox (2026-12-27) under Stage 1376's debt.
- copper_cycle: at 100 times 2683 steps, 3 over the 2680 owed (the gate's verify_golden, run 52101629133); main within it,
  890 the same digest, the same 4683 steps at 10 times and the same busiest sample (663). Owed under Stage 773's debt by
  the inbox's word (2026-12-27), which takes any further such hair (5 % or less) the same way, each listed here.

## A dish dried to its last quantum cracks under the next drops (kernel-check, run 52070081618)

Puzzles 27 and 41 (`puzzles_1334.3`, `puzzles_1528.1`, `.2`) boil 2 mL drops dry on one dish, then pour the next
drops after 60 s, at 130 C. On main the dried dish kept 15 quanta of liquid at the activity model's edge (DRY_EDGE
0.999 held every film); with the edge at a quantum of the liquid, the solve boils them out and the dish is dry. Stage
714's strain reads a contact by its liquid's effusivity, not its amount: main's 15 quanta read as the glass already
wet, and the next 2 mL from the room arrived as no new contact (strain 0.84). On the dry dish it arrives whole: strain
1.09, the dish cracks, its drops run out and leave no crust. Bisected: the edge alone (the speck skip and the solves'
rule leave the strain at 1.09 and 0.84 as before).

The cold drops on a dry 130 C glass dish cracking it is Stage 714's model as it stands; the 15-quanta film was what
spared it. The two walks let the dish cool to 60 C before the next drops (and check it is whole). For the strain's
owner: a contact's share does not weigh how much liquid makes it (a film of 15 quanta wets the whole face).

## separating_funnel's shake, 1.46 times its instructions (pace-hold, 2026-12-27)

Bisected over the branch's first parents: 5.80 G (the dearest sample's instructions) before main's merge of Stage 1345's
land, 7.44 G after it (main alone 5.22 G, the record 5.11 G). Taking each of main's kernel and lab merges out of the
branch's tip again: Stage 1464 (a stir near the brim) alone brought it back to 5.84 G.

The cause is this branch's, Stage 830's D2 mend (`set_stirring`): a vessel with no swirl and nothing held up forgot what
its swirl could hold, so a save that does not tell of it loads as the running lab. A shaken funnel has no swirl (a hand's
shake is work, not a turning), so it forgot it every step and worked it out again every step: since Stage 1464 its brim
too, some twenty lyings of its two liquids each time (2,800 times in the tutorial's shake). Main never forgets it, and
worked it out once.

The mend: a shaken vessel keeps it, and its save tells of it then (`state_tables.cpp`, swirl_holds while shaken), so D2
holds as before. separating_funnel 1.085 of its record (5.52 G); no reading moved, its digest did (records made again).
Held by `separating funnel: shaken, what its swirl could hold is kept and saved, and a lab saved mid-shake goes on as
the one that was not (Stage 890)`, and Stage 830's own D2 case.

## A test's pour, said after the land (Stage 1655)

`test_over_brim.cpp`'s rivulet case pours at 0.8, not 0.86 (Stage 830's change, carried here): at 0.86 its front ran 16.6 px
a frame down the 49 px it is timed on, so two steps of it fit or one, by where in a frame it came over the brim; under
16.4 px two always fit. The test's timing alone, no behaviour.
