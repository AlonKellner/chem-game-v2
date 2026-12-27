# TDD 1625: the least pour off an outlet's own tip (dropper, stage A)

The Inbox's dropper design (2026-12-27; the physics answered by the Inbox, Chem reads the Fable review later): Stage 1561's floor
(a pour under one drop gives the drop) took the drop of a wide lip for every vessel. A vessel with a delivery outlet lets its drops go off
its tip, whose rim Stage 174 already used to make its drops. One law for every delivery outlet, no case for any vessel.

## What changes

- `lip_drop_m3` (`native/game/src/lab_pouring.cpp`): when the source has a delivery outlet (`delivery_s > 0`: a pipette, a burette; a
  funnel's stem is none, and a funnel tipped to pour leaves over its mouth, the review's finding), its drop is
  Tate's law with Harkins and Brown's factor at that tip's rim: half its bore and the glass about it (`TIP_GLASS`), the outer
  rim, a wetting liquid's. Any other vessel: as before (the rim a drop of that liquid's own length lets be).
- Tests (`native/tests/game/test_pour_tip.cpp`): the 0.2, 5 and 10 mL pipettes (tips 0.55, 0.58, 0.68 mm, from their delivery
  times) give water drops of 0.042, 0.042, 0.043 mL (the 25 mL pipette: 0.86 mm bore, 0.046 mL; the 50 mL burette: 0.69 mm, 0.043 mL; the law's within 3 % for each), each the law's within 3 %, and the bottle's loss the notice's drop;
  ethanol's off the 0.2 mL tip 0.015 mL, the law's within 5 %, under water's. The law at the pharmacopoeia's medicine dropper
  (3 mm outside, USP32-NF27 <1101>: drops of water of 45 to 55 mg) gives 47.4 mg (`docs/DATA_SOURCES.md`, "The medicine
  dropper").
- The tip's bore is the glassware's own (derived from the standard's delivery time); its rim is the outlet's rim of Stage 174, the
  bore and the glass about it (`TIP_GLASS`, 1 mm, a design number): the one rim the lab already gives that outlet's own drops. It
  is not the data's outside diameter (the review: the 0.2 mL pipette's rim, 2.5 mm across, is wider than its 2.4 mm capillary;
  the 5 and 10 mL pipettes' `jet_diameter_mm` of 3.0 is not used): the drops are 5 to 15 % off by it, and a cleaner rim, from the
  glassware's own outside, is the lab's outlets' to change at once, drips included, not this stage's. 0.5 and 1.2 mm are not tips
  the lab holds; the four pipettes' 0.55, 0.58, 0.68 and 0.86 mm, the burette's 0.69 mm, and the medicine dropper's 1.5 mm outer radius, bracket the use.
- Callers of `lip_drop_m3`: cmd_pour's least (Stage 1561) and its `last_drop` check of a bed dissolving under its liquid (Stage 1167,
  `lab_commands.cpp`), both a hand's request, so both read the tip.
- Not changed: a held `rate` pour of a pipette is tilted over its lip (`set_pours`, `by_hand`): it drips the lip's drops. The
  dropper's by-hand drop (stage B) is the tip's.
- No record moves: a beaker's lip is unchanged, Stage 1561's tests pass as they were.

## Left to stage B

The dropper item and its "drop" action; the pipette's own pour of a few drops (all of it) is as before.
