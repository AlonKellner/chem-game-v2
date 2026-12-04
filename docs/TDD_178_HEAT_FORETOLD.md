# TDD 178: The heat a phase change takes, foretold (Stage 178)

GAME_SPEC §5 (Conduction), §7 (Asked again after the heat), §3 (The step's length). The redesign's T-CORE-9, a
first part (`docs/roadmap/REDESIGN.md`); R-CORE-1. **Behaviour changes**: a cell at a boil is taken by the heat
solve to keep its temperature, and takes fewer steps; a rated reaction that stood at its balance as a step began
takes the step's heat in that step (an ice bath's water no longer stands a step's melting behind).

## 1. Why

Stage 173's table named two heads this stage is about. **Hidden heat holds steps short**: a cell at a phase change
keeps its temperature while the heat solve, which knows only its heat capacity, takes it to warm; the guide holds
such a cell's step to a hundredth of its capacity over its links' conductance (demo's condenser 538 steps of ten
seconds, dumas' flask 530, a crucible's film). **And ice holding a temperature reads off at long steps**
(freezing_point, heating_curve, charles' baths, alum's bath over most of its play: 2 to 13 resolutions).

## 2. What changed

- **The share a cell's fast equilibria hid, foretold** (`Simulation::foretell_hidden`, `hides_`): as a step begins,
  from the last step's own flows (each edge's conducted heat; each cell's extents of its fast equilibria, times
  their enthalpies): the part of what the equilibria took that went the same way as the conducted heat, and no more
  than came, over what came; 0 to `MOST_HIDDEN_SHARE` (0.999); nothing where less than `hidden_joules` came. The
  flows are in a save (and, since Stage 181, in the digest), so a loaded lab foretells as the saved one did: no new
  state.
- **The heat solve takes that cell's capacity as `C / (1 − share)`** (`conduct_heat`): in its matrix, its closed
  forms, its entropy check and its balance alike. Its bound is untouched: no cell past its network's extremes by
  the cell's own state and capacity (T1), so a foretold cell whose liquid has gone is cut where it always was.
- **The guide counts what was not foretold** (`guide_after`): the hidden heat less the share's part of the step's
  conducted heat, against the limits it had; and a foretold cell may be warmed, in the solve's own account, by
  `pinned` (`GUIDE_PINNED`, 0.025) of its driving difference a step. `pinned` 0: nothing foretold, no second pass,
  as until this stage (`LAB_GUIDE_PINNED=0`; `--converge p0`).
- **The rated reactions asked again after the heat** (`react(true)`): each that took nothing before the heat, made
  no nucleus and stood at its balance (its affinity nought, or its affinity's factor under a millionth), or was cut
  at its affinity's end having taken something, is asked once more once the heat is in. What it then takes is the
  exact answer for a balance that moved steadily over the step, followed at the reaction's rate: with `far` the
  extent to its affinity's end as the cell now stands, `b0` what it was behind by as the step began (the extent to
  its end then; nought for one that took its way there) and `x` what its law asks of the step over `far`, it takes
  `far − ((far − b0)(1 − e^−x)/x + b0 e^−x)`: all of `far` where it is fast against the step, an exponential's
  share of an old imbalance, half its rate's asking of a new one. What the first pass carried of it under a quantum
  is put back (carried twice, a reaction too slow for a quantum a step went at twice its rate: §3.7). Its cell
  counts as one where a rate was held short (it keeps the amounts' fiftieth, as an ice bath did).
- **A share that misled** (`conduct_heat_once`): a share foretold is a wager that the cell's transforms hide again
  what they hid. Where the foretold solution, by the cells' own capacities, would carry a link's ends past each
  other, the network's shares are dropped and the solve made again without them (T1 and T2 are the solve's by the
  capacities it is given).
- **Two tutorials' checks of a pour typed on the screen** (§5): alum's beaker under 26 g of water after it (24),
  the ammine's ethanol bottle under 186 g (185).

## 3. What was tried, in order (each on Stage 173's measure)

1. **The hidden heat weighed by what the cell's links could carry of it** (`G h / C`, one at most). 139,164 steps
   to 121,744, and demo, quota and gravimetric newly beyond a resolution, freezing_point 1.9 to 5.7. A phase change
   fed by conduction errs by the hidden difference over twice the driving one whatever the cell's size: the old
   rule's hundredth of the drive is right for it.
2. **That, with the swing held as a temperature's change** (0.5 K): quota mended, the ice baths not.
3. **Split into what conduction paid for and a reaction's own heat**, the second alone weighed: only
   activity_series, heating_curve and the titrations gained (8 % of the steps touched), and ice melting in its own
   warm water and the titrations' outlets read farther. The hidden limit guards several couplings at once; it is
   not loosened by a rule. Dropped.
4. **The share foretold, every reaction's hiding counted** (this stage's first form, `pinned` 0.5): dumas' worst
   point 357 steps to 13 at the same reading; demo 1.0 to 2.5, freezing_point 2.4 to 5.4. Ice's melting is a rated
   reaction's: it hides the heat a step on, and foretold as hidden in the step it made the lag worse.
5. **`pinned`** at 0.5, 0.1, 0.05, 0.025 and 0.01: demo's condenser reads 2.5 off at 0.05 and over, 0.6 at 0.025
   (0.95 with nothing foretold), in 28 % fewer steps; at 0.01 the steps are back.
6. **The lag**: an ice bath at steps of a second read 0.03 g behind short steps, one step's melting. A second take
   for a reaction cut at its end, bounded by what its rate had asked: half the steps still lagged (on the next
   step the reaction stands at its balance and is not cut). The second pass for what took nothing alone: none
   mended (in a steady bath every first pass takes the last step's heat). Both: the bath is handed to the second
   pass once and stays there.
7. **What the tests found in the first whole form** (35 failing, 9 of them not records): a reaction too slow for
   a quantum a step carried its fraction in both passes and went at twice its rate (Sheng's induction time of the
   pentahydrate's first crystal 3090 s for 6120 to 7200; malachite's decay 0.0016 off its exponential; ethanol's
   vapour "burning" eight quanta in an hour): only what stands at its balance is asked again, and its carry put
   back. Two conservation sweeps lost entropy (43 kJ/K in a step): a share foretold of a cell that did not hide
   again, its network carried past where its ends meet: the misled share's fallback. A clock at 600x ran at half
   after a pour: `pinned` held a flask of acid at rest, whose evaporation the room's heat pays milliwatt for
   milliwatt (foretold whole): `pinned` is counted in kelvin with the hidden heat's own floors under it. And M4's
   salted ice bath read 1.28 of a resolution (0.75 on main): asked the whole of its rate at the step's end's
   imbalance, a melting led by half a step where it had lagged by one: the moving balance's own solution (0.61).

## 4. What moved

### Every experiment (`tools/converge_survey.py --scales p0,1`: nothing foretold against this stage, at the same points)

Ten seconds from each of 1,957 points at the 100x step's cap, against short steps and their spread. All 72
complete. Steps over all points: 137,478 to 130,952. Experiments with a point beyond one resolution: 20 to 18
(demo and vacuum leave; none joins). **Points beyond one: 287 to 159.**

| Experiment | Steps, all its points | Its worst point | Farthest reading (resolutions) | Points beyond one |
|---|---|---|---|---|
| alum | 12907 to 12082 | 2400 to 2400 | 7.58 to 2.97 | 182 to 93 of 322 |
| ammine | 6572 to 5406 | 397 to 397 | 22.66 to 22.66 | 51 to 15 of 89 |
| charles | 189 to 189 | 41 to 41 | 9.22 to 9.22 | 5 to 2 of 8 |
| demo | 9215 to 6442 | 538 to 538 | 1.49 to 0.67 | 1 to 0 of 69 |
| dumas | 3479 to 2384 | 528 to 269 | 0.17 to 0.17 | 0 to 0 of 64 |
| freezing_point | 2849 to 2826 | 468 to 468 | 2.10 to 2.10 | 11 to 14 of 23 |
| gravimetric | 5708 to 5330 | 189 to 189 | 0.69 to 0.69 | 0 to 0 of 78 |
| heating_curve | 1944 to 1947 | 583 to 583 | 7.54 to 6.68 | 3 to 3 of 23 |
| mixtures | 380 to 344 | 59 to 59 | 0.13 to 0.14 | 0 to 0 of 18 |
| quota | 3189 to 3057 | 601 to 601 | 0.21 to 0.21 | 0 to 0 of 27 |
| solubility | 1560 to 1560 | 94 to 94 | 0.36 to 0.64 | 0 to 0 of 82 |
| vacuum | 1101 to 1102 | 122 to 122 | 1.14 to 0.38 | 2 to 0 of 98 |

Two have more points beyond a resolution, neither a farther one:

- **freezing_point**, three points more of its salted bath (14 of 23 for 11), its farthest as it was (2.10).
- **alum's crucible on the suction flask**, 77 points: its temperature 0.16 K off (1.6 of a thermometer's tenth)
  where it stood 0.07 off, its steps 9 of ten seconds for 22: `pinned`'s price (§3.5). 166 points of the same play's
  ice bath come within a resolution.

### The sessions against main's records (`chem_tool bench SESSION --check RECORD`)

- **pressure**: 338 readings moved, four beyond a resolution, one reading at two commands: the flask's pressure
  after its thirty seconds of warming stoppered, 36.599 kPa to 36.776 (1.77 of the gauge's 0.1 kPa), and its
  temperature there, 73.873 C to 73.988 (1.15). Stage 166 found that reading unconverged on main and its converged
  value 36.800 kPa, 74.004 C (`docs/TDD_166_GAS_SHARE.md` §5): this stage stands 0.24 and 0.16 of a resolution
  from it, where the record stood 2.0 and 1.3.
- **demo**: 868 moved, four beyond a resolution, two readings at two commands, as the distilling ends (command 17):
  the receiving beaker 45.745 C to 45.323 (4.22 of a thermometer's 0.1), the condenser 56.360 C to 56.256 (1.04).
  Against the session with every limit a tenth and three tenths (`LAB_GUIDE_SCALE`):

  | | the condenser, C | the beaker, C |
  |---|---|---|
  | main's rule (nothing foretold), as built: the record | 56.360 | 45.745 |
  | main's rule, limits x0.1 | 56.206 | 45.843 |
  | this stage, as built | 56.2556 | 45.323 |
  | this stage, limits x0.3 | 56.2555 | 45.325 |
  | this stage, limits x0.1 | 56.2557 | 45.336 |

  The two rules do not come to the same beaker however short the steps, and every other reading of the session
  does (within half a resolution, each at a tenth of its limits). The condenser's vapour is a cell of a hundredth
  of a joule a kelvin against a watt a kelvin to its jacket: its time against its links is some 10 ms, over twice
  the guide's least step (1/240 s). Unforetold, the solve takes it to cool to its jacket within any step the lab
  can take and gives the jacket what that cooling holds, not what a cell at its dew point gives; the condensate
  leaves warmer than it should and the beaker with it. Foretold, the condenser reads the same to a ten-thousandth
  of a degree at every step. So the record's beaker was 0.4 K warm, at any step main could take.

### A pour typed on the screen (§2's two checks; and a correction to `docs/TDD_175_RATES_MEASURED.md` §6)

The ammine's play stopped at "20 mL of ethanol in": its bottle held 185.16 g after the pour, where the check asked
under 185. A pour typed on the screen is a hand's (`"about"`, Stage 50): the lab aims at the amount typed and
misses by up to a tenth, by a seeded draw whose key holds the world's count of steps (`Lab::Impl::by_hand`). A
stage that changes how many steps came before a pour draws another miss: main's was +9.8 % (21.96 mL of 20), this
stage's is -6.3 % (18.74 mL). The check passed 18.95 mL and over: a quarter of the draws a hand can make failed
it. It asks under 186 g now (a hand's least, 18 mL, leaves 185.75). Alum's check of the same kind, which Stage 175
moved from 22 g to 24 and put to how fine its crystals came, is of this cause first (its pours ran 18.3 to 21.6 g
of water across plays: a hand's tenth each way, the slurry's share within it): it asks under 26 g (a hand's
least of a beaker at its fullest leaves 25).

### The pace

`tools/pace_survey.py`, three surveys, and `data/pace.json` made again from them. At 100x or more at the 100x cap
with the steps on their own thread: 49, 50 and 51 of 72 (Stage 175's three: 51, 48 and 50; the machine loaded in
both). By experiment: demo 45x to 66 to 75x, the ammine 11x to 20 to 22x, dumas over 100x.

### The tests

`test_guided.cpp`, two cases: water boiling over a burner, twenty seconds at a clock of 100x: 27 steps for 68, its
water 0.0008 g from short steps' where it stood 0.014 g; an ice bath in a warm room, a minute: 0.0016 g from short
steps' where it stood 0.0039 g. M4's cases (`test_converge.cpp`): every one within a resolution, the salted ice
bath 0.61 (0.75). The kernel's 130 cases of sweeps, kinetics and measured data: as they were.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 178.1 | The hidden heat weighed by coupling, three forms: tried, measured, dropped | Done |
| 178.2 | The share foretold in the heat solve; `pinned` | Done |
| 178.3 | The rated reactions asked again after the heat | Done |
| 178.4 | Every test: what the first whole form broke, and its four mendings (§3.7); the survey of every experiment in the last form; the sessions against near-converged runs | Done |
| 178.5 | The user's approval and sign-off ("Approved, land and proceed", 2026-12-04: given on the first form's account, and held to the last form showing no more than it); the records and the pace made again; the sanitizer build (540 of 540 of the kernel's, the guide's and the convergence cases); the gate; the pre-land | Done |

## Open

- **A small cell foretold** (a crucible's film under suction) reads a little farther than it did, and a salted
  ice bath has three points more beyond a resolution (§4).
- **A rated phase change is not foretold**: the bath's steps are still held by its hidden heat (freezing_point
  468 of ten seconds, heating_curve's cup 583). Foretold as a boil's is, with its second pass, it read worse
  (§3.4): it wants the second pass's melting and the solve's share made one account.
- **The solve's bound still cuts a foretold cell at its source's temperature** by the cell's own capacity: a cell
  tiny beside its links (a condenser's vapour) cannot take a long step's heat in one go, whatever is foretold.
  That is T1 as it stands (no cell past its network's extremes when the conduction ends); to pass it wants T1 read
  at the step's end.
- Stage 173's other heads: an outlet's flow over a step (the liquids' session's), a gas's vessel warming or
  pumped.
