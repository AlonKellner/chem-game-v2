# TDD 413: incompressible liquids, V2 (Stage 413)

The roadmap's T-KNOB-2, its last knob (R-KNOB-1; `docs/roadmap/FEATURE_KNOBS.md` V2; Stage 370's Open,
`docs/TDD_370_IDEAL_VOLUMES.md`). The user's choices (2026-12-12): V2 next; V2 off is constant density.

**Bit:** a lab without V2 set is as it was. Every digest, golden record and session is unchanged. The textbook and
ideal volumes presets gain V2, so each experiment's shares are measured again.

| Phase | What | Status |
|---|---|---|
| 413.1 | Why nought failed, and why a thousandth alone fails too: C_v | Done |
| 413.2 | The core: `IdealParts::compressibility` a thousandth of each row (`IDEAL_COMPRESSIBILITY`), every density at 25 C with it | Done |
| 413.3 | The lab: `volume.compressibility` (V2) back in the catalogue, at its end; the presets | Done |
| 413.4 | Shares measured again on the runners (every experiment but iodine, new on main); the user's look: signed off 2026-12-12 | Done |

## 1. Why V2 waited

Stage 370 made V2 every compressibility row nought. A sealed rigid cell full of liquid (a tube's slug, a
thermometer's bulb) then has no pressure of its own: nothing in it gives, so `Sealed::at` finds none, and the closure
overfilled it (V2 of §18 fired on the capillary bench). Five experiments stopped: capillary, galvanic_cell,
manometer, thermometer and torricelli.

A thousandth of each row instead (as W1 keeps a thousandth of a plunger's drag) gives such a cell a pressure, a
thousand times stiffer. But alone it fails too: the thermometer's bench would not build ("a temperature is set in a
cell that cannot have one"). Traced: the mercury bulb's sealed solve met a heat capacity of -141 J/K, and a cell of
water 3.2 bar over the room's -1596 J/K.

That is thermodynamics, not numerics. A sealed rigid cell's heat capacity is

    C_v = C_p - T V alpha^2 / kappa_T

Shrink kappa_T while alpha stays and C_v falls below nought: the state has no stable temperature. It holds only while
kappa_T > T alpha^2 / (rho c_p), the adiabatic compressibility's floor: for water at 20 C a factor of some 0.0065 of
its own, at 90 C 0.1, for mercury 0.13. An incompressible liquid that still expands is no liquid at all, which is why
a textbook takes one of constant density.

## 2. V2 off: constant density

`SpeciesTable::idealised` with `compressibility`: every row (the solvent's, each liquid's own) a thousandth, and every
density held at its 25 C value as `expansion` (V1) holds it. Then alpha is nought and C_v is C_p; a sealed cell full
of liquid has a pressure, a thousand times stiffer (a part in a million over its volume: 2.2 kPa over the room's, V2
off 2.2 MPa, `chem_tests.ideal_volumes`). `IdealParts::bits` is unchanged, so V2 off is a table of its own whether
V1 is off or not, and the same densities.

The knob `volume.compressibility` (V2) is a model knob, the bench's, `when` "warns" as V1's is: a switch that moves a
sealed vessel's temperature is taken and warned of. It is the catalogue's last (index 38), so no other knob's index
moves. The presets "ideal volumes" and "textbook ideal" hold it.

With V1 and V2 off, four of Stage 370's five play (capillary, galvanic_cell, manometer, torricelli); the thermometer
stops answering (its thread stands at its 25 C mark, 25.2 C in ice water), as with V1 alone: a mercury thermometer
reads by expansion. Its shares count V1 and V2 among its subjects.

## Tests

`native/tests/test_ideal_volumes.cpp`: V2 off, each liquid a thousandth of its compressibility and its slope, its
density at 25 C at 60 C; a sealed cell of water a part in a million over has a temperature, a positive heat
capacity and a thousand times the pressure over the room's. `native/tests/game/test_ideal_volumes.cpp`: V2 in the
catalogue, the model's, warns, in both presets.

## Open

- Twelve experiments' golden records moved on main (Stage 382's iodine and others) while their shares were measured
  on this branch's code: bell_jar, carbonate_curve, combustion_ideal, freezing_point, gravimetric, iodine_clock, seed,
  sulfate, titration, titration_curve, vapour, vinegar are named in `bench/verify/shares_pending.txt`, measured again
  on main after the land (Stage 416); iodine's shares (Stage 382's) have no V2 yet.
- I1g (repeatability) with T-TOOL-1; otherwise T-KNOB-2 is done.
