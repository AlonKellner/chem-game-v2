# TDD 1625: the least pour off an outlet's own tip (dropper, stage A)

The Inbox's dropper design (2026-12-27; the physics answered by the Inbox, Chem reads the Fable review later): Stage 1561's floor
(a pour under one drop gives the drop) took the drop of a wide lip for every vessel. A vessel with an outlet lets its drops go off
its tip, whose rim Stage 174 already used to make its drops. One law, no case for any vessel.

## What changes

- `lip_drop_m3` (`native/game/src/lab_pouring.cpp`): when the source has an outlet (a pipette, a burette) with a tip, its drop is
  Tate's law with Harkins and Brown's factor at that tip's rim: half its bore and the glass about it (`TIP_GLASS`), the outer
  rim, a wetting liquid's. Any other vessel: as before (the rim a drop of that liquid's own length lets be).
- Tests (`native/tests/game/test_pour_tip.cpp`): the 0.2, 5 and 10 mL pipettes (tips 0.55, 0.58, 0.68 mm, from their delivery
  times) give water drops of 0.042, 0.042, 0.043 mL, each the law's within 3 %, and the bottle's loss the notice's drop;
  ethanol's off the 0.2 mL tip 0.015 mL, the law's within 5 %, under water's. The law at the pharmacopoeia's medicine dropper
  (3 mm outside, USP32-NF27 <1101>: drops of water of 45 to 55 mg) gives 47.4 mg (`docs/DATA_SOURCES.md`, "The medicine
  dropper").
- The tips are the glassware's own (a bore derived from the standard's delivery time), not a new number: 0.5 and 1.2 mm are not
  tips the lab holds; the three pipettes' 0.55 to 0.68 mm and the medicine dropper's 1.5 mm outer radius bracket the use.
- No record moves: a beaker's lip is unchanged, Stage 1561's tests pass as they were.

## Left to stage B

The dropper item and its "drop" action; the pipette's own pour of a few drops (all of it) is as before.
