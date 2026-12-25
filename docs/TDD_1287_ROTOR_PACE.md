# TDD 1287: the rotor experiments' pace

Stage 1041 (`docs/TDD_1041_FIELD_PROFILE.md`) left three rotor experiments dearer than their records, their ceilings
raised provisionally (the inbox, request 1227): spin_law, settle_or_spin and sedimentation_velocity. This stage brings
them back toward the records before 1041 with no physics loosened: no coarser table, nothing read less exactly. Every
change reads the same numbers it read before, bit for bit (below, "Records").

## Where the cost was (`sample` of each experiment's dearest 10 s, the repeated sample alone)

- **The floor's solids placed by the gradient, twice a step** (spin_law, settle_or_spin). `graded_of`
  (`src/lab_pouring.cpp`) asked the liquid's density at the floor and by height (`Simulation::band`, `density_at`,
  `shapes_of`, `exponents_of`) for every solid, from `follow_strata` and again from `set_walls`; the second missed its memo
  because the lab sets each vessel's brim between the two (`World::set_brim` draws a revision). Of what it makes only the
  lumps' places are read (`floored_of`, `rests_of`, `slabs_of`), and spin_law's beads and settle_or_spin's gel are grains
  (`flocs::SETTLING_GRAINS` and more): some 11 % of spin_law's dearest sample read nothing anybody used.
- **The table of a species' exponent** (settle_or_spin): 65 rows made at each whole kelvin the rotor's heating crosses,
  each a `rest_exponents` of its own; a profile reads the few rows about its mean.
- **The analytical ultracentrifuge's scan** (sedimentation_velocity): a logger's reading made the whole view, the scan's
  colours with it (`scan::seen_through`, an exponential at each of 401 nanometres at every eighth radius), some 23 % of the
  dearest sample. No reading reads them; the screen does.
- **The Galerkin's step** (all three): each of some ten species carried by its modes is stepped every step with its
  `M + gamma tau K` factored again: its sigma, d and field move in their last figures every step (the air's carbon dioxide
  and the step's settling move the cell's amounts), so the kept factor is never found again (spin_law: 17 of 363,000
  steps). In the sector cell the small ions keep 32 modes. A fresh basis (a field that moved, a profile begun) made the
  weak form's four matrices for 16 modes where 8 were read.

## What changed (each the same numbers)

1. **No lumps, no gradient read** (`Lab::Impl::graded_of`): where no solid of the column is a lump, it returns before
   asking the liquid's density: its result is read for lumps alone.
2. **A layer's memos kept through a brim** (`Simulation::LayerReads`, `src/strata.cpp`): `shapes_of` and `densities_of`
   keep what they made within a tick while the layer's and its top's states and their meta but the brim stand. The brim
   is read by the overflow alone (`grep brim native/core/src`: `sim.cpp`'s overflow, `invariants.cpp`), so the floor's
   density is read once a step for both its users (the coordinator's (a)).
3. **A table's rows as they are first read** (`Simulation::TableRows`): each row is a function of the table's key alone
   (its liquid to three figures at a whole kelvin), made on its first read and kept; between whole kelvins a row is read
   as the two kelvins' rows interpolated, `lo + f (hi - lo)`, as the whole table was. The same rows, the same numbers: no
   table built ahead (the build's datagen would need every composition key; the key is the cell's own liquid).
4. **A rest of depth alone** (`sediment::equilibrium(h, sigma, depth_alone)`): a dilute species' sigma reads no
   concentration (`sigma_of` says so), so each depth's Runge and Kutta sum is read once and added in every round, as
   before, with no exponential of p made for it (`-ffp-contract=off`: the same sums).
5. **The weak form's entries as a step first needs them** (`WeakForm::filled`, `weak_fill`): each entry of M, K0, K1 and
   K2 is its own sum over the points in their order, so the entries of the modes a step reads are made then, the rest when
   a later step reads more. Its size and so which path `galerkin_structure` takes are as they were.
6. **The weak form's step**: a point's flux shape (`slope - sigma basis`) made once for its rows; the explicit stage's
   `(1 - gamma) tau K` kept with a linear step's map; the map's matrices moved into it, not copied. `galerkin_of`'s row
   made once for its points.
7. **A reading's view makes no scan's colours** (`Lab::Impl::unlit`, set by `item_view` for its `lit`): a reading that is
   no colour (`coloured(q)`) is read off a view with no `scan.seen`; the screen's view has them as before.
8. **The lab's step check reads the kept index of the equilibria by species** (`Simulation::equilibria_by()`), not one
   made again each check (`check_all`'s `by`).

Not done, and why: the field at its mean over a step (the operator is not what costs: the factor is, and it is made
again every step whatever the field does); a step's map kept across a change in the last figures of sigma or d (that
would read them less exactly); fewer modes for the small ions (the bound's trim decides them).

## Pace (instructions, G; `chem_tool pace`, the Mac)

| experiment | | work_all | work_most | x100 all | x100 most |
|---|---|---|---|---|---|
| spin_law | record before 1041 | 9.428 | 0.365 | 1.550 | 0.066 |
| | 1041's ceiling | 9.428 | 0.514 | 1.964 | 0.091 |
| | main measured (1041's tip) | 11.30 | 0.50 | 1.94 | 0.09 |
| | this stage | 10.08 | 0.412 | 1.727 | 0.076 |
| | its ceiling written | 9.428 | 0.412 | 1.725 | 0.075 |
| settle_or_spin | record before 1041 | 5.092 | 0.539 | 1.735 | 0.264 |
| | 1041's ceiling | 5.092 | 0.701 | 1.735 | 0.366 |
| | main measured (1041's tip) | 5.95 | 0.71 | 2.07 | 0.37 |
| | this stage | 5.449 | 0.614 | 1.860 | 0.300 |
| | its ceiling written | 5.092 | 0.617 | 1.735 | 0.301 |
| sedimentation_velocity | record before 1041 | 6.450 | 0.164 | 0.823 | 0.031 |
| | 1041's ceiling | 8.496 | 0.228 | 1.124 | 0.031 |
| | main measured (1041's tip) | 8.49 | 0.228 | 1.125 | 0.038 |
| | this stage | 7.843 | 0.205 | 0.942 | 0.034 |
| | its ceiling written | 7.865 | 0.209 | 0.943 | 0.031 |

Against the records before 1041 every figure is now within the hold's quarter: spin_law at most 1.13 times,
settle_or_spin 1.14, sedimentation_velocity 1.25 (its 10 s at the boundary's crossing, `work_most`). What is left is the
profile's own carrying, which 1041 added (sedimentation_velocity's sample: a third of it is `carry_profiles`, its
factoring of 32-mode systems for each species each step): the physics needs it as the bound sets it.

`make pace-hold` (main merged): 86 of 86 held. `make pace-work ONLY='spin_law settle_or_spin sedimentation_velocity'`
wrote each figure the lower of its run's and its ceiling (`work_all` and the x100 figures kept where the record before 1041
is the lower), none refused.

## Records

This stage moves no digest, and carries no record. `make verify-record` on main merged (d5561a9e2) found five digests
apart, every reading the same (0 of their readings moved): beer, divider, kc, salts_ph and spectra, each from its first
step. They are main's own: main at d5561a9e2, built alone, makes the same five digests, byte for byte the branch's
(`chem_tool verify ID --record`), and spectra holds no liquid this stage's changes reach. They are left to main (told to
Watch), not made again here.

A first build read a weak form's held amount (`galerkin_held`) by summing again where the mass's first row was not made
yet, the last figure of an amount apart; it now reads the row's entries made and sums the rest as `weak_fill` sums them.

Tests (Stage 1287, `native/tests/test_sediment_shapes.cpp`): a rest whose sigma reads no concentration is the same read
once at each depth, bit for bit; the weak form's matrices made as a step first needs them read the same as made at once,
linear or not; a held amount the same with six modes' entries made and ten read.
