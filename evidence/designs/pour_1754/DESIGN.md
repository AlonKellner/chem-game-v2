# Stage 1754: the 1.5 s pour, on paper (Flow, 2026-12-30; nothing built; second cut after Judge's five points)

The user (2026-12-28T19:00:59Z): "the entire pour last 1.5 seconds and not any longer? 0.5 wait for the target to set, and
1 second for the pour itself." So: **0.5 s wait + 1 s of stream = 1.5 s, counted in screen seconds from the press** (the
press is when the hand takes the vessel; the bar's still second is the 0.5 s, `STILL_S = 1/POUR_PACE`; the stream then has
POUR_SECONDS = 5 lab s = 2.5 screen s today, and would have 2 lab s = 1 screen s). Every column below is "seconds from the
press": the stream starts at about 0.52 s on every vessel (that is the wait) and a time of 1.5 is the user's whole.
Probes were run in a probe build off main (not on this branch): `flow-pourprobe`, never landed.

## 1. What main does now (60 fps, vessels about 80 % full of water, hand held to the end)

| vessel | mL | first flow | 90 % out | 99 % out | last change | water left, g |
| --- | --- | --- | --- | --- | --- | --- |
| beaker | 200 | 0.52 | 2.17 | 2.70 | 3.27 | 0.008 |
| conical flask | 200 | 0.55 | 2.17 | 2.80 | 3.45 | 0.002 |
| round flask | 200 | 0.55 | 2.15 | 2.62 | 3.40 | 0.000 |
| bottle | 401 | 0.55 | 2.13 | 2.53 | 3.07 | 0.000 |
| crucible | 24 | 0.58 | 2.22 | 2.72 | 3.05 | 0.028 |
| foam cup | 190 | 0.52 | 2.18 | 3.15 | 4.88 | 0.221 |
| measuring cylinder | 80 | 0.55 | 3.30 | 8.33 | 9.50 | 0.523 |
| test tube | 14 | 0.58 | 2.93 | not in 5 s | 5.30 | 0.231 |

(Of main's 3.05 to 9.5 s, 0.5 is the wait; the stream is 2.5 to 9 s, against the 1 s asked.) Solids (probe, 38 g wet salt,
30 g dry salt, 120 g slurry of chalk in 100 g water, 102 g chalk bed in water; screen seconds from the press): main's 5 s
plan: dry salt 90 % 2.20, 99 % 3.02, last 4.17, left 0.000; wet salt 2.30 / 3.10 / 4.18 / 0.000; slurry 2.77 / 5.72 / last
7.15 / left 0.302 g; chalk bed 2.18 / 3.78 / 5.10 / 0.359 g. With a 1 s plan and no other change: dry salt 1.60 / 2.40 /
3.57; wet salt 2.08 / 2.88 / 3.97; slurry 1.83 / 4.23 / 5.65 / 0.325; chalk bed 1.25 / 2.65 / 3.97 / 0.344: the solids'
tails (the grains' own rules) do not shrink with the hand's plan; they are the "stubborn last bits" of the user's
2026-12-29 word, for the later stage that owns what clings, not this one.

## 2. The law that gives the time (no factor on the flow, no table by vessel)

The hand's pour is `turn(t) = tilt(t) * full_tilt(vessel)`, where `tilt(t)` in 0..1 is `Lab::pour_tilt(ml_s(t))` (the least
tilt at which the vessel's own law lets the planned flow run) and `ml_s(t)` is the plan: a smooth step up over the first
half of the stream and down over the second, whose area is what the player asked for. What runs is the pour law of
`contents::plain_pour`: with the mouth's opening set by the turn, the head h above the lip, flow Q = integral of
sqrt(2 g y) over the opening up to depth h (`over_brim`, an orifice law), `dV/dt = -min(Q(turn, h), over/step)`. Nothing
in this is a vessel table. The time of a pour is then what falls out of the vessel's `full_tilt` (the least turn at which
nothing is held below the lip, by bisection) and how far past it the hand may turn.

Probe 1, the law alone (the tilt set at once and held; 200 mL (24, 190, 80, 14 mL for crucible, foam cup, cylinder, tube) over a
1000 mL beaker), **in the lab's seconds from the tilt. A hand's pour runs the lab's clock twice as fast (HAND_POUR_PACE = 2), so a
screen second is two of these**: the cylinder's 14.54 is 7.3 screen s (main's hand table: 99 % at 8.33, the hand's slow start
making up the 1 s), the tube's 11.12 is 5.6 (main: last change 5.3). That was the disagreement between the two tables: not a
different tail, a different clock. In screen seconds the same column reads:

| vessel | full tilt, deg | 99 % out at full tilt | at 120 deg | at 150 deg | at 170 deg |
| --- | --- | --- | --- | --- | --- |
| beaker | 87.9 | 0.95 | 0.14 | 0.09 | 0.08 |
| conical flask | 101.2 | 1.38 | 0.31 | 0.21 | 0.19 |
| round flask | 104.9 | 1.02 | 0.32 | 0.21 | 0.19 |
| bottle | 109.2 | 1.00 | 0.52 | 0.35 | 0.32 |
| crucible | 72.1 | 0.58 | 0.08 | 0.06 | 0.05 |
| foam cup | 80.2 | 1.40 | 0.14 | 0.09 | 0.07 |
| measuring cylinder | 90.0 | 7.27 | 0.21 | 0.15 | 0.14 |
| test tube | 90.0 | 5.56 | 0.17 | 0.13 | 0.12 |

So at the turn the model stops at (`rate` is a share of full tilt, at most 1) **the usual vessels pour to 99 % in 0.6 to 1.4 s
of stream** (the crucible 0.58, the beaker 0.95, the bottle 1.0, the round flask 1.02, the conical flask and the foam cup 1.4),
and the cylinder and tube take 7.3 and 5.6 s. The cylinder and tube are the two that need a turn past full tilt; at 150 deg
all eight are under 0.4 s to 99 % in the law (the hand's plan, not the law, is then the limit: its 1 s).
With a 1 s hand plan and today's turn the whole hand is slower than the law alone (the plan's slow start and end): 99 % at
1.65 to 2.22 s from the press on the usual vessels (probe 2, last paragraph).

Probe 2, the whole hand (main's hand with a 1 s plan, `full_tilt` read as 150 deg in the probe so the tilt share reaches
past today's; seconds from the press, 60 fps):

| vessel | first flow | 90 % out | 99 % out | 99.9 % out | last change | left, g | peak tilt share of 150 deg |
| --- | --- | --- | --- | --- | --- | --- | --- |
| beaker | 0.52 | 1.12 | 1.27 | 1.32 | 1.37 | 0.000 | 0.63 (94 deg) |
| conical flask | 0.55 | 1.02 | 1.12 | 1.20 | 1.28 | 0.000 | 0.88 (132 deg) |
| round flask | 0.55 | 1.03 | 1.15 | 1.22 | 1.25 | 0.000 | 0.74 (111 deg) |
| bottle | 0.53 | 0.97 | 1.03 | 1.08 | 1.30 | 0.000 | 0.99 (149 deg) |
| crucible | 0.52 | 1.22 | 1.55 | 1.77 | 1.77 | 0.003 | 0.49 (74 deg) |
| foam cup | 0.52 | 1.13 | 1.33 | 1.45 | 1.53 | 0.000 | 0.58 (87 deg) |
| measuring cylinder | 0.55 | 1.05 | 1.22 | 1.32 | 1.37 | 0.000 | 0.66 (99 deg) |
| test tube | 0.57 | 1.05 | 1.22 | 1.32 | 1.32 | 0.000 | 0.64 (96 deg) |

The same with a 1 s plan and the turn kept to today's full tilt (what a 1 s plan does without the extra turn): beaker 99 %
at 1.73, conical 2.05, round 1.70, bottle 1.65, crucible 1.62, foam cup 2.22, cylinder 7.92, tube not in the 5 s (0.25 g
left): the usual vessels end 0.2 to 0.7 s late; the cylinder and tube are far off.

**With the plan "turn on until nothing runs"** (Judge's point 3: the hand keeps turning to full share once the last fifth of
the plan is out and something is still in the vessel; one rule for all, not a table; probe: `PROBE_ON=0.8`, 1 s plan, turn up
to 150 deg), seconds from the press, 60 fps:

| vessel | 99 % out | last change | left, g |
| --- | --- | --- | --- |
| beaker | 1.22 | 1.47 | 0.000 |
| conical flask | 1.15 | 1.33 | 0.000 |
| round flask | 1.18 | 1.33 | 0.000 |
| bottle | 1.03 | 1.30 | 0.000 |
| crucible | 1.23 | 1.33 | 0.000 |
| foam cup | 1.25 | 1.40 | 0.000 |
| measuring cylinder | 1.20 | 1.33 | 0.000 |
| test tube | 1.18 | 1.33 | 0.000 |

All eight end under 1.5 s (the crucible and the foam cup at 1.33 and 1.40 now, from 1.77 and 1.53): the hand that keeps
turning while a puddle still lies there empties what its lip held. Starting it at the plan's end (1.0 instead of 0.8) gives
the beaker 1.53, the foam cup 1.48. **The fifth is by eye of the probe, not derived**: I tried 0.8 and 1.0 only, and 0.8 is the
later of the two that brought the beaker under 1.5 s. A reason for a number (the lip's puddle's time scale) is owed before it is
built; it is one law for every vessel, with one constant.

**What nature gives (the "shortest in nature" column), one clock: screen seconds of the hand's pour.** Source: Clanet and Searby
(J. Fluid Mech. 510, 145, 2004, "On the glug-glug of ideal bottles"). **Only its abstract was read; the full text was not, nor
Davies and Taylor 1950; the 0.35 sqrt(g D) is from memory.** The abstract's law: the emptying time of a vertical bottle, a
cylinder of diameter D0 and length L with a thin-walled hole of diameter d, is Te = Te0 (D0/d)^(5/2), Te0 about
3.0 L / sqrt(g D0) the unrestricted cylinder's (the open tube upside down: a long bubble rising at about 0.35 sqrt(g D),
1/0.35 = 2.9: the same law). These are physical seconds, i.e. the lab's; a hand's pour runs the lab's clock twice as fast, so
on the screen they are halved. Vessel sizes from data/glassware.json; the liquid column L = the filled volume over the body's
area; the neck's inside diameter for d. Fully turned over:

| vessel | D0, cm | d, cm | L, cm | nature, lab s | nature, screen s | mine (1 s plan, 150 deg), screen s, first flow to 99 % out |
| --- | --- | --- | --- | --- | --- | --- |
| beaker 250 | 6.8 | open | 7.6 | 0.3 | 0.15 | 0.75 |
| conical flask | 8.3 | 3.2 | 3.5 | 1.3 | 0.65 | 0.57 |
| round flask | 8.3 | 3.2 | 3.5 | 1.3 | 0.65 | 0.60 |
| bottle 500 | 8.3 | 3.3 | 7.4 | 2.5 | 1.25 | 0.50 |
| crucible | 5.0 | open | 1.2 | 0.1 | 0.05 | 1.03 (0.71 with the turn-on plan) |
| foam cup | 8.1 | open | 3.7 | 0.1 | 0.05 | 0.81 |
| measuring cylinder | 2.6 | open | 15 | 0.9 | 0.45 | 0.67 |
| test tube | 1.2 | open | 11.6 | 1.0 | 0.50 | 0.65 |

(Rough: the formula is for a hole in a flat base; a neck 4 to 5 cm long and a cone shoulder, as the flasks and the bottle
have, are not that. The figures are Flow's arithmetic from the abstract's law, orders, not to be built on.) On one clock: the
law as it is is **a little faster than nature on the flasks (0.57 and 0.60 against 0.65), about 2.5 times faster on the bottle
(0.50 against 1.25)**, and *slower* than the open tubes' bubble on the cylinder and tube (0.67 and 0.65 against 0.45 and 0.50:
the hand's plan, not air, limits them) and than the open wide vessels' (a wide open mouth is not bubble-limited, its own
time is the law's). So an air limit at the neck costs the bottle about 0.75 s more of stream (1.25 for 0.50: whole pour
about 1.8 s from the press, since 1.03 s + 0.75) and no other vessel anything. One law, no table: the flow through a neck is
the smaller of the orifice law's and the bubble's, 0.35 sqrt(g d) times the neck's area (open vessels' d is their mouth).

**What the user chooses**: (A) the orifice law as it is, a turn to 150 deg: all eight in 1.3 to 1.5 s from the press, the bottle
2.5 times quicker than a glugging neck can (nobody else faster than nature); (B) A with the neck's air limit above: the same
for seven vessels, the bottle about 1.8 s: over the user's 1.5 s by 0.3 s, by what air does. B is cheap enough to be this
stage's, **but its law has only an abstract behind it**: before it is built it needs an open full text or a second source,
and its row in DATA_SOURCES (the stage does not build it until it has them); (C) no change from main. I recommend B once
sourced, A until then.

## 3. The rules of the design

1. **One law**: the hand's turn is `tilt(t) * T(vessel)` with `T` = `full_tilt` extended to at most 150 deg; the stream is the pour
   law above; no factor on the flow, no table by vessel.
2. **No film in this stage.** What clings to the wall (and the slow tails of the cylinder and tube) is a later stage's.
3. **The lip's rules** (a lip holds back a puddle for a slow or stopped pour) stay; they hold nothing back from a pour held to its end.
4. **Layer removal**: oil taken off water keeps a window of at least 0.3 s of a let-go in grams and seconds, at 60 and
   45 fps; the puzzles' oil step is the check (puzzle 1; the same probes as 1739).
5. **Solids** (the user's own word, the last bits): traced, by one run with each rule taken out (1 s plan, 150 deg, the turn-on
   plan at 0.8; slurry = 20 g chalk in 100 g water): what is left of the slurry is **water**, not chalk (the chalk is all out).
   - Today's plan and a 1 s plan with today's turn: 0.30 and 0.33 g of water left after 7.15 and 5.65 s: **the lip's puddle**
     (the hand has stopped turning while a film still lies there), the same as the beaker's tail, not a solids' rule: taking
     the bed's pore rule (`bed_keeps_m3`, Stage 1167, line 4018) out changes it by nothing (0.325 g either way).
   - With the turn-on plan: **0.014 g of water left, last change at 1.38 s**, 99 % out at 1.30 s; a chalk bed 0.009 g, wet salt
     0, dry salt 0; with the pore rule out, 0.000 for all four.
   - The other two rules (the bed's own orifice law `over_brim(..., solid_head)`, and the bed waiting under any liquid that
     runs, `lab_pouring.cpp:4004-4008`) taken out change nothing in what is left (0.000 and 0.000; the times by 0.0 to 0.1 s).
   So the 0.3 g was the liquid's, the turn-on plan mends it, and what is left (0.014 g, a bed's pore water) meets the bar (no
   more left than today's hold plus 0.1 g). **The solids need no stage of their own for this tail**; what remains of the user's
   "last bits" is a film on the wall, the stage that owns the film's. (The sweep over the shipped puzzles' solids is below.)

   **Sweep: every solid the shipped puzzles pour** (probe reading data/puzzles: every vessel holding a solid species, 71 distinct
   by glassware, volume and contents; 20 s lab settle, a hand's pour into a 1000 mL beaker, 40 s watched; today's plan against
   the 1 s plan + turn to 150 deg + turn-on at 0.8; seconds from the press, screen). Today: last solid change 1.9 to 8.1 s
   (dry or wet powders 2.7 to 3.4 s; a solid under 20 to 332 g of liquid 3.6 to 8.1 s; an ice bath 8.1 s), 0.2 to 0.8 g of
   liquid left in 12 of them. With the plan: last change 1.0 to 2.4 s, no solid left in 70 of 71, liquid left at most 0.015 g.
   Only the misses of 1.5 s, in full (solid last / liquid last / liquid left, g and s):

   | puzzle, vessel | solid g | liquid g | today | with the plan |
   | --- | --- | --- | --- | --- |
   | four_clear_cups, bath (ice) | 468 | 332 | 8.07 / 8.07 / 0.779 | 1.62 / 1.70 / 0.000 |
   | water_three_ways, bath (ice + salt) | 110 | 47 | 7.38 / 6.02 / 0.296 | 2.38 / 2.38 / 0.015 |
   | salt_fire, cup (0.3 g salt in 40 g) | 0.3 | 40 | 3.85 / 2.87 / 0.000 | 1.62 / 1.57 / 0.000 |
   | sharp_or_deep, rust_1 (0.02 g) | 0.02 | 0 | stays (0.02 g) | stays (0.02 g), same as today |

   The ice baths are over 1.5 s by their size (0.1 to 0.5 kg of ice and water: the vessel's law, not the plan's; 1.6 and 2.4 s).
   The cup of salt_fire is 0.1 s over. The rust grain does not pour today or with the plan (0.02 g held by the vessel's floor:
   the unchanged floor law). **A change the sweep found beside it: bead_hangs, glass (a 0.07 g nylon bead) does not leave
   the vessel today (-1: never inside 40 s) and does with the plan (1.15 s):** if the puzzle's point is that the bead hangs,
   the plan must not free it; to be read in that puzzle's check before the build.
6. **`pour all` leaves 56 to 148 g of a slurry's bed**: a fault in main, not a finding of this stage: it goes to the ledger
   (FINDINGS.md row, dated 2026-12-30, owner Flow, until: its own stage) and is not mended here.
7. **The three slow vessels**: named above; all three go under 1.5 s only by the turn past full tilt (rule 1).
8. **Release windows for "pour 10 g"**: main against new for small, half and nearly all at 60 and 45 fps (to be probed; main's
   figures: 10 %: 2 frames; 50 %: 4 / 3; 95 %: 47 / 35 frames).
9. **Budget**: runs with a biting budget (4 ms) so a faster pour does not skip lab steps.
10. Gentle pouring stays for puzzles 6 and 7: a slow hand still pours slow.

## 4. How it meets 1739 (the let-go's way back): measured, 1739's build merged into a probe, the hand's pour from the press held 0.8 s, then let go; turn up to 150 deg, the 1 s plan with the turn-on

The way back is 1739's: by accelerations in shares of the full tilt (13 shares/s^2 for the turn, 25 for the hand), so its time
from a share s is 2 sqrt(s / 13). With the full tilt grown to 150 deg a share is more degrees. Measured per vessel at a
let-go 0.8 s after the press (the plan's peak): the way back's length and its peak turning acceleration (deg/s^2, second
difference at 60 fps from the let-go), beside the press's own tilting in (the same measure from the press to the let-go):

| vessel | let go at (deg) | way back at 0.55 s's accelerations | at 0.7 s's (accelerations x0.617) | the press's own tilting in, peak |
| --- | --- | --- | --- | --- |
| beaker | 78 | 0.37 s, 5365 | 0.47 s, 5365 | 1647 |
| conical flask | 109 | 0.43 s, 2409 | 0.57 s, 2409 | 2810 |
| round flask | 110 | 0.45 s, 2707 | 0.57 s, 2707 | 2794 |
| bottle | 138 | 0.50 s, 1954 | 0.63 s, 1204 | 4973 |
| crucible | 38 | 0.25 s, 6734 | 0.32 s, 6734 | 1146 |
| foam cup | 67 | 0.33 s, 6804 | 0.43 s, 6804 | 1877 |
| measuring cylinder | 96 | 0.42 s, 1952 | 0.52 s, 1206 | 2956 |
| test tube | 94 | 0.40 s, 1950 | 0.52 s, 1229 | 2919 |

Read: where the let-go falls while the hand is still turning fast (the beaker, crucible and foam cup, let go at 38 to 78 deg,
early in the plan's rise), the peak is the same at both settings (5365, 6734, 6804): it is not the ease, it is the frame of the
let-go itself, 3 to 6 times the press's own tilting in. That is a finding for 1739's sibling, not a thing the way back's
setting changes: the ease starts from the speed the plan had and 1739 holds that. Where it falls late (the flasks, bottle,
cylinder, tube: 94 to 138 deg), the way back is at or under the press's own (1954 against 4973 for the bottle), and the 0.7 s
setting takes the bottle, cylinder and tube from about 1950 to 1200. So: **0.55 s is the half second the user asked for and
is no more sudden than a press for five of eight vessels; at 0.7 s the three that follow it are gentler; the let-go's own frame
(the three early ones) is the same at both and is not the way back's.** The user chooses between 0.55 and 0.7 s; I do not.
(One let-go time, 0.8 s; one measure. A sweep of let-go times is owed before the number is read as a limit.)

## 5. Open before building
- The still: the fullest and the slowest vessel (a bottle at 149 deg and the crucible) at their furthest turn, with
  coloured liquid, one CPU-rendered picture (`optics_picture`, from a probe build) for the user with the table in five lines.
- The let-go windows (rule 8), main against new, from the probe build.
- The ledger row for `pour all` leaving 56 to 148 g of a slurry's bed is Fl-1 in the findings ledger (review/FINDINGS.md), owner Flow, dated 2027-01-05; its failing test goes with a solids' stage, if the user wants one.
- Judge's answer on A, B or C; the user's on 1739 first.


## The let-go windows, puzzle 1's oil (probe: the 1739 case taken at every half gram)

The oil poured off the water (puzzle 1), let go with k g left in the beaker, a win = every goal met after the water pour. On
the 1739 tip with today's plan: 60 fps 3.0 to 4.0 g, 45 fps 3.5 to 5.0 g (the figures of TDD_1739: main 7.5 to 8.5 / 7.0 to 8.5).
**WITHDRAWN (2026-12-30): the claim "2.5 to 4.0 g" for 1754's plan was a stale read.** Re-run, 1754's plan (150 deg, 2 lab s, turn-on at 0.8) has no winning frame at 60 or 45 fps (section 6).
The half pour with the bead (puzzle 30) is Fl-2 in the findings ledger: main and plan lose the bead at the same moment.

## 6. Round five (2026-12-30): the bar is the way; the stream's level flow, measured against main and the plan as first drawn

**The bar is the way: the law must reach the line the bar sets, whatever else it does.** The goal's margin (water 0.5 g or
less in C) is what the pour is held to; main reaches the line with 0.077 g. Everything below is measured in a probe build
(`flow-pourprobe`, never landed), 150 deg turn, `POUR_SECONDS` 2 lab s (1 s on the screen's clock), at 60 and 45 fps.

**The clock.** S and the end tau are in LAB seconds; a hand's pour runs the lab at twice the screen's clock (`POUR_PACE`).
S = 1.05 lab s is 0.525 s of screen time for the mean stream; the rise of the tilt and the tail add the rest, which is why the
measured pour ends at 1.4 to 2.2 s. Every time below is in the screen's seconds from the press (stream starts about 0.52 s).
End tau 0.25 / 0.3 / 0.4 lab s = 0.125 / 0.15 / 0.2 s of the screen's clock.

**The law ("level flow").** demand = min( what was to pour when the stream began / S , what is left above the line / tau_end ), 0
once the line is reached. "What was to pour" is down to the bar's line, or all that is held when no bar. S = 1.05 for all vessels
(no table by vessel). Earlier forms, withdrawn: the last-share law (the last fifth of a 29 mL pour at 350 mL/s is 17 ms, the
hand turns back only at the let-go acceleration: all the water went, 33.6 g at 60 fps) and plain rem/tau (0.25: crucible 1.77 s,
bar 0.446 g, no let-go window; 0.4: 1 window frame, crucible 2.4 s, only about 4 of 8 vessels under 1.5 s).

| | main | plan as first drawn (1 s, 150 deg, turn-on) | level, end tau 0.25 | level, 0.3 (0.15 s) | level, 0.4 |
|---|---|---|---|---|---|
| water in C, worst of the five aims, 60 / 45 fps (limit 0.5 g) | 0.077 / 0.077 | 1.10 / 1.10 (fails) | 0.23 / 0.27 | 0.077 / 0.077 | 0.001 / 0.001 |
| plain water pour, 44.05 g asked, clear of a snap (60 / 45 fps) | 44.25 / 44.26 | 44.98 / 44.87 | 44.13 / 44.12 | 43.98 / 44.01 | 43.94 / 43.94 |
| puzzle 1's oil window, winning held frames, 60 / 45 fps | 2 / 2 | 0 / 0 | 2 / 1 | 2 / 1 | 2 / 1 |
| beaker (60 fps; 45 in brackets) | 3.27 (3.29) | 1.47 (1.40) | 1.75 (1.73) | 1.87 (1.84) | 2.18 (2.20) |
| conical flask | 3.45 (3.40) | 1.33 (1.31) | 1.53 (1.53) | 1.55 (1.58) | 1.65 (1.64) |
| round flask | 3.40 (3.38) | 1.33 (1.29) | 1.57 (1.58) | 1.62 (1.62) | 1.87 (1.89) |
| bottle | 3.07 (3.20) | 1.30 (1.18) | 1.43 (1.44) | 1.47 (1.49) | 1.55 (1.56) |
| crucible | 3.05 (3.04) | 1.33 (1.36) | 2.08 (2.09) | 2.22 (2.69) | 2.57 (2.80) |
| foam cup | 4.88 (4.96) | 1.40 (1.42) | 2.00 (2.00) | 2.22 (2.20) | 2.52 (2.51) |
| measuring cylinder | 9.50 (9.56) | 1.33 (1.36) | 1.75 (1.80) | 1.73 (1.78) | 1.95 (1.96) |
| test tube | 5.30 (5.29) | 1.33 (1.27) | 1.65 (1.64) | 1.92 (1.93) | 1.85 (1.84) |

(the time of the last change of what is held; main's pours last 3 to 9.5 s; the oil window frames are the held-frame counts
from the press, main at 60 / 45 fps: 78 and 79 / 58 and 59; the level law at 51 and 52 / 39)

The plain water pour (an aim 40 px under the line, 44.05 mL asked) is reached by every variant to within 1 g; deeper aims (88
and 132 mL asked) reach the whole 50 g of water in the beaker in all (the bar's top is the vessel's own contents).

**Calm.** The tilt is traced frame by frame for all eight vessels (end tau 0.1, the calibration run; two rounds a frame, so the
printed value repeats): one rise, one peak, one fall for the beaker (0.425 to 0.667, down to 0.587), the same for the others; the
crucible's tilt rises steadily 0.145 to 0.55 with no turning back; at the very last 4 samples it ripples by 0.017 (the stop). No turning back
and forth otherwise.

**What I would take: level flow, S = 1.05, end tau 0.3 lab s (0.15 s of the screen's clock).** It keeps the bar exactly where main has it (0.077 g,
the same at both rates), the plain water pour within 0.1 g, the let-go window (two frames at 60, one at 45, against main's two at both), and it brings the
eight vessels from 3.05 to 9.5 s on main to 1.47 to 2.22 s (60 fps; the crucible 2.69 s at 45). It does not reach 1.5 s on seven of the eight: the plan as
first drawn does (1.30 to 1.47 s) but loses the bar (1.10 g) and the whole window. End tau 0.25 gives 0.1 s on most, 2.08 at the crucible, with the bar at 0.23 / 0.27 g
(half of the 0.5 g limit used). The crucible and the foam cup (2.0 to 2.2 s) are the tail's: their tilt rises slowly (a wide, shallow vessel pours at a low tilt for a long time).
A shorter 1.5 s for them would need either the tilt's rise itself quicker or the bar's margin spent; neither is in this paper.

**What is not measured:** the tap's way into this pour (the first stream's rise under 1739's let-go); the hint (two sentences at most) and the goal's margin
(the water limit 0.5 g to what the user chooses) are Judge's to decide.
