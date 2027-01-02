# Stage 1849 (B), claimed as 1912: everything pourable leaves inside the plan (the user, 2026-12-29T17:47:54Z: "I want everything that's pourable to be poured from a vessel in the duration of the pour itself. Any extras, leftover solids and liquids, and whatever must remain only if they are unpourable.")

`Ui::Impl::legacy_pour` (main's 8 lab-s bell, two rounds a frame, the clock 2x, for any vessel with an undissolved solid) is gone. A bed, a dry heap and a slurry are poured
by the plan of a liquid (`lab/pour_plan.hpp`): 0.5 s of aim, 1.5 s of bell, the lab's clock at 1x or lower. Judge's ruling (2026-12-30, on the user's words of 12-30T09:11:03Z:
"the time and target line restrictions are strictly enforced, regardless of the animation calculations").

## What changed
- The UI: no `legacy_pour` (press, let-go, held aim); `dry_pace` unchanged.
- The lab's `by_hand` (lab_pouring.cpp): a plan's flow moves the bed too, as the bar counts it (grains and liquid together), never past the plan's line (`plan_keep_m3`):
  a bed under the lip's level, a dry heap, a slurry. The order stays: liquid first, the bed when no more than its pores' liquid is over it. A last trickle of liquid
  (a step's flow or less above the pores) no longer holds the bed back: with a line at 0.7 of the bed it held the grains until the plan was over (2.02 s, 10 mL past the line).
- Solids leave by `set_drain` as before, so mass and energy are conserved by transfer.

## Openly (Judge tells the user at the land)
By the heap's own law 60 g of dry quartz takes 19 s to pour. It leaves in the plan's 1.5 s by the user's choice, not by that law.

## Measured (remote runs, 30 / 60 / 120 fps)
Dry heap of 60 g quartz: 1.47 / 1.47 / 1.48 s, 0 mL left, 60 g over. A line half way in the bed: 1.44 / 1.49 / 1.49 s, held within a pixel of the line (0.83 mL here).
Lines at 0.3, 0.4, 0.6, 0.7, 0.8 of the bed (60 fps): 1.43 to 1.49 s, within 0.1 mL of the line.

## Tests
`ui: at a person's pace, a line in the bed and a dry heap are poured by hand in the plan's time, at 30, 60 and 120 frames a second, and the line is kept (Stage 1849 B)`.
## Not yet
small_jug's dish, puzzle 4's cup A chalk, `muddy`, a slurry and a pour of all of it, the slow computer: each a follow-up test (ledger Fl-4).
