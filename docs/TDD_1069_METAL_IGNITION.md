# TDD 1069: a metal ignites and burns in its vapour (magnesium first)

Asked by the Inbox, 2026-12-23. After Mishap's Stages 924 and 946 the crucible reaches about 720 C and its magnesium flares 3.4 mg of
oxide where a real one gives more than 30: the solid's oxidation (Stage 111) is all the lab has. **A design, for the Inbox's answer; nothing is built.**

## The proposal: no ignition temperature entered

An ignition temperature depends on the piece, its heating and the air round it, so it is a check here and never a constant. What is entered
is the metal's own data:

1. Magnesium melts and boils: a liquid and a vapour species, their heats and vapour pressure from tables.
2. Hot magnesium gives off vapour by its vapour pressure, across the gas layer the oxygen already crosses.
3. The vapour burns where it meets oxygen, as fast as they meet, to the oxide as smoke. That takes the vapour away near the metal, so more leaves.
4. The flame's heat goes partly back to the metal. **Ignition is where that heat outruns the losses**: it comes out, for each piece and place.

The solid's oxidation stays as it is. Any metal with a vapour pressure in the table burns by the same law; one that boils above its oxide's
limit (iron) does not, by its own numbers.

## The limits, written before any of the checks is read (2026-12-23)

| Check | Held to |
|---|---|
| Ignition of bulk magnesium in air, at the source's own piece and heating | within 40 K |
| Coffin 1954 (NACA TN 3332): magnesium ribbons' burning times in oxygen with argon, nitrogen and helium | each within a factor of 1.5, and the gases in his order |

A point past its limit is written as known wrong; neither the limit nor a constant is moved for it.

**What I knew already**, so these are not wholly blind: `docs/DATA_SOURCES.md` quotes some 0.9 cm/s for Coffin's ribbon in still air, 82 % of it leaving
as smoke; a search result quoted 507 C for a ribbon (Brown, second-hand); and I recall bulk values near 620 to 650 C.

**The crucible is not a source.** `crucible_lab.1`'s flare (more than 30 mg) and the `magnesium_oxide` tutorial are run after, and nothing is set from them.

## To be settled before the ask

- A trial outside the engine: one piece, its heat balance, the checks above. If it fails, the design comes to the Inbox with that.
- The share of the flame's heat that goes back to the metal: from a source or from the two diffusions, never chosen.
- Magnesium vapour's diffusion in air: a source.
- What it costs a step, and what a bench without a hot metal pays (it should be nothing).

## Read since (2026-12-23): Coffin 1954, NACA TN 3332, its text to p. 15 (the figures' burning times not yet read)

- **The mechanism is his too**: ribbon burns as vapour, not at its surface (pp. 6-7). The ribbon softened and did not run; its surface lay between
  melting and boiling by his argument, not measured.
- **The heat given back needs no chosen share.** His model (pp. 7-9): vapour leaves the metal at its boiling point; a reaction zone is held at about
  magnesium oxide's boiling point (3200 K), past which the oxide comes apart; heat goes back by conduction through the vapour between; oxygen comes in
  by diffusion. Without that ceiling his flame came out far too hot (p. 7). Radiation is not in it.
- **His absolute times were off by 2.0 to 2.7 times** (p. 11), the shape with oxygen right in argon and nitrogen. He lays some of it, a factor near 2, to
  the flame's spreading along the ribbon, which his sum leaves out. A lump in the lab has no spreading either, so the factor of 1.5 above may well be
  missed. **The limit stands**; the miss, if it comes, is written known wrong.
- About 18 % of the metal stayed as oxide ash in air (p. 5): what the 82 % of smoke in `docs/DATA_SOURCES.md` is.

**By hand, no trial yet**: at 720 C the vapour leaving across 5 mm of air is about 0.8 of what the solid's law already takes (5.7e-3 against 7.0e-3 mol of
magnesium per m2 and second). Before a flame stands near the metal the vapour less than doubles the burning; whether that is enough to run away in a
crucible is the trial's to show.

**Still to find**: bulk magnesium's ignition in air with the piece and heating described (Fassell and others, *J. Metals*, "Ignition Temperatures of
Magnesium and Magnesium Alloys"); magnesium vapour's diffusion in air. The vapour pressure is JANAF's (its gas, crystal and liquid tables are fetched).

**Sought 2026-12-23**: Fassell's paper is behind a paywall (its abstract: ignition measured in O2-N2 mixtures and in oxygen from 0.166 to 10 atm, and it *rises* with the
oxygen's pressure; the law above must say why, or miss it). Aref'ev, Guseva and Khomchenkov 1987 measured the vapour's diffusion in nitrogen; no open copy found. Both are on the wanted list.
NBS Report 6325 (Robertson and Bailey 1959) burns alloys and turnings, no pure piece: not a check.

## The trial outside the engine: its predictions, committed before Coffin's figure 5 is read (2026-12-24)

Coffin's three zones with one change: he measured the flame's width and put it in; here it comes out, the outer edge being the still film of a horizontal cylinder in its own
convection (Churchill and Chu). Heats from JANAF and NIST; the gases' diffusion and conduction from Lennard-Jones numbers (Svehla); the vapour's conduction by his Sutherland
formula; the flame no hotter than 3200 K. Choices of mine, made before: the ribbon as a cylinder of equal surface (his too), burning along its whole length at once.

| Gas | O2, volume share | Burning time predicted (s) |
|---|---|---|
| Argon | 0.176, 0.182, 0.215, 0.241 | 5.8, 5.6, 4.8, 4.3 |
| Argon | 0.32, 0.342, 0.437, 0.706 | 3.2, 3.0, 2.2, 1.1 |
| Nitrogen | 0.21, 0.349, 0.445, 0.70 | 4.9, 2.8, 2.1, 1.1 |
| Helium | 0.18, 0.53 | 3.3, 0.8 |

Not blind for air: some 0.9 cm/s was known, which is about 5 s for his 4.6 cm.

**A lump in a furnace of air** (3 to 30 mm; the solid's oxidation as it stands, the losses by convection and radiation): it runs away once the air is at 596 to 608 C with an
emissivity of 0.1 and 652 to 655 C with 0.3, the metal itself then 640 to 715 C. Without the vapour these are 6 to 17 K higher. So **the solid's law already
ignites**, the vapour only helps, and the metal's emissivity moves the answer by more (50 K) than the limit (40 K): it needs a source. The trial counts neither
the heat of melting nor the oxide's skin, and gives back half of the vapour's heat by assumption.

## Read after: Coffin's figure 5 against the predictions (2026-12-24)

Read by eye from the figure, to some 0.05 s; his own runs spread by up to 0.4 s.

| Gas | O2 share | Measured (s) | Predicted / measured |
|---|---|---|---|
| Argon | 0.176, 0.182, 0.215, 0.241, 0.32, 0.342, 0.437, 0.706 | 6.80, 6.45, 5.70, 5.23, 3.72, 3.53, 2.70, 1.42 | 0.85, 0.87, 0.84, 0.82, 0.86, 0.84, 0.82, 0.76 |
| Nitrogen | 0.21, 0.349, 0.445, 0.7 | 4.97, 3.13, 2.43, 1.28 | 0.98, 0.90, 0.87, 0.83 |
| Helium | 0.18, 0.53 | 2.50, 1.27 | 1.31, 0.61 |

**13 of the 14 stand within the factor of 1.5, and the gases stand in his order. One misses: helium at 0.53, 1.63 times too fast; known wrong.** Helium's slope with oxygen is
too steep (1.31 to 0.61); why was not looked for. The lab has no helium in a burning, so the miss costs it nothing today. In argon and nitrogen the law is 2 to 24 %
fast, which is the side his flame's spreading along the ribbon would put it. In air: 4.9 s against 5.0 (air was not blind).

## Ignition, against pieces that are described (read 2026-12-24; not blind: each value was seen before its sum was made)

- **Abbud-Madrid and others, NASA 1998 (NTRS 19990052616)**: a magnesium cylinder 4 mm by 4 mm, a lamp of 2 MW/m2 on its top, cold oxygen at 1 atm. "The temperature at which the heat
  generated by oxidation first overcomes heat losses": **1050 K**. It is this design's own definition, and does not depend on the lamp. The trial gives 980, 1010 and 1042 K for an
  emissivity of 0.1, 0.3 and 0.6. The same group's 1996 paper (NTRS 19970001785, 1 MW/m2) has 1250 K for the same piece, by an inflection of the curve: the two stand 200 K apart, so
  this is no check to 40 K.
- **Hill and others, NACA RM L55L23b, 1956**: wires 1/16 inch thick heated by a current; "magnesium was observed to ignite when it melted" (923 K). The gas and pressure of that run are not given.
  The trial in still cold air at 1 atm gives 1100 to 1180 K: **a miss if it was that.** They lay it to the oxide skin floating off as the metal melts; the law has no skin.
- **Bulk magnesium in hot air, a furnace**: reviews say 630 to 650 C without the piece. The trial's lumps run away in air of 596 to 655 C. Not a check either, by the rule written above.
- **So the 40 K limit has no source that can judge it yet.** It stands, for Fassell's paper (wanted) or another.

**The heat given back needs no assumption**: conducted from where the vapour meets the oxygen, the metal's share is 2x / (p + 2x), x the oxygen's share and p the vapour's at the metal,
both of the pressure. Against the half assumed first it moves the oxygen's figure by 8 K and the air's by 27 to 30 K.

## What would be built

1. Species: `molten_magnesium`, made from the solid's row by a `"melts"` as Stage 582 makes lead's, zinc's and aluminium's, and `magnesium_vapour`, listed (JANAF). Stage 582 left
   magnesium out because its burning names the solid, so molten it would have stopped (`docs/TDD_582_MOLTEN.md` §2): the vapour's burning takes either, and the solid's laws
   (oxidation, nitridation) go on at the melt's surface. The melt's row in `data/liquids.json` (density, viscosity, conduction, tension, compressibility): sources to find. Leads,
   none read (2026-12-24): density, Stankus and others, *Trans. Nonferrous Met. Soc. China* 2019, and Grosse, *J. Phys. Chem.* 1962; the rest, Yamdb (arXiv 2402.10922), whose site refuses programs.
2. One reaction, magnesium's vapour with oxygen to the oxide as smoke, at a new law among the rate laws: a hot surface's vapour burning in the gas over it. Its rate is the
   vapour's own diffusion while that is slow, and the three zones' once oxygen limits it; its heat is shared as above. No ignition temperature, no flag "lit".
3. **Corrected 2026-12-24, after the design was accepted (question 978).** It said "the smoke goes to the air as the lab's other smokes do". The lab has none: a vessel's mouth passes gases
   alone, and no solid is ever in the air (`lab.cpp`, `PHASES_GAS`; the clouds are pictures of gases). So this stage leaves the oxide in the vessel where it is made, as Stage 111 does
   today: **known wrong in the open**, where some 82 % leaves (Coffin), small under a crucible's lid. A solid carried by a gas is a stage of its own, for every smoke (this one,
   ammonium chloride's, soot's). Nothing else in the design changes: the burning's rate and its heat do not depend on where the oxide goes.
4. The emissivity is the one the engine has: 0.9 for the oxide's powder, 0.038 for the bare metal (both at 10 um). In the oxygen test above they give 1067 K and some 970 K, the measured
   1050 K between; hot magnesium is covered, so the oxide's is taken.

**Known wrong as built**: helium (above); no skin; no nitride in the flame; the lump burns all over at once; the vapour's own diffusion is taken as oxygen's in nitrogen until Aref'ev's
measurement is found.

**Cost**: one test of a cell's temperature where the metal is; nothing on a bench without it. Limit: 0.5 % of a step on a bench with hot magnesium.

**Records it will move**: `magnesium_oxide` and whatever else heats magnesium, no other.


## The melt's and the vapour's numbers: what is found, and how it was read (2026-12-24)

Nothing here is in `data/` yet. A `"melts"` with no row in `data/liquids.json` takes **water's** viscosity, conduction, compressibility and tension (none above 647 K), with no error: molten
magnesium needs its own row.

| Property | Value | Source | Read | Before it goes in |
|---|---|---|---|---|
| Density | 1.834 - 2.647e-4 T g/cm³, 923-1390 K, ± 0.0014 | McGonigal, Kirshenbaum, Grosse, J. Phys. Chem. 66, 737 (1962) | a search's snippet of its abstract | the abstract itself; 1.590 at 923 K beside 1.584 in a Met. Trans. B table |
| Viscosity | 0.0877 exp(20655 / RT), 1.29 at 923 K; mPa s inferred, the unit not seen | LLNL-TR-750486 (Turchi) | secondary | its unit and its primary |
| Surface tension | 0.58 N/m at melting, no slope | Mills and Su, Int. Mater. Rev. 51, 329 (2006), through a Met. Trans. B table | secondary; the **highest** they collected | their recommended value and slope |
| Resistivity | 26.1 - 0.0016 (T - 922) e-8 ohm m, 922-1200 K, ± 10 %, provisional | Chi, J. Phys. Chem. Ref. Data 8, 439 (1979) | the compilation | by Wiedemann and Franz 86 W/(m K) at 923 K: an estimate (a 2022 measurement is said to find the law fails in the liquid; its values not read) |
| Speed of sound | **not found** | McAlister, Crozier, Cochran, Can. J. Phys. 52, 1847 (1974) | not read | the compressibility waits on it |
| Vapour in argon | P D = 15.7 ± 1.7 N/s at 1030 K, as T^1.73 (the exponent theirs from other vapours): 1.55e-4 m²/s at 1 atm | Aref'ev, Guseva, Khomchenkov, High Temp. 25, 250 (1987) | the primary | nothing |
| Vapour in nitrogen or air | **not found** | | | an estimate, said to be one |

## The gaps, sought again (2026-12-24)

| Property | Value | Source | Read |
|---|---|---|---|
| Speed of sound | 4070 m/s at 923 K, 4038 at 973 K | Iida and Guthrie 1993 and Kawakita and others 2003, through Scopigno, Ruocco and Sette, Rev. Mod. Phys. 77, 881 (2005; arXiv cond-mat/0503677, p. 52) | second-hand |
| Compressibility | isothermal 4.9e-11 /Pa (adiabatic 3.8e-11), by that speed, 1.590 g/cm³ and the same table's heat ratio 1.29 | derived | |
| Viscosity | the fit above is in mPa s, 1.29 at 923 K; from Zhang and others, CALPHAD 49, 79 (2015) | Turchi, LLNL-TR-750486 | second-hand; its "experiment" is 1.25 |
| Surface tension | 577 - 0.26 (T - 923) mN/m | Keene, Int. Mater. Rev. 38, 157 (1993), in the same report, p. 69 | second-hand; it takes the place of the 0.58 above |
| Vapour in nitrogen or air | not measured in what could be read; Lennard-Jones for Mg 2.926 A, 1614 K, themselves estimates | Svehla, NASA TR R-132 (1962), p. 23 | an estimate |

**Ignition, seen before any engine run** (so not blind): pure magnesium, 2 x 2 x 1 mm at 590 C and 2 x 2 x 2 mm at 609 C, heated at 10 C a minute; the furnace and the gas
are not stated where it was read (Han and others 2020, citing Tekumalla and others 2018). It is no check to 40 K until the primary says the gas.

Every row the melt needs now has a source. McGonigal's density is still a snippet's.
