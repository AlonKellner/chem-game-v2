# TDD 941: a flame as one body at the old redraw cost (the follow-up of Stage 648)

GAME_SPEC §12.5 (A flame is one body). The user, 2026-12-23 (question 438: the provisional A stands): Stage 648 lands with
a full redraw about 1 ms dearer, and the stage that wins it back is Torch's very next, its ask showing the redraw at
parity. Nothing moves: the same picture to the bit, no record.

## 1. Phases

| Phase | What | State |
|---|---|---|
| 941.1 | The cause, measured (level 0, the shaders apart) | done |
| 941.2 | The shader rewritten to its old layout, 648's result kept | done |
| 941.3 | The cost (pass-cost, three builds taking turns), the bits (pass-ab), the budgets | done |
| 941.4 | Docs, the ask | in progress |

## 2. The cause

Stage 648 does no more work (the CPU's study: some 2.5 % fewer instructions than its base); the GPU's compiler laid it
out dearer. With the governor off (level 0) 648 against its base: the full redraw +4.5 ms on 26, settled +0.15 to 0.2:
- a field's channel picked by its index (`columns[channel]`): 1.2 to 1.5 ms of the redraw, 0.15 to 0.2 settled; picked
  by a dot product, as before 648, it goes (30.88 to 29.65 ms);
- the flame's parts sampled written out sixteen times a channel wherever `layer_at` is inlined (the beams' copies,
  `slot_does`): about 1.5 ms (`slot_does` 0.8 of it);
- `slot_does` and `beam_shade` reading `body_does`'s rows in a new order: about 0.5 ms;
- the dropped-body counter and the shade's `flame_parts`: about nothing.

## 3. The change (`optics_pixel.glsl` alone)

- `thing_at`, the field's reader, as before 648 (its channel by a dot); `field_columns`, `field_channel`, `field_of` gone;
- `layer_at` is `layer_of(..., bool parted)`: a body's sixteen points and its parts' read in one loop of a length the
  compiler cannot see, so `thing_at` is written out once, not sixteen times a channel;
- the tracer's three places that read only a ray's cover, solid and depth call `layer_bare`, reading no parts;
- `beam_shade` and `slot_does` read their rows in their old order.
Kept: `BODY_VECS` 13, `FLAME_PARTS`, the counter, `flame_parted` / `flame_parts` at their four calls. The same products
summed in the same order: the same bits.

## 4. Its cost

`pass-cost` (the full-air play: magnesium oxide over a Bunsen, its collar open, `PICTURES=0`), three rounds, the three
builds taking turns (a busy machine: compare the rows, not the numbers with 648's TDD):

| build | settled (ms) | full redraw (ms) | worst (ms) |
|---|---|---|---|
| main before 648 (34c487056) | 2.28 / 2.29 / 2.29 | 15.79 / 16.77 / 15.40 (15.99) | 15.12 / 14.88 / 15.38 (15.13) |
| 648 (2863e385e) | 2.50 / 2.42 / 2.47 | 17.52 / 17.31 / 17.44 (17.42) | 17.16 / 17.29 / 17.67 (17.37) |
| 941 (63ee7033b) | 2.30 / 2.27 / 2.30 | 16.89 / 15.15 / 15.51 (15.85) | 13.10 / 15.41 / 16.05 (14.85) |

At parity by the play. With the governor off (`pass_times --plain`, level 0, the same run) a remainder: the full redraw
+0.78 ms on about 26 (26.55 to 27.33), settled +0.1 (in the noise); four more variants did not move it.

**Budgets.** `tools/shader_budget.json` lower (step_pixel written out 404425 to 401317 before main's merge; functions
449 to 448; `layer_at`'s calls 6 to 3). `tools/pass_budget.json`: 648 alone stood 3.5 to 4.7 % over every pass's budget
(ctest `shader_compiles`, 2 % allowed: main's verification on macOS would have failed it after 648's land); after this
stage 1.3 to 2.0 %, the budget recorded again with what is left.

## 5. Tests

The flame, optics, pass_digest, truth3d, ui, soot and shimmer families on the runners (run 51319757174): the dropped
bodies' counter, magnesium oxide at 70 % air dropping no pixel, one body against three. `make pass-ab` against 648:
the same bits (run 51323654466).
