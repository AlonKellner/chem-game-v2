# TDD 924: a round bottom's floor over its boiling water (Stage 924)

A fix forward of Stage 591's wall (GAME_SPEC §6 "The wall"). Stage 839's merge with Stage 714 found it: on main, a test
tube or a round flask of water boiling on a burner holds its floor's glass at 700–1180 °C, while its water stays at
100 °C. It cracks when its flame is turned off, at every valve. A beaker's and a conical flask's floors stand at
170–314 °C, and turning a full flame off under them is warned of. It is on Watch's ledger as 924.

**The test tube is not mended by this stage.** Its flame's heat all goes into its bowl, and the bowl's 0.7 cm² cannot pass
it through its own glass: on a low flame its floor's glass stands at some 600 °C, and its flame turned off strains it to a
warning. The flame's heat on the walls it reaches is the next stage's (Stage 946), urgent: its row in the new test is
held as known wrong (should_fail), its numbers printed.

| Phase | What | Status |
|---|---|---|
| 924.1 | The cause confirmed by print: the floor ring's inside area | Done |
| 924.2 | A floor ring up to where its inside stops facing up (a round bottom's bowl), its faces along their slope | Done |
| 924.3 | A glass face's heat read over its mean face (Stage 714's strain); a boil-over warned until its bubbles reach its surface | Done |
| 924.4 | A test for every heated glassware: water boiled a minute at each valve, the flame off: no crack, no warning, its floor under its strain point | Done (the test tube held known wrong) |
| 924.5 | Records made again; the moved listed | Done |

## The flare that is not one (the user, inbox request 1247, option A)

`crucible_lab.1` failed on this stage's tip and the user answered how it lands: its flare rows are held as known wrong,
their limits untouched, and the flare stage mends them. Measured, the same test on main and here:

| | main | here |
| --- | --- | --- |
| the flare, the lid off ten seconds | 82.7 mg | 3.0 mg (the row asks for over 30) |
| the floor, shut | 773.9 C | 714.0 C |
| its gas, shut | 738.4 C | 702.9 C |
| metal left, lifted | 0.00042 mol | 0.00452 mol (the row asks for under 0.00051) |
| the most nitride, lifted | 3.6e-05 mol | 2.1e-07 mol |

The geometry is this stage's own floor working as designed: the crucible's floor ring is the glass to its foot at
0.396 cm, 1.89 cm3 of it with a 9.57 cm2 outside, where it was a slice at the inside's lowest point. Nothing of it reads
as a defect, and the 60 K is its consequence.

What the rows really rest on is missing: magnesium has no ignition in the kernel, only a rate that rises with the heat,
so 60 K decides whether a ribbon flares at all. Main passes by standing at the hotter of the two temperatures, not by
burning a ribbon as a ribbon burns.

**A correction to this paragraph, made while the flare stage was being designed (Stage 1356, 2026-12-25).** It said
"Real magnesium lights near 650 C and then carries its own flame at over 2000 C". Neither figure is sourced and the
first is wrong for a ribbon. 650 C is *massive* magnesium, whose ignition sits near its melting point, from torch-flame
testing of bulk metal; NOAA's CAMEO datasheet says "Magnesium ribbon and fine magnesium shavings can be ignited at air
temperatures of about 950°F" -- **510 C** -- with an autoignition temperature of 883 F (473 C) attributed to no
particular form. And no single measured flame temperature exists to quote: published values run from about 1340 C to
3900 K depending on method and form. `docs/TDD_1356_THE_FLARE.md` carries the figures and the limits; nothing in this
stage's own rows depends on either number, so this is a correction to the words and not to the work. Chem found the same hole from the other side (three `converge` tests named for a flare that no longer
flare on main, green because none of them checks that the metal burned: ledger `reported:1798130161`).

So the three rows moved into a `should_fail` case of their own, with their numbers printed and their limits as they
were, and the rest of `crucible_lab.1` still holds the shut crucible, its nitride burning back to oxide and its floor
between 700 and 900 C. One caveat for whoever takes the flare stage: the surviving `nitride_lifted > 0` row now passes
on 2.1e-07 mol against main's 3.6e-05, so it is nearly hollow until ignition is real.

## The cause

`walls.cpp`'s `rings_made` made the floor ring the glass from the base to `v.floor`, the inside's lowest point, with
an inside of `π rᵢ²` at that height. A round bottom's radius there is nought: a test tube's floor ring had 5.8e-5 cm² of
inside, a round flask's 3.8e-4 cm² (a beaker's 17.4, a conical flask's 24.9). The burner's heat goes all into the floor
ring (`lab_commands`' `heats` to `rings.front()`), and the floor ring alone boils (`bubbles::floor_through`, its
conductance at most its area over half its glass's resistance): a few µW/K. Its glass passed its flame's heat up the wall
instead, at hundreds of degrees.

## The change

- `walls::foot(v)`: the floor's top, where the inside's slope dr/dy falls under 1 going up from its lowest point (from
  the shape alone, kept for the shapes `glass::find` keeps). A test tube's 0.36 cm (its lowest 0.18), a round flask's
  1.31 (0.09), a beaker's 0.56 (0.26: its corner's round), a conical flask's 0.60 (0.21).
- The floor ring's glass is the glass under it; its inside the disc at the inside's lowest point and the bowl's face
  along its slope (`sloped`, a frustum's side a slice); its outside the base and the side along theirs; its radius the
  rim's. The wall's rings, its knots, its splits, its table and its profile start from it (`rings_made`, `cumulative`,
  `rings_at`, `split_of`, `knot_from`; `Lab::Impl::profile_wall`, the wet wall's least split).
- The floor ring's inside after: a test tube's 0.70 cm², a round flask's 32.0, a beaker's 31.4, a conical flask's 46.6.
- Stage 714's strain reads each face's heat over the glass's mean face: a bowl's outside is larger than its inside, and
  read over each face's own area a steady heat through it read as a glass cooling (a test tube on a full flame cracked
  heating).
- Stage 768's boil-over is warned before its bubbles reach its surface (it was warned only before any bubble): a floor
  that boils under a cooler bulk boils from the start now.

## What it does now

Water boiled a minute on a flame, the flame turned off (the floor's hottest glass, the most strain after):

| glassware | valve 0.15 | 0.5 | 1.0 |
|---|---|---|---|
| round flask, 150 g in 250 mL | 130 °C, 0.05 | 142 °C, 0.07 | 157 °C, 0.10 |
| beaker, 150 g in 250 mL | 165 °C, 0.17 | 195 °C, 0.25 | 229 °C, 0.34 |
| conical flask, 150 g in 250 mL | 141 °C, 0.10 | 161 °C, 0.15 | 183 °C, 0.21 |
| test tube, 12 g in 18 mL (not mended) | 616 °C, 0.75 (warned) | | |

## Known wrong after it

- The test tube (above), Stage 946.
- Stage 714's empty beaker on a full flame no longer warns or cracks in 180 s (main warned at 29 s and cracked at 49 s,
  0.31 cm up: the step from its hot floor to its wall, now inside its floor ring; its floor stands at 770 °C, its wall
  725 °C). The user's A on inbox request 611: its test held known wrong (should_fail), turned on again by Stage 946 or
  brought to the user.
- Its gate on the merged tip (run 51369995549; the user's A on inbox request 693, 2026-12-23):
  - `lab_tests.lay.3`: the census's minute leaves mixtures' vessel hotter, its liquid moving where it is seen close: 0.71
    of its pixels read again (77153 of 109111; main 0.56) against the test's 0.6, not raised. Held known wrong
    (should_fail), Screen's row T-REN-LAY-1.
  - `lab_tests.ui.9`: the demo's flask, boiled before and with nothing to start its bubbles, bumps five times as it
    boils again on a full flame (1472.5 s to 1493.7 s). No boiling chip is in the lab yet (T-MISHAP-9): the test holds its
    events to those bumps until the demo adds one.
  - `lab_tests.shares.4`: thermometer_ideal's real reading 50.36, the test 49.0 until now: 50.4 (its ideal 59.8 holds).
- Known at every sample (LAB_SPARSE=1), not in the gates: `lab_tests.kept.1`, one pixel behind dew drops at a flask's
  foot, 8.85 from its settled colour at 32 points (the limit 8). It is grain, falling as 1/sqrt of the points, the same
  with keeping off; main's renderer, 924 moves only where the sample lands. The user's word, 2026-12-23 22:25, through
  the Inbox ("Yes, let 924 land with the dew grain test"): unmarked, its limits untouched. Owner: Screen, a stage after
  779 and next_body.8 (the ledger's reported:1798049623). Screen's finding
  (runs 51449115391, 51451015581): the truth's red there 0.091; keeping and sharing play no part (frames begun anew with
  keeping on, and with keeping and sharing off, give the same bits to frame 2058; the corners' shared rays and the
  pixel's own are bit for bit equal). It is the estimate's noise behind the dew drops at the flask's foot: the pixel's
  history began again near frame 1932, and its red against its points: 0.295 at 32 (frame 1992), 0.339 at 48, 0.275 at
  64, 0.219 at 128 (2028), 0.156 at 208 (2058), 0.126 afresh at 401, falling about as 1/sqrt(points); young pixels
  scatter both ways (-0.19 to 0.80 at 8 to 28 points). 924's taller first ring (its foot 0.212 to 0.604 cm) moves only
  where it lands; main has the same machinery. Open: what began that history again at frame 1932 (no step of the
  pixel's own there). The mend is a renderer stage of its own (more points where the variance is high, its frame cost
  measured), not the test's line: EYE_VISIBLE and the young line stay.
- Controller.4 on 924 alone (a flask held at 60 C, 1.06 K at 900 s against 1 K): its trial's fit tips from integrating
  to a 580 s lag, and its closed-loop time with it (control.cpp); Stage 1075 makes the tuning the same either way. On the
  merged tip with Stage 946 it passes.
- The floor ring's corner at the floor's one temperature (Wall): at most 0.9 W of a crucible's 131 W over a flame; its
  profile from the base disc's edge (Stage 591's fin) is owed to its own stage.

## Records

`make records` (2026-12-23, digests on GitHub's runners, timing here). Every vessel's floor ring is new, so most
experiments' records move: 100 experiments' golden records made again, 39 with readings beyond their resolution, listed
for the user (`make approvals`, land first, approve after). No report's answer moved beyond its resolution. What moved
beyond, the most in each: the water a boil takes off (boiling's beaker 193.6 → 197.1 g, 343 of its resolution), a
heated vessel's temperatures (demo's flask 418.1 → 407.3 °C, 108; copper_cycle's flask 70.8 → 69.4 °C), and the times
of their notices. The 39: alum, ammine, antacid, bell_jar, boiling, boiling_point, carbonate, charles, copper_cycle,
demo, dumas, entropy, freezing_ideal, freezing_point, gravimetric, heating_curve, hydrate, hydrogen_volume, ksp,
lechatelier, magnesium_oxide, manometer, mixtures, mountain, precipitate, quota, rate, separate, solubility,
specific_heat, sulfate, thermometer, thermometer_ideal, titration, torricelli, triiodide, vacuum, vapour, yield.

- **The demo's strain warning** (Stage 714's, its record's since): `flask's glass is strained: 51 % of what cracks it`
  at 1888.9 s (1793.5 s before), as its flame is turned off over its last 12 g of water. Not mended here (Stage 946
  leaves it at 50 %, 1773.1 s).
- **alum's cost** (the user, 2026-12-23, inbox request 635: A): its points chosen again (the record's point 1 is no longer
  stood at). Its whole run 1.13 of the record's instructions (1.19 at 100x); its worst sample, the dish's last minute of
  drying (step 26 "Until its water is gone" +60 s: 279 steps, the dish's alum_trihydrate their limit in 250, some 27 M
  instructions a step against 18 M) 1.78 of its ceiling (1.82 at 100x). Entered as owed (`--owed 'since Stage 924;
  Mishap owes the fix'`): its ceilings stay, nothing slower recorded; its parts cut again by the user's re-cut rule
  (q529, Stage 940) on the train's merged build. The drying step's cost is Mishap's next stage after 946.
- **rate's and antacid's pace** (the user, 2026-12-23, inbox request 693: A): at 100x rate all_steps 590 (545 on main),
  most 44 (40), its hot bath's copper_oxide their limit; antacid most_steps 129 (114), at 100x most 118 (94), work_most
  1.42, its flask's CO2(aq). Recorded at 924's cost, owed to the cost stage after Stage 989.
- **magnesium_oxide** made again on the merged tip (Stages 827, 936): its crucible's conductivity 3.375 → 3.133 uS/cm
  (14.3 of its resolution) at step 15, listed for the user.
- The sessions' records made again (`make sessions`): demo (107 readings beyond their resolution, the most its flask's
  temperatures) and pressure (61), listed for the user.
- Timing records (`data/times.json`, `data/pace.json`) made here; shares pending for bell_jar, conductivity,
  freezing_point, mountain, neutralisation, peroxide, thermometer_ideal, titration (measured again on main after the land).

magnesium_oxide's pace (the user, inbox request 695, A): its steps and instructions recorded at 924's, 9650 steps in 121
samples (main 6339 in 62), its work 29.9 G instructions: the crucible's carbon dioxide, hydroxide and pinned heat held
step by step as its floor takes the flame. Owed to Mishap's cost stage (`work_why` in `data/pace.json`).

## The wall cell's cost (the inbox, request 1196)

Speed measured what the floor ring's extra wall cell costs them: **yield +33 %, quota +22 %**. I am not paying it back in
this stage, and say so here rather than leave it to be found. It is one more cell on every vessel, so paying it back
means making a cell's step cheaper for every cell in the lab: a kernel change, Speed's lane, not something to improvise
inside a stage about a floor's geometry. This stage's own pace parts are recorded at that cost (magnesium_oxide, rate,
antacid above), and Speed profiles it on main once this lands, as the inbox put it.

## What moved in magnesium_oxide, and why (found by Watch, 2026-12-25)

Watch checked the thing I had guessed at -- that main's own records had moved under this branch -- and the figures say
otherwise. Main's pace run on the same kind of runner (71bb9bad9) misses no step cap in `magnesium_oxide`, `rate`,
`oxygen_chlorate`, `vacuum` or `manometer`, and its work sits at 1.00 to 1.10 of the records. **The rises are this
stage's.** They are listed here rather than left for a records pass to write down as the new truth.

**The reading that moved furthest is a warning, and the cause is this stage's own floor.**

| the reading | recorded | now | resolutions |
| --- | --- | --- | --- |
| step 17-20, warning | 4699.006 s | 4722.252 s | 23.25 |
| step 17-18, crucible | 411.173 C | 410.477 C | 6.96 |
| step 12-13, crucible | 684.932 C | 684.664 C | 2.69 |
| step 10-11, water | 2.9091 uS/cm | 2.9169 uS/cm | 0.54 |

The crucible stands **0.70 C cooler** at step 17 and 0.27 C cooler at step 12, and the dryness warning comes **23
seconds later** in a run of 4700 seconds -- half a per cent. Both follow from the same change this stage was built to
make: a crucible's floor is now the glass to its foot, 1.89 cm3 of it with a 9.57 cm2 outside, where it was a slice at
the inside's lowest point. More glass under the contents and more outside to lose by is a crucible that warms a little
slower and sits a little cooler, and a warning that waits on dryness waits a little longer for it. The 60 K in
`crucible_lab` above is the same cause at its largest; this is the same cause at its smallest.

Nothing here reads as a defect, and every one of these is in the direction the geometry predicts. They go to the user
as readings moved beyond their resolution (`make approvals`), after the land and not before it.

**The steps are a separate matter and are not written over the caps.** `magnesium_oxide` takes 9652 steps against a
record of 6336, `oxygen_chlorate` 319 at most against 247 with its work 1.37 to 1.47 of the record (at step 13, *Heated
again*), `rate` 611 against 537 at 100x, `vacuum` 26 against 23, `manometer` 94 and 39 against 81 and 33. The worst rows
are all heated vessels, which is what a thicker floor ring with a larger face would do to the solver: the conduction
network under a hot vessel is stiffer, so the adaptive step is shorter. Per Watch and Stage 1344 these go in the rows'
`owed` fields rather than over the caps, so the caps stand as they were and what this stage costs is on the record as
this stage's.

**And one thing the Inbox should hear**: Stage 946 carries this stage's `walls.cpp` whole, so part of the rise the Inbox
agreed as 946's under q1352 is really this stage's. Whichever lands first, the figures belong here.

## The three step counts are this stage's own (the control, 2026-12-25)

I claimed in `ddd685be98` that the three step counts over their caps were pre-existing and not this stage's. **That
claim is wrong, and this section withdraws it.** What I had measured was the floor cache alone: with `foot()`'s cache
taken out altogether, magnesium_oxide still reads `all_steps` 9652, the same figure to the step as with it. That is a
sound result and it still stands -- a cache that returns the same number cannot move a step count -- but it says only
that the CACHE is innocent. This stage is not only a cache: it also changes `lab_strain.cpp`, `lab_vessels.cpp`,
`lab_boilover.cpp` and the geometry in `walls.cpp`. I read a narrow result as a wide one.

The control is main's own tree at this branch's merge base (da959a7ec), built and measured here, which is the thing I
should have measured first:

| experiment, the figure over its cap | main at the merge base | the record | this stage |
|---|---|---|---|
| magnesium_oxide, `all_steps` | 6336 | 6336 | **9652** (+52 %) |
| rate, `all_steps` at 100x | 537 | 537 | **611** (+14 %) |
| vacuum, `most_steps` at 100x | 23 | 23 | **26** (+13 %) |

Main holds its records exactly, to the step, on all three (`check_pace: 3 of 3 experiments' instructions held to
data/pace.json: ok`). So the rise is this stage's. **What in it raises them is not yet measured**, and the sentence that
stood here -- that the stepper subdivides more where the geometry varies more -- was a guess of the same kind as the one
above, written as though it were a finding. It is struck. Chem put the better question: WHICH cell holds the step, and
is it one the round floor cut thin?

`chem_tool pace ID -v` answers it, step by step, naming the cell and the species that holds each one. On main, at the
merge base, over the whole stretch to step 18, every holder is chemistry and not a wall:

| main's step | steps (ordinary cap) | what holds it |
|---|---|---|
| 1-5 (the lid, the weighings, the ribbon) | 63 | `water carbon_dioxide_aq` |
| 6-8 (over the burner, time sped up, red hot) | 555 | -- (the play's own pace) |
| 9-10 (the lid lifted, the flare) | 63, then 70 | `crucible magnesium_nitride` |
| 11-12 (the lid back, until it is all oxide) | 235 | `crucible magnesium_nitride` |
| 15 (a few drops of water) | 111 | `crucible bicarbonate_ion` |
| 16-17 (heated again, dry) | 311 | `crucible steam` |

So on main the steps are held by what is dissolving, nitriding, carbonating and steaming -- by the chemistry. Whether
this stage's floors put a wall cell in that column, and at which step the +3316 enter, is the measurement this section
is waiting on; the same run on this branch is what will say. Until it has run, no cause is claimed here.

What that leaves is a question and not a fix of mine to make: a cap is not widened by the session that went over it,
and these three were recorded before these numbers were seen. Stage 1344 (found on Stage 946, this session's own) gives
exactly the place for an accepted rise -- `owed`, holding `all_steps` and `most_steps` beside the old cap, written by
`make pace-work ONLY=ID OWED='...'`, with no margin over the figure owed. Whether magnesium_oxide's +52 % belongs there
at all, or wants this stage to make the round floor cheaper first, is the inbox's to say, and it is asked.

### Which step, and what holds it: WRONG ONCE, THEN FOUND (Chem's question, 2026-12-25)

**The first answer in this place was wrong and is struck.** It read the per-step figures as though they were each
step's total and compared only the rows that differed, so it put the rise at steps 16 and 17 and said "it is
established where to look". Chem added the rows up: they came to 1469 on main and 1413 here, against totals of 4479
and 7916, so 3010 of main's steps and 6503 of these were in steps the table never showed. A table whose rows do not
sum to its own totals cannot locate anything. Steps 16 and 17 are real, and they are 115 steps of 3437.

Counted again, every sample summed per tutorial step, both trees to step 18 (the totals now reconcile exactly with
the run's own `all_steps`, 4479 and 7916):

| tutorial step | main, steps (samples) | this stage, steps (samples) | rise |
|---|---|---|---|
| 1-5 (the lid, the weighings, the ribbon) | 63 (1) each | 63 (1) each | 0 |
| 6-8 (over the burner, time sped up, red hot) | 555 (1) each | 530 (1) each | -25 each |
| 9 (lift the lid) | 63 (1) | 63 (1) | 0 |
| **10 (the flare)** | **133 (2)** | **3183 (53)** | **+3050** |
| 11 (the lid back) | 235 (1) | 63 (1) | -172 |
| 12 (until it is all oxide) | 415 (4) | 843 (14) | +428 |
| 13-14 (off the heat, cooled) | 806 (13) | 752 (12) | -57 |
| 15 (a few drops of water) | 111 (1) | 142 (1) | +31 |
| 16-17 (heated again, dry) | 311 (1) each | 426 (1) each | +115 each |
| 18 (off the heat again) | 114 (1) | 113 (1) | -1 |

**Step 10 alone is +3050 of the +3437: seven eighths of it, in the flare.** And the samples say what the steps alone
do not. The guide samples a waiting step every 60 s of the lab's own time, so the count of samples is how long the
step lasted:

    main        step 10 (The flare), then +60 s                  -- 2 samples, about a minute
    this stage  step 10 (The flare) ... +3000 s, +3060 s, +3120 s -- 53 samples, fifty-two minutes

So this is not a stepping cost at all: **step 10 takes fifty-two minutes of the lab's time on this branch where main
takes one**, and the extra steps are that duration being stepped through.

**And it is the thing this stage already knows about, measured and answered a day before I went looking for it.** The
section at the head of this document has it: with round floors the crucible stands some 60 K cooler -- its floor 714.0 C
where main has 773.9 -- and magnesium, which has no ignition of its own in the kernel but only a rate that rises with
the heat, stops flaring; lifted for ten seconds it burns 3.0 mg where main burns 82.7. The user answered that as inbox
request 1247 on 2026-12-24, option A: this stage lands with those rows marked known-wrong, **their limits untouched**,
and the flare stage -- magnesium's own ignition, Stage 1356 -- takes the mark off.

Step 10's fifty-two minutes is that same fact seen from the other end. The step waits for the magnesium to fall under
5 mg; a ribbon that no longer flares gets there by slow oxidation instead of by burning, and slow oxidation of a tenth
of a gram takes the best part of an hour. **So of the two readings the steps could not tell apart, it is the second**:
the ribbon does not burn fifty times slower all along -- it hardly flares at all, which is what was measured yesterday
at 3.0 mg against 82.7, and the remnant oxidises slowly. I wrote "about fifty times slower" and then "a fault, not a
price"; both were wrong, and the measurement that settles it was already in `test_crucible_lab.cpp` above the
`should_fail` the user granted.

What that leaves for the three step counts is therefore neither a fault to mend here nor a cap of mine to widen: it is
a consequence of a state the user has already accepted for this stage, and it has a named payer -- the same Stage 1356
that takes the `should_fail` off will restore the flare, and with it the minute. That is what is asked, and it is asked
of the inbox because a cap is not widened by the session that went over it.

**What that does NOT yet say** (Chem, who read the tutorial while I was writing "the flare lasts fifty-two minutes"):
step 10 does not time the burning. Its check is `{"item": "crucible", "species": "magnesium", "below_g": 0.005}` --
it waits until under 5 mg of magnesium is left. Fifty-two minutes to reach that can be either of two quite different
things, and the steps cannot tell them apart:

1. it burns slowly the whole way, about fifty times slower than main; or
2. it flares as main's does, goes out with a little more than 5 mg left, and that remnant oxidises slowly.

"Fifty times slower" was my words for the first of those, written as though the second were ruled out. It is not. The
run that separates them is in the section below.

Why the records barely moved while this happened (310 readings, the worst 2.6 of its resolution) also follows: the
chemistry still arrives where it arrived, and the readings are taken when the step gives way, so a flare that takes
fifty-two minutes to reach the same oxide reads almost the same at every step boundary. The pace gate saw what the
goldens could not.

**What is not yet measured:** why the floors slow the burning -- whether less oxygen reaches the ribbon, whether the
reacting face is smaller, or whether the floor carries heat away faster so the crucible runs cooler. Nothing is claimed
here. Main holds step 10 with `crucible magnesium_nitride 28` and `crucible oxygen 2`; this branch with `crucible
oxygen 3` and `the cap 5`.

## Why the crucible stands 60 K cooler: the floor was always losing this heat, and main did not count it

Traced 2026-12-25. **What is read exactly: the geometry and the code paths. What is modelled: the temperatures** --
they come from a reduced Python model of the crucible, not from the kernel, and the model's own drop is 86 K against
the kernel's measured 60 K. That gap is NOT explained (the lid and the gas exchange are left out of the model); it is
named here rather than smoothed over.

**The flame's input does not change at all.** The burner's edge goes to `rings.front()`
(`lab_commands.cpp:1213-1214`) with a conductance of `f.carries_w_k * taken_share(f, m2, wall_k)`, where
`m2 = flame::reached_m2(f, *g)` (`flame.cpp:1107-1123`) walks the whole vessel OUTLINE along its slope. No `walls::Ring`
field enters it, and this stage does not change the outline. So the input is the same before and after -- about
0.106 W/K, some 120 W -- and a cooler floor in fact takes slightly MORE of it.

**What changes is what the floor loses.** `outside_of(ring)` (`lab_impl.hpp:880-885`) sets each ring's edge to the room
from `outside_cm2` and `base_cm2`, and the crucible's floor ring is the hottest glass on the vessel:

| cm2 | main | this stage |
|---|---|---|
| the floor ring's outside face | 4.98 | **9.57** |
| of which its side band | 2.11 | 6.70 |
| the floor ring's inside face | 2.87 | 5.66 |
| the walls' outside | 36.50 | 35.06 |
| the whole vessel's glass, cm3 | 10.54 | 10.54 (unchanged) |

At 773.9 C that floor ring's loss goes from about 35 W to about 68 W, of a 120 W input. Hence a cooler crucible.

**And two thirds of the new area is area MAIN NEVER COUNTED.** Of the +4.59 cm2:

- 1.44 cm2 is a band moved from the cooler wall ring into the hot floor ring, because the floor's cut moves from
  `v.floor` = 0.25 cm to `walls::foot(v)` = 0.396 cm;
- **3.16 cm2 is new.** The bottom of the outer rounded corner is nearly horizontal, and `2 pi r dy` gives a nearly
  horizontal face almost nothing. Main's floor ring left that annulus out altogether. Measuring the faces along their
  slope is what finds it.

**So this is a correction, not a cost.** The crucible does not run cooler because round floors cool it; it runs cooler
because a real crucible loses heat from the underside of its own corner, and main's geometry did not. The flare that
main shows was being held up by an under-measured vessel. That is also why Stage 1356 is the right place for the mend
and this stage is not: magnesium has no ignition of its own in the kernel, only a rate that climbs with heat, so a
vessel 60 K cooler stops the flare -- and the thing to mend is the rate law, not the geometry that is now right.

**What would settle the chain** (one probe, owed before this is stated as more than a model): put the floor ring's
`outside_cm2` back to main's formula and nothing else, then run `crucible_lab`. The floor should return to about
774 C. In the model, changing only that area in the old geometry gives 679 C, and setting it back in the new gives
768 C -- so the area carries essentially the whole of it there.

**Not quantified:** the floor's INSIDE face also doubles (2.87 -> 5.66 cm2), which should be why the gas falls only
35.5 K while the floor falls 59.9. That is inferred, not shown.
