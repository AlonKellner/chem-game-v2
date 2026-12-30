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
the beaker 1.53, the foam cup 1.48: 0.8 is the rule I would build. It is one law for every vessel.

**What nature gives (the "shortest in nature" column).** Clanet and Searby (J. Fluid Mech. 510, 145, 2004, "On the glug-glug of
ideal bottles"; abstract read, the full paper not): the emptying time of a vertical bottle, a cylinder of diameter D0 and
length L with a thin-walled hole of diameter d, is Te = Te0 (D0/d)^(5/2), Te0 about 3.0 L / sqrt(g D0) the time of an
unrestricted cylinder (the open tube upside down: a long bubble rising at about 0.35 sqrt(g D) is the same law, 1/0.35 = 2.9;
Davies and Taylor 1950 not read, and the 0.35 is Judge's from memory). The vessels' own sizes (data/glassware.json; liquid
column L = the filled volume over the body's area; the neck's inside diameter for d) give, fully turned over:

| vessel | D0, cm | d, cm | L, cm | nature (fully inverted), s | mine (1 s plan, 150 deg) 99 % out, from the first flow |
| --- | --- | --- | --- | --- | --- |
| beaker 250 | 6.8 | open | 7.6 | 0.3 | 0.75 |
| conical flask | 8.3 | 3.2 | 3.5 | 1.3 | 0.57 |
| round flask | 8.3 | 3.2 | 3.5 | 1.3 | 0.60 |
| bottle 500 | 8.3 | 3.3 | 7.4 | 2.5 | 0.50 |
| crucible | 5.0 | open | 1.2 | 0.1 | 1.03 (0.71 with the turn-on plan) |
| foam cup | 8.1 | open | 3.7 | 0.1 | 0.81 |
| measuring cylinder | 2.6 | open | 15 | 0.9 | 0.67 |
| test tube | 1.2 | open | 11.6 | 1.0 | 0.65 |

(Rough: the formula is for a hole in a flat base; a neck of length 4 to 5 cm and a cone shoulder, as the flasks and the
bottle have, are not that, so these are orders, and the figures are Flow's arithmetic from the abstract's law, to be checked
against the full paper before a line of code.) So: **the cylinder and tube at 150 deg are within nature (0.65 against 0.9 and
1.0, about 30 % faster: the orifice law has no air in it); the bottle (2.5 s) and the flasks (1.3 s) are the cases where the
law as it is pours 2 to 5 times faster than a glugging neck can.** The beaker, crucible and foam cup are open: the law's own
time (the bubble does not limit a wide mouth). If the hand keeps the neck part open by turning less far (as people do),
nature gives no number I have read: Clanet and Searby's law is for the fully inverted bottle; I give none for the partial turn.
The way to one law, no table: a limit on the flow at the neck, the smaller of the orifice law's and the bubble's
0.35 sqrt(g d) times the neck's area (which is Te as above, for the neck as the hole), every vessel the same formula; open
vessels' d is their mouth, so their limit is theirs. With it the bottle's 1 s becomes about 2.5 s and the conical and round
flasks 1.3, so their wholes would be 3.0 and 1.8 s: over the user's 1.5 s by what nature does.

**What the user chooses** (the law does not give it): (A) the orifice law as it is, a turn to 150 deg: every vessel in
1.3 to 1.5 s (the neck vessels 2 to 5 times faster than a bottle can empty); (B) as A, with the neck's air limit above: the
beaker, crucible, foam cup, cylinder and tube still in 1.3 to 1.5 s; the conical and round flasks about 1.8 s, the bottle
about 3.0 s: three vessels over 1.5 s by what air does, and a law that needs its source read in full; (C) no change from
main (2.5 to 3.5 s on the usual vessels, 9.5 s the cylinder). I recommend A with B written as the stage after it
(it is a law to build with its own source and DATA_SOURCES rows; the user's "1.5 s" is in the way of it).

## 3. The rules of the design

1. **One law**: the hand's turn is `tilt(t) * T(vessel)` with `T` = `full_tilt` extended to at most 150 deg; the stream is the pour
   law above; no factor on the flow, no table by vessel.
2. **No film in this stage.** What clings to the wall (and the slow tails of the cylinder and tube) is a later stage's.
3. **The lip's rules** (a lip holds back a puddle for a slow or stopped pour) stay; they hold nothing back from a pour held to its end.
4. **Layer removal**: oil taken off water keeps a window of at least 0.3 s of a let-go in grams and seconds, at 60 and
   45 fps; the puzzles' oil step is the check (puzzle 1; the same probes as 1739).
5. **Solids are not solved by this stage, and the paper says so**: a slurry leaves 0.3 g after 5.7 s (a chalk bed 0.36 g, a
   wet salt and a dry salt nothing), with a 5 s plan and with a 1 s one alike, so the bar "no more left at 1.5 s than today's
   25 s hold plus 0.1 g" is missed by the slurry whatever the hand does. The rule that makes the tail: a bed pours over the
   lip by the same orifice law as a liquid, `p.solids = packed * min(over_brim(brim, turn, l.solid_head), over / step)`
   (`native/game/src/lab_pouring.cpp:4004-4008`), flowing as its head to the 3/2, so its last layer, a thin head over the lip,
   runs ever slower; and the bed waits under its liquid while any liquid runs (line 4004's guard) and keeps what its pores hold
   (`bed_keeps_m3`, line 4018, Stage 1167: a wet bed keeps its liquid's pore share). I have NOT traced which of the three holds
   the slurry's 0.3 g (a trace of the 0.3 g at the last frames is owed before any claim); what mending would take, by the
   same one-law rule: the bed's head-to-the-3/2 tail needs a law of how a heap slumps at its angle of repose (a sourced granular
   flow, Beverloo's or the repose's: its own stage), a hand that turns on until nothing runs (rule above) helps the liquid's
   tail and shortens the bed's by little (probe: slurry 90 % at 1.83 s, 99 % at 4.23 s, last change 5.65, with the 1 s plan).
   Proposed: its own stage, "the bed's last layer", before the user's "last bits" word is called met.
6. **`pour all` leaves 56 to 148 g of a slurry's bed**: a fault in main, not a finding of this stage: it goes to the ledger
   (FINDINGS.md row, dated 2026-12-30, owner Flow, until: its own stage) and is not mended here.
7. **The three slow vessels**: named above; all three go under 1.5 s only by the turn past full tilt (rule 1).
8. **Release windows for "pour 10 g"**: main against new for small, half and nearly all at 60 and 45 fps (to be probed; main's
   figures: 10 %: 2 frames; 50 %: 4 / 3; 95 %: 47 / 35 frames).
9. **Budget**: runs with a biting budget (4 ms) so a faster pour does not skip lab steps.
10. Gentle pouring stays for puzzles 6 and 7: a slow hand still pours slow.

## 4. How it meets 1739 (the let-go's way back)

1739's way back is by accelerations in shares of the full tilt (13 shares/s^2 for the turn, 25 for the hand), so its time from a
share s is 2 sqrt(s / 13): 0.55 s from the full share. Full tilt grows from today's T deg to 150: a share is then more degrees,
so the same 0.55 s is quicker in degrees by 150 / T. Both ways, the figures the user is shown in 1739 (the turn's peak
acceleration, today's at a full-share let-go at 13 shares/s^2 of T):

| vessel (today's T) | keep 0.55 s: peak angular acceleration against today's | keep today's angular acceleration: the way back from the full share |
| --- | --- | --- |
| beaker (88) | x1.71 | 0.72 s |
| conical flask (101) | x1.48 | 0.68 s |
| round flask (105) | x1.43 | 0.66 s |
| bottle (109) | x1.37 | 0.65 s |
| crucible (72) | x2.08 | 0.80 s |
| foam cup (80) | x1.87 | 0.76 s |
| cylinder, tube (90) | x1.67 | 0.72 s |

(The let-go of most pours is not from the full share: the plan's peak share is 0.5 to 1.0, 0.63 for the beaker; there the
way back is 0.44 s at 13 shares/s^2, or 0.57 s at today's angular acceleration.) So the choice is the user's: the way back
at 0.55 s with a turn 1.4 to 2.1 times as sudden as today's, or at 0.65 to 0.8 s with today's. Neither is measured against a
plain press: I give the ratio to today's limits, not a figure against a press; a probe of a plain press at 150 deg needs the
1739 build and is owed if the user wants it. The user's "half a second even" was said for a way back of 1.4 s; 0.55 s is
the half, 0.7 s is not, and I would not choose it for them.

## 5. Open before building
- The still: the fullest and the slowest vessel (a bottle at 149 deg and the crucible) at their furthest turn, with
  coloured liquid, one CPU-rendered picture (`optics_picture`, from a probe build) for the user with the table in five lines.
- The let-go windows (rule 8), main against new, from the probe build.
- The ledger row for `pour all` leaving 56 to 148 g of a slurry's bed: `native/tests/known_wrongs.json` rows are held to a test case, so a row needs a test that holds the fault; there is no such case yet, so it is in this paper and in the stage's TDD until Judge says which ledger (owner Flow, from 2027-01-02).
- Judge's answer on A, B or C; the user's on 1739 first.
