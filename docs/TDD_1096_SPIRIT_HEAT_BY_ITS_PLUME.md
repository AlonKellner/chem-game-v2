# TDD 1096: A spirit lamp's heating, measured and the lab's (Stage 1096, first phase)

## The request

The inbox's question 109, answered A: "a lab stage: the spirit burner's heat by its plume at the bench gap". The user's
rule: underheating is reported before anything is changed. This phase compares; no data and no lab code is changed.

## Measured

No peer-reviewed measurement of a lamp's burning rate or of its flux onto a flask was found. The sources are teaching
ones and one forum's. Read 2026-12-24.

| | Source | Read | What it gives |
|---|---|---|---|
| M1 | The Open University, OpenSTEM Africa, *Calorimetry: combustion of alcohols*, exemplar lesson, 2019 (CC BY-SA 4.0), Appendix 2: https://www.open.edu/openlearncreate/pluginfile.php/678169/mod_resource/content/1/OSA_EL_Combustion_of_alcohols.pdf | full text | A spirit burner under a clamped conical flask of 100 mL of water, no gauze: ethanol burnt, means of five trials, 0.56 g for +20 K, 1.12 g for +40 K, 1.59 g for +60 K. No time, no gap (its photo: the flame at the glass). |
| M2 | Toyama's science teaching centre, 水を加熱したときの温度の測定 (heating water, its temperature): https://www.digirika.tym.ed.jp/wp-content/uploads/2014/01/mizuokanetuondo.pdf | full text | An alcohol lamp under a beaker on a gauze on a tripod: 53 °C at 4 min, 65, 73, 82, 90 °C at 8 min (read off its graph), so 9.25 K/min; it levels at 95-96 °C. The water's amount and the fuel are not given (100 g is assumed below). |
| M3 | A forum answer: https://www.zhihu.com/question/46358030 | a search excerpt only (the page refused) | A small 150 mL alcohol lamp burnt 16.1 g in an hour (0.27 g/min), about 43 % of its heat into the water. Weak. |
| M4 | https://en.wikipedia.org/wiki/Alcohol_burner ; a school lamp's listing (3/16 in wick), https://www.flinnsci.com/catalogs/Flinn_US_2022pdf/page_122.html | page; search excerpt | A flame up to about 5 cm; a wick 4.8 mm across. |

Worked from them (ethanol's lower heat, 26.8 kJ/g, the table's):

- M1's share into the water: 56 % (+20 K), 56 % (+40 K), 59 % (+60 K); 50-53 % of the higher heat.
- M3's heat release: 120 W.
- M2, if 100 g: 64 W into the water (129 W if 200 g); +20 K in about 2.2 min.
- M1 with M2 (two experiments, two vessels, so only a cross-check): 0.56 g in 2.2 min is 0.26 g/min, 116 W.

## The lab's

`native/tests/game/test_spirit_heat.cpp`: 100 g of water at 20 °C in a 250 mL conical flask (110 g of glass) over a lit
spirit burner (`heat`, `light`), the wick as made (4.5 mm) and fully up (9 mm), eight minutes. Run on GitHub's runners,
Linux: https://github.com/AlonKellner/chem-game-v2/actions/runs/51484421305

| | wick as made | wick up |
|---|---|---|
| Fuel burnt | 0.181 g/min | 0.239 g/min |
| Heat released (mean) | 84 W | 111 W |
| To the vessel (mean) | 19.6 W | 24.7 W (22 % of the release) |
| To the plume | 27.4 W | 33.2 W |
| Into the water | 14.8 W | 18.6 W |
| +20 K | not in 8 min (+17.0 K then) | 449 s (7.5 min), 1.79 g |
| Water's share of the heat burnt | 18 % | 17 % |

A 250 mL beaker (100 g of glass), wick up, is the same to 2 s: only the floor under the flame is heated. TDD 124's own
experiment read 17.5 % and said so under Open.

## Lab over measured

The wick up, the lab's best case (as made in brackets).

| | Lab | Measured | Ratio |
|---|---|---|---|
| Burning rate | 0.239 (0.181) g/min | 0.27 (M3); 0.26 (M1 with M2) | 0.9 (0.7) |
| Heat release | 111 (84) W | 116-120 W | 0.9 (0.7) |
| Heat into the water | 18.6 (14.8) W | 64 W (M2, if 100 g) | 0.29 (0.23) |
| Efficiency | 17 (18) % | 56 % (M1); 43 % (M3) | 0.31-0.40 |
| Fuel for +20 K, 100 g | 1.79 g | 0.56 g (M1) | 3.2 times |
| Minutes for +20 K | 7.5 (more than 8) | 2.2 (M2) | 3.4 times as long |

**The lab underheats about threefold.** The flame burns about as much as a real one (a little less at the wick as made).
The shortfall is in what reaches the vessel. M1 is the firmest: the same vessel, water and fuel, weighed.

## Where the lab's flux comes from

- `native/game/src/lab_spirit.cpp`, `set_spirits`: the conductance of the edge `heats` (the flame's zone to the vessel's
  floor ring) is `flame::to_floor_w_k(s, zone, floor)` each step.
- `native/game/src/flame.cpp`, `to_floor_w_k`: Sibulkin's laminar h = 0.763 (beta rho mu)^0.5 Pr^-0.6 cp, with
  beta = U / `flame_diameter_mm` (12) and U the buoyant speed over `gap_mm` (25), **times a disc of radius 12 mm**
  (4.5 cm²). Nothing of the floor past that disc, or of the walls, takes heat from the flame's gases.
- `data/flame.json`, `spirit`: `gap_mm` 25, `flame_diameter_mm` 12, `sibulkin` 0.763, `wick_mm` 4.5, `wick_radius_mm` 3.
- The bench draws the vessel 51.05 mm over the wick (`field/spirit/bench_gap_mm`); the heat does not use it.

**The bench gap alone does not mend it.** h goes as gap^0.25: 25 to 51 mm raises it by 1.19, and through a longer way
it should not rise at all.

## A change, as a recommendation only

Heat the vessel over a spirit flame by the mechanism a Bunsen's has (Stage 514: `flame::burnt`, `reached_m2`,
`taken_share`): the burnt gas rises from the flame over the bench's gap (51 mm), its breadth and speed from the burning,
and washes the vessel's floor and walls, the flux falling along the wall; what it gives is its share of the heat the gas
carries, never more. One law for both burners, and the drawn gap and the heated gap the same number. Not tried here: the
share it would give for a flame this small is not known. It should be held to M1 (about 56 % of the burnt heat into 100 g
of water in a 250 mL conical flask) with the Bunsen's factor over laminar and fall re-examined for a buoyant diffusion
flame, not fitted past them unsaid.

It would touch: `to_floor_w_k` and `set_spirits` (and the wall rings the flame then heats); `set_exhausts` (the gases'
heat over the vessel, Stage 302, must not be given twice); `data/flame.json`'s `spirit` and `data/sources.json`; the gate
`measured: Sibulkin's laminar stagnation point ... is a spirit burner's heat`; `DATA_SOURCES.md`, "The spirit burner";
GAME_SPEC §13; the digests, sessions and records of `combustion` and `combustion_ideal` and any bench heating with a
spirit lamp; their notes and tutorials ("some fifth").

Before that change, a measurement with time, water, fuel and gap together would be worth having; one weighed run at home
would give it.

# The build (second phase)

The user's side answered question 982: "A. One general law, the Bunsen's rising-gas heating, used for the spirit flame
too, with the 0.6-1.6x limit set before against the Open University's 56%. Records land first and are approved after. Not
by a special factor."

## The limit, set before the change

`measured: a spirit lamp under 100 g of water in a conical flask ...` (`test_spirit_heat.cpp`): the lesson's own water,
rise and vessel, the wick up; the share of the burnt fuel's lower heat the water took must be 0.336 to 0.896 (0.6 to 1.6
times 0.56). Before the change: **0.175**, failing (+20 K in 449 s on 1.79 g;
https://github.com/AlonKellner/chem-game-v2/actions/runs/51498529893). After: **0.425** (+20 K in 185 s on 0.737 g), 0.76
of theirs.

## The law

`flame::burnt` of a `Spirit` shares one core with a gas burner's: the wick's vapour (Spalding's rate), no air drawn in
before it leaves, its bore the wick, the gap the bench's (51.05 mm, `field` `spirit` `bench_gap_mm`), the fuel's own
adiabatic temperature and air. The vessel takes 1 - exp(-UA / C) of what the gas carries, over its floor and walls
(`Impl::reached_m2`, the Bunsen's), UA Sibulkin's coefficient times the Bunsen's 1.5, falling by its 1.5: no number of
the spirit's own. The plume carries that much less. H10 off: all of it. Gone: `to_floor_w_k`, the disc of the flame's
diameter, `data/flame.json` `spirit` `gap_mm` and `flame_diameter_mm`. The drawn flame's height is untouched.

## Open

- The heat is led as a conductance from the lamp's own zone, as a Bunsen's is from its. A Bunsen's zone stands at its
  burnt gas's temperature; the lamp's also loses by the gas it exchanges with the room, and under a flask stands near
  1,370 K against the law's 1,773 K. So the flask takes some quarter less than the law's full heat.
- The factor 1.5 and the fall are methane's, premixed; none was read for a small diffusion flame.
- The flask takes nearly all of the carried heat (share near 0.95), so the plume edge carries some 2 %.
- **Known wrong: the flame zone's step split** (Torch's decision: not fixed here, a stage of its own since it moves every
  flame's records). `converge: the spirit lamp ... at steps of 1/30 s as at 1/240 s` (Stage 483) reads 1.33 resolutions
  (limit 1, kept; 0.72 before): 37.38 C against 37.52 C. It is printed and not held. Declared in
  `data/simplifications.json` (`flame_zone_step_split`, GAME_SPEC §20); the fix is `docs/roadmap/ROADMAP.md` T-BURN-14.
  The diagnosis, the same bench at three steps, 210 s after lighting:

  | Steps | Zone, C | Released, kJ | To the vessel, kJ | Water, C |
  |---|---|---|---|---|
  | 1/240 s | 1104.7 | 17.519 | 9.367 | 37.52 |
  | 1/60 s | 1098.5 | 17.481 | 9.338 | 37.46 |
  | 1/30 s | 1090.0 | 17.432 | 9.296 | 37.38 |

  The fuel drawn is the same (0.6322 g). The zone's offset is there at 10 s and stays while the floor warms from 36 to
  62 C, so it is not the floor's or a wall's stiffness, nor a lookup (the gap is a constant). Inferred, not isolated: a
  step burns, conducts and exchanges the zone's gas in turn.
- The tutorial's "most of the rest went up past the flask in the hot gases" still holds, narrowly (gases some 25 % of the
  release, light 22 %).

## Records

`combustion` and `combustion_ideal` made again on the runners; listed by `make approvals` (entry 226 and the one after).

| | Reading | Was | Now |
|---|---|---|---|
| combustion | ethanol burned, g | 1.746 | 0.730 |
| combustion | enthalpy measured, kJ/mol | -221 | -534 |
| combustion | its share of the table's, % | 16.2 | 39.0 |
| combustion | flask water left, g | 99.65 | 99.81 |
| combustion | flask conductivity, uS/cm | 0.950 | 0.918 |
| combustion_ideal | real flame into the flask, % | 23.6 | 53.4 |
| combustion_ideal | real flame's plume, % | 32.8 | 2.0 |
| combustion_ideal | ideal water, kJ (half the wait) | 10.43 | 4.98 |

Changed assertions: `test_spirit.cpp`'s Sibulkin gate now holds `stagnation_w_m2_k` of the lamp's burnt gas (the law) to
0.763 (beta rho mu)^0.5 Pr^-0.6 c_p times the Bunsen's factor, not `to_floor_w_k`'s disc. `bench/smooth/combustion*`
were not walked (main's).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The comparison | done |
| 2 | The gate, then one law for both burners | done |
| 3 | Records, texts | done |
| 4 | The Stage 483 converge test at 1/30 s | declared known wrong (T-BURN-14) |
