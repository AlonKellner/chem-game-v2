# Stage 1849 (A): liquid over a bed is poured by the plan (the user, 2027-01-01T21:13Z: "When will we properly support quick pouring with solids involved?")

Part A of the solids' pour (Judge, 2027-01-01): a hand's aim held over a bed's top, with liquid over the bed, takes the plan of any liquid: 0.5 s of aim, 1.5 s of
bell, the lab's clock at 1x while it pours. Part B (a line under the bed's top, a dry heap, a pour of all of it: `legacy_pour` still) follows.

## Measured first (main 092fa16029, `evidence/designs/1849_solids_probe.patch`)
The hold rule already stops the solids' flow in every case probed (small_jug's dish, puzzle 4 cup A's chalk, `muddy`): rests 0/12/20 frames at the foot, then up to the
lowest boundary: 0 / 3.64 / 6.99 g of quartz over (the dish's only boundary is the bed's top, so the foot is "pour all" for the rest), chalk 0 / 0 / 0.0019 g,
oxide 0 g. Nothing leaves after the stop. The dish's 7 mL all lie in the bed's pores (one layer, `held_ml` 15.09).

## What changed
- `Ui::Impl::legacy_pour` is decided again when an aim is held (`Waits` to `Pours`): old route only if the vessel has solid and no liquid, or the aim's line is under the bed's top
  (`bar_ml < bed_ml()`); pressed with the bar's foot (all of it) still old route.
- The lab's line (`keep`, told with the flow) counts what the vessel holds as the bar does, the bed's grains too: the liquid's line is `keep - solid` (lab_pouring.cpp: the
  step's most, `plan_room_m3`, the bed's own cap). Before, with the old route gone, a pour "to 50" left 59.6 mL (9.6 mL, the oxide's grains, too much).

## Tests
- New: `ui: at a person's pace, water over a bed of oxide poured by hand to a mark over its bed leaves in the plan's second and a half at the lab's own clock, the bed staying (Stage 1849)`.
- Stage 475's `water over a bed ... to a mark` and `... to a target in its bed` and Stage 1754's two powder/bed cases pass unchanged.

## Not done (B)
A line under the bed's top, slurry and dry powder inside the plan's 1.5 s; the rests, 30/45/120 fps and the full-pour sweep for them.
