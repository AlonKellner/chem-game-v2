# Stage 648: what a flame meets on the bench (T-BURN-11b, Stage 616b)

T-BURN; GAME_SPEC §12.5 "What a flame meets"; R-BURN-1. Three parts in one solver change (question 53, the user,
2026-12-20):
- the narrow floor: a crucible's bottom narrower than the flame, so the flame curls up its sides;
- the warm floor;
- the gauze as a mesh that passes the flame's gas.

The first plan (question 84) re-solved every rung under four gaps, two vessel widths and the crucible. The user turned
it down (2026-12-21): "40 hours is quite excessive. Find a way to cut the precomputation significantly", and asked
whether every flame meets a mesh at one height. It does. The reduced plan was taken with question 95 (the inbox, on the
user's behalf, 2026-12-21). It had three conditions: a smooth set-down held by a test, a guard against any other
height, and what is given up said here (§6).

| Phase | What | State |
|---|---|---|
| 648.1 | The prototype: a body over the flame, the gauze; their pictures and cost | done |
| 648.2 | The budget: what the bench needs (one gap), measured; question 95 | done |
| 648.3 | The solver's body and gauze (Azizi's law), the bench in `chem_flamegen` and the reader | done |
| 648.4 | The screen: what stands over a flame, the guard | done |
| 648.5 | The new rungs on the runners (twice: the first at a wrong gap); the tests | done |
| 648.6 | Docs, the gate, the look (request 110: rejected) | done |
| 648.7 | The look's three faults, their causes (question 116), the fix, the rungs again on the runners, sweeps | in progress |
| 648.8 | The look again (request 331: rejected, the crucible pale between 90 and 60 % air) | done |
| 648.9 | Its cause (five bodies at a pixel), the fix (question 359, A: a flame one body), its cost (question 438: the user, 2026-12-23, the provisional A stands: land, the 1 ms won back by Torch's very next stage), the look again | done |

## 1. The prototype

A body over the flame is a set of solid cells: everything at a radius under `half_m` and over the gap.
- **The body.** Its faces hold no speed: they are zeroed before and after the projection. Its cells take their fluid
  neighbours' scalars, so nothing flows into it. The mixture fraction's diffusion sees a mirror at its face.
- **The flame's light.** It fades to nothing within the quench layer of the body, measured from the bottom, the side or
  the corner (`quench_share` of the distance).
- **The gauze.** It is a layer of the w faces at the gap, beside the body: a pressure loss by the speed through it.
- **The domain.** It is open at its top, so the gas passes up beside the body.

What a free rung pays is unchanged: every new branch is off where there is no body. The seven samples of
`flame_revision` came out to the same bits, so no revision bump was needed.

The pictures (evidence in `~/Library/Caches/chem-game-v2/evidence/stage-648/`): a Bunsen at 0.5, its gap 60 mm.
- Under a 12 mm bottom the flame curls up its sides.
- Under a 6 mm one it wraps round.
- Beside a beaker on a gauze some flame passed the gauze (at the bench's gap, with the bench's quench at the gauze,
  almost none of its light does: §7).
- The wide floor is as Stage 320's was.

A convergence test was tried, to end a rung's settling once its light stops changing: two 50 ms windows' means of its
light, within its light, under 1e-3. It cut a Meker's free rung from 191,270 steps to 37,618 (0.012 % off) and a Bunsen's
from 32,355 to 8,166. It fired on no puffing rung, and on none of the 15 bench-gap samples. With the free rungs left as
they are, it saves nothing here, so it was dropped.

## 2. The budget: one gap

The screen sets a vessel over a burner on its tripod at one height, and draws the burner under it 64 px under its
bottom (`ui_controls.cpp`, a burner `under` a vessel), a spirit burner's wick 4 px under its top (11.75 px a
centimetre). So a gas burner meets what stands over it 54.45 mm over its mouth, and a spirit burner 51.05 mm over its
wick, to the screen's 20th of a millimetre. Anything held is before the flame (Stage 557).

(The first solve, 86 rungs on the runners, took the gap as the vessel's 94 px lift less a gas burner's 26 px height
and a spirit burner's 38 px wick: 57.85 and 47.65 mm. The burner hangs from the vessel, not the bench, 4 px over the
bench's line; the guard below, putting every glass over a burner on the screen, found 54.45 mm under every one. The
rungs were solved again at the screen's gaps.)

Stage 320's four floors (312 rungs) were only ever read near that one gap. As `chem_flamegen` solves them, 42 columns
reach it: 84 rungs, a gauze's and a crucible's each, all of them gas burners'.
- a Meker's never do: its hole's flame boxes are 1 to 4 mm;
- no spirit burner's does: its tallest flames (1.35 of its burning) end short of 51.05 mm (at the first solve's 47.65
  mm one spirit and two isopropanol columns reached it).

The cost of each family was measured on this Mac (4 threads, the full settle and average) on six columns at the bench's
gap. The Mac-to-runner factor is set so that today's floors come to today's 12 h re-key.

| Column | Today's floor | On a gauze | In a triangle |
|---|---|---|---|
| Bunsen 1.0 | 49.7 s | 99.0 s | 51.3 s |
| Bunsen 0.3 | 11.8 s | 28.0 s | 16.3 s |
| Bunsen "more" 0.15 | 6.5 s | 19.3 s | 18.8 s |
| Cartridge 0.45 | 17.4 s | 33.7 s | 23.4 s |
| Spirit 1.35 | 43.2 s | 93.9 s | 75.8 s |

On the runners that came to some 1.6 hours of solving, 2 to 3 with their builds. Question 84's plan was 40 hours.

The free rungs are untouched, so there is no 12 h re-key, and the table falls from 395 rungs to 395 − 312 + 84. The
two solves took 75 and 170 minutes of the runners' time from start to end (the second behind a morning's queue), some 4
to 5 runner hours in all.

## 3. The gauze

The gauze is a plain-woven wire screen. Its loss is Azizi's fit (Chemical Engineering Science 207 (2019) 464, eq. 12;
`docs/DATA_SOURCES.md`, "What a flame meets on the bench (Stage 648)"):

    K = (1 − a²) / a² × (10.76 Re^−0.8213 + 0.4537)

- K is the pressure, Δp / (½ ρ U²).
- a is the open area, ((M − b) / M)², M the pitch and b the wire.
- Re is the wire's Reynolds number, at the speed coming to it and the gas's viscosity there (the solver's air
  viscosity, by its temperature).

The gauze is a laboratory gauze of 10 mesh, 24 SWG iron wire: a = 0.608. Hot gas at 1 m/s through it (Re 2.8) takes
K 8.65. The prototype's constant K 10 lay within the fit. The step's loss is taken implicitly:

    w /= 1 + dt K(|w|) |w| / (2 h)

## 4. The warm floor

The warm floor was to have a thinner quench layer at a hot vessel's bottom, faded at read time. No readable source for
the quench distance by the wall's temperature was found:
- Boust et al. 2007 (Combust. Flame 149:286) and Cleary and Farrell (SAE 950162, 940683) are paywalled.
- The open reviews give only head-on Péclet numbers.

So what a flame meets is cold whatever its temperature, as the inbox's answer to question 84 allowed, and
GAME_SPEC's simplification says so.

## 5. What was built

- **The solver** (`flame_solve.hpp`/`.cpp`): `Body` (gap, half width, `Gauze`, its domain), `Gauze::loss`, and
  `solve(data, stream, param, body, threads)`.
- **The bench** (`flame_solve.hpp`/`flame_solve_data.cpp`): `Bench` / `bench_of` read data/flame.json's `bench`.
  `Bench::body` is the one rule for chem_flamegen and the revision test.
- **The generator** (`chem_flamegen`):
  - each ladder's `bench_gap_mm`; for each rung and each of `Over` (GAUZE, CRUCIBLE), the rung solved under it where
    its free box reaches the gap, else its free rung;
  - a body rung's key adds its body (width, gauze, domain), so the free keys are as they were;
  - the self-test's counts, on a toy ladder under a 5 mm gap.
- **The reader** (`flame_field`):
  - `Kind::bench_gap_m` and `Kind::floors`, one list per `Over`;
  - `at(kind, param, gap, over)` and `box_at` mix the free field and the one under what stands there by the gap's share
    of the way from the free box's top to the bench's gap (`under_share`), eased in over the first `tip_mm` (10 mm)
    its free tip passes the bench's gap (below);
  - `soot_under(kind, param, along, over)` reads at the bench's gap.
- **The lab** (`lab_burner.cpp`): the soot laid on a glass over a sooty flame is read under its glass (a crucible's or a
  gauze's): under its base by how far from the middle, and up its side the gas that left its base's edge (the field
  holds the gas under the gap, not beside the side over it; `soot_laid` thins it on the way up as before).

**The ease (`bench/tip_mm`).** A rung whose free flame is short of the gap is its free rung; its neighbour that reaches
it, solved under the vessel. Read by the gap's share alone, the field leapt from the one to the mix of both where the free
tip crossed the gap, as a valve opened or a burning grew: a valve opened from shut stepped a channel's light by 12.5 %
of its most in one of 400 steps (SM1 allows 2.5 %). Eased in over the first `tip_mm` its tip passes the gap, the
biggest step is 1.4 % over 5 mm, 0.88 % over 10 mm and 0.75 % over 20 mm, the last the shrinking flame's own step with
no vessel's part in it. No physical length gives it (the quench layer is a millimetre); 10 mm keeps the switch's share
of a step under a fifth while every rung's free flame (88 mm and more) is far past it, so no rung is read eased.
- **The screen** (`ui_geometry.cpp`, `ui_compose.cpp`):
  - `flame_over(i)` says what stands over a flame (a crucible, else a gauze); `flame_rect` and the flame's field read
    under it, and its cache is keyed by it too;
  - `Ui::flame_floor` gives the tests the gap and what stands there. An assert in `flame_gap_m` was tried and taken
    out: a lit burner carried under a glass, or a tripod being taken down, meets a lower bottom for a moment, and a
    debug build would stop there.

## 6. What is given up (question 95's condition)

1. **One vessel width.** Whatever stands on a gauze reads a 250 mL beaker's bottom, 70 mm across: a 50 mL beaker's (42
   mm) and a litre flask's alike.
2. **One height.** Nothing on today's bench stands at another gap. While a vessel is set down onto its tripod, the flame
   is the free one and the one solved at the bench's gap mixed by the gap, not solved. A future stand or clamp that
   holds something over a flame at another height needs its own rungs. The guard fails until it has them:
   `Ui::flame_floor`'s test, every glass the bench has over a Bunsen and a beaker and a crucible over every other
   burner.
3. **The floors at four gaps are retired.** A flame read at a gap under the bench's reads the bench's.

The rest of what is simplified is in GAME_SPEC's table:
- the light behind a glass on the gauze is hidden by it as behind the crucible's porcelain (§9);
- what a flame meets is cold;
- the gauze is one layer of cells, its flame passing where its gas does (a cold gauze holds back a premixed flame,
  Davy's lamp);
- the gauze catches no soot.

## 7. What moved

- **Pictures:** a flame under a beaker on its gauze or a crucible in its triangle (the look, at the sign-off). Measured
  on the rungs (`test_flame_floor`):
  - under the gauze it spreads to 21 to 41 mm of half width (free, 6 to 16 mm) and fills the 54 mm under the bottom;
    of its light 0.02 % at most passes the gauze beside the beaker: the flame stays under it, its gas goes through;
  - in the triangle it spreads past the crucible's base (18 to 25 mm of half width against its 15 mm) and a lazy one's
    light curls up its sides, 2 to 6 % of it; a roaring, blue one keeps its light in its cone, under the bottom.
- **The shimmer under a vessel:** at the bench's gap its hot gas is a thin layer turned along the cold bottom, seen
  across the beaker's 70 mm: a lens. Solved as drawn (§9), the layer is 2 to 3 mm thick: the hot channel's column
  0.041, 0.089 and 0.081 of its scale over the last three rows under the bottom, 0.035 over it. At 7x its bend changes
  by up to 1.89 px from a pixel to the next (0.53 under no vessel) and a pixel sees up to 3.0 px of the wall (1.4 at
  most under none); past the lens's focus a sliver of the wall, 0.09 px, is seen turned over (the wall's read takes a
  folded box by its span, `wall_box`). Its pixels' boxes still tile the wall (2e-5 px apart). At 1x all of it is a
  fifth of that. `test_shimmer` holds the free cases to their limits as before and the ones under a vessel to these
  (a step under 2.1 px, a box no more turned over than 0.2 px, none wider than 3.3). Asked at the look: the user took
  these limits (A, 2026-12-22, through the inbox).
- **The soot on a crucible:** its sides now take the soot of the gas leaving its base's edge, up which its flame
  curls: a yellow flame's minute lays 0.002 mg on its base and 0.032 mg up its sides (before, most on its base). A blue
  flame's ten minutes burn its base and the foot of its side clean and leave its cooler upper side black, 53 % of it.
- **The lab:** the soot laid on a glass over a sooty flame is now read under that glass at the bench's gap, not under a
  wide floor at 55 mm. The bench records' readings that move are listed by `make approvals` (Stage 597). Made again on
  the second solve (2026-12-22): beyond their resolutions rate (85 readings, at most 2.58 of one), quota (554, 2.51),
  heating_curve (201, 2.57), copper_cycle (1024, 1.07) and the pressure session (343, 3.08), each a vessel heated over
  a Bunsen at the bench's gap; within theirs dumas, entropy, nernst.
  Made again after main merged (2026-12-23, Stages 714 and 867 with it): heating_curve against main's record 6 readings
  beyond of 476, at most 4.42 (the ice water at the first plateau, 100.002 to 100.047 g) and 3.67 (the cubes, 14.49 to
  14.12 °C); its old record had none of main's warnings (275 resolutions against it, all main's). solubility's pace
  points chosen again (its point 2 off its share): its part 1 at 100x reads 1.27 of its record, the re-cut the user
  already has (inbox 529, 675); alum's points main's, its parts recorded.
- No free rung moved.

**Found, left to its own stage (question 109, the inbox on the user's behalf, 2026-12-21: A).** A spirit burner heats
what stands over it as a flame striking a floor 25 mm over its wick (`spirit.gap_mm`, a Sibulkin stagnation flux at the
flame's temperature). On the bench that floor is 51.05 mm up and its solved flames are 12 mm (0.3 of its burning) to 48
mm (1.35) tall: no spirit flame touches it, its plume does. 648 only draws it so. A lab stage after it heats over a
spirit burner by its plume at the bench's gap (the plume law Stages 319 and 624 have), held first to a measured heating
rate over a spirit lamp, said before anything moves if the plume underheats; its moved records land first (Stage 597).

## 8. Tests

- (question 116, §9) `test_flame_floor.cpp` too:
  - the columns over a body seen to it (`seen_columns` on a field of 1: the near half over it, as free beside and under);
  - no rung under the bench cut flat at its domain's top (each one whose box reached it solved again open);
  - a crucible and a beaker over a Bunsen and a cartridge burner, the air swept shut at full gas and the gas swept down
    at half air: no flat top (the top row under a twentieth of its most), and smooth (half the step, half the change);
  - the bench's bodies held to the glassware's drawn shapes (the beaker's height, the crucible's rim and height).

- `test_flame_floor.cpp` (lab_tests), Stage 648's:
  - the ladders under the bench (every kind and side, their gap, a Meker's all free);
  - the bench's bottoms against the glassware's;
  - the gauze's law at the source's conditions;
  - the shapes (spread, up a crucible's sides, held under a gauze beside a beaker);
  - the set-down and the valve smooth (SM1, R-LIQ-8), the valve from shut through its first rung too;
  - the guard (every glass the bench has over a Bunsen; a 250 mL beaker and a crucible over every other burner).
- Stage 320's quench test stands; its floor tests and Stage 616's spirit floors' are retired with their floors.
- `test_flame_revision.cpp`: its samples under a crucible, under a gauze (a side), and two whose free flames are
  short of the bench's gap (the Meker's, methanol's).
- `chem_flamegen --self-test`: the bench's rules on a toy ladder.
- Others held to the bench: `test_flame_field`'s box-to-the-bit test under a gauze and a crucible; `test_flame_flicker`'s
  drawn specks against the bare wall (no pixel under 0.8 of it: soot before the wall takes some of its light);
  `test_soot`'s crucible (above); `test_shimmer`'s cases under a beaker at the bench's gap and coming down.

## 9. The look at request 110, and its fix (question 116)

The user looked at a crucible over a Bunsen (gas at 100 %, the air collar swept down) and rejected the stage (inbox
request 110, 2026-12-21):
1. near 90 % air the crucible's bottom turns more transparent, the band rising with less air to its top near 86 %, gone
   from 64 % to 60 %;
2. the flame looks as if it passes through the crucible, clearest near 38 % air;
3. near 0 % air the flame ends in a flat top.

Swept headless (the user's sweep, and the gas swept at fixed air; crucible and beaker), two causes, both general:
- **A domain cap.** A rung's domain was open at its top `above_mm` (60 mm) over the body's bottom. 28 of the 92 rungs
  under the bench had light at that top: cut flat there (fault 3). Blended with a shorter neighbour as the collar turns,
  the cut row is a line or band moving through the glass (fault 1; over the beaker a floating line sinking from 70 % to
  60 %).
- **The whole line of sight drawn over the body.** A column summed the light behind the body as well as before it and
  was drawn over the body's outline in full (fault 2; over the beaker an orange sheet on its lower part). The solved
  crucible was also narrower than the drawn one: a 30 mm cylinder, the drawn one 30 mm at its base out to 50 mm at its
  rim, 31 mm high. The shape test missed both: it counted only the light outside the outline.

The fix (question 116, the inbox on the user's behalf, 2026-12-21):
1. a rung whose box reaches its domain's top is solved again with the top a quarter over its free box's top
   (`Bench::capped`; the generator's second pass, those rungs alone);
2. the solved bodies are the drawn ones (the beaker 95 mm high, the crucible's sloping side to its rim and open air
   over it: `Body::half_at`, from data/glassware.json's numbers, held to them by a test);
3. a line of sight that meets a body holds the light in front of it alone (`seen_columns`); free rungs keep their bits
   (a column with no body is its near half doubled, a power of two);
4. the sweeps above as tests (§8).

Every rung under the bench re-keys (the Body hash gains the shape and the seeing), 42 columns on the runners.

**The first solve's faults, found by its tests** (2026-12-21; run/stage-648/3e5614331), and a third cause:
- *A box as high as a cone that is not there.* A rung's box reached the front its premixed inner cone would have free.
  Near the rich limit the flame's speed goes to nothing and the front far up: boxes of 114.6 mm (the cap), and 330 to
  660 mm once opened, over light ending 55 to 96 mm up. The light lay in 4 to 8 of the grid's 48 rows and was blended,
  by shares of the box, with a neighbour's lying in all of them. So a box at the cap was not always light cut there,
  as this section first said of all 28: the lazy rungs' was (0.05 of the ladder: light to 125 mm), the middle rungs'
  was an empty box. Under a body the cone's box now ends at the body's bottom, where its light does; a test holds each
  such rung's light to over 0.7 of its box's height.
- *The shimmer folded.* The hot gas's columns had lost their far half with the light's. It gives no light: it bends the
  wall's on all of its way past the body. A pixel's box was seen from -0.37 px a side (a fold) at 7x. The hot gas keeps
  both halves (`seen_columns`' `through`), the body's cells still none of it.
- *The valve under a gauze or a crucible*: the inner cone's light changed 2.9 and 3.1 % of its most in one of 400 steps
  at 0.753 (SM1's allowance 2.5 %), between two rungs of boxes of unlike heights.
Both corrections re-key the rungs under the bench again; free rungs keep their bits.

**The second solve** (run/stage-648/c1a9d593c, 380 runner minutes, 87 rungs, none missing). The tallest box under the
bench is 135.9 mm (a lazy Bunsen's, opened), none at 330 or 660. Over a crucible every box's top row holds at most 0.4 %
of its brightest (air 0: 0.1 %, 0.25: 0.04 %, 0.5: 0.4 %): its light fades out within its box over some ten rows.
The flame tests pass on the runners (run/stage-648/67782b9ee); the shimmer's under a beaker set the limits above.

**The sweep, as the user swept it** (run/stage-648/3484cee6f; sheets in the evidence, stage-648/look2): a crucible
and a 250 mL beaker over a Bunsen, the air from 100 % to 0 at full gas (14 settings, 86 to 90 % among them) and the gas
from 100 % to 5 at half air (7).
- Fault 1: no band. The crucible stays opaque from 100 % air to 64 %; the first light beside it shows at 70 % as an
  orange edge at its base's sides, growing as the air closes.
- Fault 2: what shows over the crucible is the sheath curling up the side toward the eye. At 38 % it covers the
  crucible's lower sides; from 25 % down it rises past the rim and the crucible's outline is seen through it, as a
  luminous flame in front of it would show it.
- Fault 3: at 0 % the flame over the crucible ends in a rounded top with tongues. At 25 % its top is near the rim,
  across it: the sheath leaving the rim at one height and fading over some 20 mm (none of it cut, above).
- Over the beaker a lazy flame spreads under the bottom and up the sides to about the 50 mL mark, its edges brighter
  (the sheath seen along its side). Only its near half is drawn; the far half, which a clear beaker would show through
  its glass, is the simplification below, named at the look.
- The gas swept down at half air: the flame shrinks smoothly from the bottom's whole width to a thin column short of it
  (the beaker at 15 % and under), with no step.

**Left to its own stage: the light behind a glass seen through it** (the inbox, on the fix, 2026-12-21). A beaker is
clear: a flame curling up behind it should be seen through its glass and what it holds, dimmed by them. The flame is
drawn as bodies of the optics pass (`OpticsBody::Cone`) at the burner's depth; the far half would be a second set of
bodies, its own columns (a second grid in each rung under the bench: the rungs solved again), standing behind the
vessel's axis so the pass carries it through the glass. That is a renderer change with its own cost in the pass, kept
out of 648: here the light behind any glass is hidden as behind porcelain (GAME_SPEC §20), shown in the sweep sheets
(a beaker over a lazy flame, its light curling up beside it) and named at the look for the user to judge by eye.
The user, 2026-12-22: "It's fine to have no flame behind the glass for now, but it needs to be solved at some stage":
it is committed as T-BURN-11b (docs/roadmap/ROADMAP.md).

## 10. The pale crucible (request 331) and a flame made one body (question 359)

**The user, 2026-12-22 (request 331):** "the strange crucible color/brightness/opacity bug occurs, where with the valve on
100% and the air on 90% it starts getting brighter from the bottom, and slowly rises as the air percentages drop, and
around 60% it turns back to normal. Investigate".

**The cause.** The optics pass keeps four bodies a pixel (`MAX_LAYERS`, in the GPU's and in the truth's path alike), and
a fifth is left out of the path. A flame was three bodies (its mantle, its soot, its inner cone), each over its field's
whole box. Under about 90 % air its soot body exists, over about 60 % its inner cone; between, all three. With the
crucible, its soot film (Stage 538's print) and the triangle at its bottom, a pixel there held six rectangles; past
four, the crucible itself was left out and the flame's light showed through it. The first sweep missed it: 1.5 s a
setting was too short for the film to form, and O4 agreed with the GPU because the truth has the same limit.

**The fix (question 359, A, on the user's behalf: "a flame's three field bodies drawn as one body with its channels
inside, so a flame takes one layer whatever overlaps it").** The mantle stays the body (its shimmer, a metal's light and
its narrow lines unchanged); the soot and inner cone become its parts: `BODY_VECS` 12 to 13, a block `FLAME_PARTS` with
each part's spectra, channel and scale, their count in `FLAME_CYCLE.z`. The shader reads the field once a sample for all
four channels, keeping each channel's path apart in two `Layer` fields a flame never uses (no more registers), and
`flame_parts()` combines them at each wavelength in the old stacking order. The truth compiles the same source. One
body against three, in the truth: at most 3.6e-15 apart at three settings. The flat tier draws each part.

**The counter.** `path_of` counts a body that reaches a pixel past `MAX_LAYERS`; `lab::optics_dropped(scene, step, &x,
&y)` counts such pixels on a 1920 by 1080 screen and names the first.

**Its cost** (`pass-cost`, three runs each, the same build): the settled frame 1.82-1.87 to 1.91-1.97 ms (+0.1); the
full redraw 10.2-11.0 to 11.3-11.5 ms, the worst frame 9.2-9.8 to 10.7-11.7 ms (8 to 15 %), likely the whole shader's
registers grown by the inlined loop (not proven). Channels picked by index rather than by a vector saved 0.3 ms of it;
padding the body to 16 vectors changed nothing (reverted). Asked of the inbox (question 438): provisionally A, on the user's behalf ("land the fix ... The follow-up stage that wins the 1 ms back is your very next stage, before anything else in your queue, and its ask shows the redraw back at parity"). Its shader's budget (tools/shader_budget.json, after main merged 2026-12-23): 10214 lines of code (+84), 449 functions (+5), the step pixel written out 404425 (+2.4 %), the relay step 68703, the corner step 52991.

**Tests** (`test_flame_layers.cpp`): five overlapping slabs drop 1,760 pixels and four none (the counter's self-test);
one flame body equals three, and a flame under three more slabs drops nothing; the user's case, magnesium oxide over a
Bunsen at 70 % air with its film laid: at most four bodies at any pixel of the crucible and no pixel dropped on the
screen. **The margin:** four at the crucible's bottom is the limit; one more thing overlapping there drops again, and
the test says so.

**Pictures** (`~/Library/Caches/chem-game-v2/evidence/stage-648/`): `sweep_base_over_fixed.png`, the crucible at 90 to
40 % air before (above: pale at 75 to 65 %) and after (whole at every setting); full frames in `gpu_sweep_base/` and
`gpu_sweep_unified/`.

**Made again on main of 2026-12-23 13:40 (the train's local tier).** The sessions against main's: pressure's bottle
104.59 to 104.28 °C (3.1 of its resolution), and the demo gains a glass-strain warning (Stage 714's) at 1793.6 s, the
flask over the burner now heated as the flame meets it; listed for the user (make approvals). The passes' budget
(`tools/pass_budget.json`, ctest `shader_compiles`) recorded with what this stage adds: every tracing pass 3 to 4.5 %
more written out (BEAMS 513871 to 533846, CORRECT 491717 to 513995, RELAY 527173 to 544530, SCREEN 621710 to 641067),
1 to 1.4 % more instructions, five functions more (the flame's parts read beside each body's sixteen points); RESAMPLE
2.5 % more instructions. Its cost in frames (pass-cost, the full-air play, three rounds against main before this
stage): the full redraw 17.42 against 15.99 ms, settled 2.46 against 2.29 ms; the user took it with the win-back the
next stage (question 438): Stage 941, the same picture to the bit, the redraw at 15.85 ms and these budgets lower.
