# TDD 623: iodine and iodide

T-SEP-13, part 6 (`docs/roadmap/SEPARATION.md`; R-SEP-3, R-SEP-6), on Stage 572. The triiodide's share, the last part of
T-SEP-13 (the inbox, on the user's behalf, 2026-12-20: (a) the triiodide's share, then (b) caps and the rotor's loading made
smooth, then (c) gas layers). The experiment's shape the inbox's choice on the user's behalf (question 31): **the textbook's two
funnels**, water and iodide water, the share measured from the first and the constant from the second, the oil's iodine by
difference.

## Phases

| Phase | What | Status |
|---|---|---|
| 623.1 | What exists: shaken, iodine shares by the triiodide already | Done (§1) |
| 623.2 | Across a still boundary: what holds the crossing species | Done (§2) |
| 623.3 | The experiment `triiodide`, strict, by hand, free | §3 |
| 623.4 | Records, docs, the sign-off | §4 |

## 1. Shaken, the share already follows the triiodide

Triiodide's balance (Stage 91: Palmer, Ramette and Mesmer's K = 698 at 25 C) and iodine's share with an oil (Stage 572) are both
fast equilibria in one cell: a shaken funnel, one cell, settles both at once. 50 g of water with 5e-5 mol of iodine under 10 mL
of cyclohexane, shaken, at 20 C:

| Iodide (mol/kg) | Iodine's own share | The oil's per litre over all the water's |
|---|---|---|
| 0 | 59.65 | 59.65 |
| 0.01 | 59.53 | 6.83 |
| 0.05 | 59.41 | 1.44 |
| 0.1 | 59.38 | 0.709 |

The constant the distribution gives at 20 C is some 800, Palmer's 698 carried to 20 C by its heat (−17 kJ/mol). Gate (25 C,
the source's conditions; `test_column.cpp`): the textbook's working on a shaken cell gives K within 8 % of 698 at 0.025, 0.05
and 0.1 M, and the share 1 / (1 + K [I-]) of iodine's own.

## 2. Across a still boundary

Stage 572's crossing (`partners_cross`, `strata.cpp`) moves the liquid Y (iodine) by D A / dz times the poorer side's
concentration per unit of Y's activity times the difference. The water's was its free iodine's alone, kg / (k γ). With iodide,
most of the water's iodine is triiodide, its free iodine some ten to a hundred times less: the crossing slowed by as much, and
iodide water stood nearly still under an oil for hours (0.5 % of the way in an hour, against 4 % with none).

The triiodide gives its iodine up as the free iodine falls (the equilibrium is fast): it is held in proportion to the free
iodine's activity. **A general rule**: for each partner X(aq) -> Y(l), the dissolved species S a fast equilibrium makes of X one to
one, X + B -> S (`Simulation::partners_`'s `holders`, found from the table: triiodide, and starch's iodine), count S's
amount over Y's activity in what the layer holds. What crosses is still X or Y; the triiodide gives the free iodine back by its
own equilibrium.

Still, 20 C, a step of 600 s:

| Iodide | The oil's after an hour, of its end | After two days: the share, of the shaken one |
|---|---|---|
| 0 | 4.2 % | 8.4 of 59.7 (still on its way) |
| 0.01 | 3.6 % (0.5 % before) | 4.59 of 6.83 |
| 0.05 | 8.9 % (0.4 % before) | 1.41 of 1.44 |
| 0.1 | 11.5 % (0.5 % before) | 0.704 of 0.709 |

## 3. The experiment

`triiodide` (`data/benches/triiodide.json`, `data/tutorials/triiodide.json`, on extraction's steps): 10 mL of 0.0200 M
iodine in cyclohexane shaken with 50 mL of water in funnel 1, and with 50 mL of 0.100 M potassium iodide in funnel 2; each water
run off; 25 mL of each titrated with 0.00500 M thiosulfate to starch's end point (some 3 and 35 mL, one fill). Funnel 2's water as the textbook
titrates it: the tap half open to a pale yellow, then the starch, then drop by drop (put in at the start, the starch holds
the iodine firmly and gives it up slowly: the first play's drop-by-drop titration took 1540 s; now 640 s, every mode ok). The report: the
percent the iodide water holds (the prediction), each water's iodine, the share, and K = [I3-] / ([I2][I-]), [I2] the oil's
over the share, the rest triiodide.

## 4. Records

Made on the Mac on the build merged with main (Stage 589), then Stage 610 merged (the shader alone):

| What | Moved |
|---|---|
| Every experiment's digest (104), the sessions (demo, pressure), the schema | none: extraction, iodine_clock and every starch and iodine experiment bit for bit as they were (the holders act only where two liquids share a species a fast balance binds in the water) |
| alum's pace points | re-cut by CPU share (where the pace's parts are cut), its end digest as it was |
| triiodide | new: its golden record (`bench/verify/triiodide.jsonl`, readings), its time (about 23 min: 768 s on the screen, 594 s reading), its pace, its 20 SM1 rows (`bench/smooth/triiodide.json`) |

No reading moved; `make approvals` holds nothing of this stage's; shares pending: none.

**The keys' walk (the train's gate, 2026-12-21).** `verify_keys.triiodide` failed twice over: the keys open a tap a
percent a press, so at 41 % "above 40" held while the step also waited for the pale yellow, and the press on was refused;
and four presses down from 5 % leave 0.9999 %, "below 1", so funnel 1's tap ran on and its oil was in beaker A by the end.
The pale yellow is waited for in a step of its own ("A pale straw yellow", 43 steps), and a tap is shut under half a
percent. The record made again: the report's readings as they were; the steps from 37 on read at their new places; the
strict play 6346 lab steps (5806). SM1's rows from step 37 on are a step later (the same changes).

## Open

- SM1 (the user, 2026-12-20, inbox question 46): triiodide's 28 changes at once recorded (`bench/smooth/triiodide.json`,
  20 rows), the kinds extraction's are. Stage (b), caps made smooth, takes the stoppers' rows (118 and 125 on the eye
  metric) and the starch's blue-black fading at each drop (flask 2, 116): an end point fades over the drop's mixing, not
  at once.
- Titrating the oil itself (its iodine by difference is the report's) is left a free gesture (inbox question 31).
- A slider's values off its grid (the inbox, 2026-12-21): a step by the keys is a click at a float pixel, read back as
  (x - track.x) / track.w, so four presses of a hundredth down from 5 % leave a tap at 0.9999 %, "below 1" yet running.
  The keys' walk of this tutorial passes by its checks (the pale yellow waited for in a step of its own; a tap shut
  under half a percent). Keeping every slider on its grid, keys and clicks alike (D29 holds them alike), moves every
  tap's, valve's and wavelength's value at about 1e-6, so every record and session that clicks one is made again:
  taken to Stage 644's list.
