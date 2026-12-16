# TDD 540: a filter's cake keeps what its pores hold

GAME_SPEC §6 (What a drain leaves), §13 (A filter crucible); R-CORE-1. Found by Stages 500, 485 and 515: alum's wait to dry
on the suction ended 70 to 90 s sooner or later with nearly every change to the simulation, its record moved by 160
resolutions and more each time, and its yield by nothing.

## 1. Two answers, and nothing between

Alum played by its script with the room a hair warmer or colder; when the wait ends, lab seconds:

| Room nudged, K | Until now | Now |
|---|---|---|
| 0 | 14,672.0 | 14,791.9 |
| +1e-9 | 14,672.1 | 14,791.9 |
| +1e-5 | 14,762.7 | 14,791.8 |
| +1e-4 | 14,672.4 | 14,791.8 |
| +1e-3 | 14,766.0 | 14,791.4 |
| −1e-3 | 14,759.4 | 14,792.3 |
| +1e-2 | 14,705.3 | 14,787.9 |

Now the wait shortens by 400 s a kelvin, at every size of nudge.

Every cell after every step, two plays side by side: they go together through both washes and part in one step, the last
of the second wash's draining. The crucible's frit passes 0.355 mL a second. The lab cut that to nothing where a step began
with no more liquid than the cake's pores and the frit keep, so the last step ran its whole length, here 1/6 s, whatever was
left to run: up to 0.06 mL out of the pores. Half a step's shift in when the wash began left 3.112 g of ethanol for 3.092 and
0.734 g of water for 0.730, and the last of that water takes 90 s to dry.

Stage 419's survey nudged each experiment by 1e-9 K, which shifts the steps by less than shows; Stage 515's TDD (§6) laid
the wait to that and was wrong.

## 2. The rule

A drain has what it **leaves**: `Edge::keeps`, a volume of its upper cell's liquid. Its step takes at most what stands over
that. A filter crucible's is what its cake keeps: the frit's 0.6 mL and the crystals' pores. The pump's air breaks through
where the cake is within a thousandth of that.

A funnel's paper and a tip's orifice have no such cut: their rates fall to nothing with their liquid's height.

## 3. Tests

- `test_phase.cpp`, "a drain that keeps some leaves just that": 36 mL run off at 6 mL/s down to 5, at steps of 1/240 to 1/3 s,
  to a thousandth, with its share of the salt.
- `test_alum_lab.cpp`, "a cake drained on its suction flask keeps what its pores hold": six washes of 5.00 to 5.05 g leave
  1.27552 to 1.27560 g. Without the rule, 1.2732 to 1.2752 (its steps are shorter than alum's play takes).

## 4. Records

Every golden record is as it was, digest for digest, but the four experiments that filter by suction. **sulfate** and
**gravimetric** move in their digest alone, no reading. Two move beyond their resolution, for the user to approve:

| | What moves most | What the experiment finds |
|---|---|---|
| **alum** (228 resolutions) | its wait to dry ends 119 s later, at 16,588 s for 16,469; its bath has 2.3 g less ice | the yield 79.938 % for 79.941; 11.627 waters a formula for 11.627 |
| **ammine** (15) | its bath has 0.15 g less ice | the yield 75.419 % for 75.420; 25.86 % copper for 25.86 |

The cakes keep all their pores hold, so they dry longer.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | The wait nudged; the step the plays part in, and what decides it | done |
| P2 | The rule, in the kernel, the lab and the save | done |
| P3 | Tests | done |
| P4 | The goldens; records | |
| P5 | The user's look and sign-off | |
