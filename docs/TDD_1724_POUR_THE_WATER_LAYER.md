# Stage 1724: a pour aimed at the line on a bed's top is the liquid poured and the bed left (the user's play note 10, 2026-12-27)

**Why:** the user, 2026-12-27 (play note 10): "'No room for water' is confusing. Pouring gently should not be a thing anymore, let's just make
it a pour which targets the layers correctly. The chalk is a layer of solids at the bottom. Once we have the evenly spaced layer bar this
will be trivial, pouring just one layer, leaving the other, their sizes are irrelevant." Stage 1678 gave the bar its layers' column; this
plays puzzle 4 by it, at a person's pace.

**Found:** a hand's pour of cup A's water, the pointer on the layers' column at the line above the chalk, came to B with 69.64 g of water and
**0.053 g of the chalk**, and A held 0.700 mL where the line was 0.737 mL (the bed, with the water in its gaps). The kernel lets no stream drag a
settled bed; the cause is the plan: the target was the bed's volume exactly, the hand's `pour_means` asks for whatever is held over the target,
the liquid gone the bed's own gaps are held a hair over it, and the hand tilted on and tipped the bed's top out (waiting 120 s before the pour
changes nothing; the scripted `pour all` stops with the liquid and drags none). (The first version of this stage widened B's chalk limit to
0.08 g: refuted by the review, which named this cause.)

**What changed**
- `ui_controls.cpp` (`Ui::Impl::bar_target`'s layers' branch): a line on the bed's top is the bed's volume plus `BAR_NEAR_ML` (one pourable drop, 0.05 mL,
  "within this of its target what is in it is at it"): the pour ends when the liquid does and the bed is left whole (0.7374 mL before, 0.7374 after).
- `data/puzzles.json`: puzzle 4's third hint and its explain no longer say "gently": they say to pour just the water layer, aimed by the
  right-hand bar at the line above the chalk. `docs/roadmap/PUZZLE_WALKTHROUGHS.md` and `data/sources.json` are brought into line.
- B's chalk limit stays at 0.02 g.

**Not done, named:** a line aimed on the *receiving* vessel's bar does not get the drop (`by_into`), so a bed there could still be tipped; it needs a receiver with a bed under liquid, to be tried once at a person's pace (Judge, 2026-12-29), a small mend of its own if it tips. Also: puzzles 6 and 7's hints still say "pour gently" (a slow pour for a settling cloud): each belongs with its own goals review;
the pour's gentle control is Flow's to remove.

| Phase | What | Test (`test_puzzle_no_room_layer_1724.cpp`, at a person's pace) |
|---|---|---|
| 1 | the drawn line on the chalk's top is where the aim is; the pour leaves the chalk in A, the water in B, under 0.02 g of chalk in B | "puzzle 4: at a person's pace, the water layer poured off by the right-hand bar ..." |
| 2 | then the acid onto the chalk: both goals | the same case |

Fail first: on base the case fails (B's chalk 0.053 g, `water_kept` not met); `chalk_gone` holds.

**Records:** the scripted walk's records do not move; any record that pours by the bar to a bed's top moves by one drop's volume (none known: the
pace and play records are re-read by the gate).
