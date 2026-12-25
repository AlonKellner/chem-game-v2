# Stage 1456: a crystal's saturation searched inside a bracket

Found by Critic (2026-12-25, the review ledger's C-11) while tracing another lead: a hydrate dissolving from a dilute solution could go all at once.

## 1. What was seen

60 g of magnesium sulfate heptahydrate (2000 grains) under 50 g of water in a room at 55 °C, left alone: it dissolved at 0.06 g/s for 7 s, stood for 2 s, then 59 g were gone inside one half second and the liquid fell from 54.81 to 38.86 °C in it.
Frame by frame (a sixtieth of a second each) the worst frame took 29.06 g and 7.84 K. At 45 and 30 °C, and for copper sulfate pentahydrate and sodium chloride at 55 °C, the same bench was smooth. Every conservation total stayed exact: the fault was
a rate, not a balance.

## 2. Why

The surface law's film carries `Sh D / d (C_eq − C)` (GAME_SPEC §7), `C_eq` the concentration at which the crystal's affinity is nought with all else held. `surface_steps` found it by Newton's steps in `ln n`, eight at most, with nothing to hold
a step that went wrong.

A hydrate's affinity to come out, against its ions' amount with the water held, is not monotonic: each mole dissolved takes `n` moles of water, so `ln Q = ν ln(m γ) + n ln a_w` rises, turns at the hydrate's own composition (`m = 55.5 / n`: 7.93 mol/kg
for a heptahydrate, 5.55 for a decahydrate) and falls. A first step from a dilute solution is long (the slope there is the dilute one, the root far) and lands by the turn, where the slope is near nought or reversed; the next step is thrown anywhere.
Traced on the bench above, the cell at 0.08 mol/kg: step 1 to 7.8 mol/kg (affinity +3924 J/mol, slope −331 J/mol), step 2 +11.86 in `ln n` to 5.7e16 quanta (57,000 mol), then six steps of −1/3 through numbers of 1e19 J/mol; the search ended at
`C_eq = e^14.4 C`, and the step's one transform took 0.169 mol.

The kernel test of §4 shows how wide it was on the unmended search, the film's rate against the law's from a solution at each share of saturation (a kilogram of water):

| the crystal | at | out (of 7 shares from 1e-4 to 0.2) | the worst |
|---|---|---|---|
| MgSO4·7H2O | 55 °C | 6 | 15.6 against 1.31; 0.0004 against 1.33 |
| MgSO4·7H2O | 25 °C | 0 | |
| FeSO4·7H2O | 50 °C | 2 | 1.4e19 against 1.07 |
| ZnSO4·7H2O | 30 °C | 6 | |
| CaCl2·6H2O | 20 °C | 7 | |
| Na2SO4·10H2O | 15, 30 °C | 0 | |
| KNO3, KI | 25 °C | 0 | |

So it was not one bench: most dilute solutions of these four hydrates dissolved them at a wrong rate, by a tenth to many decades either way.

## 3. The mend

`rate_surface.cpp`, `surface_steps`: the search keeps a bracket, in `ln n` taken the way `C_eq` lies (over `C` where the crystal gives the species up, under it where it is used up):

- `near`: the furthest point met this side of `C_eq` (the affinity's sign the start's) whose slope led on;
- `far`: the nearest point past `C_eq`, or this side of it with its slope turned back (past the turn);
- a step that would leave `(near, far)`, or that points back this side of `C_eq`, is replaced by the bracket's middle; after a refusal the search goes on by its own rule (a step under 0.02 ends it) to 40 rounds, not 8;
- no root under the turn (the hydrate melts in its own water: sodium sulfate decahydrate over 32.4 °C): the halving comes to the turn itself, and `C_eq` is the hydrate's own composition at its face;
- a search none of whose steps is refused takes the same steps as before, to the bit (the step is the same expression; the bracket only reads it); a start whose own slope is turned back (a solution past the hydrate's composition) is searched as
  before.

One rule for every surface reaction with a dissolved species; no salt is named. No data moves, no tolerance is changed.

## 4. Tests

Limits written with the tests, before the mend was run:

- `test_solubility.cpp`, "the film's gap is to the salt's own saturation from any solution under it": for nine crystals and temperatures (the table's, with potassium nitrate and iodide), `J(m) / J(m*/4) = (m* − m) / (m* − m*/4)` at seven
  shares of saturation, `m*` by the file's own climb (`holds`), to 5 % (the search's own 2 % in `C_eq`). 21 of 63 failed before; none after.
- the same file, "a hydrate past its own melting": sodium sulfate decahydrate at 45 °C has no saturation under its turn; the film's gap is to the turn, to 5 %.
- `test_hydrate_dissolving.cpp` (lab, a person's pace, SM1): the bench of §1 for 20 s, a frame at a time: no frame takes 0.05 g of the solid (ten times the film's own 0.005 g a frame by hand: Sh 2, D 1e-9 m²/s, 3 mol/L over 0.06 m²) nor 0.05 K.
  Before: 29.06 g and 7.84 K in a frame. After: 0.00106 g and 0.00021 K; 1.24 g dissolved in the 20 s.

## 5. Records

Listed here once the gate has run them.
