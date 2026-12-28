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
- The hand's arrival is read from its angle (over 45 degrees and changing by under 0.05 degrees a frame: no rest there now, the bar's wait runs with the approach), nothing out before it, and the held smoothness window (limit 10, as before) starts there.
- The layered stream's smoothness (test_ui, "what is in the air falls at the frame's clock") runs at the lab time a frame held at 45 and 60 a second before (1/90 and 1/120 s, the ratio of 2, five fronts and three steps as they were) and at the real 45 and 60 a second, where a frame of a hand's pour holds two lab frames and one fall shows fewer fronts: there four falls are read, their first frames a quarter apart, every step held by itself to the law of its fall (its step grows by g dt^2 a frame, within a quarter; the ratio of 2 a free fall at such a frame breaks, 2.09), and the fronts and steps counted together against main's own 5 and 3 (Judge, on the user's behalf, 2026-12-28: "keep main's counts"); measured 14 fronts and 4 steps at 45, 20 and 9 at 60. What a player sees: the front moves up to 1.76 cm in a frame at 45 a second (the stream falls twice as quick, so its steps are as long as at 22 frames a second before), each step longer than the last by under 0.6 cm: no jump in it (SM1: held by the law, not widened).
- The replay holds exactly the frames played and, for each frame begun with a hand pouring, its other round (test_screen_replay: 2602 = 2061 + 541); the journal's frames are its runs' (seconds, how many, cut) summed.
- The clock's menu says "(its pour: <speed>)" while a hand pours, the one speed the lab runs at; the lab's sound is heard at the player's own speed, not the hand's pace (`sound_speed`, the exchange's cap over it). Neither words nor sound speed has a test of its own yet (left, named in the ask).
- With the steps on their own thread (the Godot host) round two collects round one's batch inside the frame: not measured (no timing runs while the user plays); named in the ask.
- No limit of a smoothness (turning, moving, steepest, the boundary's overshoot, the dish's) is widened; the held bounds read below 10 (5.3 and 5.2 at 60 a second, 9.4 and 9.2 at 45, for the 240 mL bottle: the measurements below).

## The hand-over (Judge, on the user's behalf, 2026-12-28: "the hand's hand-over from the approach to the pour is what a player sees as a jerk, so it is mended, and both limits stay at 10")

The held window (limit 10, from where the hand stands at its pouring place: its angle changes by under 0.05 degrees a frame, frame 29 at 60 a second) read 16.3 deg/s and 15.0 px/s for the 240 mL bottle at the doubled pace (main's own reading 5.2). The plan is a fifth of the way in when it begins (`pour_since = MOVE_SECONDS`), so its first tilt is not where the approach left the vessel and the follower stepped to it. `RAMP_S`: the follower's target is eased from where the vessel stands to the plan's over a quarter of a lab second, rising evenly, so how fast it speeds up has no step there. Measured (new test "where the hand's approach hands over…", frames from the click on, both bottles, 60 and 45 a second): the window reads 5.3 and 5.2 (60), 9.4 and 9.2 (45) for the 240 mL bottle, 1.3 and 1.1, 2.2 and 1.9 for 30 mL, all under 10, the first liquid at frame 30 and 23 (0.5 s, 0.51 s of the screen's: no wait added). Scanned (lab seconds): 0.1 reads 17.2 deg/s at 45 a second (flow steepest 3.8 mL/s of the 96 mL/s peak), 0.15 14.3 (4.0), 0.2 11.6 (4.3), 0.25 9.4 (4.7), 0.3 7.9 (5.0 > 4.8, the limit of the flow's steepness): a longer ease holds the vessel behind the plan and its catch-up (0.25 s) pours the lag back in a burst, so the quarter second is the length between the two limits.

## Windows retimed after a failure (Judge, 2026-12-28)

Stage 1707's case on a rivulet's top (`over the brim: a rivulet's top never steps back…`) judged a flow "rising or level" by three means of 6 frames each, looking back 17 frames. At the doubled pace each mean spanned twice the lab's time, so a short dip of the hand's flow hid in it, and the lab's own first length read thinned in 3 frames by 0.894 % on "even frames at twice the clock", where the check is 0. The windows are now the lab time they were on main, 6 over `HAND_POUR_PACE` frames (3), the look-back with them (8), in all four plans, once; no limit moved (0 stays 0, 2 % stays 2 %). At pace 1 the change is empty (6 over 1 is 6; the case as it stands on main passed Stage 1707's gate and its land). Measured after it (runner, 4.5 s of the lab's clock as the hand pours it): rising frames against 25 over the pace (12.5): even 36, uneven 66, even at twice the clock 19, uneven at twice 42; the lab's first length thinned in 0, 0, 0 and 6 of them, by 0.403 % at most on uneven at twice (limit 2 %); the top turned back in none, its largest move against the flow plainly 0.0089, 0.0019, 0.0229 and 0.0170 px (limit 0.05). The hand's flow around the frames that thinned (uneven at twice, frames 92, 95, 104, 107, 110, 113): each stands after a frame where the flow fell by about 1 % (e.g. 53.23, 52.64, 53.62 mL/s at frames 93 to 95): the hand's own wobble, the cause the 2 % was set for.

## Cases that pass on main without the stage

Each is a case whose counts or waits follow the pace, or that waits for the pour's state: its claim is the same at pace 1.

passes on base: bar boundaries: at a person's pace, a pour's target bar has its lines and no layer outlined (Stage 1658): a retimed guard: it reads a held volume, a geometry or the pour's state, which hold at pace 1 as at the doubled pace; this stage changes its fixture's waits (half a second, the pour's state waited for), not its claim

passes on base: bar target by side: at a person's pace, a pour aimed part way up a layer leaves that share of it, a hand's shake not moving it (Stage 1678): a retimed guard: it reads a held volume, a geometry or the pour's state, which hold at pace 1 as at the doubled pace; this stage changes its fixture's waits (half a second, the pour's state waited for), not its claim

passes on base: bar target by side: at a person's pace, nothing pours with the pointer in the gap between the pairs (Stage 1685): a retimed guard: it reads a held volume, a geometry or the pour's state, which hold at pace 1 as at the doubled pace; this stage changes its fixture's waits (half a second, the pour's state waited for), not its claim

passes on base: bar target by side: at a person's pace, a running pour's bars are a quarter opaque but for the target's line (Stage 1685): a retimed guard: it reads a held volume, a geometry or the pour's state, which hold at pace 1 as at the doubled pace; this stage changes its fixture's waits (half a second, the pour's state waited for), not its claim

passes on base: bar target by side: at a person's pace, a pointer coming late to the layers' column, the top layer having poured meanwhile, aims at what it sees: the line between the layers stands, and half the bottom layer is left (Stage 1693: a guard; main holds it too): a retimed guard: it reads a held volume, a geometry or the pour's state, which hold at pace 1 as at the doubled pace; this stage changes its fixture's waits (half a second, the pour's state waited for), not its claim

passes on base: state: a lab saved with a rivulet running goes on as the unsaved one does, and a save from before Stage 1707 loads and pours on (Stage 1707): the rule it tests landed with Stage 1707 on main; this stage changes only its old-save half (both loads run from the same moment, the review's minor)

passes on base: text player: hold keeps the button down: what is in hand pours by hand while it is held, the longer the more, and a click pours none so; a hold with no time is refused (Stage 1201): its holds are halved with the pace; its claim (the longer the held, the more poured; what went over is told) holds at pace 1 as well

passes on base: pour told: by name, a held pour let go says how much went over and what is left; one that never ran says nothing (Stage 1231): its holds are halved with the pace; its claim (the longer the held, the more poured; what went over is told) holds at pace 1 as well

passes on base: ui: a vessel carried over another is poured by hand: held, it goes to where its lip is over the other's mouth and turns about its lip, and pours once its liquid reaches the lip; let go, it turns back and is in the hand again; the right button's menu sets it upside down (Stage 27, Stage 31): its frame counts follow the pace; its claim holds at pace 1 as well, the counts being waits that pace 1 passes with room (retimed guards of the same claim, not new claims)

passes on base: ui: a hand's pour takes five seconds of the lab's clock from the press whatever is in it: to the pouring place in half a second of the screen's, fast and then slowing as its liquid comes to the lip; then the stream grows smoothly for two and a half seconds, to what empties it in that time, and dies away for two and a half, until nothing comes out; the vessel turns and moves without a jump in its speed, and never back while held; held still, its pour bar's second first (Stage 172, 174, 345): its frame counts follow the pace; its claim holds at pace 1 as well, the counts being waits that pace 1 passes with room (retimed guards of the same claim, not new claims)

passes on base: ui: a pour by hand held still waits the bar's second at the lip, nothing running, then pours all of it; moved to a mark and held there it leaves what the mark reads, the stream stopped (Stage 345): its frame counts follow the pace; its claim holds at pace 1 as well, the counts being waits that pace 1 passes with room (retimed guards of the same claim, not new claims)

passes on base: ui: the pour bar is filled with what is in the bottle, to its volume on the bar, and falls as it pours; its arrows step its target a mark of either bar at a time and start its second again (Stage 381): its frame counts follow the pace; its claim holds at pace 1 as well, the counts being waits that pace 1 passes with room (retimed guards of the same claim, not new claims)

passes on base: ui: a person pours the top of a layered beaker to a mark by its bar: shaking hands keep the target, a correction mid-pour is followed, what is left ends at the mark and the layer under it stays; every invariant held (Stage 345): its frame counts follow the pace; its claim holds at pace 1 as well, the counts being waits that pace 1 passes with room (retimed guards of the same claim, not new claims)

passes on base: ui: a dry powder poured by hand has its bar as a liquid has, its bed as it stands, gaps and all; held still, all of it pours in the plan's five seconds after the bar's second, its stream leaving the lip as a liquid's (Stage 475): its frame counts follow the pace; its claim holds at pace 1 as well, the counts being waits that pace 1 passes with room (retimed guards of the same claim, not new claims)

passes on base: tap held: a beaker carried to the tap and pressed over it goes under its nozzle over frames; its line raised and held still, it fills to it and the tap shuts itself, said once (Stage 1398): its frame counts follow the pace; its claim holds at pace 1 as well (a retimed guard)

## Records

No digest moves (the lab and kernel are untouched; no golden holds a hand's pour at a clock). Sessions' and pace records are the Mac's and the user is playing: none made here.
