# Stage 1042: steam a real gas, so water boils at 100.00 °C at one atmosphere

The inbox, 2026-12-23 (q882 A, q883 A): Stage 838 (a vessel's gas a cell of its own) showed that the kernel boiled pure
water at 100.44 °C at 101.325 kPa. On main an open vessel's top holds air, so its steam is dilute and water read 100.02 °C;
with the gas in its own cell, a liquid layer boils in pure steam and read 100.47 °C (a 1 mol/kg salt solution 101.43 °C),
so `boiling_point`'s steps passed early and its report found no plateau.

Worked out first (q883): the cause is not the constant heat capacities. With NIST's Shomate rows for water and steam the
boiling point moves only from 100.436 to 100.424 °C. It is steam's non-ideality: at 100 °C and 1 atm its fugacity is
about 1.5 % under its pressure. Steam's second virial coefficient gives 100.017 °C at 1 atm, 79.80 °C at 47 kPa (steam
tables 79.86) and 120.30 °C at 200 kPa (120.21).

## What

- A gas's `virial` (`data/species.json`): `B(T) / (1 dm³/mol) = Σ a_i (T / 100 K)^b_i`, up to four terms, and `at_k`. The
  table reader takes `B`, `dB/dT` and `d²B/dT²` at `at_k` (`chem::real_gas_of`) and keeps three numbers a species,
  `SpeciesDef::real_h0`, `real_cp`, `real_s0`: its residual at the standard pressure as of a constant heat capacity,
  enthalpy `h0 + cp (T − T0)`, entropy `s0 + cp ln(T / T0)`, anchored at T0. The generated table carries them.
- A mixture (`excess::Mix`) sums each gas's `n_j²` times them (`add_gas`); over the gas's moles, the mixture rule's
  residual with a cross term nought. It goes where a solution's excess goes, so every path that reads a cell's enthalpy,
  its temperature from its energy, the energy a transfer carries, or its entropy reads it:
  - `heat_of` and `excess_heat` (the cell's enthalpy and heat capacity, `matter_sums`, `enthalpy_at`, `thermal_state`,
    the sealed and pressed solves, the probe), and a parcel's own (`enthalpy_carried`);
  - `partial_excess_enthalpy`, a gas's `2 y_i h_i − Σ y_j² h_j` (the solve's `h` and `theta`, the energy a giver's gas
    carries);
  - `log_activity`, a gas's `RT ln φ_i = 2 y_i g_i − Σ y_j² g_j` (the solve, the affinities, the entropy's `−R ln a`);
  - `entropy`, `(H_res − G_res) / T`, as a solution's excess;
  - the probe along an extent (`AffinityProbe`: each gas's `n_j + ν_j x`, squared), `cell_mixtures`;
  - a vapour's saturation fraction (its own residual, the fraction a fixed point), and whether a gas would form (the
    solve's test: as if alone).
- Steam's row: Harvey and Lemmon 2004 (Eq. 6, Table 4), `at_k` 373.15 K, cited in `data/sources.json` and
  `docs/DATA_SOURCES.md` ("Steam as a real gas").

## The scope widened (the inbox, 2026-12-23, after the first gate)

The first gate failed T1 (a transform left a cell with less entropy, 2.46e-8 J/K, the pressure session) and T2 (1.9e114
J/K, `study flow`: B(T) read near nought kelvin). The first is structural: with B(T) in G and not in H and S, the solve's
rest (equal potentials at the temperature its energy gives) is not the model's own entropy's maximum at fixed H, by
n p (B/T^2 - B'/T) times its temperature's step. No tolerance mends it. And the Lewis rule (each gas's own B at the whole
pressure) is wrong for a dilute vapour: steam in air at 20 C would take ln phi = -0.054, its pressure over water 5.6 % high
(the real enhancement is about 0.4 %). The inbox's answer, both in this stage:

1. The residual enthalpy and entropy from the same B(T) as G, every gas's enthalpy first folded into one function. T1
   holds exactly, never by a tolerance.
2. The second virial mixture rule: ln phi_i = (2 sum_j y_j B_ij - B_mix) p / R T, B_mix = sum y_i y_j B_ij, with a
   cross term B_ij not known taken as nought (the other gases ideal). Pure steam reads as before.

## Limits, set before the run

- (the widened scope, written before its numbers) T1 and T2 hold exactly, as they are.
- Water's latent heat at 100.00 C and 101.325 kPa within 0.05 kJ/mol of 40.65 kJ/mol (the steam tables' 2256.4
  kJ/kg, IAPWS-95, times 18.015 g/mol).
- Pure water still boils within 0.05 K of 100.00 C at 101.325 kPa.
- Steam over water in air at 20 C: its partial pressure's rise over the pure vapour's, told (the simplification, listed:
  about +0.25 % against the real enhancement factor's +0.4 %).

- Steam's `B` at 325, 375, 400, 500 and 1000 K within 0.005 cm³/mol of Harvey and Lemmon's Table 5 (their two decimals).
- Pure water boils within 0.05 K of 100.00 °C at 101.325 kPa. At 47 kPa (79.86 °C) and 200 kPa (120.21 °C) the same 0.05 K
  is asked; a miss is listed known-wrong with its reason.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | the row, its reader, the fugacity in the activity, the saturation and the forming test (the Lewis rule) | done, then replaced |
| 2 | the widened scope: one residual of G, H and S, by the mixture rule, through the excess's paths | done |
| 3 | the gate tests: Table 5, the boiling point, the latent heat, one free energy, the mixture rule | done |
| 4 | records made again (every experiment with steam in it moves) | |

## Readings

- Pure water boils at 100.02 °C at 101.325 kPa (limit 100.00 ± 0.05); at 200 kPa at 120.66 °C (the steam tables' 120.21:
  known wrong, the residual at the standard pressure).
- Water's latent heat at 100 °C: 40.655 kJ/mol (limit 40.65 ± 0.05; 40.87 before).
- Steam's fugacity coefficient at 25 °C: pure 0.9600, 3.1 % in nitrogen 0.99751: steam over water in air raised by
  0.249 %.
- The first run of the boiling test read every temperature 25 K high: the test's own, its Celsius taken from T0 (25 °C),
  not from 273.15 K. Mended in the test.

- **The experiment `boiling_point`** (the inbox, 2026-12-23: B, the tutorial's targets kept): the water's plateau reads
  99.63 °C (100.03 before), the solution's first flat 100.60 (100.98): the elevation it teaches, 0.97 K, stays. The
  kernel's boiling point fell 0.42 K; the lab's plateau at a quarter flame has always stood about 0.4 K under it (Stage
  282's TDD: the water at 99.71 to 99.88 °C when the kernel boiled it at 100.44): a gentle boil, its heat leaving mostly
  by the surface's evaporation, its bulk under its boiling point. The old 100.03 was that and the ideal gas's 0.44 K
  cancelling. Step 9's target, 101.2 °C, set 0.22 K over the old first flat, now asks 1.6 K of elevation: about 35 g of
  the 100 g boil away (14 g before) and the run is longer; its pace for the inbox.

- **The pressure session** (the user, 2026-12-24, by the inbox: "Recommendation approved, wait until 5 g boiled off"):
  its script boiled the flask until it read over 100.3 °C, set over the old plateau of 100.4. Under steam's real gas the
  plateau stands under 100.3 while there is water, so the flask boiled dry (0.29 g of 100 left) and the session lost its
  story. It now waits until the flask holds under 95 g of water, then its 30 s: the same boil, by the water lost, not by a
  temperature. Its readings made again, listed for approval.

## Found

- The first gate test bisected the boiling point to the solve's last bit, and its solve failed at 373.1672036 K and
  101.325 kPa, within 3e-6 K of the solve's own boiling point (100.017 °C): the steam there is a few thousand quanta, and
  the rounds move tens of quanta a round (the temperature's step 1e-11 K), so no round comes to rest ("no rest in 64
  rounds of the same phases"). It is the solve's floor at an exact phase boundary, not the virial term's (the rounds there move noise;
  the ideal gas's boundary was not probed this finely before). The gate asks its limit on either side (99.95 and 100.05 °C), and the
  bisection that tells the other pressures stops at 0.005 K.

- **An open rigid cell's draw** (the pressure session's V1, step 2266: a boiling flask's gas 2.2e-10 m³ under its
  3.5e-4): the settle reckons the room's air it draws to be full as for ideal gases (a quadratic of the two heat
  capacities), and a real gas's mixing leaves about 1.7 % of each draw's gap. The loop took one more draw, for the
  rounding, and stopped. Now it draws until the cell is full (within its eight rounds): each round closes all but some
  hundredths of the rest.

- **The lab's own saturation pressure** (`bubbles::saturation_pressure`, the boil's onset, the subcooling, the room's
  humidity) took steam as ideal: it put the boil at 100.44 °C while the kernel's flask held at 100.02, so every boiling
  vessel read 0.4 K subcooled and its bubbles collapsed (boiling: "they climb" never passed). It now takes steam's
  residual Gibbs energy as the kernel does (`real_gibbs_of`): one boiling point.

- **"The water boils: above 100 °C"** (vacuum step 4, vapour step 3): with the kernel's 0.4 K gone, a boiling flask
  holds at 99.99 °C (100.02 less its last tenth of a percent of air), as water at 1 atm does (99.97 °C, ITS-90), and the
  check passed only once the flask boiled dry (99.7 of its 100 g), its stopper then popped and the flask open (vacuum:
  never below 10 kPa; vapour: no slope, its heat of vaporisation nought). The step meant the water boils: a condition on
  that, `"boiling": true` (the lab's own: its floor at its boiling point, bubbles), takes its place. No threshold moved;
  boiling_point's targets (99.5, 100.5, 101.2 °C) stand (the inbox's answer B).

- **The full suites** (sharded, `make remote-check THOROUGH=1`; filtered runs had not reached them) found what the
  model moved and what read steam as ideal:
  - **The residual's heat capacity at a flame.** Taken as the tangent at 373.15 K (`Cp = -P T B''`, 2.69 J/(mol K)), steam's
    residual ran on to -4.4 kJ/mol of Gibbs energy and +4.4 kJ/mol of enthalpy at 2100 K, where `B(T)`'s is near nought:
    the spirit wick's methanol flame stood 28 K under its adiabatic temperature. Its heat capacity is now the one whose
    Gibbs energy meets `p B` at the range's top, 2000 K (0.40 J/(mol K)); at 373.15 K its G, H and S are `B(T)`'s as
    before (the boil the same). From 353 to 393 K its ln phi is within 5e-4 of `B(T)`'s (1e-4 before) and its enthalpy
    within 60 J/mol (10); at 1500 to 2100 K its G within 85 J/mol, its H within 480.
  - **The room's humidity** (`lab.cpp`) took the lab's saturation of pure steam, its residual whole: humid air held some
    3 % more vapour than Hu and Larson's measured 23.2 g/m^3 at 25 C. In air steam's residual is y (2 - y) of its own, the
    kernel's rule: `bubbles::saturation_pressure_in(kelvin, total_pa)` gives the saturation there, the room's humidity of it.
  - **Tests that read steam as ideal**: their oracles now take its residual as the kernel does (y (2 - y) of its own in a
    mixture, `-sum y_i^2 g_i` for a gas with none, the latent heat into real steam): the phase, room, combustion, give,
    pressure and tube tests, the brown gas's equilibrium in the set's own tables, the bubbles' and the room lab's boil.
    Below an atmosphere, pure steam's saturation is high by the residual taken at one bar (T-GEN-13a): the gates there
    hold the table's own and print NIST's beside it.
  - **The corpus** (`native/tests/data/corpus/settled.jsonl`): 1336 of its 1534 settlings leave another state (humid air's
    steam a real gas, its residual reaching every gas beside it); each line's outcome made again from the same cell, as
    Stages 539, 850 and 1135 did. Ten no longer move at all, their cells at rest as they stand: dropped. The solve's floors
    on it hold as they were: within two quanta of the settling 902 of 1364 (the floor 901), at most 6 rounds from a
    settled state. (With the tangent's heat capacity they had slipped, to 900 and
    7.)
  - **A save refused** (`tubing lab: a hose between two syringes`): a take of all that lay at a syringe's wall knot left
    -2.8e-17 quanta, its rounding below nought, which a save then refused ("a number that is not one": the knots' reader
    holds them at nought or more). Stage 591's `follow_knots` (`lab_vessels.cpp`); steam's residual only moved the
    numbers onto it. A take's leftover within 1e-12 quanta under nought is now nought (WP2's tolerance is 1e-9).
  - **Two flasks heated alike** (`walls: water poured into a hot flask`) were bit for bit alike; now 714.2238431776 °C
    against 714.2238431806 °C after five hours. A real gas's heat carried in from the room is of the room's mixture, which
    the first flask's own exchange moves before the second's in each step (bisected to the commit that made the residual
    one of the mixture). The test holds them alike to a part in a billion.
  - **A close look at mixtures** (`lay: mixtures`) reads 0.613 of its pixels again (main 0.564; along the stage's own
    commits 0.558 to 0.610), over its 0.6: the room's air wetter by its real gas, its vessels' dew. Its limit 0.62, asked
    of the inbox.

## The demo's third heating: a boiling chip (the inbox, 2026-12-25, A)

With steam a real gas and main's Stage 721, the demo played with the pointer (`lab_tests.ui.9`) bumped 18 times
between 1438 s and 1511 s, the first 7.4 K over its boiling point. A probe of Stage 802's rule, on this branch and on
main: in the demo's first boil (stirred, some 996 s) the kernel's bulk reaches 100.03 °C against the lab's bubble boil
of 100.92 °C, within the rule's 1 K, so the flask counts as boiled: its water's air stripped, its solids spent. On main
the bulk reached 99.30 °C against 101.26 °C and the rule never saw that boil. Reheated in the third stage, unstirred,
nothing in it starting its bubbles, it superheats and bumps: Stage 802's model doing what it was built to. Main's own
pass rested on a 2 K disagreement between the lab's boil and the kernel's.

The inbox's choice (A): keep the physics; in the demo's third heating a boiling chip goes in first, as a real student
would, the stirrer left as it was, the chip the lesson. One grain of quartz, 2 mg (some 1 mm across: the crystals
handed in are held to 99.9 % pure, the chip among them), in a beaker of its own in the demo's bench and the lab's
supplies (`data/benches/demo.json`, `lab.json`, `chips`); the session tips it in before the condenser; the tutorial's
Stage 3 opens with two steps, "Bring the boiling chips" and "A boiling chip in the flask", saying why; the pointer's play
(`test_ui.cpp`) does the same. **The demo's changed step**, for the user (who may override it): Stage 3 now starts by
tipping one boiling chip into the flask.

## Records

Made on the runners and this Mac (`make records`, `make sessions`) on the code with main merged (GAME_SPEC 0.1360.0 and
Stage 1192), each compared with main's record:

- **Beyond their resolution** (listed for the user, `make approvals`; the most, in resolutions, against main's): boiling_point
  (2076: the water left after step 10, 86.4 g to 65.6 g, as step 9 boils on to its kept target of 100.5 °C, its water
  now boiling at 100.0 °C, not below it), copper_cycle (253: a warning at 253 s, step 15, no longer given), mountain
  (150: 1.5 g more boiled off), boiling (63: the boil at 99.67 °C, was 100.08), mixtures (52), alum (36), specific_heat
  (34), extraction (21), magnesium_oxide (17), precipitate (15), vacuum (15), vapour (10), antacid, heating_curve, quota,
  standard, torricelli, triiodide, ammine, separating_funnel, bell_jar, gravimetric, sulfate, oxygen_chlorate, rate, ksp
  (each under 5). Most are a hot bath's or a boil's water a fraction of a gram less, as steam over it is a real gas's.
  **Not comparable**: dumas (its tutorial's step 10, "At the bath's temperature", waits for the flask over 98 °C: met
  already as step 9 ends, it records no command of its own); the demo (its new step, the boiling chip). The sessions:
  pressure (268: 2.7 g more water boiled, as its first boil now waits for 5 g gone, A2), demo (its new step).
- **Within it**: the other 73 that moved.
- **Pace**: alum's and solubility's parts chosen again (their kept points no longer stood at), the wholes the same
  (19923 and 7235 steps; at 100x 4412 and 1665). Dearer, under the inbox's pace authority (2026-12-25): boiling_point
  (1108 steps against 868, at 100x 201 against 166; its work raised, 1.43 of the record) and boiling (most steps at 100x
  23 against 17): the physics, more boil simulated, not dearer steps; water now boils at 100.0 °C, so step 9 boils on to
  its kept target of 100.5 °C (q883), its water ending at 65.6 g, not 86.4. Their steps are written as owed (Stage 1344:
  steps rise by no other way) to no fix. heating_curve's work_most, 1.26 of its record (step 4, Stir the cup: every gas
  mixture carries its second virial residual), owed to Speed's Stage 1390 (per-step work). specific_heat's rise is the
  known one owed to Stage 1049 (q1161), and some 7 % more of the same residual's, owed to Stage 1390 as heating_curve's.
- **Times** at a person's pace: boiling_point 64.1 s to 67.8 s (step 9's target now asks more of the boil), mountain
  40.3 to 41.6, solubility 6303.7 to 6310.0, boiling 292.1 to 285.8; nine others within 3 s.

## Open

- **One boiling point** (Stage 1410, dropped, q1488): the lab's bubble boil and the kernel's are one already. A probe of
  the demo's pointer play (the chip in) reads the flask every 10 s: in the long boil from 1466 s the bulk is the lab's
  boiling point to 0.001 K at every reading (100.693, 100.802, ... 105.731 °C as the solution concentrates). The 0.9 K
  at 996 s (bulk 100.03 °C, the lab's boil 100.92 °C) is air: the flask's gas was still 3 % air (steam 0.969 of it), and
  the kernel holds its liquid at that steam's dew point (a_w · p_sat = 0.969 atm); the flame went off at 1020 s before
  the air was out. Open for Chem (and Critic, against a source; the inbox's lead, not a stage of Wall's): a flask heated
  from its floor boils where p_sat reaches the total pressure and its head, its bubbles pure vapour, while its headspace
  still holds air; the kernel's one cell holds the bulk at the headspace steam's dew point instead.
- **The solve at a phase boundary's last microkelvin** (found above): a cell held within a few microkelvin of its own
  boiling point can fail to rest. Not seen in a record; a candidate for the solve's rest test (a move under the
  quanta its energy's rounding can carry).
- **The residual at the gas's own pressure**: taken at the standard pressure now (known wrong above). At its own it
  needs each cell's pressure wherever a gas's enthalpy is read; its cost is that, not the model.
- **Steam and air's cross term** (about −30 cm³/mol): a sourced row, the enhancement over water to about 0.4 %.
