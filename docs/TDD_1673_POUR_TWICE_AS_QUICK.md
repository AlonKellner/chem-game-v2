# TDD 1673: a hand's pour twice as quick (play note 8)

The user's play of 2026-12-27, note 8: "pouring should be twice as fast in all aspects, the waiting period before pouring, and the pouring duration itself". One change in one place (Judge's order): `lab::HAND_POUR_PACE` (lab/ui.hpp), read by `Ui::Impl`.

## What changes

- `clock_speed()`: while a hand pours (`pouring && drag >= 0`) the lab's clock runs `HAND_POUR_PACE` times the (capped) player's speed, as at the speed key. The plan's five seconds, the way back and the flow keep their shape in the lab's seconds.
- `STILL_S` (the bar's second still, the tap's too) is over the pace: 0.5 s. `CHIPS_REST_S` (the chips' rest, the tap's stand hover too) keeps main's 0.3 s (Judge, 2026-12-28: the user asked for the pour's wait to be halved, not the chips').
- Not changed: `MOVE_SECONDS` (the hand's turn and reach; the smoothness limits SM1 hold as they were), the pour law, the kernel, a slow pour by a small tilt (the plan is the same, shorter), the least pour of a drop.

## Why the clock, and why rounds

Halving `POUR_SECONDS` alone made the hand's half-second reach a fifth of the plan: the bottle's flow peaked at 214 mL/s where the plan meant 193 and fell early (31 frames), failing the plan's shape checks. The clock at twice the speed leaves the plan's shape whole.

At twice the clock one frame held two frames' worth of the lab, and the hand's control (`hand_frame`) acted once: a pour to a layer boundary overshot (1.52 g of water in the cup, where 0.5 g is allowed). The Inbox's answer to question 1829 (2026-12-27): while a hand pours, a screen frame is `HAND_POUR_PACE` rounds (`Ui::frame` calls itself that many times with the frame's time over it), each the hand's turn and one lab step of the 1/60 lab second it was, so the hand and the lab go through the sequence they did before, quicker. The limits are the ones they were.

## Tests

- New (test_ui.cpp): a full pour of the 240 mL bottle is all out within 165 frames (2.75 s; measured 158, 2.6 s; limit set after the number, Judge 2026-12-28) of the press; 313 frames before, 158 after (failed first).
- Frame counts of a pour follow the pace (over_brim: the loops, the let-go frame 330 -> 165, and the thresholds `held > 30`, `over > 300`, `pouring > 400`, `poured > 300` over the pace; the user, 2026-12-27, play note 8: "pouring should be twice as fast in all aspects", the same pour in half the frames); the clock's test expects the pace (`took == P * T`); the text player's holds are 1.25 s and 1.75 s (were 2.5, 3.5), 1.5 s (was 3); the waits and holds of test_actions, test_bar_boundaries, test_ui_tap_held, test_puddles halved.
- The hand's arrival is read from where its lip is (within 2 px of where it stands as the first liquid leaves; no rest there now: the bar's wait runs with the approach), nothing out before it, and the held smoothness window (limit 10, as before) starts there.
- The layered stream's smoothness (test_ui, "what is in the air falls at the frame's clock") runs at the lab time a frame held at 45 and 60 a second before (1/90 and 1/120 s, the ratio of 2, five fronts and three steps as they were) and at the real 45 and 60 a second, where a frame of a hand's pour holds two lab frames and one fall shows fewer fronts: there four falls are read, their first frames a quarter apart, every step held by itself to the law of its fall (its step grows by g dt^2 a frame, within a quarter; the ratio of 2 a free fall at such a frame breaks, 2.09), and the fronts and steps counted together against main's own 5 and 3 (Judge, on the user's behalf, 2026-12-28: "keep main's counts"); measured 14 fronts and 4 steps at 45, 20 and 9 at 60. What a player sees: the front moves up to 1.76 cm in a frame at 45 a second (the stream falls twice as quick, so its steps are as long as at 22 frames a second before), each step longer than the last by under 0.6 cm: no jump in it (SM1: held by the law, not widened).
- The replay holds exactly the frames played and, for each frame begun with a hand pouring, its other round (test_screen_replay: 2602 = 2061 + 541); the journal's frames are its runs' (seconds, how many, cut) summed.
- The clock's menu says "(its pour: <speed>)" while a hand pours, the one speed the lab runs at; the lab's sound is heard at the player's own speed, not the hand's pace (`sound_speed`, the exchange's cap over it). Neither words nor sound speed has a test of its own yet (left, named in the ask).
- With the steps on their own thread (the Godot host) round two collects round one's batch inside the frame: not measured (no timing runs while the user plays); named in the ask.
- No limit of a smoothness (turning, moving, steepest, the boundary's overshoot, the dish's) is widened; the held bounds read below 10 (8.9 and 8.2 where measured).

## The hand-over (Judge, on the user's behalf, 2026-12-28: "the hand's hand-over from the approach to the pour is what a player sees as a jerk, so it is mended, and both limits stay at 10")

The held window (limit 10, from where the hand stands at its pouring place: its angle changes by under 0.05 degrees a frame, frame 29 at 60 a second) read 16.3 deg/s and 15.0 px/s for the 240 mL bottle at the doubled pace (main's own reading 5.2). The plan is a fifth of the way in when it begins (`pour_since = MOVE_SECONDS`), so its first tilt is not where the approach left the vessel and the follower stepped to it. `RAMP_S`: the follower's target is eased from where the vessel stands to the plan's over a quarter of a lab second, rising evenly, so how fast it speeds up has no step there. Measured (new test "where the hand's approach hands over…", frames from the click on, both bottles, 60 and 45 a second): the window reads 5.3 and 5.2 (60), 9.4 and 9.2 (45) for the 240 mL bottle, 1.3 and 1.1, 2.2 and 1.9 for 30 mL, all under 10, the first liquid at frame 30 and 23 (0.5 s, 0.51 s of the screen's: no wait added). Scanned (lab seconds): 0.1 reads 17.2 deg/s at 45 a second (flow steepest 3.8 mL/s of the 96 mL/s peak), 0.15 14.3 (4.0), 0.2 11.6 (4.3), 0.25 9.4 (4.7), 0.3 7.9 (5.0 > 4.8, the limit of the flow's steepness): a longer ease holds the vessel behind the plan and its catch-up (0.25 s) pours the lag back in a burst, so the quarter second is the length between the two limits.

## Records

No digest moves (the lab and kernel are untouched; no golden holds a hand's pour at a clock). Sessions' and pace records are the Mac's and the user is playing: none made here.
