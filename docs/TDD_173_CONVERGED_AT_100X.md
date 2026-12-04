# TDD 173: What every experiment reads at 100x (Stage 173)

GAME_SPEC §3 (The step's length), §18 M4, §19. The redesign's T-CORE-15, the measure it is to be judged by
(`docs/roadmap/REDESIGN.md`); R-CORE-1. **No behaviour changes: every digest, record and golden as it is.** A
measure is added, and one saving of a frame's own work.

## 1. Why

R-CORE-1 asks 100x of every experiment. After Stage 168 the experiments still under it take 100 to 2400 steps of
their worst ten seconds where six would do, and a step's cost is by now spread thin (the solver's own lines 14 %,
the heap 12 %, nothing else over 7 %): what is left to gain is in how many steps a scene takes, which is the guide's
limits (§3: 0.5 K, 2 % of an amount, the heat a phase change hid).

Those limits were calibrated on a handful of sessions (`data/converge/`, M4's cases in the gate). Before changing
any of them the question had to be put to every experiment: **at 100x, with the limits as built, does a scene read
as it does at short steps; and which limit is what keeps it so?** Nothing answered it. This stage is the tool that
does, and its first answer.

## 2. The measure

`chem_tool pace EXPERIMENT --no-samples --converge SCALES` (`native/hosts/headless/pace.cpp`, `converged`). At each
of the play's points (a tutorial step's start, every minute of a wait: the points `pace` samples) the lab is copied
and ten of its seconds are played:

- **near where short steps put them**: the guide's limits a tenth, no step over 1/120 s (1200 steps or more);
- **again at half of both** (the limits a twentieth, 1/240 s): how far the two stand apart is the model's own
  spread at short steps (M4's words), which a scene with a nucleation or a boil in it has;
- **at the 100x step's cap** (1.67 s) with the limits times each scale asked: `1` as built, `3`, `10`; or one kind
  of limit alone, `k10` the temperature's, `h10` the hidden heat's three, `s10` an amount's share and the share of
  one no rate read; `1@0.5` names another cap, in seconds.

Each play ends at the ten seconds exactly (a frame's whole last step would end each at its own moment: the first
form of this measure did, and read a burette's extra second of running as an error of twenty resolutions). What
is compared is what the instruments read of every vessel (`lab::converge_readings`: 0.1 C, 0.01 pH, 0.1 kPa, 0.5 %
of a conductivity, 0.01 g of a substance in a phase), by `lab::converge_apart` (new: two sets of readings, the
farthest in its resolutions and which; a substance one holds none of is nought grams there, a pH one does not read
is not compared). A row tells each scale's steps, what held them (the guide's own account, as a sample's) and its
distance; the table subtracts each point's spread.

`tools/converge_survey.py` plays every experiment side by side and prints the table (`--show FILE ID` an
experiment's points one by one). `CHEM_PACE_SERIES="flask water l g"` prints a reading after every step of every
play (how the whole-step error above was found).

## 3. What it says (main at c84b0531f, 72 experiments, 1,940 points)

### As built

| | experiments |
|---|---|
| every point within one resolution of short steps (beyond its spread) | 52 |
| a point beyond one | 20 |

The 20, each with its farthest point (resolutions beyond the spread; the reading at 100x for the short steps'):

| Experiment | Points beyond 1 | Farthest | Reading | Its steps, and what held them |
|---|---|---|---|---|
| alum | 182 of 309 | 13.4 | the bath's water, 95.852 g for 95.986 | 16: the beaker's aluminium hydroxo ion |
| ammine | 60 of 88 | 23.1 | the crucible's conductivity, 4.17 uS/cm for 4.72 (elsewhere in its play its own spread is 21.9) | 30: the crucible's ammonia |
| torricelli | 1 of 3 | 21.0 | the dish's mercury, 628.53 g for 628.31 | 182: the jar's temperature, the dish's air |
| freezing_point | 13 of 23 | 11.6 | the bath's water, 38.396 g for 38.277 (its ice melting) | 58: the bath's hidden heat |
| heating_curve | 3 of 23 | 10.7 | the ice's water, 28.748 g for 28.858 | 109: the cup's water |
| siphon | 3 of 5 | 9.5 | the high beaker's water, 63.921 g for 63.823 | 90: a hydroxo ion |
| charles | 5 of 8 | 9.2 | the syringe, 58.26 C for 59.18 | 16: steam, the cap |
| separate | 3 of 11 | 8.3 | the funnel's water, 16.278 g for 16.362 | 56: the funnel's water |
| ksp | 4 of 32 | 8.0 | a funnel's water, 17.993 g for 18.074 | 55: the funnel's water |
| magnesium_oxide | 2 of 62 | 4.9 | the crucible, 720.78 C for 721.28 | 427: its hidden heat, its temperature |
| bell_jar | 1 of 3 | 4.2 | the jar, 0.99 C for 1.50 | 302: the jar's steam, the beaker's oxygen |
| gravimetric | 2 of 78 | 4.2 | the crucible's conductivity | 19: the crucible's water |
| rate | 3 of 34 | 4.2 | the hot beaker, 60.46 C for 60.04 | 18: steam, the oxide, the cap |
| thermometer | 2 of 6 | 3.9 | the thermometer, 43.91 C for 44.32 | 118: its temperature, its stem's mercury |
| copper_cycle | 3 of 20 | 3.3 | the funnel's water, 1.501 g for 1.536 | 348: the beaker's water |
| redox_titration | 2 of 28 | 2.2 | the burette's water, 44.735 g for 44.758 | 24 |
| demo | 2 of 69 | 2.1 | the condenser, 46.56 C for 46.34 | 271: the condenser's hidden heat |
| yield | 3 of 16 | 1.9 | the flask's water | 257: the beaker's carbon dioxide |
| titration | 2 of 14 | 1.5 | the flask's water, 32.647 g for 32.632 | 28 |
| standard | 2 of 9 | 1.1 | a flask's water | 65 |

They gather under few heads: **a liquid running out through paper or a tip, its rate taken as its level stood**
(separate, ksp, copper_cycle, yield, siphon, the titrations: 1 to 9 resolutions); **ice or a boil holding a
temperature** (freezing_point, heating_curve, charles' baths, demo's condenser, magnesium_oxide); **a gas's vessel
warming or pumped** (torricelli, bell_jar, thermometer, charles' syringe); and alum, whose bath loses water at a
rate the long steps misjudge over most of its play.

### What each limit keeps

All 1,940 points' steps together: 163,978 as built; every limit threefold 100,921 and tenfold 74,243; the
temperature's alone tenfold 153,568, the hidden heat's 145,856, the share's 116,824. Experiments with a point
beyond one resolution: 20 as built; 30 and 38; 21, 21 and 31.

So no limit is slack everywhere, and none is tight everywhere:

- **The share of an amount, tenfold, costs nothing in 22 experiments** (every point within a resolution, or as it
  was) and takes their steps from 23,782 to 9,720: at their worst points crystal_violet 283 steps to 34,
  iodine_clock 130 to 23, molar_volume 292 to 47, peroxide 188 to 30, prepare 508 to 58, rate 132 to 19, solubility
  290 to 70, specific_heat 196 to 32, standardise 203 to 24, hydrogen_volume 301 to 46, iodide_electrolysis 287 to
  38, fizz 283 to 56, galvanic_cell 139 to 20, capillary 97 to 24, seed 207 to 25. There the species that holds the
  step is a solute, a solid or a gas whose own law is integrated over the step (a solid's cube root, a first-order
  decay's exponential, a mouth's exchange) or which nothing fast reads. **And it is what keeps 28 others**, 11 of
  them within a resolution until it is loosened: a funnel's or a siphon's water (ksp and separate 8 resolutions to
  70, siphon 9.5 to 45), a cup of ice (heating_curve 10.7 to 47), torricelli's dish (21 to 69), yield (1.9 to 10),
  gravimetric (4.2 to 13), the titrations' flask (0.7 to 2.2), alum, bell_jar.
- **The hidden heat's, tenfold, costs nothing in 7** (dumas 3516 steps to 1057, its worst point 530 to 93; the
  titrations with a neutralisation's warmth, 116 to 75; buffer 439 to 274; activity_series 491 to 301): cells
  large beside what conducts into them, where the heat a reaction hid changes little of what flows. It is what
  keeps 11: demo's condenser (2.1 to 18.5), freezing_point's bath (11.6 to 18.6), gravimetric's and
  magnesium_oxide's crucibles (4.2 to 9.6, 4.9 to 8.9).
- **The temperature's** is slack almost nowhere (carbonate, manometer) and keeps 5 (thermometer 3.9 to 9.5,
  hydrate, magnesium_oxide, torricelli).

## 4. What follows (not this stage)

The table is the yardstick for the stages that change the guide; each is a behaviour change, to be shown on this
measure before and after, every experiment:

1. **An amount's share by what reads it.** Stage 161 and 166 freed what no rate read (a taker's condensed species,
   a gas by its fraction); this table says the same holds of a species whose only reader integrates it exactly.
   22 experiments, their steps by 2 to 8.
2. **The hidden heat weighed by what could have conducted.** The heat the solve misjudges in a step is what the
   cell's conductance could carry of the hidden difference in that time, not the difference itself: a large cell
   barely coupled misjudges nothing. 7 experiments, by 1.3 to 5.
3. **The points that are off as built**, by their heads above: an outlet's and a paper's flow over a step's fall
   of level (the lab's `set_outlets`: told to the liquids' session before it is touched); a cell held at a phase
   change in the heat solve (T-CORE-9); a sealed gas warming (the closure's step).
4. T-CORE-15 (a step that estimates its own error) would be judged by this table as it stands: the same or fewer
   points beyond a resolution, in fewer steps.

## 5. A frame's own work

Found by the same profile (`sample` of a whole play of the demo): `Ui::Impl::composed` made every supply's search
keywords at every frame (each a scan of the table's retired species against the supply's contents) to match them
against a search that, almost always, asks no word. A query that an empty list of keywords meets (no word in it)
now leaves every supply and asks none its keywords. The demo's whole play (`chem_tool pace demo --no-samples`,
instructions retired): 121.0 thousand million to 47.7; a bench of few supplies as it was (titration 10.00 and 10.03,
ksp 240.8 and 241.2). The view is the same view: a frame's work on the screen's own thread, none of a step's.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 173.1 | A step's cost by the profile after Stage 168 (spread thin); the choice of the measure over more of it | Done |
| 173.2 | `pace --converge`: short steps, their spread, each scale at the cap; the whole-step error found and removed; `lab::converge_apart` and its test; `tools/converge_survey.py`; ctest `pace_converge` | Done |
| 173.3 | The survey of every experiment at 1, 3, 10 and each limit tenfold; what it says | Done |
| 173.4 | The supplies' keywords only when a search asks | Done |
| 173.5 | The gate; the pre-land; the user's sign-off | Done: "Approved, land 173 and proceed" (2026-12-04) |

## Open

- The four heads of §4, each its own stage.
- The measure is of ten seconds from a point; a whole play at 100x against short steps, read where each tutorial
  step ends, would say what a pupil's result is off by. The plays run at their tutorials' own speeds (1x, 60x).
- A survey takes a quarter of an hour of eight cores: no gate holds it. A stage that changes the guide runs it and
  shows the table.
