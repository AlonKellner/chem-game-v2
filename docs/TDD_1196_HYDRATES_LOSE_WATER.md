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

## 6. No whole rate exists in what could be read (2026-12-24)

Two searches: no source gives, for one sample, an energy with its prefactor, or with its peak and heating rate. Asked of the inbox. The candidate mixes
two works, both read second-hand in Russ. Chem. Rev. 85, 585 (2016): Tomaszewicz's energies (58.5, 117.0, 179.0 kJ/mol, matched to the steps in
order) and Nandi's DTG peaks of powder (134, 178, 345 °C at 5 K/min). Each prefactor is the first-order peak condition's, (β E / R Tp²) e^(E / R Tp):
1.1e5, 2.1e11, 6.3e12 /s. Held against a third work not used in them, Hayat's thesis (10 mg, 10 K/min), water lost, % of the mass:

| up to | candidate | thesis |
|---|---|---|
| 140 °C | 6.3 | 14.5 |
| 300 °C | 34.4 | 35.7 |
| 381 °C | 40.9 | 43.0 (all the water is 41.1) |

The energies 15 % either way move these by 0.2 at most. The first step is late by some tens of degrees against the thesis; Straszko's peaks (their
heating rate not known) would put it early (19.4 % at 140 °C). At 20 °C the steam of a room holds the hexahydrate: 7.7 Torr over the pair (Köhler and Zäske).
