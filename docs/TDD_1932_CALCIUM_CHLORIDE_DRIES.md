# TDD 1932: calcium chloride boiled dry loses its water

`reported:1798852285` (Year1; an ask by 2027-01-12 20:00Z; puzzle 42 waits on it): 0.01 mol of CaCl2 in 40 g of water, boiled dry in a silica
dish over a burner, ends as the tetrahydrate and stays it at 636 °C. Being built; what follows is read and computed, nothing is in the tables yet.

## 1. The cause (by reading the data)

The hexa-, tetra- and dihydrate pass into one another only through the solution (`..._precipitation`). Once the water has gone no solid can give
off steam, and there is neither a monohydrate nor an anhydrous salt. The law is there (Stage 1196, nickel sulfate): first order, held back by its steam.

## 2. What is sourced

- Heats of formation, NBS 1982 (Table 94, read on the page): CaCl2 -795.8, .H2O -1109.2, .2H2O -1402.9, .4H2O -2009.6, .6H2O -2607.9 kJ/mol; CaCl2's S
  104.6 and Cp 72.59 J/mol/K (JANAF 104.602, 72.856).
- Rates, Kato, Hotta and Koga 2024 (doi 10.1039/D4CP00790E, Table 2, dry nitrogen, linear heating, 300 to 500 um grains): .2H2O to .H2O 72.5 kJ/mol, 1.16e8 /s;
  .H2O to CaCl2 81.5 kJ/mol, 1.06e9 /s; each with its own f(a), so first order with these is an approximation to be held against their curves.
- The line of .2H2O and .H2O at 12 mbar of steam, Eberbach and others 2025 (Cryst. Growth Des. 25, 5679), between: .H2O takes up water at 59 °C, stands for
  12 h at each of 61 to 67 °C; .2H2O gives up one water at 81 °C. So 60 to 81 °C.
- Not had: the lines as measured (Lannung 1936, doi 10.1002/zaac.19362280102; Pitzer and Oakes 1994, doi 10.1021/je00015a035). They replace what is estimated here.

## 3. The dihydrate's entropy is in the way

The tables make a hydrate's entropy from its solubility through the game's own activities. The dihydrate's comes out at 136 J/mol/K. CaCl2's own is 104.6, and a
crystal's water commonly adds about 40 (Latimer's rule of thumb; its source is to be read before it is used), so about 185 is expected; Stage 1196's estimator by volume says 216 +- 27.
It matters as soon as the salt can dry: with 136 the dihydrate and the dry salt would be in balance with 12 mbar of steam, a room's, near 20 °C,
so crystals on the bench would dry by themselves. With 185 to 195 that is at 59 to 69 °C.

So the two lower salts cannot only be added. Either the dihydrate's own entropy is mended (then its solubility at 45 to 100 °C must still hold:
the fault would be in the activities at 12 to 14 mol/kg, or in the heat capacities left out between 25 and 100 °C), or the gap is told and kept. First: which.

## 4. The monohydrate's heat does not fit the measured line

With NBS's -1109.2 the step .2H2O to .H2O takes 51.9 kJ. With 40 to 45 J/mol/K a water, its line at 12 mbar is then at -1 to 22 °C, not at the 60 to 81 °C that
was seen (section 2); no entropy near the usual brings it there. The sum of both steps, 123.4 kJ, does fit (59 to 69 °C, their mean). So the heat of the
monohydrate alone is in doubt, not the dihydrate's or the dry salt's. Sinke, Mossner and Curnutt (1985, J. Chem. Thermodyn. 17, 893; title and citation seen, not read)
measured the lower hydrates' heats of solution again and found a third-hydrate (Eberbach 2025 says so); NBS's table is of 1968. Until a newer
value is read, the monohydrate's heat is an estimate set within the bracket, and said to be one.
