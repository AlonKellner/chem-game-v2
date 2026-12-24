# TDD 1196: nickel sulfate's crystals lose their water when heated

Found by Wall in the user's Two layers play (2026-12-24, passed on by the inbox): nickel sulfate hexahydrate keeps all its water at 540 °C, while copper
sulfate pentahydrate dries in its three steps. Sources being searched; nothing built yet.

## 1. The law

There is one already, and it takes data alone: a first-order reaction whose steam holds it back (`pentahydrate_dehydration`, `alum_dehydration`). Each
salt needs its lower hydrates as species, each solid's heat of formation, entropy and heat capacity, and a measured rate a step, each held to its source at
the source's conditions. A salt with no measured rate is listed below, not guessed.

## 2. The same gap in the other hydrates (main, 2026-12-24)

Only copper sulfate's and alum's have a dehydration. The rest keep their water however hot:

- sulfates: magnesium (7, 6, 1 H2O), zinc (7, 6, 1), iron(II) (7, 4, 1), nickel (7, 6), cobalt (7, 6), manganese (5, 1), sodium (10), calcium (gypsum);
- chlorides: magnesium (6), calcium (6, 4, 2), barium (2), strontium (6, 2), cobalt (6), nickel (6), manganese (4);
- others: sodium carbonate (10), magnesium carbonate (3), sodium thiosulfate (5), sodium's phosphates (12, 7, 2; 2, 1), calcium's, magnesium's, zinc's and
  iron's phosphates, tetraamminecopper sulfate (1).

## 3. The order

1. Nickel sulfate: this stage, for the user met it.
2. Calcium chloride: puzzle 42 ("Clean up the spill") boils its solution to a dry white salt. No other hydrate is boiled dry or heated in the puzzles'
   walkthroughs (`origin/stage-677`, read 2026-12-24 by its "boil dry" and "evaporate" lines), and no bench, lesson or play names a hydrate but
   copper sulfate's and alum's.
3. What a free bench makes most readily by boiling a shelf solution down: magnesium, zinc, iron(II) and cobalt salts; then the rest.

## 4. The test from the user's play (Wall)

The save: `native/tests/data/two_layers_boil_hard_line.json` on `stage-1192` (Two layers on a full burner, boiled dry). As it stands the beaker ends at
a 540 °C floor with 17.9 g of anhydrous copper sulfate and 16.8 g of nickel sulfate hexahydrate, untouched. There is no lower hydrate and no anhydrous
nickel sulfate in `data/species.json` for it to become.

Played on in frames of 1/60 s (`lab::Ui::open`, `ui->frame`; the loop in `test_layers_boil_line.cpp` on the same branch) for 8 minutes of frames: once
the beaker shows no liquid water and has been over 320 °C for a lab minute, under 1 % of its nickel is still the hexahydrate. The rates are the sources',
each held at its own conditions; this scene checks them and none is set by it.

## 5. Nickel sulfate's sources, so far (2026-12-24)

Marked R: read in the source; 2: quoted in a source that was read; S: a search summary only (not to be cited until read).

- **Heats of formation, entropy, Cp** (R: NBS Tables 1982, p. 2-167; kJ/mol and J/mol/K): the green hexahydrate −2682.82, 334.47, 327.86; the
  heptahydrate −2976.33, 378.94, 364.59; the tetrahydrate −2104.1 alone; NiSO4 −872.91, 92, 138. Archer (1999, JPCRD 28, 1485; R) says NBS's entropy of
  the anhydrous salt was estimated and its Cp is of 1863; measured: Weller (1965) Cp 99.08, S 103.8; Stuve (1978) S 101.3.
- **Steam over the pair** (R: Archer, after Köhler and Zäske 1964; the signs restored from a garbled text): 6 to 4 H2O, log10(p/Torr) = 9.34 − 2478/T,
  313 to 327 K, 47.57 kJ a mole of water.
- **The steps**: 6 to 4, 4 to 1, 1 to 0 (R: Hayat's thesis, PUC-Rio, 10 mg, 10 K/min: losses 14.5, 21.2 and 7.3 % by 140, 300 and 381 °C, the oxide after
  813 °C); 2, 3 and 1 waters at 362, 420 and 613 K, each first order in air (2: Straszko 1995); DTG minima 134, 178, 345 °C for powder (S).
- **Rates**: energies alone. 71 ± 17 kJ/mol in vacuum (S: Thomas and Renshaw 1969); 58.5, 117.0, 179.0 kJ/mol, 10 K/min (2: Tomaszewicz and Kotfica 2004).
  No prefactor found. For a first-order step an energy, a peak temperature and its heating rate of one measurement give it; never of two.
- **Densities** (R: Handbook of Mineralogy): the hexahydrate 2.075, the monohydrate 3.357 (of a natural crystal with a fifth iron). NiSO4 4.01, by its cell
  (COD 2310561). None found of the tetrahydrate.
- **No heat of formation read of the monohydrate** (one old value, S).

## 6. No whole rate exists in what could be read (2026-12-24; corrected the same day)

Two searches: no source gives, for one sample, an energy with its prefactor, or with its peak and heating rate. The candidate mixes two works:

- **Peaks**: Nandi et al. 1979, DTG of powder at 5 K/min, 134, 178 and 345 °C for two, three and one waters. Quoted in Russ. Chem. Rev. 85, 585 (2016),
  read there. The review says Nandi's atmosphere is not given, and holds two other works to be more reliable on the steps.
- **Energies**: Tomaszewicz and Kotfica 2004 (Coats-Redfern), 58.5, 117.0 and 179.0 kJ/mol "for the respective stages". Quoted in Hayat's thesis (PUC-Rio,
  p. 66), **not in the review**, as this section first said. Which stages is not said: that they are the three dehydrations in order is an assumption (copper sulfate's
  three, 71, 112 and 165, run alike). For the first step the review itself has 15 ± 2 kcal/mol (63 ± 8 kJ/mol) of powder in vacuum (Thomas and Renshaw 1969).

Each prefactor is the first-order peak condition's, (β E / R Tp²) e^(E / R Tp): 1.1e5, 2.1e11, 6.3e12 /s.

**The check against the thesis's own run is withdrawn.** Its table (14.5, 21.2 and 7.3 % beside 140, 300 and 381 °C) does not say whether a loss is over or begins at its
temperature (the text: water loss "begins at approximately 140 °C"), and its plotted curve (Fig. 14, p. 57) loses about 48 % by 190 °C, more than all the
crystal's water (41.1 %). So neither the agreement at 300 and 381 °C nor the lag at 140 °C first told here is evidence. What is left of it is rough: its DTG
(Fig. 15) has one large peak near 150 °C and a small one near 340 °C at 10 K/min, where the candidate peaks near 145, 190 and 355.

**What is sound**: the peaks fix each rate near its own temperature whatever the energy (15 % either way moved the losses by 0.2 of 41 at most). **What is
not**: the rates far below the peaks, at room temperature most, hang on the energies.

**Sound and read in the source**: the steam over the hexahydrate and tetrahydrate, log10(p/Torr) = 9.34 - 2478/T, 313 to 327 K, and the tetrahydrate's Gibbs energy from
it, -1746.66 kJ/mol (Archer 1999, sections 14 and 15).

## 7. What was built (question 1121, A2)

- **Species**: `nickel_sulfate_tetrahydrate`, `nickel_sulfate_monohydrate`, `nickel_sulfate`; **six reactions**: the three losses, first order, and each salt's crystallization from solution (the way back, by the stand-in
  every soluble salt has).
- **The rates are declared an estimate** (GAME_SPEC §20 `nickel_sulfate_dries_by_estimate`): the peaks are one work's, 134, 178 and 345 °C at 5 K/min; the first energy the review's 63 ± 8 kJ/mol (62.76), 4.273e5 /s;
  the others the thesis's 117.0 and 179.0, 2.026e11 and 6.268e12 /s, their order my assumption. No independent check is claimed. Nandi 1979 or Tomaszewicz and Kotfica 2004, once read, replace them.
- **Tests**: `test_nickel_dries.cpp`: the steam over the hexahydrate and the tetrahydrate against Archer's line (26.74, 39.82, 58.29 Torr; 26.72, 39.80, 58.28 at 40, 47, 54 °C), which the entropy was set to; the three peaks
  at 5 K/min, which the prefactors were set to (so both hold the data to its source, and predict nothing). `test_layers_dry.cpp`: the user's save boiled dry; a minute over 320 °C, none of the
  nickel is still the hexahydrate.
- **Copper's anhydrous heat**, −771.36 kJ/mol, one of the five the monohydrate's estimate leans on, is the value of the NBS table as `docs/DATA_SOURCES.md` already holds it.
