# TDD 427: volumes that mix (Stage 427)

The roadmap's T-SEP-5 (`docs/roadmap/SEPARATION.md`; R-SEP-2; T-AP-3's excess volume). The user's decisions
(2026-12-12): volumes that mix is a stage of its own, before the solution's gradient (T-SEP-8), which reads a
species' partial molar volume in its buoyant mass. One general law at every strength. Records that move are re-made
with their evidence and the user's approval.

**Δ, beyond resolution:** a mixture's volume, and every density, reading and digest that follows from it, moves
wherever liquids mix or a salt is strong. The readings that moved, before and after, are in §6 for the user's
approval before `make records APPROVED=1`.

| Phase | What | Status |
|---|---|---|
| 427.1 | The sources read and fitted: Osborne 1913 (ethanol–water), Estrada-Baltazar 2003 (acetone–water), Krumgalz, Pogorelsky and Pitzer 1996 (17 salts' volume terms); `docs/DATA_SOURCES.md` | Done |
| 427.2 | The ions at infinite dilution, conventional (H⁺ nought): 121 rows rebased | Done |
| 427.3 | The core: `volume_of_mixing`, `partial_molar_volume`; every volume sum, `liquid_density`, `potential_over` and the affinity probe read it | Done |
| 427.4 | The lab: a vessel's liquid, "to the mark" and "pour N mL" take the mixing; knob V4 `volume.mixing` | Done |
| 427.5 | The experiment `partial_molar_volume` (ethanol and water in a volumetric flask) | Done; its golden record with the records |
| 427.6 | Records: the readings that moved, for the user's approval; then `make records APPROVED=1`, `make sessions APPROVED=1`; the settlings' corpus harvested again | Done: approved by the user (2026-12-12) |
| 427.7 | The user's test | Signed off (2026-12-12, "Signed off, land it and start T-SEP-6") |

## 1. The law

A mixture's volume is the sum of its species' own (each liquid's molar volume, each solute's at infinite dilution)
and its volume of mixing, the pressure's derivative of its excess Gibbs energy:

    V = Σ n_i v_i° + V_mix,    V_mix = ∂G^E/∂P

Two parts, each from a measured model:

- **Liquids**: Redlich and Kister's excess volume per pair, over the liquids' mole fractions (solutes not counted):
  V^E = n x_a x_b Σ A_k (x_a − x_b)^k. Two pairs are measured: ethanol–water (seven terms) and acetone–water (four).
  A pair without terms mixes ideally.
- **An electrolyte**: Pitzer's volumetric terms, per kilogram of solvent: A_V (I/b) ln(1 + b√I) + RT Σ_c Σ_a m_c m_a
  (2 B^V_ca + Z C^V_ca), B^V = β⁽⁰⁾ⱽ + β⁽¹⁾ⱽ g(α₁√I) + β⁽²⁾ⱽ g(α₂√I). It is the same form as the activities'
  (Stage 321), with A_φ and each parameter replaced by its pressure derivative, so each salt alone is Krumgalz's Eq. 15.
  The mixing terms' own volumes (θ, ψ, Eθ) are none. Above an ionic strength of 30 the terms are held there (the
  soft edge of Stage 341's activities, `VOLUME_MOST_IONIC_STRENGTH`).

**Partial molar volumes** come from the same model, analytically (`chem::partial_molar_volume`). Each liquid's share of
the Redlich–Kister term follows from its derivative. An ion's comes from the Pitzer terms' derivative in its molality.
The solvent's is the rest, by Euler's relation (Σ n_i v̄_i = V). `potential_over` (a species' μ at a cell's pressure)
and the affinity probe's sealed and pressed cells read v̄ = v° + its mixing part. So the volume a cell takes, the
work a reaction does against its pressure, and (T-SEP-8) the buoyant mass in a field all come from one model.

## 2. The ions at infinite dilution

Before this stage an ion's `volume_cm3` was on a "footing" of its own (Stage 63): Stage 63 split sulfuric acid's
apparent volume at 10 % (35.7 cm³/mol, a finite-strength value, low confidence) as H⁺ nought and SO₄²⁻ 35.7. It then
derived Na⁺, OH⁻, Cu²⁺ and Ni²⁺ from salts, and shifted later ions' sourced values by −16.74 z to match. With a
concentration-dependent model the value at infinite dilution has to be the true V°. So every ion is now on the
conventional scale (V°(H⁺) = 0):

- the base ions are Krumgalz's (Cl⁻ 17.824 from HCl; Na⁺, K⁺, NH₄⁺, Mg²⁺, Ca²⁺, Ba²⁺ from their chlorides; NO₃⁻, Ag⁺;
  SO₄²⁻ 14.184 from Na₂SO₄; Cu²⁺ −27.074, Ni²⁺ −29.404 from their sulfates; CO₃²⁻ −4.072);
- the 39 ions that came from OBIGT get OBIGT's own conventional value back (old + 16.74 z);
- complexes are rebuilt by their additive rules on the new values;
- two are kept: OH⁻ at 1.204 (so NaOH stays at 0) and HSO₄⁻ at 35.7.

Every retired formula unit stays its ions' sum exactly (`sources: each ion's data is its formula units' split`). The
largest moves, per formula unit: sodium aluminate and zincate about +67 cm³/mol (their hydroxo complexes had mixed
footings); every sulfate about +12 (Stage 63's sulfate was the acid's value); sulfuric acid −21.5; copper and nickel
sulfates about −16 at infinite dilution. At working strengths, with the Pitzer terms, these last two land near their
old values: CuSO₄ at 10 % is 1.1067 g/mL at 20 °C, against the 1.107 measured.

## 3. Where it is read

- `chem::volumes_of`, `groups_of`, `content_of`, `volume_at`, `enthalpy_over`, `liquid_density`: each adds the cell's
  volume of mixing when it holds two liquids, or a liquid and a solute.
- `ion_terms_of`, `potential_over`, `AffinityProbe`: each species' v̄ with its mixing part.
- `sim.cpp`: a surface's and a drain's runs take the liquids' mixing. `spill_from` rounds by the sign of v̄.
- The lab: a vessel's `liquid_ml` and `condensed_ml`, `made_of`'s runs, "pour N mL".
- "To the mark" fills so that the joined volume stands at the mark. The portion's share is found in up to four
  rounds, with the mixing of what the vessel held, what is poured and the two together.

- `strata.cpp`: what a stirrer's or a stream's work pays to exchange or lift between layers. It was priced as if
  volumes add. Now each layer's change of volume of mixing is priced too: it lifts the layer's own mass by half of it
  and everything above by all of it, at the exchange the work would pay for, once over (`mixing_work`; the stream's
  lift likewise). Before this, Linden's test (a stream on a layered column gains 0.2 of its kinetic energy) gained
  0.93 of what it paid, because diluted copper sulfate shrinks. Now it gains 1.002. Where nothing mixes the correction
  is nought, so those bits stay the same.

### What moved with it

- **Cobalt's tetrachloro complex, calibrated again.** Stage 81 calibrated CoCl₄²⁻ to Bjerrum, Halonin and Skibsted's
  α₄ = 0.496 in 8.23 M HCl, converting molarity to molality through the model's own volume. Hydrochloric acid took
  34.5 cm³/mol there (Stage 63's chloride), so 8.23 M was about 11.5 mol/kg. With Krumgalz's volumes it is 9.93 mol/kg
  (the acid's density, 1.13, gives 9.92), and at the old constant α₄ fell to 0.025. S° moves from −65.082 to
  −34.59 J/K mol, its heat (ThermoChimie's 22.57 kJ) kept: log K −13.256 to −11.663, and α₄ 0.495.
- **The tests' own volume sums** (a column's potential energy, Fick's first step, a split beaker's level) take the
  volume of mixing, as the model's densities do.
- **A cuvette holder's reading** swings some 0.3 K about its mean, with or without V4. Its test now holds the mean of
  four minutes below the set point, not one reading at 240 s.

## 4. The knob

`volume.mixing` (V4) is a model knob, the bench's, and warns. Off, the volumes add: every liquid and every dissolved
species is at its own molar volume at every strength, so 50 mL of ethanol and 50 of water make 100. It is the
catalogue's last (index 39), so no other index moves. The presets "ideal volumes" and "textbook ideal" hold it.
`SpeciesTable::idealised` with `mixing` clears A_V, the volume pairs and the liquid pairs (`IdealParts` bit 64).

## 5. The experiment

`partial_molar_volume`: 25 mL of ethanol is pipetted into a tared 100 mL volumetric flask at 25 °C and weighed, then
water is added to the mark and the flask weighed again.

- **The truth.** The strict play takes 19.593 g of ethanol and 76.959 g of water.
- **The calculation.** Over their own densities the two come to 24.956 + 77.186 = 102.14 mL: 2.14 mL more than the
  flask holds. Ethanol's apparent molar volume, (100 − 77.186) / 0.4253, is 53.6 mL/mol, against 58.68 on its own.
- **Real vapour, kept.** "To the mark" leaves the flask 0.009 mL over its mark one step later: the ethanol vapour
  that filled the empty flask (about 0.011 g) falls back as the water takes its room. The step's check is held to
  ±0.02 mL, a fifth of the flask's class.

## 6. Records: the readings that moved

Every reading is compared with its record (`chem_tool bench --check`, `chem_tool verify --check`); a reading
moves "beyond" when it moves more than its instrument's resolution.

**Sessions.** `pressure` is within resolution (its largest 1.9e-5 of one). `demo` moves beyond only in its
conductivities, per litre of a solution whose volume is now true: the flask 169,260 → 173,193 µS/cm (+2.3 %,
4.5 resolutions), the acid +0.31 % (0.61), the waste −0.24 %; every other reading under 0.26 of a resolution.

**Golden records.** Of 77 experiments, 48 stay within resolution. The 29 that move beyond, each by its worst reading:

| Experiment | Reading (where) | Recorded | Now | Resolutions | Why |
|---|---|---|---|---|---|
| alum | bath water l g (step 26) | 416 | 425.8 | 975.2 | time: crystals ~300 steps later, drying 2,590 longer; the ice bath melts on |
| ammine | bath water l g (step 22) | 120.4 | 122 | 153.0 | time: crystals ~320 steps later; the ice bath melts on |
| ksp | flask_a pH (step 24) | 5.389 | 4.566 | 82.3 | steep: unbuffered, a drop past the end point; the titrant's molarity by its true volume |
| antacid | flask pH (step 14) | 8.991 | 9.349 | 35.8 | steep: at the end point's pink |
| lechatelier | tube_warm uS/cm (step 8) | 3,496,129 | 3,896,208 | 22.9 | per litre: strong HCl's true volume (about half the old); CoCl4 2- recalibrated |
| freezing_point | bath water l g (step 14) | 97.6 | 97.8 | 20.3 | time: the tube read at "Frozen", 30 steps later, still falling |
| solubility | b7 uS/cm (step 12) | 4,433 | 4,881 | 20.2 | level: the probe's depth in strong KNO3 at its true volume |
| copper_cycle | funnel celsius (step 15) | 36.33 | 34.72 | 16.1 | time: the funnel's cooling from a filtrate of another volume |
| carbonate_curve | flask water l g (step 8) | 40.83 | 40.71 | 11.9 | volume: a pour by volume takes its solution's true mass |
| standard | water water l g (step 9) | 276.3 | 276.2 | 10.0 | volume: "to the mark" over copper sulfate |
| separate | flask water l g (step 7) | 40.58 | 40.66 | 7.8 | volume: what drains |
| mixtures | half uS/cm (step 1) | 0.1333 | 0.138 | 7.1 | per litre: 50 % ethanol shrinks 3 % |
| freezing_ideal | bath water l g (step 8) | 58.19 | 58.25 | 6.4 | time: the brine bath |
| qualitative | acid uS/cm (step 5) | 609,136 | 626,308 | 5.6 | per litre: strong HCl's true volume |
| vinegar | flask pH (step 13) | 11.08 | 11.03 | 5.1 | steep: past the end point |
| quota | flask water l g (step 14) | 6.009 | 5.958 | 5.0 | volume: what drains |
| thermometer | cold water l g (step 5) | 160.8 | 160.9 | 5.0 | volume: the cold water poured |
| demo | flask uS/cm (step 29) | 169,511 | 173,444 | 4.6 | per litre: strong copper sulfate and sulfuric acid |
| titration | flask pH (step 10) | 7.196 | 7.153 | 4.3 | steep: at the end point |
| charles | cold water l g (step 6) | 162.3 | 162.3 | 3.9 | volume: the cold water poured |
| hydrogen_volume | flask uS/cm (step 2) | 333,456 | 338,506 | 3.0 | per litre: the acid's true volume |
| prepare | water water l g (step 8) | 350.6 | 350.6 | 3.0 | volume: "to the mark" |
| activity_series | acid uS/cm (step 7) | 322,337 | 327,056 | 2.9 | per litre: the acid's true volume |
| redox_titration | iron water l g (step 5) | 275.4 | 275.5 | 2.4 | volume: a pour by volume |
| yield | flask water l g (step 12) | 70.83 | 70.8 | 2.3 | volume: what drains |
| conductivity | flask water l g (step 4) | 24.87 | 24.89 | 2.1 | volume: a pour by volume |
| sulfate | beaker water l g (step 8) | 46.1 | 46.09 | 1.5 | volume: a pour by volume |
| standardise | flask pH (step 13) | 9.619 | 9.633 | 1.4 | steep: at the end point |

The causes fall into four kinds:

- **Per litre.** A conductivity or a concentration read per litre of a strong solution (HCl, copper sulfate,
  50 % ethanol): the litre is now the solution's true volume.
- **Volume.** Water poured or drawn by volume, or made "to the mark", is now its solution's true mass; a few
  tenths of a gram.
- **Steep.** A pH read past or at an end point, where a drop's volume moves the pH by a whole unit (ksp, unbuffered).
- **Time.** A step reached tens to thousands of steps later or earlier (crystals, drying, freezing, cooling),
  so an ice bath has melted further or a probe reads a falling temperature at another moment. The results are
  the same: alum's crystals and ammine's salt as before.

**The reports' results.** None of the 340 results in the reports moves more than 0.3 of its resolution. The
largest: ammine's salt 1.85699 → 1.85554 g (0.29), conductivity's acid concentration 0.04728 → 0.04764 (0.25),
an end point 11.82 → 11.91 (0.23).

**The settlings' corpus** (`native/tests/data/corpus/settled.jsonl`), harvested again as Stage 387's was
(`tools/corpus.py --to ammine=21`: the 78 plays on the runners, the sessions and the pressed scene here, the sample
selected here): 1,543 lines from 72 experiments, 1,412 open. Under the old corpus, 74 of its cells settled a few
quanta from their lines (bell_jar's sealed jar, galvanic_cell): the volume of mixing moves a sealed cell's gas.
The solver on it is within its floors (`equilibrium.3`): 8 not solved, 917 of the 1,404 solved within 2 quanta
(387's 9 and 918).

**Pace** (`data/pace.json`, found by the train's full gate): mixtures' steps moved, its ethanol and water a
smaller volume as the burner goes off. At 100x's cap 270 steps in all (294 before), the most in one sample 42 at
"The burner off" (30 before, past the 10 % margin); at 10x's 1,122 (1,136), the most 64 (66). Still above 100x
at its worst sample (551 lab s a CPU second). Its row re-recorded from two surveys (`check_pace.py --update`);
every other experiment's steps as they were.

## Tests

- `native/tests/test_volumes_mixing.cpp`:
  - ethanol–water against Osborne at 25 °C (within 1.6e-4 g/mL);
  - 50 + 50 mL → 96.54 mL;
  - acetone–water against Estrada-Baltazar (within 5e-4);
  - NaCl against Pitzer, Peiper and Busey from 0.1 to 6 mol/kg;
  - each salt's Eq. 15;
  - partials equal to finite differences, with Euler's sum;
  - V4 off.
- `native/tests/test_sources.cpp`: CuSO₄ and H₂SO₄ at 10 % against their densities at 20 °C (Stage 23's check, now
  through the model).
- The ion-volume rows of Stages 81, 82, 87 and 91 now read on the conventional scale.
- `native/tests/game/test_volumes_mixing.cpp`:
  - a beaker of 50 + 50 mL reads about 96.5, and 100 with V4 off, unwarned;
  - "to the mark" over ethanol stands at the mark with 2.2 g more water than adding volumes would take.

## Open

- **Sulfuric acid's own volume terms.** No source gives H⁺/HSO₄⁻ or H⁺/SO₄²⁻ volume terms in this form, so sulfuric acid at 1 mol/kg reads about
  30 cm³/mol against about 35 (its density about 0.5 % high). Declared in §20.
- **Other liquid pairs.** Only ethanol–water and acetone–water have measured Redlich–Kister terms; other pairs of the table mix
  ideally.
- **Temperature.** The excess volume's terms are 25 °C's at every temperature.
- **A crossing's parcel in the closure** carries its own rounded amounts' volume of mixing, not its giver's partials'
  share. A tube at rest under a dish whose water holds the dissolved air's trace ions (9e-18 m³ of volume of mixing)
  lets more ghosts by than before: 1.5e-6 of its water over 300 steps. Stage 132's bound is now 2e-6
  (`capillary: a tube of air lying under water`); with V4 off there are none.
- **A cylinder's marks** read `liquid_ml`, the liquids' volume without what is dissolved in them (since before this stage).
