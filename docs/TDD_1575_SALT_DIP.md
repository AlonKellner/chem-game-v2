# Stage 1575: a dipped salt comes into the flame from nought

GAME_SPEC §13 "The flame test", SM1 (q1746, q1762). The user's word (q1762 (a), 2026-12-27): a salt dipped on a loop comes
into the flame by physics: the drop dries and heats in the flame's gas, the salt leaves by its vapour pressure, so the light
rises from nought, flashes, then fades as the salt is spent. The seven flame tests read at the dip's peak, every limit
unchanged. The flames lesson's clock runs while the loop dries and feeds (as the tap's fill does, Stage 1412).

## 1. The mechanism

`lab::flame::loop_after` (`native/game/src/flame.cpp`), in steps of 1/120 s (section 6):

1. **Heat.** The wire (a calibrated 4 mm loop of 0.5 mm platinum wire) takes heat from the burnt gas as the safety burner's
   thermocouple does (Stage 608: Churchill and Bernstein's cylinder across the stream, Churchill and Chu's free
   convection); wet, its drop's film across the loop too. The drop's water warms and boils at the table's own boiling point.
2. **Radiation (the last term, §3).** The hot wire radiates to the room: epsilon(T) sigma A (T^4 - T_room^4).
3. **Leaving.** Each salt's chloride leaves its crust at its JANAF vapour pressure over the wire's temperature: Hertz and
   Knudsen's free evaporation in series with diffusion across the wire's film into the flame (resistances add), the
   film's Sherwood number the Nusselt cylinder's with the Schmidt for the Prandtl number, its D Fuller, Schettler and
   Giddings's (Stage 519). The film is the slower resistance by far (a metre a second across a film against hundreds
   leaving a crust): it sets the rate.
4. What is in the flame fades at `fade_s` (3 s).

## 2. Data and sources (in `data/flame.json` `model/loop`; entries in `data/sources.json`; `docs/DATA_SOURCES.md`)

| Number | Source | Gate |
| --- | --- | --- |
| loop 4 mm | Albers and Fletcher 1983 | `measured: a dipped loop is a calibrated 4 mm loop ...` |
| platinum 21.452 g/cm3, 132.561 J/(kg K) | Wikipedia, Platinum (citing Arblaster 2018); no primary table loaded | same |
| wire 0.5 mm | declared estimate: no flame-test loop's wire gauge was found (Wikipedia, supplier pages read) | none (`design`) |
| vapour pressures, 7 chlorides | NIST-JANAF, log Kf at 1000, 1200, 1400 K | `measured: each salt's vapour pressure over the loop ...` |
| diffusivity | Fuller, Schettler and Giddings's law, estimators.json constants; salt vapours at chlorine's 38.4 volume (declared) | `measured: a dipped loop's salt crosses its film ...` |
| emissivity of platinum | Foote, "The emissivity of metals and oxides. III. The total emissivity of platinum ...", Bull. Bur. Standards 11 (1915) 607-612, Table 1 (0 to 1700 C, +-0.01), read 2026-12-27 | `measured: a hot platinum wire radiates Foote's total emissivity ...` |

## 3. Why the radiation term, and why it was written before its run

`flame_loop_wire` declared the wire's radiation left out (a tenth or so of what the gas gives it above 1000 K). After the
film's diffusion limit was added, the sodium walk of the flames lesson (step 5) fell from 3 SM1 violations at 6.9 to 1 at
4.40 (SM1 allows 4). A hot wire radiates; that is physics the stage had declared omitted, independent of that walk. Its
source (Foote's Table 1: 0.124 at 1000 C, 0.162 at 1500 C) was read before this term was coded, and the term is
the table as it stands (no scale, no fit). No other term is added if sodium is still above 4; the number is told and the
limit is the user's.

## 4. The seven tests, read at the peak (the loop spent)

Main's values are from run 52081271604 (main's code, the tests as they read before): every test read 0.5 s (salt_glow,
flame_colours, flame_brightness), 1 s (display_paced, glare_drawn) or a frame (flame_names) after the dip, the loop's
whole drop in the flame at once. Now each reads when its loop is spent (`reach::to_dip_peak`): the seconds after the dip
at which each salt's loop is spent, and the share of its drop then in the flame (the rest faded: 3 s):

| Salt | Before: read at | Before: drop in the flame | After: read at (s) | After: share of the drop in the flame |
| --- | --- | --- | --- | --- |
| sodium | 0.5 to 1 s | all, at once | 3.02 | 0.961 |
| potassium | 0.5 to 1 s | all, at once | 2.97 | 0.959 |
| lithium | 0.5 to 1 s | all, at once | 2.92 | 0.963 |
| calcium | 0.5 to 1 s | all, at once | 3.98 | 0.913 |
| strontium | 0.5 to 1 s | all, at once | 4.45 | 0.883 |
| barium | 0.5 to 1 s | all, at once | 4.33 | 0.891 |
| copper | 0.5 to 1 s | all, at once | 3.27 | 0.947 |

Every limit in the seven tests is unchanged (their files: `test_salt_glow`, `test_flame_colours`, `test_flame_names`,
`test_flame_brightness`, `test_display_paced`, `test_glare`, `test_flame`; also `test_glare_drawn`, `test_experiments_e`),
and an eighth reader the gate found: `test_screen_truth` (a burner's element-tree text, "its flame coloured ..."), which reads
after `reach::to_dip_peak` too (at step 4 the loop has just been dipped; its salt is in the flame only when it is spent).
One constant of `test_display_paced` was wrong: its wall's KNEE 0.86 above the shoulder's own 0.85857 let a pixel the
shoulder moves into the wall at barium's peak; it is the shoulder's own knee now (a tighter wall, the same `wall_moved == 0`).

## 5. The rows this fixes

The flames lesson's walk (SM1) at the dip: copper (step 25: 111.1 over 11 tiles on main), barium (27.9), sodium (step 5:
40.3 on main by Watch's walk after Stage 1616): each `test_flame_dip.cpp` case walks the dip at a person's pace and asks
that nothing of the flame change at once. History of the sodium case: the kinetic rate alone, 3 violations at 6.9 on the
eye (the load rose from 1e-4 to 98 % in 0.33 s); with the film's diffusion in series 1 at 4.40; with the wire's
radiation (section 3) none. The new cases' own thresholds: the load rises monotone until the loop is spent, and the
share of its drop in the flame at the end is over exp(-feed / fade), the fade's own bound (section 7).

## 6. The loop's step, and the pace

The gate's pace read (`qualitative` step 7, the flame test) rose to 1.26 of its record, past its 25 % margin: the loop
ran in 1/480 s steps for the 3 to 4 s of a dip. The loop's step is now `steps_per_s` = 120 (a parameter of
`loop_after`, 480 before). It is sound because nothing in the loop moves fast: the wire's heating time constant is
seconds (its conductance over its heat capacity, h A / C, about 0.2 /s; Euler's error at 1/120 s is under a tenth of a percent), the
drop's warming and boiling are energy-accounted (never more than the heat given), the salt leaving is capped by what the
crust holds, and its rate follows the wire's temperature, smooth over 8 ms. A test holds it: a 10 uL drop of 1 umol of
sodium or barium chloride in 1900 K gas at 1 m/s is spent within 5 % of the same time at 120 and at 480 steps a second
(`flames: a loop's heating and leaving are the same at 120 steps a second as at 480 ...`). The seven-salt table of
section 4 was read at 480 steps a second; a passing test prints no message, so its times were not read again at 120 (they may move by under a twentieth: the test above). The gate at 120 passed every test and held the pace (88 of 88 experiments; `qualitative` is not at its edge: only `magnesium_oxide`, 0.975, is).
No separate hoisting was tried first: the film and radiation terms need the wire's temperature, which changes every step,
so only the step count bought a real saving.

## 7. Two checks of the stage's own new tests, changed after reading (disclosure)

- The share of the drop in the flame when the loop is spent: first written `> 0.9 * drop` (a guess), changed to `> 0.8`
  after the run read 0.88 (strontium, barium); now replaced by the bound the model itself gives: of what fed in over the
  last `feed` seconds, the flame's fade (`fade_s`, 3 s, a 1/e time) has taken at most `1 - exp(-feed / fade_s)`, so the
  share is over `exp(-feed / fade_s)`, `feed` the seconds from a ten-thousandth of the drop to the loop spent in the same
  walk: strontium's feed of 1.9 s gives over 0.53 against the 0.88 it shows. The number 0.8 is gone; this is no limit of
  the seven tests'.
- The emissivity gate's hand value at 1050 C: written 0.1276, a slip of arithmetic; half way from 0.124 to 0.132 is 0.128.

## 8. The review's findings (Fable, on `6ff03465d`), and what was done

- **Blocker, the user's word wanted: `test_display_paced`'s KNEE 0.86 to 0.85857.** Held as written in section 4: a limit of one
  of the seven tests changed after a failure (the wall's `wall_moved == 0` over pixels under the knee). Its reason: the
  shoulder (`optics_pixel.glsl` SHOULDER_KNEE 0.85857) moves a pixel above that, so a pixel between 0.85857 and 0.86 was
  moved by the display's own rule and could not be a wall; at the old peak read it did not occur. The ask names it for the
  user. `test_flame.cpp` reading the drop at the dip (the copper-chloride glow) is the first flame case's same reading (the
  drop on its loop), and the chlorine's carriage into the flame is now read at the peak (added).
- **Mended:** the JANAF gate pins each salt's literal log10 p at 1000, 1200, 1400 K (DATA_SOURCES's table); a test holds
  flame.json's film constants to estimators.json's (the lab's flame has no `Estimators` in reach: that object is built
  from the table set; the copy stays, held equal); `to_dip_peak` requires the loop spent; the wire radiates to the burner's
  air's temperature, not the photometer's; a table with no water or steam dries the drop at once (the loop is spent);
  the words of `flame_loop_wire`, `flame_loop_evaporation`, DATA_SOURCES, the CHANGELOG and this TDD made to agree.
- **`tools/pass_budget.json`** rose by 2 functions and 470 instructions on merging main: `make budgets` writes it from the
  merged shaders (main's Stages), none of this stage's source (it changes no shader).
- **Left for the plays' owner (Screen): `data/plays/glare.json`, `flames.json`, `flame_light.json`** shoot and mark 20 to 90
  frames after a dip, when the salt is still on the wet loop: each needs frames to the loop's spent moment (3 to 4.5 s)
  before its mark. They need the GPU, which this stage does not run.

### 8.1 The second review (on `8aae65a17`), mended

The copper-chloride glow's limits (blue under 0.01 for the chlorideless drop, over 0.1 for the other) are now also read of
the flame's own load at the peak, as main's were; the unknown-salt experiment reads the flame's load after its wait; the
literal pressures are held to 5e-4 absolute (a decade's two thousandth); the film test's name says what it holds; the dry
branch of `loop_after` has a test; `to_peak` requires the loop spent; the GAME_SPEC bullet names the film and the radiation;
the wire radiates to the room's reservoir temperature as `follow_safety` does. The plays (Screen's) and KNEE (the user's)
stand as told in section 8.
