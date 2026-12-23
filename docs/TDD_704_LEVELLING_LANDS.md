# TDD 704: what levels a split vessel lands where its density belongs (Stage 704)

GAME_SPEC §6 (Side by side, Stage 112). The sides row of Stage 695's walk (by eye: "in sides, at the lab's 0 s, the split
beaker's clear half turns pale blue at once (20 tiles, 1 frame), where a front should move across it"), given to Sep;
the inbox's question 182 (A, on the user's behalf, 2026-12-22): a stage of its own after 697.

## 1. The cause

A split vessel's two surfaces are brought to one level each step: what stands higher runs across from its topmost
liquid. It went into the other side's topmost liquid whatever its density (`across(from, f.high, t.high, ...)`), not
through the landing the exchange by height uses. The sides beaker opens with 80 g of water on each side, the left's a
1.4 mol/kg copper sulfate standing 0.4 mL higher: its first step sent 0.47 % of the solution (5.3e-4 mol of copper)
into the right's whole 77 mL of water, mixed through it, before the gravity current (its 3.5 mL, its own layer at the
floor, as it should be). Traced by a subagent's instrumented run; `make_room` and diffusion (3e-6 mol) not at fault.

## 2. The fix

The landing (`intrude`'s: merged into a layer alike it, else a layer of its own between the lighter over it and the
denser under it) is a helper, `land`, taken by the levelling as by the exchange. A parcel alike the other side's top
still goes there, as before.

## 3. Tests and records

- `measured: copper sulfate beside water runs under it as a lock exchange's current ... (Stage 112)`: its first step's
  bottom layer now holds the levelling too; less it (0.265 mL), the current is 1.8614 mL against Rotunno et al.'s
  1.8619. New: the water over it holds under 1e-4 of the copper (it held 0.47 %).
- The Daniell cell's (Stage 110: `test_circuit.cpp`): what levels its two sides lands as a thin layer at the other's
  floor, which its rod meets too; the tests read a couple at the rod's largest face (its side's own solution: 1 mol/kg
  zinc's e_eq and Parsons' i0 as before). Stage 420's current at 4 g, as Stage 112's, less the half difference leveled.
- Records: no golden record holds a split vessel (sides, divider and battery have none); `make records` made antacid,
  entropy and nernst again (within resolution; entropy's and nernst's alike Stage 697's, so main's were behind them).
- The walk: sides, divider, battery (below).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 704.1 | The trace, the fix, the test | done |
| 704.2 | SEPARATION.md §9 (the track's handover) | done |
| 704.3 | The gate, the walk, the sign-off | in progress |

- **sides, step 1 (Left to itself), recorded standing at 82.2 by eye, 17 tiles, one frame** (the user's A, q293,
  2026-12-22): the copper's first floor layer on the right comes in one frame. It stands for one stage; Stage 758 grows
  the layer in from nothing (the user: "as the liquid collects at the bottom of the other side, the layer gets
  thicker") and clears the row.
