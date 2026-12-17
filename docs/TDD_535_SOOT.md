# Stage 535: a flame's soot, modelled

T-BURN-6 (`docs/roadmap/BURNERS.md`; R-BURN-1). A yellow flame's soot formed "where rich and hot" and burnt "where lean
and hot", at two rates set by eye (Stage 313), and glowed in a yellow placed by eye, greener than any hot soot. The user
wanted it more orange. Now its rates are measured flames', it is held to how much soot NIST measured, and it glows as
Planck's law at the temperature it was measured at.

A picture's stage: the lab reads none of it, so no record, digest or journal moves.

## 1. What was read (2026-12-16)

`docs/DATA_SOURCES.md`, "A flame's soot (Stage 535)": Lautenberger et al. 2005 (the rates), NIST's steady methane flames on
Santoro's burner (how much soot, where), Norton et al. 1993 (how hot a methane flame is by its mixture), Santoro's
thermocouple (how hot where the soot is most).

## 2. The model

- **Formed and burnt** by the mixture and the temperature, each a cubic hump (the paper's, its points by the
  stoichiometric so any fuel's).
- **Its own temperature.** The flow's is Burke and Schumann's, some 2140 K where soot forms the most: past the 1825 K
  where the paper's soot stops forming, so none would form. A real flame is cooler where it is rich (fuel cracks,
  gas radiates): 1683 K there, measured. The soot reads that. The flow keeps its own, which its heights are held by.
- **Less where it is strained.** Formed over 1 + (x / 0.8)^2, x the scalar dissipation (1/s). Without it soot starts at
  the rim. The mixture's is the pure fuel's, so that a stream with air in it is held to the same strain.
- **Cold by a wall.** Its temperature falls to the room's over twice the distance a flame goes out at (`quench_mm`), by
  the burner's rim and by a floor over it.
- **The stream's share of fuel**, the paper's rule: a collar a fifth open leaves a Bunsen's stream a quarter
  fuel by mass, and its soot's rate a quarter. None where the stream is premixed under its rich limit.

What was tried and left out, for it changed nothing of methane's: a second equation for what soot grows from (the strain
does what it was for), soot's drift down the temperature's slope, and the cooling of what it glows from (25 K at most).

**A fault found**: the step that carries a field may overshoot what was there, and in the slow gas by the burner the
soot's overshoots grew without end once it formed slowly enough to see them (27 ppm after 1.75 s in NIST's smallest flame,
0.1 before). The soot's is now bounded by what was there. The mixture's is as it was.

**Three faults of the first solve of every rung**, none of which NIST's flames of pure fuel could show:

- **A stream too rich to burn alone made soot at its rim.** Six tenths open, a Bunsen's gas is 1.9 of the stoichiometric
  throughout, cold till the air outside it burns it, but read the measured 1670 K of a pure fuel's flame at that mixture:
  five times the soot of a flame less open. No hotter now than its own stream makes it.
- **Its strain was measured in its stream's mixture fraction**, which is three times a pure fuel's at a twentieth open
  and thirty at three tenths: an open collar lost its soot too soon.
- **Soot formed against a cold glass** at a flame's full heat.

## 3. Against NIST's flames

Solved at build with the rungs (`soot_checks`), their flicker damped as their coflow held it (the speeds drawn to their
own slow mean): undamped, the solver's flame of 7.53 mL/s puffs at some 11 Hz and its mean smears its soot.

| Methane, mL/s | Over its area, ppm cm^2 | Measured | Most, ppm | Measured | From, of its height | Measured | Where most, K |
|---|---|---|---|---|---|---|---|
| 3.87 | 0.057 | 0.012 | 0.11 | 0.11 | 0.28 | 0.39 | 1817 |
| 7.53 | 0.123 | 0.103 | 0.16 | 0.34 | 0.25 | 0.25 | 1820 |
| 9.78 | 0.163 | 0.195 | 0.20 | 0.59 | 0.17 | 0.23 | 1822 |

The rate and the strain are fitted to the second and third rows' first column. The rest is only checked: 1874 K was
measured where the second's is most.

**Ethylene**, with the paper's own rate, no strain's limit and nothing fitted (the study's, not in the gate): 8.8 ppm at the most against
NIST's 10.3 in its flame of 3.85 mL/s.

## 4. What it gives

**The soot of a Bunsen as its collar opens**, all its soot's light against its collar shut (the solved rungs; held by `flame:
however its gas is set, ...`):

| Its gas | 0.05 | 0.15 | 0.3 | 0.45 | 0.6 | 0.75 | 0.9, 1 |
|---|---|---|---|---|---|---|---|
| least | 1 | 0.47 | 0.30 | 0.12 | 0.02 | 0.001 | 0 |
| wide open | 1 | 0.62 | 0.29 | 0.14 | 0.02 | 0.001 | 0 |

Its base is blue, its body orange (chromaticity 0.524, 0.414; 0.468, 0.466 before) up to its tip, and it fades to a blue flame.

**Under a glass** 30 mm over it, a yellow flame's soot is 0.34 ppm at the most against 0.05 free: the gas spreads along the
glass slowly, at little strain, cooled by it into the temperatures soot forms at. Some of it leaves unburnt, a thin layer of
cold smoke along the glass: what blackens a flask (T-BURN-7).

**Its brightness** (`match` `soot_light`): twice Stage 82's cone. As bright as the cone it was salmon on the white wall; three
times, and the screen's eye closed on it and the room went dark.

**Its flicker.** The soot is a thin shell that a puff carries past a place, so at one place it is a short flash, and three
harmonics of a flash ring: a puff under a gauze was a stack of discs. Each soot's harmonic is now drawn less than the one before
(Fejer's means), which never takes a light under nought.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | The sources; a prototype against NIST's flames | done |
| 2 | The solver's soot, its data, the checks solved with the rungs | done |
| 3 | Its glow (`tools/flame_light.py`, `flame_soot.csv`) | done |
| 4 | Every rung solved again on the runners; tests; the look | done; the look: passed 2026-12-16 |

## Open

- **535.1** The smallest flame has some five times too much soot over its area, and the tallest's thickest is a third of
  what was measured: its shell is some 0.5 mm, the solver's cell 0.9 mm. A finer grid is the cure, at its cost.
- **535.2** The smoke point is T-BURN-8's, with the fuels that smoke. Tried here on ethylene: soot that cools by its own
  glow with no heat led back to it cools by 600 K, and the flame smokes at a flow where NIST's does not. Its heat must
  diffuse as the gas's does.
- **535.3** Ethanol forms soot at methane's rate, and a spirit burner's is drawn by the same match as a Bunsen's.
- **535.4** How bright soot is drawn is a choice (`match` `soot_light`, twice Stage 82's cone). By Planck's law and the
  soot solved, a small yellow flame's is some 6 times the room's white, and under a glass some 60: the eye that Stage 90
  gives the screen would close on it and darken the room, as it did at 3 times the cone.
- **535.5** A flickering pixel is drawn between its settled mean and that mean less what its flame adds, and the latter is
  its first estimate, never corrected (`optics_pixel.glsl`, `anim`): up to 4.4 on the eye metric where a bright flame's soot
  thins out (2.8 before; 8 is visible). Kept as the colour without the flame, not the difference, its error would not grow
  with the flame: a change to every flame's and every bubbling liquid's pixels, so a renderer's stage.
