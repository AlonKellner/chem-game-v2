# TDD 353: a layered stream's next colour comes down to the surface by its fall (Stage 353)

The follow-up to Stage 351 (`docs/TDD_351_ODD_CHARGE.md`, Open). After Stage 351's fix, `lab_tests.ui.29` (Stage
208), which follows a layered pour's colour change down its stream frame by frame, saw its last move before the change
lands go 3.60 cm after 1.72 at 60 frames a second (1.45, 1.73, 2.02 before). The user chose (2026-12-09) to land 351
with that frame left out of the check, and to fix the stream in a stage of its own.

**Bit:** the screen alone (GAME_SPEC §13, At the frame's clock). What is drawn in the air in some frames moves; no lab
state, digest or record does.

| Phase | What | Status |
|---|---|---|
| 353.1 | The frame's bits, one by one: where each is drawn and why | Done |
| 353.2 | The bits behind a stretch's first at the frame's clock; GAME_SPEC §13 | Done |
| 353.3 | The Stage 208 check whole again; the gate | Done |
| 353.4 | The user's look and sign-off | Done (2026-12-09) |

## 1. What the frame drew

The stretch's bits printed in the frames before the change lands (1/60 s a frame; the lab's step ran ahead of the
frame by 6.1 ms, `ahead_s()` = −0.0061 s). In the frame of the jump the stream held, oldest first:

| Bit | Left (s ago, the lab's clock) | Lands at (s) | Its colour | Drawn at (s) | Its front (cm along) |
|---|---|---|---|---|---|
| 0 | 0.16299 | 0.16034 | the layer before | 0.16034 (landed) | 10.08 |
| 1 | 0.15466 | 0.16026 | the next layer | **0.16026 (landed)** | **10.08** |
| 2 | 0.14443 | 0.16008 | the next layer | 0.13833 | 7.24 |

Stage 264's `front_s` draws a bit landed when the lab lands it within the step it is ahead of the frame
(0.15466 + 0.0061 ≥ 0.16026). It was meant for a stream's first bit: the bit ahead of it has already landed in the
lab's step and is gone from the air, so the stream drawn at the frame's clock would stop short of its surface for the
frames the step spans. But it was applied to every bit of the stretch. Bit 1, the next layer's first, has bit 0 ahead
of it, still in the air, so it was drawn at the surface too: the next colour's band reached the surface, and the layer
before it was left a band of no length. At the frame's clock, bit 1 left 0.1486 s ago and is about 8.9 cm along.

Before Stage 351 the change came a little earlier or later against the lab's steps, and no bit of the next colour fell
in that window. The jump was the drawing's, whenever the timing put a colour's first bit there.

## 2. The fix

`ui_compose.cpp`'s stretch reads each bit's time in the air by `in_air_s(j)`. For the stretch's first bit (none ahead
of it in the air) that is `front_s`, as Stage 264 has it. For every other bit it is the frame's clock,
`began_s + ahead`. The stream still reaches its surface: its first bit is drawn landed early, from the tail of the bit
behind it. Where the lab's step is behind the frame (`ahead` > 0), `front_s` was the frame's clock already, and nothing
changes.

GAME_SPEC §13 (At the frame's clock) says it.

## 3. Tests

`lab_tests.ui.29` (Stage 208) checks every frame again, to the last before the change lands. At 45 and 60 frames a
second, each move past the shoulder is further than the last and no more than twice as far.

## 4. Records

No lab state moves, so no digest, session or golden record does. What is drawn moves only in a frame where the lab is
ahead of it and a stretch has a bit landing within that step behind another bit still in the air.

## Open

None.
