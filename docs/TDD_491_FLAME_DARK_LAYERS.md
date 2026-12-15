# TDD 491: a flame's dark path darkens only its own layers

Main's verification failed at 49e053829 (its sanitizers, run 49361484585): `lab_tests.iodine_lab.6` crashed under
ASan, a read in `scene_vec` past the scene's table, from `flame_of_layer` ← `flame_dark` ← `path_without` ←
`step_pixel` (UBSan before it: a vector's offset overflowed).

## Phases

| Phase | What | State |
|---|---|---|
| 0 | The cause | done |
| 1 | The fix; the frames as they were | done |
| 2 | Land (no look: no behaviour changes) | signed off by the user, 2026-12-14 |

## Phase 0: the cause

- A pixel's `Path` holds four layers (`l0`..`l3`) and how many of them are set (`layers`). `path_without` (Stage 314:
  a pixel's path with its moving flame dark, its second colour) darkened all four. A layer past `layers` is never set:
  on the CPU it holds what the stack held. `flame_of_layer` reads its body's form where its glow, haze or gas is over
  none, and a body from what the stack held is past the table.
- So it fails only where the stack holds such numbers: the iodine play's frames under ASan once (49e053829), not again
  on the runners (the same case under ASan on Stage 487's branch, main through 479: passed). The GPU reads the same
  layers (undefined there too); a layer past the count is never shaded, so no picture took them.

## Phase 1: the fix

- `path_without` darkens a layer only under the path's count (`flame_in` already stopped there).
- No pixel changes (`make pass-ab BASE=origin/main`, 228 marks of 13 plays, double and single): the same bits but the
  bench's infrared mark in single precision (28 pixels, none visible, the worst 1.59), the mark that varies between
  runs of one source (TDD 476's Open). The work 1.0004 of main's. The shader budgets written again (`make budgets`).

## Open

- No test makes the stack hold such numbers on purpose: the per-pixel source is not reachable from the tests. ASan's
  run every six hours (Stage 469) is its check.
