# TDD 407: the lean pass puts its parts apart

GAME_SPEC §12.3 (the lean pass, a kept beam's parts read apart), §19 (the performance budget, R-GPU-5: 120 fps); the
roadmap's T-GPU-5. TDD 401 §4 left the GPU's group of the census: the experiments whose frames over 8.33 ms are the
pass's, not the CPU's (dumas, fizz, molar volume, thermometer, solubility, charles; and, once composing was fixed,
activity series and ammine). This stage asks what their waiting frames step and takes the part that changes no bit.

## 1. The group's waiting

The census (TDD 401 §4, governed, a player's frames), the waiting mark:

| | frames | over 8.33 ms | mean ms | the CPU's part, ms |
|---|---|---|---|---|
| dumas | 10,196 | 96 % | 16.6 | 3.8 |
| fizz | 13,050 | 74 % | 13.2 | 1.8 |
| molar volume | 12,580 | 70 % | 10.8 | 3.2 |
| thermometer | 11,740 | 70 % | 11.5 | 2.7 |
| solubility | 12,312 | 67 % | 9.5 | 2.6 |
| charles | 9,750 | 75 % | 10.0 | 3.1 |
| activity series (§5 of TDD 401 after) | 8,596 | 84 % | 11.8 | 4.8 |
| ammine (after) | 7,500 | 94 % | 12.0 | 4.3 |

The governor holds a frame's corrections (the parts pass) to its budget of rays; the lean and full passes are outside
it. At a lab step, what changed is stepped again whatever the budget.

## 2. What the full pass steps

`chem_tool study retrace` (every 8th pixel; on the runners), the census play's waiting, a frame. A study's hook (not
kept) recorded which of the lean pass's stubs (Stage 201: whatever traces a ray or reads a wall afresh) each pixel
the full pass stepped met, and whether it traced:

| | full pass | traced | read only: a correction | read only: a correction and the wall |
|---|---|---|---|---|
| dumas | 38.8 | 8.5 | 3.4 | 26.3 |
| fizz | 118.3 | 63.8 | 14.0 | 40.4 |
| molar volume | 81.1 | 41.3 | 26.1 | 13.6 |
| thermometer | 62.0 | 25.6 | 20.9 | 15.5 |
| solubility | 93.6 | 25.8 | 30.0 | 37.8 |
| charles | 120.2 | 66.1 | 36.7 | 17.4 |
| activity series | 7.5 | 0.4 | 0.9 | 6.2 |
| ammine | 90.8 | 64.5 | 12.7 | 13.6 |

A quarter (fizz, charles, ammine) to three quarters (dumas, solubility) of the full pass's pixels trace nothing: they
are there because they take corrections. The lean pass is compiled without `OPTICS_CORRECTIONS_APART` (Stage 221 put
the full pass's parts apart; the lean pass was older), so a correction is read in place in it, and its stub misses.
The wall these pixels read is a band's, read in place (the band's walls are not a kept beam's: Stage 201 keeps a fixed
estimate's), not their fixed estimate's: no record lacked its walls for that. So the full pass stepped them again,
with its tracer's registers, to put in its list what the lean step would have put.

## 3. The change

- The lean passes (`BEAMS_LEAN`, `BEAMS_GROUPS_LEAN`) are compiled with `OPTICS_CORRECTIONS_APART`, and given the
  frame's `apart` as the full pass is: a pixel's band parts (its light and its correction's ray) go in the same list,
  and its history waits for the finishing pass, as a full step's does.
- A lean step that put parts apart and then missed (it traced after all) empties its pending record
  (`lean_leave`: its place -1), which the finishing pass passes by; its parts are read for nothing, and the full pass
  puts its own. On the CPU's frames the lean step's parts are left so (`optics_pixel_host.inc`).
- `LAB_LEAN_APART=0`: the lean pass puts none apart (the frame as before), for timing the two.

The same arithmetic: O36 holds the lean step to the full step value for value, and both now put their parts apart.

The study again, with this (its frames now put parts apart, as the GPU's): the full pass steps only what traces.

| | full pass before | now | traced |
|---|---|---|---|
| dumas | 38.8 | 9.2 | 8.5 |
| fizz | 118.3 | 63.8 | 63.8 |
| molar volume | 81.1 | 41.3 | 41.3 |
| thermometer | 62.0 | 25.6 | 25.6 |
| solubility | 93.6 | 25.8 | 25.8 |
| charles | 120.2 | 66.1 | 66.1 |
| activity series | 7.5 | 0.4 | 0.4 |
| ammine | 90.8 | 64.5 | 64.5 |

## 4. On the GPU

`make pass-times` on the census plays (each pass ended and waited for, the governor off: the passes' own ms), the
tree with `LAB_LEAN_APART=0` and without, turn about, twice (dumas' second turn without the change lost to restarts;
2026-12-11, 00:44 to 02:34). The waiting mark, a frame:

| | passes, ms | lean | full | apart | listed |
|---|---|---|---|---|---|
| dumas | 19.9 → 18.8 | 4.57 → 3.04 | 5.16 → 6.25 | 5.48 → 5.64 | 3,150 → 896 |
| solubility | 15.5, 15.6 → 14.0, 13.9 | 2.50 → 0.96 | 1.06 → 0.51 | 8.5 → 8.0 | 5,666 → 1,600 |
| charles | 12.2, 12.3 → 11.0, 11.0 | 1.86 → 0.85 | 0.86 → 0.44 | 7.1 → 6.6 | 7,505 → 4,080 |

The acting mark: dumas 6.36 → 5.42, charles 6.68 → 6.47, solubility 3.7 → 3.6.

The lean pass gained most: a pixel taking corrections had its bands read in place there, then met the stub at its
first correction and was stepped again in full. Now it reads none of them. The full pass lists a third to a quarter as
many pixels, all of them tracing; in dumas its time rose (5.2 → 6.3 ms) for 896 pixels where it took 3,150.

### 4.1 The full pass's groups

A group of the full pass takes 64 entries of its list, one a lane. Dumas' 896 make 14 groups, nearly all of their
pixels tracing (some 39 of a group's 64, where 11 were among 3,150), and a group runs as long as its slowest lanes.
`LAB_FULL_PER=k` (kept, for timing): a group takes k entries, its other lanes empty. Dumas again, three ways turn about,
twice (2026-12-11, 03:00 to 04:10), the waiting mark:

| | as before (`LAB_LEAN_APART=0`) | this stage | this stage, 16 a group |
|---|---|---|---|
| passes, ms | 20.2, 20.0 | 22.2 (a turn whose restart was 74 ms, against 48), 18.7 | 18.6, 18.3 |
| full pass | 5.24, 5.18 | 6.68, 6.24 | 5.60, 5.40 |

Sixteen a group takes back most of the full pass's rise, some 0.3 ms of the frame: within the turns' spread, and
measured on dumas alone. It stays a knob (§7).

### 4.2 A player's frames

The group's census again with this stage (governed; 2026-12-11, 03:58 to 04:29), against TDD 401's logs: charles'
waiting frames over 8.33 ms 75 → 52 %, dumas' 96 → 87 %; fizz's, molar volume's, thermometer's and solubility's 5 to
10 points more. Those logs are hours apart, and the governor spends what a frame saves on rays (molar volume's waiting
budget 49,000 → 132,000 points). So the four again, turn about with `LAB_LEAN_APART=0`, twice (04:29 to 05:11), mean
ms of a player's frame:

| | waiting, as before | waiting, this stage | acting, as before | acting, this stage |
|---|---|---|---|---|
| solubility | 9.39, 9.00 | 9.16, 8.52 | 6.48, 4.19 | 8.67, 3.47 |
| fizz | 13.71, 12.74 | 14.20, 13.55 | 8.19, 8.59 | 6.93, 6.77 |
| thermometer | 11.03, 11.97 | 11.33, 11.49 | 5.46, 5.46 | 4.84, 4.89 |
| molar volume | 10.23, 10.08 | 9.71, 9.88 | 4.33, 4.08 | 3.72, 3.65 |

The governor's waiting budget moved between turns of one version more than between the versions (solubility 46,000 to
147,000 points; fizz's turns at its ceiling, 300,000, but for one at 132,000, the lowest of fizz's frames). Acting
frames are shorter in three of the four; solubility's scatter, its acting turns 3.5 to 8.7 ms within each version.
Where the budgets match (fizz at its ceiling: 13.71 → 14.20 and 13.55) the waiting is as it was. No player's frame
is longer for this stage; the gain is the passes' own (§4), and the governor turns it into rays.

## 5. Tests

- `test_lean.cpp`, "with the kept beams' parts read apart ... (Stage 407)": the cost play's frames with the parts put
  apart, by the lean pass too, every invocation fresh, against the full pass alone with its parts apart: O36, value for
  value, settled, at a change of colour alone and through the play. At the change of colour, 347 of 545 pixels read
  stepped by the lean pass (219 with its corrections the full pass's); through the play 4,437 (2,304).
- `shader_compiles`: every pass compiled off the GPU (the lean passes now with `OPTICS_CORRECTIONS_APART`).
- `chem_tool study retrace` puts its frames' parts apart and begins each invocation fresh, as the GPU's (its numbers
  in §3 are so; §2's were taken before, without).

## 6. Records

No session's, experiment's or verification's record moves: the per-pixel source and its arithmetic are as they were.

## 7. Open

- What is left in the full pass is what traces: fizz's and charles' and ammine's beams whose rays part, held through a
  change (TDD 401 §2), and the step's change itself.
- **The full pass's groups** (§4.1): with only tracing pixels in its list, 16 entries a group in place of 64 saved some
  0.3 ms of dumas' waiting frame; not taken without more than one experiment's evidence.

## 8. Phases

| Phase | What | State |
|---|---|---|
| 407.1 | What the group's full pass steps, and why (the lean pass's stubs) | done (§2) |
| 407.2 | The lean pass puts its parts apart; O36 with parts apart | done (§3, §5) |
| 407.3 | On the GPU, turn about | done (§4: the waiting mark 1.1 to 1.6 ms shorter; §4.1) |
| 407.4 | The census of the group again; four turn about | done (§4.2: no player's frame longer; acting shorter in three of the four) |
| 407.5 | The user's look | |
