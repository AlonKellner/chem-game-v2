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
1000 mL beaker), seconds from the tilt:

| vessel | full tilt | 99 % out at full tilt | 99 % out at 120 deg | at 150 deg | at 170 deg |
| --- | --- | --- | --- | --- | --- |
| beaker | 87.9 | 1.89 | 0.28 | 0.18 | 0.15 |
| conical flask | 101.2 | 2.76 | 0.61 | 0.42 | 0.38 |
| round flask | 104.9 | 2.04 | 0.63 | 0.42 | 0.38 |
| bottle | 109.2 | 1.99 | 1.04 | 0.70 | 0.64 |
| crucible | 72.1 | 1.15 | 0.16 | 0.11 | 0.09 |
| foam cup | 80.2 | 2.79 | 0.27 | 0.18 | 0.14 |
| measuring cylinder | 90.0 | 14.54 | 0.42 | 0.30 | 0.28 |
| test tube | 90.0 | 11.12 | 0.34 | 0.25 | 0.23 |

So at the turn the model stops at (`rate` is a share of full tilt, at most 1) **no vessel pours in 1 s to 99 %** except the
crucible (1.15 s: nearly), and the cylinder and tube take 14.5 and 11 s. Only a turn past full tilt gives the user's
second: at 150 deg all eight are under 0.7 s to 99 %.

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

**What the law allows, vessel by vessel (the shortest whole pour, wait included):** with a turn of up to 150 deg, 1.25 to
1.55 s to the last 1 % on every vessel (the plan's own second is the limit, not the law). Named as over 1.5 s: the crucible
(99 % at 1.55, last change 1.77: its 24 mL are slowed by the lip, not by the turn; a hand's plan of 1 s over a small
quantity asks 22 mL/s, which the lip's rules do not hold back, the tail is a dry lip's puddle) and the foam cup (last
change 1.53). Without the turn past full tilt: seven of eight are over 1.5 s (all but none): the beaker 2.7, conical 2.8,
round 2.6, bottle 2.5, foam cup 3.2, cylinder 8.3, tube not at all.

**The one thing the law does not give.** A model of the air (a bottle filled to the brim with its mouth full of liquid
must let air in; the "glug") is not in our pour law: `over_brim` is an orifice law with no air entry, so at 150 deg a
full narrow vessel would pour as fast as at 90. Turning past full tilt is therefore a new extension, and the user chooses:
(A) turn up to 150 deg, the law as is (the numbers above); (B) as A, but with a floor on narrow mouths from the air
(a cylinder or tube at 150 deg no faster than the air lets it: a sourced law, not built here, would give 3 to 6 s for
them: not a number to promise); (C) keep 90 to 109 deg and give 2.5 to 3 s on the usual vessels and 8 to 9 on the cylinder
(no change). I recommend A, since the rules of the room (a person's hand tips any glass over) allow it, and B
as the later stage that owns the air.

## 3. The rules of the design

1. **One law**: the hand's turn is `tilt(t) * T(vessel)` with `T` = `full_tilt` extended to at most 150 deg; the stream is the pour
   law above; no factor on the flow, no table by vessel.
2. **No film in this stage.** What clings to the wall (and the slow tails of the cylinder and tube) is a later stage's.
3. **The lip's rules** (a lip holds back a puddle for a slow or stopped pour) stay; they hold nothing back from a pour held to its end.
4. **Layer removal**: oil taken off water keeps a window of at least 0.3 s of a let-go in grams and seconds, at 60 and
   45 fps; the puzzles' oil step is the check (puzzle 1; the same probes as 1739).
5. **Solids** keep what a hand pours now: no more left at 1.5 s than today's 25 s hold plus 0.1 g; a miss shows its cause.
6. **`pour all` leaves 56 to 148 g of a slurry's bed**: a fault in main, not a finding of this stage: it goes to the ledger
   (FINDINGS.md row, dated 2026-12-30, owner Flow, until: its own stage) and is not mended here.
7. **The three slow vessels**: named above; all three go under 1.5 s only by the turn past full tilt (rule 1).
8. **Release windows for "pour 10 g"**: main against new for small, half and nearly all at 60 and 45 fps (to be probed; main's
   figures: 10 %: 2 frames; 50 %: 4 / 3; 95 %: 47 / 35 frames).
9. **Budget**: runs with a biting budget (4 ms) so a faster pour does not skip lab steps.
10. Gentle pouring stays for puzzles 6 and 7: a slow hand still pours slow.

## 4. How it meets 1739 (the let-go's way back, 0.55 s)

From 150 deg the let-go has up to 150 / 109 = 1.4 times the way back (bottle) and 150 / 88 = 1.7 times (beaker) of today's.
1739's way back is a time (0.55 s) with accelerations bounded (13 turns/s^2, 25 hand/s^2): at 150 deg the time stays 0.55 s,
the peak speed goes to about 1.7 times, and the peak acceleration to about 1.7 times too, past the limits the user is
being shown in 1739. Either the way back keeps its accelerations and becomes about 0.7 s from 150 deg (my recommendation,
the way back still being "half a second even" to a person), or it keeps 0.55 s and the limits widen; the second is a
widening and is not mine to choose. The numbers are to be made by the build, in the 1739 style (frames, accelerations).

## 5. Open before building
- The still: the fullest and the slowest vessel (a bottle at 149 deg and the crucible) at their furthest turn, with
  coloured liquid, one CPU-rendered picture (`optics_picture`, from a probe build) for the user with the table in five lines.
- The let-go windows (rule 8), main against new, from the probe build.
- Judge's answer on A, B or C; the user's on 1739 first.
