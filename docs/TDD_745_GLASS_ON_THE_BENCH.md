# Stage 745: glass on the bench

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. Glassware rings in its own modes when it is set down, stoppered or burst,
and the boil's wall reads the same modes. The inbox answered question 264 for the user (2026-12-22), option A: "build
time, as the user set in q203 for the glass they loved, and by the standing rule that what can be computed ahead is
built at build time. Solve each glassware size's shell, checked against French where they overlap; the boil's wall may
then read the same table. The events are as surveyed, with Mishap's cracked event once 714 lands. Set-down onto another
vessel: both ring, each its own modes."

## The solve (b) build time

`lab/shell.hpp`: a glass vessel is an axisymmetric thin shell, its meridian taken from `data/glassware.json`'s own
outline (`glass::Vessel`, the outside chain at equal arc lengths, 48 elements), its floor's thickness below the floor's
height and its wall's above. Each element is a conical frustum with Love's strains, `n` waves round it, four freedoms a
node (radial and axial displacement, the circumferential one, the slope), the normal displacement Hermite cubic.
Stiffness and mass by four Gauss points; the liquid's added mass ρ r / n on each wetted node (a potential flow's
`n`-th harmonic, the liquid to the axis). The lowest mode for each `n` from 2 to 5 by subspace iteration (Cholesky of
the banded stiffness, Rayleigh–Ritz by Jacobi), for 31 glassware sizes at five fills (0, ¼, ½, ¾, full of water):
0.73 s in all.

`chem_tool glass-modes --write data/glass_modes.json` writes the table; `--check` makes it again and compares (each
number within 2e-4 of its size: a platform's last bit moves none of its 5 figures); ctest `glass_modes_drift` holds the
committed table to the solver. CMake embeds it (`glass_modes_data.hpp.in`); `shell::wall(kind, ml, fill, ρ)` reads it:
the table's fills drawn straight between, the liquid's added mass scaled by its density over water's.

### Checked

- **Rayleigh's ring** (measured, `test_shell.cpp`): a 30 cm tube of 7 cm, 1.1 mm glass, free at both ends, rings at the
  inextensional ring's f = (1/2π)(h/R²) √(E/(12ρ(1−ν²))) n(n²−1)/√(n²+1) within 2 % for n 2 to 5, its swing at the brim.
- **Convergence**: a 250 mL beaker's (2, 0) at 48 elements within 1 % of 96 (842.4 against 845.0 Hz).
- **French where they overlap**: French's wine-glass shell (Stage 733) gave the 250 mL beaker 1240 Hz empty; the solve
  gives 842 Hz. French's form is a wine glass's (a bowl on a stem, no flat floor) and its constant is twice Rayleigh's
  ring's (√(E/3ρ) against √(E/12ρ)): the solve is held to Rayleigh's, and the beaker's floor stiffens its base only.
  They agree on the shape of the fall with water: the beaker's (2, 0) 842 → 654 Hz half full, French 1240 → 542 Hz at
  8 cm.

| Glassware | (2, 0) empty → full | Its base's swing (of its largest) |
| --- | --- | --- |
| beaker 50 / 250 / 1000 / 2000 mL | 1635 → 704, 842 → 335, 465 → 167, 332 → 112 Hz | 0.06 to 0.10 |
| conical flask 250 mL | 1613 → 677 Hz | 0.07 (its brim 0.40: the cone's neck) |
| round flask 250 mL | 2235 → 1101 Hz | 0 (no floor: its sphere's bottom stays) |

## The events (a) runtime, from the lab's state

`Ui::Impl::sound_scene` keeps what it last saw: each landing under way (`landings`, by hand), each vessel's `shut`, the
lab's events heard. A vessel is struck (`sound::Strike`: its impulse, its contact's time, each mode's swing there) when

- **its landing ends**: set down on the bench (wood, 0.5 ms), over a burner or on a balance (metal, 0.2 ms), into
  another vessel (glass, 0.05 ms), when **both ring**, each its own modes; at its base's swing;
- **a stopper goes in** (`shut` false → true): soft (2 ms), at its brim's swing;
- **it bursts** (the lab's "burst" event): five times a set-down's impulse, glass's contact, at its brim.

The `Mixer` plays a strike as half a sine of the impulse's area over its contact into its vessel's four mode
resonators; a mode's Q 300 empty, 30 full (its liquid damps it). A band-pass of 0 dB at its peak rings with a swing as
its bandwidth, so the strike is scaled by the mode's Q over the dry glass's: the same blow, the same start, the liquid
shortens the ring. The boil's wall (Stage 733) reads the same table: French's formula is gone.

## The samples

`~/Library/Caches/chem-game-v2/evidence/sound/glass/glass.wav` (`make_glass.py` from the table, `chem_tool sound` with
the scenes' `strikes`): a 250 mL beaker set down empty (842, 2253, 3946, 5828 Hz), half full (654, 1705, 2555, 3607),
a 1000 mL beaker (464, 1246, 2155, 3106), a 250 mL conical flask on a tripod's metal, the flask set into the 1000 mL
beaker (both ring), a stopper pushed into the flask, a 250 mL beaker bursting. `glass_spectrum.png` its spectrogram.

## Checks

- `test_shell.cpp`: Rayleigh's ring; a beaker's convergence, its n, its fills; the table's format.
- `test_sound.cpp`: a size's wall from the table (lower filled, lower denser, none for a size it does not hold); a blow
  rings and dies away, brighter on glass than on wood, a full vessel quieter; a beaker carried makes no sound until it is
  set down, then rings and falls to exact silence (Stage 745).
- ctest `glass_modes_drift`. No record moves.

## Open

- **Slender glassware** (test tubes, cylinders, pipettes, burettes) rings here only in its (n, 0) modes, 7 to 165 kHz:
  their audible clink is the whole tube bending as a beam (n = 1), not solved yet.
- **Mishap's cracked event** (Stage 714, on its own branch): struck as a burst once it lands.
- A round flask's base does not swing in these modes: set down it is barely heard (its n = 0 and 1 modes, not solved).
- The lift's height: every set-down one impulse (the hand lowers it from just above); a drop from a height is a mishap's.

## Phases

| Phase | State |
| --- | --- |
| The shell solver, held to Rayleigh | done |
| The table, `chem_tool glass-modes`, its drift test | done |
| Strikes: set down, stopper, burst; the boil's wall from the table | done |
| The samples | done |
| Sign-off | open |
