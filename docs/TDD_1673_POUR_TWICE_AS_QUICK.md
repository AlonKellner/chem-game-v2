# TDD 1673: a hand's pour twice as quick (play note 8)

The user's play of 2026-12-27, note 8: "pouring should be twice as fast in all aspects, the waiting period before pouring, and the pouring duration itself". One change in one place (Judge's order): `lab::HAND_POUR_PACE` (lab/ui.hpp), read by `Ui::Impl`.

## What changes

- `clock_speed()`: while a hand pours (`pouring && drag >= 0`) the lab's clock runs `HAND_POUR_PACE` times the (capped) player's speed, as at the speed key. The plan's five seconds, the way back and the flow keep their shape in the lab's seconds.
- `STILL_S` (the bar's second still, the tap's too) and `CHIPS_REST_S` (the chips' rest, the tap's stand hover too) are over the pace: 0.5 s and 0.15 s.
- Not changed: `MOVE_SECONDS` (the hand's turn and reach; the smoothness limits SM1 hold as they were), the pour law, the kernel, a slow pour by a small tilt (the plan is the same, shorter), the least pour of a drop.

## Why the clock, not the plan's seconds

Halving `POUR_SECONDS` alone made the hand's half-second reach a fifth of the plan: the bottle's flow peaked at 214 mL/s where the plan meant 193 and fell early (31 frames), failing the plan's shape checks. The clock at twice the speed leaves the plan's shape whole.

## Tests

- New (test_ui.cpp): a full pour of the 240 mL bottle is all out within 195 frames (3.25 s) of the press; it measured 313 frames before and 158 after (failed first).
- Timings in 12 existing cases follow the pace (frame counts halved where they count lab seconds; the two layered-stream cases run at 1/2x so their frame-by-frame checks see the same steps). One limit is scaled by the pace: the held smoothness bounds `held.turning` and `held.moving` (10 deg/s, px/s per frame) are 10 x the pace, since the same smoothness over half the time changes more per frame (14.0 and 12.8 measured).

## Records

No digest moves (the lab and kernel are untouched; no golden holds a hand's pour at a clock). Sessions' and pace records are the Mac's and the user is playing: none made here.
