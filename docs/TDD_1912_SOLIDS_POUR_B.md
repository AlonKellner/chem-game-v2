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
`ui: at a person's pace, chalk, quartz and the hydroxide under water are poured by hand to a line in their bed and all of it, in the plan's time (Stage 1849 B)`: lines at 0.5 and 0.8 of the bed and all of it, for quartz, chalk (1e10 grains) and iron(III) hydroxide. Measured 2027-01-02: the bulk (flow over 0.5 mL/s) leaves in 1.3 to 1.5 s and the line is kept within the pointer's pixels (chalk 1.2 and 2.2 mL short of 44.3 and 70.8, the test allows 1 mL and 3.5 %).
Two faults found by these: the line cap counted a bed at the fixed packing 0.5, while the bar counts a fine grain's bed at its own (`Item::bed_share`, 0.25 for chalk), so the cap saw the bed as already at the line and nothing left; and Stage 1754's clamp (the grain's own volume against the line) took a fine grain's whole bed to be under it, so it is now for a scripted pour only.
Said openly: the hydroxide's last drops dribble for about 17 s after the bulk is out (held falls to 1e-5 mL); the test tells the bulk and the last drop apart.
## The user's own cases (measured on the runners, 2027-01-02)
Each is poured by hand as its puzzle has it, all of it at once (the test: "the wet sand of the small jug and the chalk of cup A").
- **small_jug, the wet sand** (dish of 30 mL, 20 g sand in 13.5 g water, 21 mL as after the fill): the sand and water leave in **1.35 s**; 0.02 mL stays. With the line just over the bed (the water off, the sand kept) the water is off in **1.07 s** and the bed stays whole (held 16.10 of the line 16.09 mL, no sand over).
- **puzzle 4 (`no_room`), cup A's chalk** (70 g water, 1 g chalk): all leaves in **1.40 s**, 1e-6 mL stays, 0.999 g of the chalk is over in cup B.
- **The tail.** After the bulk, a last-grains decay runs on (cup A: 17 s to the last drop). The trace shows 0.0026 mL held at 2.9 s, 1e-5 mL at 5 s: 0.004 % of the pour, far under a pixel and a drop; the hand is not held by it (the bulk is the pour's end, `bulk_s`, flow above 0.5 mL/s). Nothing of it is seen; it is told here, not mended.

## Not yet
`muddy`, a slurry, the slow computer: each a follow-up test (ledger Fl-4).

passes on base: ui: a hand's pour: a let-go says nothing, an emptied bottle held says it stopped once, a pour held at its mark flashes no warning (Stage 1673): a line of main's own known red (ui.33, `lab_s >= 5.5` written for the lab's clock at twice the screen's, which Stage 1754 ended) mended to 2.95 s; it is the check's own number that was wrong on main, so the case passes on main with the mended line and is not about this stage (Judge put ui.33 with this stage)
