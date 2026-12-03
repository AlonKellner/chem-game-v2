# TDD 161: What a rate reads, and what an instrument reads (Stage 161)

The redesign's T-CORE-4 (its guide's part) and T-CORE-6's third part (`docs/roadmap/REDESIGN.md` §4; R-CORE-1).
After Stage 160 the largest group of experiments under 100x was the titrations and the pours: fifteen held near
20x to 40x by one species of a vessel that was only being poured into. **This stage changes behaviour** (the
steps a lab takes, and what a pH and a conductivity are read of): the records are made again, with what moved below.

## 1. What held a titration

`chem_tool pace vinegar` with `CHEM_GUIDE_TRACE=1`: of the run's 2,369 steps, 1,653 were set by the flask's sodium
ion. The guide lets no species of a cell change by more than 2 % of itself in a step (`GUIDE_SHARE`). A flask
under a burette holds no sodium to begin with; each step may add a fiftieth of what has run in so far, so the steps
grow only as fast as the titrant does: 4 ms as the tap opens, 17 ms a second later, 82 ms after five.

The 2 % is there because a rate is taken as the cell stood when the step began: a rated reaction's by its solution,
an outlet's by its vessel's level. Nothing reads the flask's sodium. What the burette lets in comes at a rate the
burette's level sets, and the flask's equilibria are its balance as the step ends, at any step.

## 2. A larger share for what a vessel takes from an outlet

`Simulation::guide_after`: what is condensed in a cell (a liquid, what is dissolved, a solid) may change by a half
of itself in a step (`GUIDE_APART`), where in that step

- the cell took liquid from an outlet or an overflow (the taker of a drain edge's or an overflow's flow), and
- no rate read what is condensed in it: no rated reaction had a rate in it (`react()` marks the cells where one
  asked anything), no circuit's step changed it, it gave nothing by an outlet or an overflow, it is not sealed, the
  closure moved nothing to or from it (a crossing, a tube's slug, a pump), and nothing else moved matter over its
  edges but its own settling and its vessel's layers.

Every gas, and every other cell, keeps the 2 %. A half and not none: a rate that begins as an amount grows (a salt
past its solubility) begins within a step of it.

**Why so narrow.** First written as "the 2 % only where a rate read the cell", for every cell. Two things the 2 %
had been holding without anyone saying so then showed:

- **Gas swept through a vessel.** A condenser between a flask and a beaker takes the flask's gas and gives its own
  on, each step at its mixture as the step began. With its gas free to change by a half a step, its mixture at the
  end of the demo's distillation was another.
- **The closure.** A siphon between two syringes (`lab_tests.syringe_lab.15`) took 9 steps where it had taken 267,
  and had run 15 mL of its 35 in a minute where it had run them all: what moves along a hose goes by the closure's
  own calls, not by the transfers the guide's flows count, so nothing marked the syringes as read.

Both are now named in the rule (a giver of settled gas; a sealed cell, a crossing's ends), and the larger share is
kept to the one case it was wanted for. Every other cell's steps are as they were.

## 3. Hidden heat, by what hid it

The guide holds a step to the heat a phase change or a reaction took that no conduction saw (0.03 K of the cell,
or 0.1 J). It measured that as what was left over: the temperature the conducted heat and the work would have made,
against the temperature the cell came to. In a cell that takes matter the rest is the stream's own heat and the
cell's new capacity, no phase change at all: a flask under a pipette was held to a hundredth of a second by it.

Now it is what hid it: each reaction's extent in the step in that cell (the rated ones', the settling's, a solve's
told as extents: Stage 158) times its enthalpy at the cell's temperature. Where no matter moves the two are the
same number. The Stage 101 terms that made the old measure right for a jar pumped down (a sealed cell's flow work,
a pump's sweep) are gone with it.

What is still hidden heat is real: the first drops into a dry flask evaporate until its air is saturated
(`water_vaporization`, 6.6 J in the first step), and the guide holds those steps as before.

## 4. What an instrument reads: a cell's speciation

With the first form of §2 the demo's condenser read 0.90 µS/cm where it had read 0.83; with the second, 0.70. A run
with every limit of the guide ten times tighter (§5) reads 0.849 on both builds. The readings were not near it, and
not near each other, because of what they were readings of: the condenser's film is 4 mg of water holding **six
quanta of hydrogen ions and six of bicarbonate**. One quantum is a sixth of its conductivity.

`Simulation::speciation(state, meta)`: a cell's species in real numbers, the solve's answer of the cell as it
stands (an open cell, solving on, an answer found), else its whole amounts. `chem::ph` and `chem::conductivity`
take such amounts (the same mixture, the same sums: one template over whole and real amounts). The lab's pH and
conductivity (a vessel's view, the report, the session's readings) are read of it (`Lab::Impl::speciation`, kept
while the vessel's cells stand as they are).

- The state is what it was: whole amounts. The speciation is a view, a pure function of the state and the cell's
  standing.
- A vessel of more than a few thousand quanta of each ion reads as it did, to the instrument's last digit.
- Not yet read of it: the indicators' colours, the electrodes (`ion_terms` in the circuit), a rated reaction's
  drivers. They are the redesign's same item, later.

## 5. A session against its converged run

`LAB_GUIDE_SCALE=x` in the environment: every lab of the process takes its guided steps with each of the guide's
limits times x. With 0.1, `chem_tool run SESSION --record` makes a record of a run near its converged one, and
`chem_tool bench SESSION --check` that record tells how far each reading of the game's own steps stands from it,
in instruments' resolutions. A measuring aid; nothing in the game sets it.

Both sessions, each reading against the near-converged run (the same record for both builds):

| Session | Build | Readings beyond an instrument's resolution | The most |
|---|---|---|---|
| demo | main | 10 | 2.9 resolutions: the condenser's conductivity (0.834 µS/cm, the converged 0.847) |
| demo | this stage | 8 | 1.5: the condenser's temperature (main's 1.5 too); then the beaker's water, 1.3 (main's 1.3) |
| pressure | main | none | 0.66 of a resolution |
| pressure | this stage | none | 0.66 of a resolution |

The game's steps are not at the user's contract ("converged": within an instrument's resolution of short steps)
for the demo's session on main either; this stage takes the worst of it from 2.9 resolutions to 1.5 and adds none.
What is left (the condenser's temperature as the distillation ends, the beaker's water after it) is as it was.

## 6. What moved

### The sessions against main's records

| Session | Readings moved | Beyond an instrument's resolution | Of the rest, the most |
|---|---|---|---|
| demo | 868 | 2: the condenser's conductivity at commands 17 and 18, 0.834 to 0.847 µS/cm (3.0 resolutions): onto its converged value, by its speciation (§4) | 0.68 of a resolution (the condenser's pH, 5.839 to 5.832) |
| pressure | 113 | none | 0.0009 of a resolution |

The demo takes 13,844 steps where it took 14,225; the pressure session its 1,893.

### Every test

`ctest`, 1,520 entries, the long tier too: all pass but the five that hold the sessions' records and the 20 that
start from the demo's (they pass once the records are made again). The core's 515 pass in the sanitizer build.
One expectation is changed:

| Test | Was | Is | Why |
|---|---|---|---|
| `experiments.78`, standardise: the base's concentration by the student's titration | within 0.5 % of the truth | within 0.6 % | the base run in is 26.01 mL where it was 25.99, a division of the burette's later: 0.50 % off where it was 0.42 %. The game's own report still says "yours is within it" |

New tests: a flask under a burette for forty seconds at a 100x clock takes 26 steps where it took 188, and its pH,
conductivity, volume and temperature are within the instruments' resolutions of the run held to a fiftieth
(`test_guided.cpp`); a film of 0.1 mg of water in damp air holds 0.26 of a quantum of hydrogen ions and reads pH
5.61 and 0.96 µS/cm, as a kilogram of the same water does, where its whole amounts read pH 7.00 and 0.06
(`test_equilibrium.cpp`).

### Alum's last wait, and the pace tool's limit

`chem_tool pace alum` stopped at its step 20, "waited 7200 s": the crucible, dried on the suction and put on the
bench, is to warm past 19.5 °C, and stood at 19.4. It stands there while its last water evaporates, down to what the
film of the liquor's acid holds; then it warms. On main that took 2 h 5 min of the lab's time and the pace tool's
two-hour limit let it through by its margin. With this stage's steps the washes leave less acid on the crystals (a
run at steps a tenth as long agrees with this stage's to 0.01 K, and not with main's), the water has further to
go, and the wait is longer. The physics and the tutorial are as they were: `lab_tests.alum_lab` pass, their pupil
waiting up to 20,000 s. The pace tool now waits as long (`WAIT_MOST_S`). Lowering the tutorial's 19.5 °C to 19.0
was tried and undone: the crucible is then weighed with more of its water, and the report's yield is "off by".

### The pace

`tools/pace_survey.py`, main's build and this stage's run side by side (the same load on both). The steps are
exact; a speed is the machine's that minute, and between two runs of one build it varies by a third (experiments
whose steps did not change came out from 0.6 to 1.7 of main's speed: no finding).

| Worst moment's speed | 10x cap: main | this stage | 100x cap: main | this stage |
|---|---|---|---|---|
| under 10x | 4 | 4 | 3 | 3 |
| 10x to 30x | 22 | 21 | 16 | 13 |
| 30x to 100x | 32 | 34 | 27 | 31 |
| 100x or more | 14 | 13 | 26 | 25 |

Sixteen of the 72 experiments take fewer steps in their worst ten seconds; every experiment's steps together,
255,084 to 236,884.

| Experiment | Steps in its worst ten seconds | All its steps | Speed, 10x cap | 100x cap |
|---|---|---|---|---|
| titration_curve | 313 to 165 | 1977 to 1024 | 28x to 35x | 40x to 63x |
| redox_titration | 296 to 164 | 3553 to 2055 | 15x to 23x | 21x to 36x |
| vinegar | 295 to 164 | 2369 to 1389 | 22x to 29x | 30x to 52x |
| hardness | 289 to 164 | 1456 to 1078 | 25x to 37x | 33x to 51x |
| conductivity | 289 to 164 | 1563 to 1076 | 19x to 30x | 26x to 50x |
| titration | 289 to 165 | 1925 to 1168 | 31x to 39x | 37x to 71x |
| standardise | 290 to 203 | 1888 to 1436 | 31x to 48x | 38x to 62x |
| carbonate_curve | 454 to 328 | 2328 to 1531 | 20x to 27x | 26x to 34x |
| demo | 705 to 586 | 13735 to 12071 | 20x to 21x | 21x to 24x |
| buffer | 556 to 465 | 1679 to 1497 | 16x to 19x | 19x to 22x |
| gravimetric | 292 to 261 | 8389 to 8021 | 28x to 28x | 40x to 41x |
| ksp | 290 to 263 | 4030 to 2821 | 16x to 17x | 22x to 22x |
| quota | 756 to 687 | 4433 to 4223 | 17x to 19x | 19x to 20x |
| syringes | 71 to 65 | 333 to 317 | 25x to 27x | 135x to 155x |

`data/pace.json` is made again from three surveys (Stage 163's rule: each experiment's steps, the same in all
three, and the slowest of its CPU's figures).

The six that titrate from a burette go from about 290 steps in ten seconds to 164, and what holds them now is the
hidden heat of their first drops (a dry flask's air taking up water) and a pipette's own level. They are within the
simulation thread's reach of 100x (T-CORE-14), where they were not.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 161.1 | What holds a titration; the share by what a rate reads; its two failures; the rule kept to an outlet's taker | Done |
| 161.2 | Hidden heat by the cell's transforms | Done |
| 161.3 | A cell's speciation; pH and conductivity read of it | Done |
| 161.4 | `LAB_GUIDE_SCALE`; the sessions against their converged runs | Done |
| 161.5 | Measured: every test (release, and the core's in the sanitizer build), the sessions, the pace | Done |
| 161.6 | The user's approval of the change; the records made again; the gate; the pre-land; the sign-off | Done: "Approved, re-record, land 161 and proceed" (2026-12-03) |

## Open

- **The larger share is kept to one case** (§2). Two things the 2 % held without saying so were found by trying
  it wider; there may be others (a pour by hand runs at 1x and was not looked at; a funnel's cake). The redesign's
  T-CORE-8 (each process owning its links, and saying what it read) is where "the share only where a rate read
  it" can be said for every cell.
- **The demo's session is not at the convergence contract** (§5): the condenser's temperature at the end of the
  distillation (1.5 resolutions) and the beaker's water after it (1.3), on main as here. `LAB_GUIDE_SCALE` measures
  it; no gate holds a session to its converged run yet (the `converge` cases hold their own scripts).
- **A titration's end point at a fast clock** is found a step late, and steps under a running burette are longer
  now: standardise's base, 0.02 mL (§6). At 1x a step is a sixtieth of a second, as before.
- **What else reads whole amounts of a few quanta**: indicators' colours, the electrodes' exchange currents
  (`ion_terms` of the cell), a rated reaction's drivers.
- **A circuit's heats** (an electrode's half-reaction's enthalpy, its joule heat) are not in the flows' extents, so
  the guide's hidden heat does not see them (it saw their joule heat as hidden before, by the leftover): T-CORE-3.
- **Alum's last wait** is two hours and more of the lab's time for a film's last water. Whether the experiment
  should end so is the experiment's question.
