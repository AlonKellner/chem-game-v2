# TDD 538: soot on what a flame touches (Stage 538, T-BURN-7, R-BURN-3 in part)

A yellow flame blackens what stands over it. Stage 535 solves the soot in a flame and only draws it; this stage carries
it to the glass: a black film, on a balance and to the eye, burned off again where the glass is hot enough.

Built on Stage 535, and on Stage 441 (dew and frost on a ring), merged in before it is on main: the film is one more kind
of its coat, and the soot burns off along its faces to the room's air.

| Phase | What | Status |
|---|---|---|
| 538.1 | The sources; how much soot the solved flames carry to a floor | done: 1 to 12 mg a minute under a floor (§4) |
| 538.2 | The kernel: a flame's soot made of its gas's carbon, laid in a ring's cell (`Edge::soot`); burned off there | laid: done, its tests pass; burned off (`Edge::burnt`, §6): done, its tests pass |
| 538.3 | The lab: how much, and on which rings; a knob; what is said | done |
| 538.4 | The picture: the coat's third kind, on a floor's underside too | built (§3): on the near face, its foot on the floor's ring; its tests pass; pictures: `data/plays/soot.json`; the user's look passed 2026-12-17 |
| 538.5 | Records, docs, the look | done 2026-12-17: the records made again on Stage 441 at 6d5832796 (§5), what moved beyond resolution approved by the user; signed off |

## 1. The laws, and where each is from

**What reaches the glass.** The soot a flame carries up to what stands over it, kg/s: its density, its share and its
speed summed across the flame under the floor, from Stage 535's solve. Not the soot it glows with: what burns on the way
does not arrive.

**What of it sticks.** Soot is drawn down a gas's fall in temperature, v = 0.55 nu (dT/dx) / T (Waldmann's law for
grains much smaller than a gas's free path). It is the fall that carries the heat, so near the wall the two go together:

    soot laid down / (heat taken) = 0.55 Pr Y / (c_p T)

with Y the soot's share of the gas by mass. The glass takes soot where it takes heat and as much as it takes heat, and
the lab has that heat already, ring by ring (Stage 514). Gate: NIST Technical Note 1985-upd1 (2018), soot in a channel
between a hot and a cold wall, 0.6 and 0.3 mm/s at 197 and 104 C/cm, weighed within 13 %.

**How dark it is.** Its light stopped is 1 - exp(-s m), m its grams a square metre, s = 8.7 +- 1.1 m^2/g at 633 nm,
nearly the same for every fuel burned with enough air (Mulholland and Johnsson, ICFRE3, 1999, NIST's abstract; Mulholland
and Croarkin, Fire and Materials 24, 227, 2000). A tenth of a gram a square metre stops over half of it.

**Where it burns off.** Soot's own rate in oxygen, kg/(m^2 s) of its grains' surface (Guo, Anderson and Sunderland, Fuel
172, 248, 2016, eq. 12: 160 measurements of twelve studies, 800 to 2000 K, within 34 %):

    w = 15.8 p_O2 T^-1/2 exp(-195 kJ/mol / RT)      (Pa, K)

On grains of 30 nm (some 108 m^2/g at 1850 kg/m^3) in air: hours at 500 C, minutes at 600 C and over. So a yellow flame
leaves a beaker of water black, and a blue one clears a crucible's bottom (§6).

**As built.** Each piece of the wall's heat `dQ` (the stagnation law's, by its distance along the glass) lays
0.55 Pr dQ Y / (c_p T), thinned by exp(-0.55 Pr Q / (C T)) for what the gas lost on the way (`flame::soot_laid`). `Y` is
kept by the solver under every floor, in 16 rings a bore's radius wide (`Rung::soot_under`), and read between flames as
their light is (`flame_field::soot_under`).

## 2. Its atoms

The soot laid down is made of the gas fed: CH4 + O2 -> C(s) + 2 H2O, balanced, its carbon's heat unburnt left out of the
flame's. The reaction has no rate of its own (the tables' "runs when it is brought about"), so nothing else runs it and no
saved lab's list of reactions changes. It goes from the flame's zone to the ring's cell as graphite. The soot that does not stick burns, as today. A
new reaction moves every reactions' table, so alum's resume points are made again (as Stage 514's were).

## 3. The picture

A third kind of Stage 441's coat beside its drops and crystals (`coat::Kind::Film`): a dark surface (`soot_deposit`) that
stops 1 - exp(-8.7 m^2/g m) of the light behind it, m the ring's soot over its outside, and turns no ray. Seen aslant, near
the glass's edge, there is more of it on the way: its depth over how squarely the glass faces the eye, at most four times.

Its limits: one darkness for every wavelength (a thin film's brown is lost); only the glass's near face is coated, as dew
is; a floor's underside is not drawn, so what lies there shows as the band of the glass's foot. The blocks change as the
soot grows by some hundredth: in a minute of a yellow flame the darkest ring stops 0.85 of the light, and no frame darkens
it by more than 0.0103 (`test_soot.cpp`).

## 4. How much soot comes (phase 1, the runners, 2026-12-16)

The soot carried up under a floor 55 mm over the burner, at its most, and what leaves outward under it 20 and 40 mm from
the middle, mg a minute:

| Gas | Collar | Up, at its most | Out at 20 mm | Out at 40 mm |
|---|---|---|---|---|
| 0.3 | 0.05 | 1.2 | 3.8 | 0.3 |
| 1.0 | 0.05 | 7.4 | 1.7 | 12.1 |
| 0.3 | 0.3 | 0.6 | 1.1 | 0.02 |
| 1.0 | 0.3 | 0.8 | 1.6 | 6.1 |
| 0.3 | 0.6 | 0.03 | 0.05 | 0.0006 |

Soot goes on forming under the floor, where the rich gas spreads. Against some 860 mg a minute of carbon burned wide open,
a hundredth of it. With a tenth or so drawn to the glass, a beaker takes tenths of a milligram a minute over some 50 cm^2:
half its light stopped in a few minutes.

**As the lab lays it** (`test_soot.cpp`, the runners, 2026-12-16): a minute of a full yellow flame (gas 1.0, collar 0.05)
lays 0.94 mg on a 250 mL beaker of water, about a thousandth of its carbon; a blue one none. The gas just under the floor
is at most 0.11 % soot by mass (gas 0.3, collar 0.05), 0.03 % at collar 0.3, 0.002 % at 0.6, none wide open.

## 5. A step's length, and the records

**The guide.** A cell that only takes heat may warm as it will in a step; one whose matter changes is held to the guide's
kelvin (Stage 117). Soot changes the wall's matter at every step, so a wall over a yellow flame was held so: the
manometer's flask took 834 steps in its first minute, not 195, and its readings moved by what the long steps had been
off (`rate` by ten resolutions). No rate or balance reads how much soot lies on a wall, so the guide leaves out what a
flame laid (`Simulation::sooted_`): 195 steps again, the flask 0.03 C cooler after a minute (its soot's carbon unburnt). It
also ended a loaded lab's departing from the saved one in the demo. Test: `test_soot.cpp`.

**The records.** Only a burner that burns yellow lays soot. With one slider its air is its valve, so one turned low does;
wide open none. The two sessions that heat at a valve of 0.2 moved, every reading within its instrument's resolution, and
were made again: `pressure` (172 readings, the most by 0.34 of a resolution: the flask's kPa) and `demo` (735, the most by
0.094: the flask's uS/cm).

**Beyond resolution, approved by the user** (2026-12-17; the records made again on Stage 441 at 6d5832796). 77 of 88
experiments are the same digest for digest; 8 moved within resolution (`demo`, `vacuum`, `rate`, `manometer`, `solubility`,
`heating_curve`, `mixtures`, `copper_cycle`); 3 moved beyond it, and the demo session:

| What | Reading | Was | Now | Resolutions |
|---|---|---|---|---|
| `boiling_point` | the water left, g | 86.397 | 86.415 | 1.76 |
| `dumas` | its boil-over warnings, s | 516.25 | 517.69 | 1.44 |
| `quota` | the funnel once drained, C | 35.22 | 35.36 | 1.31 |
| the demo session | the flask after its two hours, C | 20.45 | 20.60 | 1.44 |

Each heats on a burner not wide open, whose flame is yellow; the soot's carbon keeps its heat, so a little less boils and
what waits for it comes a little later. With them went what they touch: `quota`'s dish, which takes the funnel's crystals
(34.76 to 34.88 C, 1.27), `boiling_point`'s second beaker (86.527 to 86.544 g, 1.75) and the demo's waste, which takes the
warm flask's liquid (20.25 to 20.39 C, 1.33). `quota`'s crop is 2.505 g where it was 2.503 (0.14 of a resolution).

**The demo, on Stage 441** (2026-12-17). Its flask ends its two hours of cooling at 20.60 C, not 20.45
(1.4 resolutions), and what it pours into the waste with it; with the knob H13 off every reading is the record's. Up to
that wait the two flasks are within 0.01 C. It is the lab's long steps, not the soot: the wait is some fifty steps of over
two minutes, and the soot moves where they fall. At steps of a second the two demos' readings agree (`chem_tool converge`:
the beaker's water 35.9085 and 35.9083 g), and at long steps each is as far from that as the other: 2.0 resolutions at
300 s, 5.9 at 1,000 s. Stage 535, with neither soot nor dew, is as far from its own: 2.9 and 5.3.

**What its train found** (2026-12-17, run 50144652062; it did not land). Two tests failed on the merge with Stages 441 and 564:

- `lay.3`: `mixtures` seen close read 51 % of its pixels again, where at most a half is asked (46 % with no soot). The film
  was drawn again as a ring's light moved by a hundredth. It is told by the cube root of the light through it now, as dew's
  mist is (`coat::HELD_LIGHT`): 47 %, and finer where it is darkest.
- `optics.12`: the demo's flask must be blue, b* under -15, and reads -13.5. Its low flame (a valve of 0.2, its air with its
  gas) lays 0.86 mg on it in the 107 s it burns. On the test's pixel:

| The demo's flask | No soot | Soot |
|---|---|---|
| dissolved | L* 26.3, b* -22.7 | 25.0, -13.5 |
| boiled down | L* 55.9, b* -60.9 | 30.3, -19.3 |

  With its collar at 0.6 the same flame lays 0.017 mg, at 1 none, and heats the flask to 95 C as soon (99 and 103 s against
  107). The user chose (2026-12-17) that the demo's low flame is a blue one: its tutorial's step "A low, blue flame" opens
  its collar after its valve (checked: the collar at least 0.9), as its session (`data/sessions/demo.json`, a `collar`
  command), its playthrough (`test_ui.cpp`) and the screenshots do. Its flask is blue again: b* -22.5 dissolved, -61.5
  boiled down.

**The demo with its collar open, approved by the user** (2026-12-17; against main's records, the session's and the
experiment's alike). Hotter, its flask comes to 95 C sooner (1,037 s against 1,045), with less of its oxide dissolved; the
rest dissolves once the flame is shut, and its crystals and every result are within resolution:

| Reading | Main | Now | Resolutions |
|---|---|---|---|
| its oxide left at 95 C, g | 2.376 | 2.451 | 7.5 |
| its conductivity then, uS/cm | 309,296 | 326,896 | 11.4 |
| its copper ions then, g | 0.976 | 0.916 | 6.0 |
| its water, pH and other ions then | | | 2.3 to 3.4 |
| the flask while its oxide dissolves, C | 63.95 | 64.32 | 3.6 |
| the beaker's distillate, g (the experiment) | 35.711 | 35.695 | 1.6 |
| the waste's water, g (the experiment) | 7.612 | 7.623 | 1.1 |

The demo session's 1.44 resolutions of §5, its flask after two hours, are gone with its soot.

`engines/godot/tools/screenshot.gd` waited for the demo's oxide to be under a microgram, nine hours of the lab's since Stage
441: it waits for the tutorial's own check now, 0.1 g. The screenshots' O4: 21 pixels visibly off where 38 are recorded, but
12 at `4_infrared` where 7 are; the record is as it was.

## 6. Burning off

Each ring's outside has an edge to the room's air (Stage 441, for what deposits on it). `Edge::burnt` on it is the share of
the ring's soot gone a second, set by the lab from the ring's temperature and the room's oxygen by §1's rate
(`flame::soot_burnt_per_s`, `Lab::Impl::burn_soot_off`). The kernel burns it by `C(s) + O2(g) -> CO2(g)`, a reaction with no
rate of its own as the soot's making has none (`Simulation::burn_soot`): oxygen from the room at its temperature, carbon
dioxide back at the wall's, the heat the wall's. Less than a ten-millionth a second, a wall under some 350 C, is none.
It is said once as the fastest ring's goes in hours.

BF2 (GAME_SPEC §18) holds each burning: no more than its share of what the wall held, gases alone across the face, every
atom of the soot carried off. WD1 had refused it, as it should: a wall's face moved what it did not report.

**An empty crucible** (30 mL, 20 g): 20 s of a yellow flame lay 0.21 mg; a blue one leaves 0.19 mg after a minute, 0.10
after five, 0.082 after ten. What is left lies on the upper rings, too cool to burn it: a real crucible keeps a black rim too.
Half a film is gone in 2.2 h at 500 C, in 4.4 min at 600 C (`test_soot.cpp`).

Its limits: it burns in the room's air though a blue flame's burnt gas stands against it, which holds less oxygen (and
hydroxyl, which burns soot too); the rate's law is carried on under 800 K, where none was measured; a vessel in an oven or
under another burns its soot in the room's air as well.
