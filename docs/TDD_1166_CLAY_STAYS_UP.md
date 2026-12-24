# TDD 1166: clay stays up in clean water

T-PUZ-7 (the puzzles' track): puzzle 7's cloud that no waiting clears. Asked by the inbox on the user's wish, 2026-12-24.

## 1. What was missing

A precipitate's grains, and any fine powder's, clump at every meeting (Stage 316), so 1 µm of any solid lay within ten
minutes of its stirring. A clay's grains do not: their surface charge parts them again, until enough salt is dissolved
with them.

## 2. The law

The share of meetings of a solid's cohesive grains that hold, one factor more in Stage 316's growth:

- `s`, the sum over the positive ions dissolved of `(C / C₁) z^n`: `C₁` the critical coagulation concentration for one
  charge, `n` how fast it falls with the ion's charge;
- `min(1, s^p)`: the inverse of the stability ratio W, whose logarithm falls straight against the concentration's.

Read each step from the cell's liquid (`solids_are`), so a salt poured in clumps a cloud already there. `data/flocs.json`
`charged` lists the solids it holds for; every other solid's factor is exactly one, so no other bench moves. Nothing new
is saved: the flocs' size, already state, is what remembers it.

## 3. Its numbers

`docs/DATA_SOURCES.md` "Clay (Stage 1166)". Measured: C₁ 0.6 mM and n 3.8 (Rommelfanger et al. 2022, sodium and calcium
chloride, one kaolin), its grain, its thermochemistry, density and index. Design: p 4.4, a polystyrene latex's, whose
own work spans 1.8 to 18.5; three charges by the power carried on from one and two.

Known wrong (GAME_SPEC §20 `clay_by_salt`): the acidity's part. Two works disagree at pH 5.8, and one has it rise a
hundredfold by pH 8.8, so in a base this clay clumps too readily.

## 4. Tests

- `measured: kaolin clumps from 0.6 mM of sodium chloride and some 0.04 mM of calcium chloride ... (Stage 1166)`: the law
  at the source's concentrations, and in the lab at its 4 g/kg and ten minutes.
- `flocs: clay stays up in clean water for hours and clumps where its counter-ions pass ... (Stage 1166)`: an hour in clean
  water, then aluminium sulfate; the law's ends; the cabinet's jar of its own fine grains.
- `sources:` its thermochemical row, molar mass and density.

## 5. Records

A species more at the table's end: no reading moves.
