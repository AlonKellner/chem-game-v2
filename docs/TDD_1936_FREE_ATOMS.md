# Stage 1936: each metal's free atoms, by equilibrium in its own flame

A metal's light in a flame comes from its free atoms alone. Stage 1296 took their share from an air-acetylene flame (some 2500 K),
which was the only one measured. The bench burns methane at 2200 K: far fewer atoms are free there. This stage computes the share.

## The law (GAME_SPEC §20; `data/flame.json` "free_atoms"; `lab::flame::free_fraction`)

The burnt gas is solved at equilibrium at the flame's temperature: H2, O2, H, O, OH, H2O, CO, CO2 and the air's nitrogen. A trace of
the metal is then shared between its atoms and its hydroxides and oxide. The constants are NIST-JANAF's. Once per run, the shares are
tabled every 25 K for the bench burner's gas (methane and its air in proportion).

Held to what was measured, each in its own flame (`test_flame_brightness.cpp`):

| Metal | Flame | Measured | The law |
|---|---|---|---|
| Ca, Sr, Ba | acetylene-air, 1.45, 2515 K (Saturday and Hieftje 1980, in full) | 0.079, 0.090, 0.0014 | 0.077, 0.076, 0.0021 |
| Na, K, Li | acetylene-air, mixture not given (Halls 1977, the abstract) | 0.98, 0.85, 0.26 | 0.90, 0.78, 0.18 |
| K | methane-air, 0.67, 1768 K (Weng et al. 2019, in full) | 0.018 | 0.016 |
| K | methane-air, 1.12, 1843 K (the same) | 0.51 | 0.28 |

Not matched: Saturday and Hieftje's richest flame (2.1 times its air's fuel), where the law gives calcium 0.39 against 0.065.

## What moves

| Metal | Free, before | Free, now (2200 K) | 1 umol's light, room whites: before | now |
|---|---|---|---|---|
| Na | 0.98 | 0.50 | 44.7 | 31.9 |
| K | 0.85 | 0.25 | 0.021 | 0.010 |
| Li | 0.26 | 0.013 | 1.59 | 0.40 |
| Ca | 0.073 | 0.0004 | 14.4 | 10.3 |
| Sr | 0.073 | 0.0006 | 36.8 | 26.2 |
| Ba | 0.0035 | 0.00002 | 98.5 | 69.5 |
| Cu | 1 | 1 | 22.1 | 15.7 |

- Calcium's, strontium's, barium's and copper's bands are set against sodium's light (calibrated, Stage 82), so they dim with it by 0.71.
- Calcium's 423 nm and strontium's 461 nm lines were a visible part of a faint flame's colour; they are now a trace beside the bands.
- Hues at 1 umol: none moves by more than 0.015 in x or y.
- **Strontium's name changes, "red" to "reddish orange"** (`light_name`, Kelly's areas), at 2200 K:

| Light | x, y | Named |
|---|---|---|
| SrOH's bands, measured | 0.679, 0.321 | reddish orange |
| SrCl's bands, measured | 0.720, 0.280 | red |
| between the two, where "red" begins | 0.692, 0.308 | red |
| 1e-8 mol, before this stage | 0.606, 0.273 | red |
| 1e-6 mol, before | 0.677, 0.310 | red |
| 1e-6 mol, now | 0.684, 0.314 | reddish orange |

  Before, the 461 nm line, with too many free atoms, drew the colour off its bands toward violet, and the name "red" came of that. Now it
  lies between the two measured lights at every load. The flames tutorial's card calls it "a crimson red".
  The inbox's ruling, 2027-01-02: test and card stay; the chlorides' share is to come from the same equilibrium as the atoms' before the
  name is judged. **Not done yet: this stage is not finished.**

## Tests

- `measured: each metal's free atoms by equilibrium ...`: the table above, within a factor of 1.1 to 2, each stated.
- `free atoms: the bench burner's flame frees fewer ...`: order, temperature, and the table against the law.
- Changed in main's tests: Stage 1296's gate held the seven numbers it put in; the first test above replaces it and holds the law to the
  same measured numbers. Stage 1222's depth by hand takes the burner's own share of potassium where it had 0.85.
