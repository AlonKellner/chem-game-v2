# TDD 693: a heap leaving its floor, a pixel a picture (Stage 693)

GAME_SPEC §11 "What floats" (Stages 645, 650), §18 SM1. The inbox, on the user's behalf (request 153, 2026-12-21): Stage
675's one new SM1 row is Stage 650's lift met by a timing change; fixed in a stage of its own, right after 675, "general
(a heap's last part leaves over as many pictures as its height asks, for any heap)", walked on freezing_ideal and
freezing_point. Built on Stage 675's branch (the row is found only with its tables).

## 1. The row

freezing_ideal, step 8 ("Below 0 C, still liquid"), the bath in the ideal lab, the lab's 104.93 s: 8.6 by eye, 2 tiles,
in one of the lab's steps (Stage 675's walk, GitHub run 50882776465; `docs/TDD_675_WATER_AND_AIR.md` §4).

Stage 650 draws what comes off its floor rising over its pictures, each picture no more than a fixed share of its volume
(`Lift::share`: one pixel over the depth it rises through, 0.0399 in the bath). The share bounds a level layer's edges,
which move as its volume does; a heap's do not. What is left on the floor is drawn as a heap, and a heap's height goes
with the cube root of its volume: the last picture took away a heap of 2.0 mL, 1.25 cm high, at once. The stirrer's
vortex stood on it; it reached the floor in the same step (its depth 2.71 to 3.95 cm), and the liquid's level round it
rose 0.26 cm (traced: `slabs_of`, the scene's lies 15 to 27, `LAB_SMOOTH_STUDY`). The same at the start: the heap afloat
is a cone from nothing. How much a lift leaves for its last picture goes with the steps' timing: main's leave up to
2.5 mL, under what the walk finds; 675's tables left 2.0 mL where the walk looked.

## 2. The law

A heap of bulk V at its slope s (its angle of repose's tangent) is no taller than its free cone, h = (3 s² V / π)^(1/3),
and its top rises with its bulk no faster than that cone's: in a vessel a cone spreads to the walls and then rises as a
level does, slower. So, for any heap, a picture that moves the free cone's height by no more than SM1's reach (a pixel
at the bench's fit) moves the heap's drawn top by no more.

`contents::heap_passes(bulk, slope, from, cm)`: from a share `from` passed of a heap going from one place to another,
the most more of it that may pass with neither heap's free cone moving by more than `cm`: the heap it comes to growing
(V' = k (h + cm)³, k = π / 3s²) and the heap it leaves falling (V' = k (h − cm)³). In closed form; some always passes; no
slope (a level layer, or rain) bounds nothing here.

In `follow_strata`, a lift's picture (`Lab::stamp`) may go on by `allow` of its rise time: its `share` (Stage 650's
depth), and no more than `heap_passes` from where it had risen at the picture's start, of its solids' bulk (what is off
its floor, over the packing) at the slope of the deposit that held the most of them. `Item::Lift::allow` is not saved,
as `shown_s` (a loaded lab's next picture is another, and sets it). The physics is as it was: what floats is off its
floor at once for every step and reading. No digest moves.

**The lag.** The tests' 110 g of ice (a beaker on a 28 x 15 bench, 11.75 px a cm): 90 pictures, where Stage 650's share
alone gave 36; at 1x 1.5 s of the screen against its physics' 0.4 s. The heap afloat is 4.8 cm high as a free cone: some
57 pixels, up as the floor's comes down.

## 3. Tests

- `float.11` (`test_float.cpp`, "a heap leaving its floor moves neither its floor's heap nor the one afloat by more than a
  pixel a picture ... (Stage 693)"): `heap_passes` from eight shares (0 to 0.999999) moves neither cone by more than its
  `cm`, and passes something; level: unbounded. Stage 650's bench: each picture's floor heap and heap afloat from the
  view, their free cones' heights, no move over a pixel (1.05: the view's rounding); as many pictures as the height in
  pixels at least. On Stage 650's rule alone it fails four checks: the floor's heap fell 0.96 cm in a picture, the heap
  afloat rose 0.38 cm.
- Stage 650's `float.10` and every other `float*`, `freezing*`, `strata*`, `density_column*`, `ice*`, `block*`,
  `contents*`, `save*`, `schema*` case unchanged (54 cases, 157,312 assertions).

## 4. Walked

On this machine, on b43d2c9e7's code (`chem_tool smooth`): freezing_ideal's step 8 row is gone, both labs; nothing new.
freezing_ideal's rows left are main's (step 2 salt, step 4 bath, both labs); freezing_point's are main's (steps 3, 5, 11,
12), as Stage 661's walk of main found them.

On the runners, the condition's walk (run/stage-693/c40a4bda6, run 50910839852): twelve walked. cold_finger, cold_flask
and dew have no tutorial, which the walk plays, and are not among the 93. freezing_ideal's step 8 is gone; ten stand as
main's or as 675's walk read them (alum's and ammine's bath rows exactly 675's); heating_curve's step 10 keeps main's
ice rows less one (20.9 at 41 s). One worse: heating_curve step 12 (The first plateau), the stirred beaker of ice, 21.0
on 3 tiles at the lab's 291.7 s, where main reads 6.4 on 1 tile at 279.0 s. It is 675's (675 alone: 17.7 on 2 tiles at
279.2 s; 675's walk of ten did not take heating_curve), 693 moving it 12 s later. By its scene it is no lift: the last
ice on the floor melts in one picture, so its pile (0.21 cm, some 2.5 px) goes, and the vortex, whose depth
`contents::swirl` takes from what lies on the floor, deepens 3.59 to 3.89 cm (some 3.5 px). The user, 2026-12-22
(inbox request 164, "all as recommended"): 675 and 693 land together, the row accepted; the last of a solid drawn
going a pixel a picture, its vortex with it, is Pack's next stage (with dew's frosted heap, Stage 695's request 175).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 693.1 | The row's cause (TDD 675 §4); `heap_passes`; the lift's picture by it; `float.11` | Done |
| 693.2 | Walked: freezing_ideal, freezing_point | Done |
| 693.3 | The commit gate (engine-free) on cf4f1f4df: 1,680 entries, none failed; it left float.10, float.11, freezing_lab.* and strata_lab.2, 6, 8, 11 to main's verification, each run by hand (the 54 cases of §3) | Done |
| 693.4 | The sign-off: the inbox, on the user's behalf (request 156), on a condition: every experiment the change reaches walked on the runners before the land (the 15 where a solid lighter than its liquid lies on a floor: freezing_point, heating_curve, charles, thermometer, cold_finger, cold_flask, dew, alum, ammine, freezing_ideal, size_by_settling, batch_settling, spin_law, density_column, isopycnic), landing after 675 | Done |

## A pour of "all" takes all there is (found at the land, 2026-12-24)

A scripted pour of `"all": true` fixed its amount once, from the liquid there at its start, and counted it off a step at
a time. In the demo, once main's Stage 998 lengthened the boil-down's steps, the flask's liquor at the pour was a trace
under saturation, and the pentahydrate dissolved 0.35 mg into it in the pour's first step (1.26e-4 mL more liquid). The
count ran out with 7.0e-5 mL still in the flask, which took up vapour as it cooled and ended the demo with 2.5e-4 g of
water against its "done when" of none (GAME_SPEC §17). Now an "all" counts off as before, and its last step is all there is then, given at once
(`lab_commands.cpp`, the pour's loop): a liquor that gained while it ran out goes with the rest, and the pour ends there.
A first form took all there was at every step; it ran after the dew that formed on the emptied glass (ammine's last pour
went on 452 steps where it had taken 44), and the state it left tipped a kernel fault: the solve counts a trace of a
third liquid (acetone, seeded at 1e-9 quanta, `equilibrium.cpp`) and `excess_born.cpp` then leaves the measured
water-ethanol dielectric curve for a linear mixing, so P1's two-liquid probe and the solve disagree by some 13 J/mol.
That fault is told to the error ledger; this stage no longer reaches it.

`test_pour_all.cpp` holds it: 40 g of water poured "all" off 30 g of the pentahydrate, which dissolves on the way. The
old pour left 0.58 g; now 0.19 mg is left, what dissolving gives in the last step itself, after its last was taken. Its
limit is what the bench's top-loading balance shows at all, half its readability of 0.01 g (`data/instruments.json`):
a student weighing the emptied beaker reads 0.00 g. (A limit of 1 mg was first set after the 0.19 mg was seen; the
inbox asked for one with a reason of its own, and this is it.)

## Its last step a whole step's volume (found at the land, 2026-12-24)

The form above gave the drain, at its last step, exactly the volume measured before that step; the drain takes exactly
that, so a hair of the solution stayed in the emptied glass: 9.5e-9 g of the separating funnel's blue solution, water
with its copper and sulfate ions, a cell whose equilibria were then solved every step to the run's end (its work 62.4e9
instructions against main's 33.1e9, the same 3166 steps; the equilibria's share 39 to 65 %). Its last step now gives a
whole step's volume, at least what is there, and the drain takes all there is when it runs, as main's pour did: the
funnel's work 33.02e9 again. `test_pour_all.cpp` holds it: after a pour of "all" what it came from holds no liquid at
all, exactly none (a limit set before any figure: a tolerance passed the hair), for the blue solution and for the liquor
that gains on its way; both read 0 g.

## Specific heat's pace raised, as a debt (2026-12-24, the inbox's q1161)

The pour that ends when its last is given puts the warm cylinder down at once in `specific_heat` (step 6): wet (8.5e-6 g
of film) and at 48.4 C, where main's pour ran on tilted to its 60 s allowance and left it at 31.3 C with 7.4e-8 g. Its
humid air dews on it as it cools (5.7 mg by step 8), and the lab solves that wet warm glass: 1431 steps against 1316, its
longest command 156 against 82, work_most 1.13e9 instructions against 0.84e9 (1.36), at 100x 0.97e9 against 0.39e9
(2.52). With main's pour on this tree it reads 692's figures exactly. The inbox raised the ceilings to this stage's
figures under its pace authority, as a debt owed to Wall's Stage 1049 (q1053), beside 692's (`data/pace.json`'s `owed`).

## It needs Stage 1135 (found at the land, 2026-12-24)

With the pour's mend, ammine's strict run failed P1 on 693 alone (ammonia_dissolution, 19.6 J/mol, step 3911, the
beaker), passed on main alone and on 693 with Stage 1135. Traced at step 3911 on 693 alone: the solve counted three
liquids in the beaker, water (3163884 quanta), ethanol (720199) and a trace of the acetone bottle's vapour condensed,
0.389 quanta, and so mixed their dielectric constants linearly (69.80); P1's probe counted two and used water and
ethanol's measured curve (61.55). With liquids under a quantum left out of the dielectric, on the same state, the
affinity goes from 19.646 to 0.011 J/mol (ethanol_vaporization's from 10.56 to 0.0025). Ammonia has no Born term of its
own: the solve's constant moved the ions (NH4+ 4971 quanta against 2235, CO3 2- 2498 against 1162) and water's share, and
its whole-number step left water re-solved at the probe's constant, ammonia and ethanol off their balance. Stage 1135
makes the dielectric continuous as a third liquid goes to nothing (Chem's), so 693 is made on it and lands after it.

Alum's bath ice at step 19 (22.69 g on main, 22.88 g here, 18 of its resolutions) is Stage 675's, beneath this stage: its
water and air data (`data/liquids.json`, `data/walls.json`), which replaced Lienhard's tables (licence "forbids") with
rows computed by `tools/water_air.py` from the IAPWS releases (IAPWS-IF97 and its viscosity and conductivity releases)
and, for air, Lemmon and Jacobsen 2004 (Int. J. Thermophys. 25, 21), each in `data/sources.json`. With those two files as main's, steps 4 and 5 are main's
exactly and the ice 22.689 g. A smaller part, the beaker up to 0.6 C off main from step 14, is this stage's heap.

## Main merged again (2026-12-25): the records made once more

Seven of 693's records had been made before main's own (combustion, combustion_ideal, mixtures, bell_jar, torricelli,
vacuum, ammine) and solubility's too: on 693's build each reads main's record within its resolution, so main's are kept.
alum is 693's own: on 693's build it reads up to 39.2 of a resolution from main's record, so it is made again here, its
points first and then its parts. Made on main merged (`make records`, `make sessions`): demo (2.77), separating_funnel (2.94),
triiodide (41.1), copper_cycle (1.1) and alum (39.2) moved beyond their resolution and are listed for the user.

specific_heat's time on the screen goes from 179.6 s to 200.8 s (still "about 6 min"): its readings are the same digest for
digest, and the minutes follow its steps, 1316 to 1431 with the dew on the warm emptied cylinder (the pace q1161 accepted).

