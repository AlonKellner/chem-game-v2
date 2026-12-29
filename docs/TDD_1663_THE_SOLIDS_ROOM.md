# Stage 1663 — a tilt never asks a vessel to hold less than its solids do

Stage 1637 let an open vessel spill when a hand shakes it, where Stage 560 had refused the press. This
stage is its mend: **what spills is liquid**, and a tilt deep enough to leave no room for the SOLIDS puts
a vessel past its brim with no way back.

## What was wrong, measured before it was believed

Watch read it in Stage 1637's diff and left it to me, and it is a crash on shipped benches. Pressing `s`
on an open vessel of solids at the key's own bound (20 m/s², a tilt of 63.9°):

| bench | vessel | holds | the tilt leaves | what the lab did |
|---|---|---|---|---|
| `heating_curve` | 250 mL beaker, crushed ice | 109.08 mL | 86.21 mL | **V2, step 0, lab stopped** |
| `alum`, `ammine` | 1 L beaker, 400 g ice bath | 436.34 mL + 60.01 mL water | 307.80 mL | **V2, step 0, lab stopped** |

```
V2: step 0: rigid cell 2 of 0.000330388 m^3 holds 0.000109086 m^3 of solids and liquids
V2: step 0: rigid cell 14 of 0.00115712 m^3 holds 0.000436338 m^3 of solids and liquids
```

The cause is two laws that do not know about each other. `carry_swell` reads the GLASSWARE -- `held_at`
level less `held_at` tilted -- and never what the vessel holds; `spill_out` gives the room back by moving
liquid and aqueous species, moves no solid, and says so where it gives up: *"solids alone: nothing can
run out (V2 reports it)"*.

## Three probes that measured nothing first

Each is written into the test that replaced it, because each is a way to pass while proving nothing:

1. **A filter with a comma in it ran ZERO cases** and exited 2 -- doctest splits `-tc` at commas, so the
   title's comma made two filters matching nothing. "0 passed, 0 failed" with an error code reads like a
   failure to shrug at.
2. **Four `lab().step()` calls instead of frames.** A lab stepped straight may step UNTRACED, and an
   untraced step is not a checked one, so the stopped lab looked perfectly quiet. A probe for an
   invariant that does not run the invariant is worse than no probe.
3. **Reading `on_floor()` after a shake with no fill first.** `specific_heat`'s dish was never brim-full,
   nothing spilled, and the coat had no time to run down: 0 mL, which read as "the law is dead".

The control that settles (2) and (3) is in the same file: the dish loses **3.0711498986545394 mL** with
no `for_s` and **3.071149850871052 mL** with `for_s` 1.0. The carry is live, and the key's own extra
argument changes nothing -- so Stage 1637's cases that omit `for_s` are not passing for a reason the game
never meets, which I had wondered about since the key always sends one.

## The mend (the inbox's own design, question 1809)

The swell is capped at the room above what cannot run out -- **not** at everything the vessel holds, so
the liquid above the solids still spills. It is capped over the SUM of the swells, in `set_swells` and
not inside `carry_swell`, so every path to a swell is held to it; and never below a swell already
standing, so a boil-over under way keeps every number it had.

Two things the measurement taught, both written where the code is:

- **A brim is a liquid's bulge**, and a cell of solids alone has none: V2 reckons such a cell by its
  volume less its swell. Drawn at `volume + brim` the beaker still stopped the lab, and the 17.67 mL of
  brim was room the solids never had.
- **The solids are not still within a step.** Drawn exactly at them, `heating_curve`'s ice grew 0.0015 mL
  in a step and `alum`'s 0.0012 mL, and V2 reported both: the lab stopped over a tenth of the volume of a
  drop. So the cap leaves a share of the solids' own volume for that movement.

`SOLID_ROOM_SHARE` is **1e-3**, and the honest order is worth saying: it was set AFTER measuring the
movement (1.4e-5 of its volume in one bench, 2.7e-6 in the other), so it is some 70 times the larger. My
first figure was 1 %, chosen as "invisible" without measuring what it cost: measured, it kept **4.36 mL**
of alum's water in, which is 1 % of 436 mL of ice and not invisible at all. At 1e-3 it keeps 0.44 mL. The
room kept back is room the liquid does not spill from, so the share is a cost as well as a guard.

**Not silently.** The inbox asked for it and the stage's own history demands it: Stage 560 refused this
press without a word, Stage 1637 reversed that, and a cap that said nothing would put the silence back in
another place. When the cap holds a tilt back the lab says *the solids in <vessel> stay packed where they
are: shaken, they ride the tilt instead of running out* -- once a shake, not every step.

## What it is held to

- `heating_curve` and `alum`, shaken by the key at its own bound: **V2 quiet**, the ice kept.
- `alum`'s bath loses **19.60 mL** of its 60.01 mL of water and keeps its 436 mL of ice -- the mixed case
  the cap must not swallow. A cap at everything the vessel holds would keep both, and the bath would ride
  a 64° tilt with its water sitting level in it.
- `specific_heat`'s dish: 3.0711 mL, Stage 1637's own figure, unchanged.
- 23 cases, 14 572 assertions across `test_spill.cpp` and `test_shaken.cpp`.

## Watch's two weak tests, and what mending them turned up

`test_shaken.cpp:69` checked `why` for the word "stopper" on a command that SUCCEEDED -- and `why` is
left as it was on a success, so the check passed for every success and could never have failed. It read
as a guard and guarded nothing.

**My first mend of it was no better.** It read the vessel's liquid and asked for any loss at all, and
passed on **7.3e-5 mL of evaporation**: the same vacuity in a new coat. The vessel those two tests read
is a 100 mL measuring cylinder, and its profile holds 105.67 mL at 63.9°, so 85 mL in it sheds nothing
whatever the key does. Both tests now say what is TRUE of that vessel, with the figure, and the spill
itself is measured where a vessel can spill: a beaker.

## What is left out, named

**Nothing, for the cylinder's figure: question 1811 is answered, and against me.** `held_at` at 63.9°,
measured today:

| glassware | level | tilted | shed |
|---|---|---|---|
| beaker 50 mL | 74.55 | 21.42 | 71 % |
| beaker 250 mL | 330.39 | 86.21 | 74 % |
| conical flask 250 mL | 351.39 | 318.09 | 9 % |
| measuring cylinder 100 mL | 117.37 | 105.67 | 10 % |
| test tube 20 mL | — | — | **no profile: the tilt passes it by** |
| foam cup 250 mL | — | — | **no profile: the tilt passes it by** |

I raised the cylinder's row as a fault I could not explain, and it was **mine, twice over**.

The loss from a full tilted cylinder is the wedge its lip's plane cuts: integrating (x + r)·tan(turn)
over the bore gives **π r³ tan(turn)**. Watch derived that and the bore with it; the inbox then caught
that I was checking the derivation against what is HELD rather than against the LOSS -- 2 % of 106 mL
would have let the loss itself be a fifth wrong, a check that cannot see the thing it is about -- and
gave the bore to the tenth of a millimetre from the glass's own profile.

Held the right way round, with the profile's own bore at the lip (**1.2224617013189023 cm**):

```
wedge = pi r^3 tan(turn) = 11.70482644675555  mL
the profile's own loss   = 11.704826446755547 mL
```

**Fifteen significant figures.** The profile's loss IS the wedge integral, so there was never anything to
explain: the whole puzzle was the radius I chose. I worked it back from the 100 mL scale --
√(100 / (π · 22.8)) = 1.18 cm -- and this glass runs 250 mm with its scale ending 22 mm under the brim,
so that was the bore of a different cylinder; my first guess of 1.9 cm was wider than the glass itself.
Because the loss goes as r³, that was an eightfold error: 43.9 mL against 11.70. A beaker sheds three
quarters where this sheds a tenth for the same r³ -- a 250 mL beaker's bore is some three times a
cylinder's.

The test carries the integral beside the pinned figure and holds the two to 1e-9. **What is still left
out is the two `no profile` rows** -- a test tube and a foam cup are carried by hand all the time, and
the tilt passes both by. They go with the solids' own design.

**Solids leaving a tilted vessel** -- option B of question 1809, which this cap stands in for. Crushed
ice really does slide out of a beaker turned 64°, and `spill_out` moves no solid anywhere in the kernel.
It is a kernel stage with an angle of repose to source, conservation to keep and somewhere for the solids
to land, and its design goes to the inbox before anything is built. It does not hold anything else up.

## The 0.07 g the view cannot place

The inbox asked where the water goes that leaves the alum bath and does not reach the floor: 0.0733732412 mL
of the 19.60 that left it. The honest answer is that **the view cannot place it**, and that the lab's own
total mass is kept.

Counted in amounts -- each item's `contents` (the whole column's; `layers` is empty while a vessel is mixed),
every wall deposit, every puddle, and the room's air -- water over the shaken bench goes from
19.183883445091002 to 19.180018913203 mol, 0.003864531888 mol or **0.0696 g**. The lab reports
`conserved = true`, and its total mass is **31417.27966696917 g before and after, equal to sixteen digits**,
so nothing has left the lab.

I first wrote that water's volume moving with its temperature explained it. It cannot: water is 0.99984 g/mL
at 0 °C and 0.99821 at 20 °C, so warming what lands on the bench makes the floor's figure 0.16 % **larger**,
where the gap is 0.37 % smaller -- wrong sign, and twice the size. Then, with the air reading 0 and a quiet
control losing nothing, I wrote that a shake causes a loss and that it is not the vapour. **Both of those are
also wrong**, and the inbox found why in my own numbers:

- the sum reads about **19.18 mol** where the bath alone should hold some **25.5** (436 mL of ice is near
  400 g, 22 mol; 60 mL of water is 3.3 more), so the ice is not in the sum, or not all of it -- and water
  that **freezes** would then read as water gone;
- the room's air reads **exactly 0 before and after**, on a bench with open water for two seconds. That is a
  reading that sees nothing, not a room holding no vapour;
- the control **rises** by 8.2e-05 mol on a bench nothing was added to, which says by itself that something
  outside the sum is feeding it.

So what stands is: **0.07 g not located by the view, total mass kept, and a count with two known holes.**
The test says exactly that and asserts only what the lab can answer for -- its total mass. What would settle
it is one run counting every species that holds water (ice, vapour, hydrates) in kernel amounts, cell by
cell, not through the view. That is written in the handover, unrun.

## The telling, after Watch read it twice

Two more faults, both found by reading, neither by any test:

- **Once a bench, not once a shake.** The words last put on the screen were remembered so that one cap would
  not repeat them every frame -- and never forgotten. A second shake then asked for words equal to the ones
  remembered and put up nothing at all. The memory is let go the moment the lab holds nothing back, which is
  what makes the telling once a *shake*. The test checks the lab's half outright: the cap passes, a second
  shake is made, and `held_back` is set again. The screen's half it cannot see, and the comment says why --
  the line stays up on purpose so a person can read it, and heating_curve's two vessels of solids are both
  beakers, so a second telling draws the very same words.
- **"the measuring_cylinder".** A glassware id is a key, not a name. Spaced now, as `lab_save.cpp:436` and
  `lab_step.cpp:234` do.

With two beakers on a bench the line does not say *which*, which is a real limit of it, and it wants
whatever the labels stage settles on.

## Where the player reads it

The first telling was invisible, and it took Watch two findings to see why.

First, the mend sat in `Ui::frame` **after** the threaded path's own `return`. The Godot host puts the lab on
its own thread, so a player would have seen nothing, while this test -- like every `lab_test` -- runs
unthreaded and passed. It is in `refresh_face()` now, where both ways pass and the view is already made, and
the case runs with the thread **on and off**.

Then, with the words set, nothing was still painted. `message` -- a refusal's reason, and this line -- is
painted in one place only, `paint_readout` (`ui_readout.cpp`), and that is the **Details panel**: shut unless
it is hovered, pinned, opened by the right button, or the debug view is on, and a shut panel's commands leave
the draw list. Watch read that and then showed it: `message()` held the line at the first frame after every
press, on heating_curve's ice and alum's bath, thread on and off, while the drawn text never held "packed" in
240 frames of each.

**Every refusal's reason on main is invisible the same way**, so where a line is drawn with every panel shut
is one decision for the whole screen. Screen built a single notice line for all of them as Stage 1698 (this line is
the one it reads `message` through), and asked me not to wait. So this stage draws its own: `paint_held_back()`, called beside
`paint_goal_strip()` in `ui_paint.cpp`, eased half a second each way (SM1), under the bench and over the
room. It could not hang off the goal strip itself, which Screen suggested, because `goal_strip_on()` wants
goal chips and a free-lab bench like heating_curve has none -- the line would have been invisible exactly
where the shake happens. When Screen's notice exists this becomes a call to it.

The test reads the **drawn text**, which is the only thing that settles it, and it asks for the words rather
than their absence: `the solids stay packed in the beaker`, with the thread on and off, and still drawn while
the cap stands.

### Drawn where nobody could read it

The first drawing was off the bottom of the screen, and the test passed on it. Watch worked it out from the
numbers alone: the bench runs from y 440 to 1040 (`BENCH`, with `BENCH_H_PX` 600), the screen is 1080 high,
and my baseline at `BENCH.y + BENCH.h + 48` was 1088 -- at size 16 the letters stood at some 1076 to 1088, so
at most their tops showed, and the foot of the screen is the replay strip's besides. **A command drawn off the
screen is still in the draw list**, which is why reading the list was not enough. The line is above the bench
now, clear of the goal strip (y 76) and the pills (y 16 to 56), and `screen_says` asks three things of every
piece of text: that it says the words, that the whole of it stands inside the screen, and that it is drawn at
half strength or more.

**And it fails on the old place**, which is the only thing that settles it: with the baseline put back to
`BENCH.y + BENCH.h + 48` and everything else as it stands, the case fails 8 of its 26 assertions on a runner
-- the words never drawn, never there two seconds on, and the second telling never read (run
`run_stage-1663_a5c919c8f`). Watch asked for exactly that run before they would pre-check the stage.

### A time of its own

The line first followed the cap, which passes about a second after the press. With half a second of easing
each way that leaves it at half strength or more for about a second -- for eight words. When the case's
"still there two seconds on" failed on that, I moved the check to "half a second after it appears" and it
passed. **That is a check loosened to fit the code**, Watch named it as such, and it is the same fault as the
three measurement claims this stage has already had to take back. The line is held three seconds from its
last telling instead, and the two-second check is back where it started. The second telling is read from the
drawn text as well, after waiting for the first to leave the screen entirely -- without that wait it would
pass on words that were already there.

### The words' own bench

Watch played the line with every panel shut on both benches, thread on and off, and found one fault left: it
**outlived its bench**. Shake, wait 40 frames, press reset from the clock's menu, and the old words stood on
the fresh bench at half strength or more for 172 frames -- 2.9 s -- because `held_back_shown`,
`held_back_for_s` and `held_back_alpha` were all kept across the new lab.

It is the very fault Stage 1644 had an hour earlier, in this same file, and from the same cause: words
remembered so they can outlive their LINE outlive their bench too unless something clears them. I had mended
it there and still did not look for it here.

`ease_held_back` keeps a pointer of its own, `held_back_of`, and clears all three the frame the lab behind it
is another. The goal strip's `goal_chips_of` cannot serve: `ease_goal_strip` runs first in `Ui::frame` and has
already moved it on. A load and a choice from the list go the same way, each being a new `Lab`. Watch also
read that the step took `seconds` raw while `ease_goal_strip` clamps its own to 0.05 s, so a hitch of half a
second would have put the line up in one frame; it is clamped now, while the three seconds still spend real
time.

**Held by its own case**, and the case fails without the mend: with `held_back_of` taken out, both checks fire
on a runner -- "the fresh bench opened with the last one's words still on it" and "the old words came back on
the fresh bench, which held nothing back" (run `run_stage-1663_2287dc9fd`). It took two reds to write, and
each was the screen telling me something true: nothing of this is drawn before the pointer has walked, and
`reset` is not on the screen at all until the clock's menu card is out (Stage 779) -- which is what Watch's
"from the clock's menu" meant and I read past.

### What the line does, measured

Watch's play of `db6ccd426c`, with every panel shut (their run 52155826379), on heating_curve's ice and alum's
bath, thread on and off, all four alike:

- **place**: x 798 to about 1144 at y 420, inside the screen, no text under it and no panel or text over it
- **time**: drawn from frame 1 to frame 269; at half strength or more for 240 frames (4.0 s), full for 213
- **ease**: at most 9 of 255 in a frame, in and out (SM1)
- a second shake says it again, the same

## What the review found, and what it cost me to learn

The whole review (claude-opus-5-6, full, 2.7 min, $2.24) came back BLOCK on `928e489d8`, with two blockers that were
both mine and both real. They are written here in full because each is a thing I asserted without measuring.

**The cap read one cell of a column.** `swell_room` asked `world().meta(x.cell)` for the room and `solid_m3(x.cell)`
for the solids, and `x.cell` is only the column's TOP. A vessel with layers -- ice under its water, a split vessel's
two sides -- therefore had its solids counted as the top layer's alone, which is nought wherever the ice lies
beneath. The benches this stage exists for are exactly the benches with ice in them, so the cap was being drawn from
the wrong number on the cases it was built for, and every green run I had was green for the wrong reason. It now sums
`chains_of(x)` and the top cell: the room is the whole vessel's volume, the solids every cell's.

**The line was told of vessels with no solids.** `capped` was set whenever the swell was cut, and a vessel holding
nothing solid can still have its tilt cut -- by asking for more room than the vessel has at all. So "the solids stay
packed in the pot" could be said of a pot with no solid in it, which is not a warning but a falsehood. The cap now
asks `holds_solid(x)` (the whole column again) before it says anything. The cap itself still applies with no solids
in the vessel, where it reduces to "the swell never exceeds the vessel's own volume"; that is the same rule with
`solids = 0`, and the spec says so.

**Battery's T1, which this stage must not be credited with curing.** Of the thirteen benches a shake stopped on main,
twelve stopped by V2 and battery by T1. I wrote in the sweep's comment that why the cap cures battery "is not
understood, and is said so in the TDD rather than claimed" -- and the TDD, until this paragraph, never mentioned
battery, T1 or the thirteen at all. The claim about my own document was false, which is the same fault as the two
blockers in a smaller place. The reviewer also drew the inference I had not: battery's pots hold no solid, so a cap
reckoned from solids could not have cured anything -- it could only have stopped the spill from happening. The sweep
passes on that because it asks only that no lab stops, never why.

So a case now reads the thing itself (`test_spill.cpp`, "the battery bench holds no solid"): what battery holds that
is solid, whether the solids' line is ever told there, and whether the lab stops.

**Battery's T1 was MASKED by this stage, not cured, and the mask is now gone.** I wrote in the round before this one
that the cap was "a cure of the cause, not a mask over it", and that the tilt had asked battery's pots for more room
than the pots have. Both were false, and the reviewer showed why with the stage's own table: a 250 mL beaker holds
330.39 mL level and 86.21 tilted, so the tilt asks 244 mL of a 330 mL vessel, and a cap drawn at the whole vessel can
never bind there. What bound was the broken room -- read from the top cell, which on a split, layered pot is a sliver
-- so the pot spilled nothing at all and the T1 never came.

With the room read truly (`column_volume`, the column's own) the measurement is this
(`run_stage-1663_cd9994cbe`, every number from the run):

| vessel | to the brim | liquid before | liquid after a shake | solid | the lab |
| --- | --- | --- | --- | --- | --- |
| battery pot1 (split 0.5, 2 layers) | 330.39 mL | 200.59 mL | 102.02 mL | 0 mL | STOPPED, T1 step 1 |
| battery pot2 | 330.39 mL | 200.59 mL | 200.59 mL (the lab had stopped) | 0 mL | -- |
| oil_and_water, the oil | 74.55 mL | 40.03 mL | 25.62 mL | 0 mL | quiet |
| oil_and_water, the water | 330.39 mL | 80.14 mL | 80.14 mL | 0 mL | quiet |

So the spill itself works -- a shake takes 98.57 mL out of pot1 and 14.41 mL of the oil -- and battery alone stops.
**The T1 is older than this stage**: the thirteen-bench sweep of the first round found battery stopping by T1 on main,
before any cap existed. It is a fault in the spill of a split vessel, and this stage neither causes it nor cures it;
what this stage must not do is hide it. Question 1834 asks the inbox whether to record it as a known, owned fault
(my recommendation: Watch's ledger, Chem's kernel) or to diagnose it inside this stage.

**AND WATCH MENDED IT WHILE THIS STAGE WAITED.** Stage 1680 landed on main at 00:01 (`3c2285283`), and the same table,
read again on the merged tip, has no stop left in it (`run_stage-1663` of this branch's last local run, every number
from it):

| vessel | to the brim | liquid before | liquid after a shake | solid | the lab |
| --- | --- | --- | --- | --- | --- |
| battery pot1 (split 0.5, 2 layers) | 330.39 mL | 200.59 mL | 102.02 mL | 0 mL | **quiet** |
| battery pot2 | 330.39 mL | 200.59 mL | 102.02 mL | 0 mL | **quiet** |

Both pots now spill the 98.57 mL the tilt leaves no room for, where before only pot1 got that far and the lab stopped
on it. So battery is back in every sweep of this stage, by name in the thirteen and swept with the rest of the 190, and
the paragraphs above are kept as the history they are: what the stage claimed, what was false in it, and who mended
what. Nothing in the solids' room changed to bring battery back -- the mend is Watch's, in the spill of a layered
vessel -- and this branch's own measurement is the evidence that it holds with the cap on top of it.

**The repro, as it was handed to Watch** (q1834: the inbox's answer was to land the true room, leave battery out by
name, and let Watch mend the T1 as the next kernel stage, since it is a fault a player meets -- which is what happened,
as Stage 1680):

> Open `data/benches/battery.json`, press `s` on `item:pot1` (one press is a second of shaking, at the key's own
> 20 m/s^2), step 120 frames of 1/60 s. The lab stops at step 1: "T1: transfer 12 moves gas out of a cell that is not
> over-full, into one that is not under-full". The pot's liquid goes 200.59 mL to 102.02 mL on the way. The pot is a
> 250 mL beaker, 330.39 mL to the brim, split 0.5 by a porous divider, two layers, no solid.

What tells the split from the layers: oil_and_water's beaker is layered and not split, spills 14.41 mL of its 40.03 mL
of oil, and stays quiet. I read that as "the fault is in the spill of a SPLIT vessel"; **Watch, who owns the mend as
Stage 1680, says it is not the split**, and their word stands over mine here: any spill that takes liquid from under
the top layer stops main the same way, in a step where the air had moved before -- a cup of water under a film of oil
does it with no divider at all. Why oil_and_water stays quiet is then a matter of which layer the tilt takes from, not
of the divider. The diagnosis is theirs; this stage records the repro and leaves it alone.

**What this stage's tests hold, and what is left out of them: nothing.** All thirteen benches that stopped a shake on
main are held to not stopping, battery among them, and oil_and_water beside them; the all-benches case sweeps every
bench and puzzle in the repository with no exclusion at all, and counts the benches the loop REALLY swept rather than
the length of the list it was handed -- Watch asked for that, having seen that a count taken from the same list could
never fail. Battery's own case keeps the two things the solids' room is answerable for (it holds no solid, and the
line is never told of it) and now adds the third: shaking it is quiet. There is no `may_fail` anywhere in the stage.

Watch agreed that their 190-bench sweep's "0 stopped" was not evidence for the cap, and ran it again counting which
vessels were capped and what each held (**run 52181619516**, on `2d25bc6d74` with their own Stage 1680 on it, so
battery is in it and quiet): **190 benches, 1095 vessels shaken at 20 m/s^2, no lab stopped, and 18 vessels capped --
every one of them packed with ice or cubes, and not one without solids told the line.** Their readings, solid / liquid
in mL before the shake:

| where | vessel | solid | liquid |
| --- | --- | --- | --- |
| benches | alum bath, ammine bath | 436.3 each | 60.0 each |
| benches | dew frosted | 138.4 | 15.0 |
| benches | freezing_ideal bath, freezing_point bath | 120.0 each | 15.0 each |
| benches | heating_curve cubes | 21.8 | 0.0 |
| benches | heating_curve ice | 109.1 | 0.0 |
| puzzles | base_leaves, blue_out, clean_chalk, copper_from_blue, first_crystal: bath | 109.1 each | 15.0 each |
| puzzles | both_alone, cold_back, salt_fire: bath | 327.3 each | 100.0 each |
| puzzles | four_clear_cups bath | 654.5 | 200.0 |
| puzzles | no_cold_bath bowl | 120.0 | 15.0 |
| puzzles | water_three_ways bath | 94.3 | 48.4 |

Its two limits, in Watch's words: every vessel of a bench is shaken at once, for one second, and at one strength.

**The share was measured at one speed.** SOLID_ROOM_SHARE was set from the solids' drift in a step on two benches at
1x, where a step is at most 1/60 s, and the longest step grows with the clock's speed. A drift of 1.4e-5 a step would
pass a thousandth at 600x if it grows with the step, and a vessel of solids alone has no brim to absorb what does not
fit -- which is how V2 stopped these benches in the first place. A case now shakes heating_curve and alum at the
clock's fastest speed and holds the lab to not stopping. Measured on this machine at 600x: 3 vessels shaken on
heating_curve, 8 on alum, the lab standing in both.

**What counts as "a vessel was shaken", twice wrong before it was right.** The guard against a press that does nothing
read `tilt` first (a measured run showed it is 0 throughout a shake: a shake is not a tilt of the vessel on the bench),
then `shaken_w_kg` -- which read 0 for every vessel of both benches at 600x and failed the case on the runner. The
reason is in `cmd_shake`: `x.shaken = on && shut(x) ? per_s * m_s * m_s : 0.0`, so the field is the SHUT vessel's
stirring work, and an open vessel's shake becomes `carried_m_s2` instead. Every vessel on these benches is open. The
sign is now the lab's own record, `view().controls` -- "shake" for a stoppered vessel, "carry" for an open one, both
written by that same command. Watch then found the same blind count in the oil_and_water case, where it had skipped
the spill's own check for every vessel and the case passed having asserted nothing: it counts the same way now and
ends with `REQUIRE(judged > 0)`, so a blind count fails loudly instead of passing quietly.

**Three smaller corrections, each a sentence I could not support.** The spare thousandth was explained, in the spec
and in the code, by "ice warms and expands": in this kernel a solid's molar volume is the table's at every
temperature, so warming grows nothing, and the measured growth is matter arriving (water or vapour freezing on, a
salt leaving its solution). The cost of the share was written as "a tenth of a millilitre" where it is 0.44 mL of
alum's 436 mL of ice, as this document and the changelog both already said. And the water-count case still said the
room's air "is where it turns out to go", a claim the same case withdraws thirty lines further down.

**The second review's seven, all taken.** It passed the stage and named seven things, every one of them true:

| What it found | What it is now |
| --- | --- |
| The sweep's title did not say that battery is left out | It said so for a round; now nothing is left out, so the title is `every bench and puzzle, every vessel shaken at once, is quiet` again -- see the mend above |
| The changelog's sweep bullet read as if battery were mended | It named battery as not mended, with its owner; now that Watch has mended it, the bullet says who mended what |
| `docs/ARCHITECTURE.md` said the cap is drawn at `meta.volume` | It says the COLUMN's own volume, less every cell's solids -- the top cell's `volume` was the very fault the first review found |
| A comment said `solid_m3` counts the walls' glass with the solids | It does not (it skips `def.wall`, lab_pouring.cpp:131), and the cap is still right because `volumes_of` skips the walls too (thermo.cpp:59) -- I read both before writing it down |
| `at_rest()` did not list the held-back line's own ease | `held_back_moving()` sits beside `goal_strip_moving()`, so a step that outlasts a frame no longer returns before `ease_held_back` |
| test_shaken's comment claimed the press must leave the vessel shaken, where the checks would pass for a dead key | It reads the "carry" record in `view().controls`, the same sign the other two cases use |
| `swell_room` was worked out for every item on every step, though with no carry the cap cannot bind | It is asked for only where `carry_swell(x)` is above nought |

The one thing it asked for and did not get: a row in `native/tests/known_wrongs.json` for battery's stop. A known-wrong
row is the user's to grant, through the inbox, and Watch's mend was already on a runner, so the exclusion was named in
both titles and in the prose here instead. **It is now needed by nobody**: Stage 1680 landed at 00:01, battery is back
in every sweep of this stage, and this branch's own run measured it quiet. No known-wrong row is asked for, and no
check of this stage is marked as failing.
