# The validation set, scored (Stage 707)

The engine evaluation's step 3 (`docs/EVALUATION.md` §8): the 24 validation cases of `docs/evaluation/cases.json`, run as
written in `docs/evaluation/runs/`, frozen before their first run (`frozen.json`), scored by `tools/evaluate.py score --set
validation`. Reported in full to the sessions that mend the engine; the inbox sends each finding to its owner (request
192). Year1 fixes nothing in the engine. How the cases were written and what was found of the method:
`docs/TDD_707_VALIDATION_CASES.md`.

**1 of 22 reproduced, 5 %** (2026-12-24, Stages 1112 and 1134; the inbox, request 1017: the two cases the game's data already holds, below, are shown apart, not counted; with them, as the set was split, 3 of 24). Not covered by the 60: optical rotation, refraction, surface tension,
density, radioactivity, and nearly all adsorption. Leaving them out flatters the engine.

## Run, and not reproduced

| Case | Area | E | Engine against measured | Owner |
|---|---|---|---|---|
| potassium-chloride-freezing-point | transport | -0.65, reproduced | 0.3974 against 0.4014 C at 0.11679 mol/kg; 0.2020 against 0.2031 at 0.05818 | |
| magnesium-cylinder-in-tenth-molar-acetic-acid | surface | -7.13 | 5.30 against 62.3 mL of moist hydrogen in 10 min (U95 8): 12 times slow; the case's cylinder is one round grain, "stirred" stands for 300 r.p.m. | Pack |
| iodine-water-absorbance-466nm | colour | -1.40 | 705 against 740 L/mol/cm (U95 23): 5 % low | Pack (spectra) |
| silver-chloride-in-ammonia-25c | colour | -1.05 (Stage 858; -1.10 before its setup was mended, -11.59 before its harness was) | 0.1333 against 0.147 mol/L of silver dissolved in 1.991 mol/L ammonia (U95 0.013): just outside, in a stoppered flask as the paper's, so not the ammonia leaving. Its harness mended in Stage 831 (Chem's finding), its setup in Stage 858 (below); every working and score in `frozen.json` | Pack (near the line) |
| lead-chloride-solubility-25c | solubility | +0.85, reproduced (2026-12-24, Stage 1112) | 0.03950 against 0.03899 mol/kg (U95 0.0006): 1.3 % high. Held by a test already (§3, below) | |
| silver-iodate-both-sides-25c | solubility | +0.42, reproduced (2026-12-24, Stage 1112) | in water 0.1797 and 0.1798 against 0.1768 and 0.1789 mmol/L (U95 0.005). Its nitric acid solubilities, not scored, are 18 to 48 % low (below). Held by its data already (§3, below) | Chem (the acid) |
| saturated-hydrogen-tartrate-ph-25c | acids | -1.34 (2026-12-24, Stage 1112) | pH 3.528 against 3.555 (U95 0.02) | Chem |

## Gaps: what the engine lacks to run them

| Case | Area | Kind | What is missing |
|---|---|---|---|
| acetic-acid-benzene-water-25c | extraction | species | benzene, the second solvent: not in data/species.json (acetic acid and water are there) |
| benzene-vapour-displaced-air | gases | species | benzene, C6H6, the substance whose vapour is weighed: not in data/species.json (nor a Victor Meyer vaporizing vessel with its water-jacketed gas burette over water) |
| benzoic-acid-bomb-calorimeter | burning | species | benzoic acid, the standard sample, is not in data/species.json; nor is a bomb calorimeter (roadmap T-AP-5: the pressure vessel, open) with oxygen at 31 atm |
| cane-sugar-osmotic-pressure-0c | transport | instrument | an osmometer: a semipermeable membrane (copper ferrocyanide in a porous cell) joined to a closed manometer; the lab has no semipermeable wall, and no osmotic pressure across a wall (data/glassware.json, data/instruments.json, native lab hold none) |
| cane-sugar-vapour-pressure-air-stream-30C | phase | process | the measurement is the water a stream of dry air carries off in turn from weighed vessels of the sugar solution, of pure water and of sulphuric acid; the lab has no carrier-gas stream through vessels in series that saturates and is weighed (only closed headspaces), and sucrose_aq has no activity data (its enthalpy, entropy and heat capacity are nought: data/species.json), so the solution's vapour-pressure lowering at 3.27 mol/kg would not be its own |
| ethane-ethene-in-water | gases | species | ethane and ethene, the two gases: neither is in data/species.json (methane is the only hydrocarbon gas); nor is a degassed-water absorption spiral |
| ferrocyanide-ferricyanide-platinum-half-cell | cells | species | hexacyanoferrate(II) and (III) ions and their potassium salts (none in data/species.json), also the saturated calomel electrode (an instrument: data/electrodes.json has zinc, copper, graphite, hydrogen, oxygen and iodine couples only, no reference electrode) |
| hydrogen-calomel-cell-0.1n-acid-and-pressure | cells | instrument | a calomel electrode (Hg2Cl2, Hg), also calomel itself as a species, and a steel bomb to raise the hydrogen to 400 atm (a vessel bursts at 200 kPa by data/glassware.json; the room holds a gas to about 1 atm): data/electrodes.json has a hydrogen electrode but no calomel or mercury one |
| hydrogen-over-copper-oxide-water-weighed | burning | reaction | the reduction of copper oxide by hydrogen, CuO + H2 -> Cu + H2O: data/reactions.json holds copper oxide's dissolution in acid and its formation, not its reduction by a gas |
| methyl-acetate-naoh-walker | rates | species | methyl acetate (CH3COOCH3) is not in data/species.json, and the saponification CH3COOCH3 + OH- -> CH3COO- + CH3OH is not in data/reactions.json (nor is methanol in solution: only methanol and its vapour as liquid and gas); acetate_ion, hydroxide_ion and sodium_acetate_aq are there |
| naphthalene-in-benzene-freezing-lowering-beckmann | phase | species | benzene and naphthalene (and the freezing of benzene, 5.5 C) are not in data/species.json or data/reactions.json; only water_freezing is there |
| nitric-oxide-through-tenth-normal-nitric-acid | surface | species | nitric oxide (NO) and nitrous acid (HNO2) are not in data/species.json (nitric_acid_aq and nitrate_ion are); the reaction HNO3 + 2 NO + H2O = 3 HNO2 and its equilibrium are not in data/reactions.json |
| o-methylbenzenediazonium-water-25c | rates | species | o-methylbenzenediazonium ion and its tetrafluoroborate, and o-cresol, are not in data/species.json; the dediazoniation (ArN2+ + H2O -> ArOH + N2 + H+) is not in data/reactions.json; nitrogen and water are there |
| potassium-chloride-into-water-0.111-molal | heats | instrument | an electrically calibrated, closed, insulated calorimeter of some 300 mL: no heater in the lab heats a liquid (a resistor's heat goes to the room; GAME_SPEC §12's resistive element cell is not built), no lidded insulated vessel of that size (the foam cup holds 237 mL). Run before as a stand-in, E +5.31 (Stage 844, below); asked of Pack |
| tris-in-sodium-hydroxide-heat | heats | species | tris(hydroxymethyl)aminomethane (TRIS, SRM 724a) and its protonated cation are not in data/species.json, nor its protonation (the neutralisation by NaOH, TRISH+ + OH- -> TRIS + H2O) in data/reactions.json; sodium_hydroxide_aq is there |
| urea-hydrochloride-methyl-acetate-rate-25c | acids | species | urea, urea hydrochloride and methyl acetate (and its acid-catalysed hydrolysis, a reaction; baryta for the titration): none is in data/species.json or data/reactions.json |
| wine-beverage-200ml-to-100ml-distillate | extraction | instrument | a 1 L round-bottomed flask and a rectifying column: data/glassware.json holds the round flask at 250 mL alone, and no column; the 200 mL of beverage with its rinsings and 10 mL of suspension do not fit a 250 mL flask |

With step 2's three not reproduced (`docs/TDD_690_EVALUATION_SCORER.md`): NH4Cl's solubility (E +10.0), the copper
ammine's absorbance (E -2.89), the peroxide-iodide rate (E +1.35): Pack's too.

**Mended after a reading** (EVALUATION.md §4, Stage 831): silver-chloride-in-ammonia-25c, its harness alone (before: the
flask's first reading, after the dissolving; now: the 8.6 g weighed in), E −11.59 → −1.10. The headline is unchanged (1
of 24); the median |E| of the five run falls from 5.31 to 1.40. For cases still to be written: an amount weighed in is
taken from the bench, never from a first reading.

**A stand-in made a gap** (Stage 844; Pack's trace; the user's rule, EVALUATION.md §4; inbox q454 A):
potassium-chloride-into-water-0.111-molal. Its run was an open 1000 mL beaker, its glass (583 g) chosen to give the
paper's own energy equivalent, 1732 J/K, and its formula multiplied by 1732.24: the setting the user rules out. Pack found
the engine's heat of dissolving right (17.48 kJ/mol in the water alone, E about −0.2) and the stand-in wrong: 64 % of its
glass dry and tied to the room, so about 1490 J/K takes part (+2.2 kJ/mol), and its evaporation not drift-corrected (+0.6);
E +5.31. Mended to the paper's apparatus, the run would measure its own energy equivalent electrically in a closed,
insulated, stirred vessel; the lab has neither the heater nor the vessel, so the case is an instrument gap
(`evaluate.py freeze --setup`, the stand-in's hash and E in `frozen.json`; its bench and session in git before Stage 844).
Counted not reproduced, as before: the headline is unchanged (1 of 24); the four now run have a median |E| of 1.25 (1.23 after Stage 858). Pack is asked for the apparatus; when it lands the case is
mended to the paper's and scored once. (Stage 829's link of it to T-CORE-16, Stage 673's KNO3, is dropped.) For cases still
to be written: a calorimeter calibrates its own energy equivalent in the bench and corrects its drift, as the papers did
(EVALUATION.md §1).

**Its setup mended** (Stage 858; EVALUATION.md §4, the user's rule; inbox request 456): silver-chloride-in-ammonia-25c.
Stage 844's audit found its ammonia's volume reckoned with the measured solubility (the 0.0147 mol of AgCl that dissolves)
and its 8.6 g excess sized as four times that, and its flask open where the paper's vessel was closed: values set from the
experiment's own number, however little they moved it (about 2 %). Now the paper's procedure alone: the ammonia made up to
1.991 mol/L first (0.1991 mol of NH3 in 100.000 g of liquid at 1.00 g/mL), a round 10.0 g excess, the flask stoppered.
E −1.10 → −1.05 (engine 0.1333 against 0.147): not reproduced, as before; the headline is unchanged. The ammonia's leaving
was not the cause of the shortfall.

**Three gaps closed by Stage 827, run once** (2026-12-24, Stage 1112; inbox question 985). Lead chloride, silver iodate
and cream of tartar, their setups written from the papers' procedures (`docs/TDD_1112_VALIDATION_827_CASES.md`) and frozen
before the run (`evaluate.py freeze --setup`; a closed gap has no score before it). E: +0.85, +0.42, -1.34. Seven cases
now run and 17 are gaps; the median |E| of those run is 1.05.

- **Two are not independent of the engine's data** (§3): `test_salts_on_demand` (Stage 827) already holds PbCl2 in water
  at 25 C to Lichty, the case's own paper, and silver iodate to the IUPAC series whose recommended Ksp is the game's
  constant. §3 would leave both out of the validation set. They are not counted in the headline (the inbox, request 1017: 1 of 22 the honest
  headline, the two shown apart). **Without them: 1 of 22, 5 %** (tartrate, the third, is not held: its constant was set
  on a solubility, no pH).
- **Silver iodate in nitric acid is wrong**: 0.0702, 0.0784, 0.0898 and 0.107 g/L at 0.125, 0.25, 0.5 and 1.00 mol/L
  against about 0.086, 0.108, 0.141 and 0.207 (the same from both sides). cases.json states a U95 for the water value
  alone, so these were in the bench and not scored. Stage 827 leaves out iodic acid's undissociated form
  (`lead_and_tartrate_species`); that it is the cause is not shown.
