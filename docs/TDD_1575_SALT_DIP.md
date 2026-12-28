# Stage 1575: a dipped salt comes into the flame from nought

GAME_SPEC §13 "The flame test", SM1 (q1746, q1762). The user's word (q1762 (a), 2026-12-27): a salt dipped on a loop comes
into the flame by physics: the drop dries and heats in the flame's gas, the salt leaves by its vapour pressure, so the light
rises from nought, flashes, then fades as the salt is spent. The seven flame tests read at the dip's peak, every limit but one (the display test's wall knee, q1838)
unchanged. The flames lesson's clock runs while the loop dries and feeds (as the tap's fill does, Stage 1412).

## 1. The mechanism

`lab::flame::loop_after` (`native/game/src/flame.cpp`), in steps of 1/480 s (section 6):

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

Every limit in the seven tests is unchanged but one (test_display_paced's wall knee, 0.86 to the shader's 0.85857, the user, q1838, section 4) (their files: `test_salt_glow`, `test_flame_colours`, `test_flame_names`,
`test_flame_brightness`, `test_display_paced`, `test_glare`, `test_flame`; also `test_glare_drawn`, `test_experiments_e`),
and an eighth reader the gate found: `test_screen_truth` (a burner's element-tree text, "its flame coloured ..."), which reads
after `reach::to_dip_peak` too (at step 4 the loop has just been dipped; its salt is in the flame only when it is spent).
`test_display_paced`'s KNEE is read at test time from the shader's own line (`optics_pixel.glsl`, SHOULDER_KNEE 0.85857...), not
typed a second time. At barium's peak the wall check read 2 pixels the shoulder moves with the old typed 0.86 (a pixel between
the two is moved by the shoulder). The user, q1838, 2026-12-27 23:11Z: "Recommendation approved". See the records: inbox/user_words.md, the 2026-12-27T23:11Z line, [q1838] "Recommendation approved."; inbox/verdicts.jsonl, id 1838, by "user", answered, the same words; the question in inbox/for_user.md, section 2026-12-27T23:01Z, option (a): "let the test use the display's own exact number, read from the same place in the code". The approval covers exactly the KNEE read from SHOULDER_KNEE and no other limit in Stage 1575.

## 5. The rows this fixes

The flames lesson's walk (SM1) at the dip: copper (step 25: 111.1 over 11 tiles on main), barium (27.9), sodium (step 5:
40.3 on main by Watch's walk after Stage 1616): each `test_flame_dip.cpp` case walks the dip at a person's pace and asks
that nothing of the flame change at once. History of the sodium case: the kinetic rate alone, 3 violations at 6.9 on the
eye (the load rose from 1e-4 to 98 % in 0.33 s); with the film's diffusion in series 1 at 4.40; with the wire's
radiation (section 3) none. The new cases' own thresholds: the load rises monotone until the loop is spent, and the
account holds, the drop = what is in the flame + what is on the wire + what the fade took, within a hundredth (section 7).

## 6. The loop's step, and the pace

The loop steps at 1/480 s, as the physics that cleared sodium's walk (section 5) was made. The gate's pace read
(`qualitative` step 7, the flame test) was 1.26 of its record, past its 25 % margin; the cost is cut at its cause
instead, the same numbers (to the last bits of a product's order): `loop_after` finds once per call each metal's salt, its Fuller factor
and the two heat films' sizes (the map lookups by name were four a step each), and keeps the wire's heat and each metal's
rate while the wire's temperature does not move: a wet drop holds it at its boiling point for the seconds of its drying,
so most of the loop's steps repeat the one before. The gate on e56d53409 reads `qualitative` step 7 at 0.985 of its limit (run 52137123499), inside it. (A first cut, finding the film's air once a step and no more, left the
gate's pace at 1.27: the cost is the portable `pow`s of the correlations, not the lookups.) Fuller's law's constants are
multiplied before the temperature's power, an order of a product. `steps_per_s` stays a parameter (default 480);
`flames: a loop's heating and leaving are the same at 120 steps a second as at 480` still holds the loop's numerics
(its spent time within 5 %), which says the 480 is no finer than the physics needs, not that it is changed.

## 7. Two checks of the stage's own new tests, changed after reading (disclosure)

- The share of the drop in the flame when the loop is spent: first written `> 0.9 * drop` (a guess), changed to `> 0.8`
  after the run read 0.88 (strontium, barium), then to a fade bound; now replaced by the account itself (q1762 (a), q1838's
  round): the drop is what is in the flame, what is on the wire (none) and what the flame's fade took (the load's own rate
  over the frames, trapezoid), within a hundredth, for all seven salts. No share bound is left; this is no limit of the
  seven tests'.
- The emissivity gate's hand value at 1050 C: written 0.1276, a slip of arithmetic; half way from 0.124 to 0.132 is 0.128.

## 8. The review's findings (Fable, on `6ff03465d`), and what was done

- **Blocker, `test_display_paced`'s KNEE.** Now read from the shader's SHOULDER_KNEE line; the user, q1838, 2026-12-27 23:11Z:
  "Recommendation approved" (section 4). The seven salts' share of the drop in the flame is no longer a bound: the test holds the
  account, drop = in the flame + on the wire + what the flame's fade took (the load's own rate, trapezoid over the frames), within
  a hundredth (q1762 (a)).
- **Mended:** the JANAF gate pins each salt's literal log10 p at 1000, 1200, 1400 K (DATA_SOURCES's table); a test holds
  flame.json's film constants to estimators.json's (the lab's flame has no `Estimators` in reach: that object is built
  from the table set; the copy stays, held equal); `to_dip_peak` requires the loop spent; the wire radiates to the room's
  reservoir temperature, not the photometer's; a table with no water or steam dries the drop at once (the loop is spent);
  the words of `flame_loop_wire`, `flame_loop_evaporation`, DATA_SOURCES, the CHANGELOG and this TDD made to agree.
- **`tools/pass_budget.json`**: main's record is kept, none of this stage's source changes a shader (the merged shaders sit about 0.7 % over it, inside the 2 % allowance).
- **Next screen stage, for Screen, together with the three plays (glare, flames, flame_light):** a drawn loop (the loop and its drying shown from the click until the colour comes), and the plays' `green` and lit marks moved to after the loop is spent (about 4.3 s for barium). This stage edits none of them (q1762 (a), q1838); Judge chose B (Torch, 2026-12-28): the notice says it, the picture is Screen's.
- **The dip's notice (Judge chose B):** the first dip says "the loop is dipped in X: its drop dries on the loop first, then the colour of what it holds comes" (no seconds); a dip of a loop still carrying salt says it was dipped again, its temperature the solution's again, with another drop on it (what the game does: the bead's temperature is set, another drop's water and salt added). The notice's point is in its first 31 characters (the top bar's cut in `ui_notebook.cpp`, Screen's file, untouched; the test applies that cut to the notice's text, it does not read the painted bar: left, named for Screen); a no-colour re-dip (nothing shows in the vessel) says the loop keeps what it held. One test reads both on the lab's notices at a person's frames, with the bead's salt after the second dip equal to what it held plus the first drop (its temperature reset is not in the view: left) (`flames: the dip says its drop dries on the loop first ...`), the first colour coming frames after the first notice.
- **Pace margin note:** the qualitative step reads 0.985 of its limit on the gate's one run, a wall-clock measure inside run-to-run noise; a failure of it on a later stage's gate is this stage's loop (the portable `pow`s of the correlations), not that stage's.
- **Test honesty, left:** `first_s > 0` stays as the existence of the first arrival (a bound on when it comes would be a number tried); a with-and-without radiation `loop_after` case is not a one-liner and the radiated term is held by sodium's walk.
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
