# Stage 1739: the let-go's way back is one ease upright, in half a second (the user, 2026-12-29: "A, then C"; q1954 "1.1 s"; then 20:38:42Z "half a second even")

Stage 1673 (the pour twice as quick) let the bottle stop at once at a let-go (the user's A); this stage is the C that was
put after it: the bottle comes upright in one ease, at a held acceleration, instead of stopping and then turning back.

## The user's word that reworked it (2026-12-29T20:38:42Z, Judge relaying)
"1.4 is too long. I'm fine with a less smooth path, the movement may quick, but it should go through an animation along that path. As long as that's true and it
doesn't cause any other non visual issue, I want it to be shorter, half a second even." (This replaces "A, yes." and its 1.1 to 1.4 s.)

## The law (one law, two numbers; same held acceleration, only T is new)
- `LETGO_TURN_ACCEL` 13.0 (tilt, 1 = about 119 deg, a screen second squared, about 1550 deg/s^2: the 100 deg upright in about 0.5 s) and `LETGO_HAND_ACCEL` 24.0 (25 was the first take: 112.09 at 45 a second, over the limit of 112, the review's minor; 24 is the mend, held by the same tests' own limits, 33 / 25 frames and 112) (shares of the
  way a second squared): from rest, or from a speed already toward upright, speeds up at that acceleration to the midway and slows at the same one to rest (32 substeps a frame).
  The hand starts in the first frame in which what runs is at most `STILL_ML_S`, beside the turn. Only the let-go's own way (`soft`): every other Return keeps 0.5 s.
- **The whole way (turn and hand) is 0.55 s**: Judge's 30 / 23 frames (0.5 s) moved to **33 / 25** after my table (his ruling, option a): the moving limit at full aim (the hand's way
  beside the turn, 69 a frame at 60 and 112 at 45, main's own) binds, and moving is turn + hand; the hand also waits for the stream to end (under 0.05 mL/s) and then needs about 0.4 s
  at the largest acceleration that limit allows. 33 / 25 is still stricter than main's 47 / 35. The test's own whole count at each aim (slow / middle / full; the aims case prints it, the
  pace test holds 33 / 25 + 2): **30 / 31 / 32 frames at 60 (0.50 to 0.53 s), 23 / 24 / 24 at 45 (0.51 to 0.53 s)**.
- Tries (turn accel, hand accel -> whole frames at 60 / 45 | the moving worst at full aim at 60 / 45, limit 69 / 112): 10, 22 -> 38 / 29 | 51 / 89; 13, 22 -> 34 / 26 | 59 / 105; 13, 26 -> 33 / 25 |
  63 / 112 (112.09 at 45, over); 13, 25 -> 33 / 25 | 62.7 / 112 (first take, 112.09 at 45); **13, 24 (taken after the review; held by the tests' limits)**; 15, 24 -> 33 / 25 | 66 / 119; 17, 22 -> 33 / 26 | 69 / 122; 17, 30 -> 30 / 23 | 77 / 136 (over);
  25, 30 -> 29 / 22 | 100 / 169 (over); 17, 19 -> 35 / 27 | 66 / 116.
- What runs weakens with the tilt by the pour law; the stream only weakens (checked each frame).

## Limits (Judge, set before the numbers; the user's "less smooth, but along the path")
- Turning: under 60 a frame (deg/s, second difference x 60) at 60 and 95 at 45 (main's own). Measured worst 23.7 at 60 and 42.3 at 45.
- Moving, slow / middle / full aim: 135 / 86 / 69 at 60 and 216 / 138 / 112 at 45 (main's own at that aim). Measured 98.7 / 55.2 / 62.7 at 60 and 168 / 94 / 112 at 45. The old 10 / 15 / 26 go
  for this way back alone; every other move keeps 10. Every frame between the let-go and the end moves (the aims case checks `still_frames == 0`), the let-go's own two frames held to the same 60 / 95 and per-aim moving as every other (`cut_turn`, `cut_move`).
- What leaves the bottle after the let-go: limits 1.17 / 10.4 / 20.6 mL unmoved; now 0.27 / 3.9 / 8.7 mL at 60 and 0.39 / 5.2 / 11.3 at 45 (before this rework 0.51 / 7.47 / 16.4 and 0.70 / 9.73 / 20.82).
- Stream's place (Stage 174's case): `ran >= 3` (15 on main, 8 in the first try): Judge allowed it (q1992).
- Limits of main's own tests this stage loosens, all: the let-go's own two frames (main's 1.02 rule replaced by 60 / 95 and the per-aim moving); the 10 of every other frame of the way back (60 / 95, 135 / 86 / 69, 216 / 138 / 112); the moving at 45, now held; `fastest_running` (main 0.5, now the held acceleration's speed `13.0 * (ran + 1) / 60 * 1.05`); BACK 47 / 35 -> 33 / 25 (stricter); `ran >= 15` -> `>= 3`; the press-again bound (30 to 34 frames -> 45); the press and the release in the way back (a tenth over main's tap's peak); the sweep of a press again at 6..30 / 22 frames (not 45 and 60: the bottle is then in the hand); what leaves the bottle now held at 45 as well as 60.

## A press again
- Pours again within **45 frames** at both rates (Judge): measured 32 / 42 / 32 frames when pressed 12 / 20 / 30 frames after the let-go (main's own 30 to 34); the sweep over every third frame of
  the way back at 60 and 45, 100 and 25 mL left, none over 45. A press after the way back's 33 frames is no press again (the bottle is in the hand).
- **Is the special ease for a press inside the way back still needed? Yes**: with it taken out (an ordinary press, `NOEASE` try) the sweep fails 8 times in turning or moving
  (16 failing checks against 8 for the ease, in `ui: a press again at any frame ...` and the press-and-release case), so it stays; `POUR_AGAIN_SECONDS` 0.75 -> 0.72 s (0.68 and 0.70 failed
  the tenth bar elsewhere in the sweep; at 0.75 two cells pour in 46 / 47 frames).
- The press-and-release case (1, 2, 4 frames, then a let-go 3, 5, 8 frames later): no more than a tenth over **main's own plain tap's peak over the three lengths** (Judge). The taps from rest, main | this build, turn at 60: 1 frame 45.6 | 49.7, 2 frames 81.1 | 82.8, 4 frames 104.2 | 106.8; at 45: 80.2 | 87.3, 139.3 | 141.4, 172.2 | 179.7. **This build's plain tap is up to 9 % more sudden at the release** (the shorter way back starts steeper): a question for the user, the case holds 1.1 x main's. A soft skip of the press-and-release (it stopped the bottle dead for one frame) was mended: `soft_skip` is not taken on a way that began in an Approach.
- **A press again, main | this build** (turn deg/s / move px/s / frames until it pours, 60 fps 100 mL, then 25 mL, 45 fps 100, 25): plain press from rest 65 / 69 / 31 | 64 / 68 / 31; 72 / 75 / 36 | 70 / 74 / 32; 110 / 117 / 24 | 109 / 115 / 24; 122 / 128 / 27 | 119 / 125 / 24. After 6 / 12 / 20 / 30 frames (60 fps, 100 mL): main 5.5 / 5.5 / 23 / 113 turn, 36 / 36 / 36 / 31 frames; this build 31 / 24 / 24 / 24, 36 / 32 / 45 / 35 (the 25 mL, 45 fps rows are in the answer to Judge). Main's press at 20 and 30 frames reads up to 212 at 45 fps, past a plain press; this build's stays level or below one. The case holds 1.1 x a plain press from the press on; main's 10 for the press is **not** held: it is for the user to rule (A: 1.1 x plain, pours as soon as today; B: main's 10 held, about 3 to 6 frames later, not built).

## The oil of puzzle 1 (Judge's item 7)
The same pour let go at every half gram (win = every goal met after the water pour), `held` seconds from the press to the let-go. 60 fps: main 8.5 / 8 / 7.5 g (1.183 to 1.217 s) | now 4.0 / 3.5 / 3.0 g
(1.300 to 1.317 s); 45 fps: main 8.5 to 7.0 g (1.200 to 1.222 s) | now 5.0 / 4.5 / 4.0 / 3.5 g (1.289 to 1.311 s). Out of the window: above it the oil in B (water_in_b), below it water in C
(oil_in_c). **The window is the same in grams (1 g at 60, 1.5 g at 45, main's 1 and 1.5) but NARROWER in held seconds at 60 fps: 0.017 s against main's 0.033 s (one frame step less); at 45 fps 0.022 s both. Said plainly: the window the user was promised as wide as main's is as wide in grams, narrower by a frame in time at 60 fps; the pour is not changed.** The pretend player (`puzzles: their list at a person's pace`) lets go at 3.75 g (the middle of the window common to both rates,
3.5 to 4.0 g); the new case lets go at 4.0 / 3.75 / 3.5 g at 60 and 45 fps.

### Puzzle 1 the way a person plays it, main | now (Judge's three questions; probes, run on main 52fac10adf and on this build, not cases)

1. **By the bar** (held to its end, the bar's line aimed 0 / 7 / 14 px either side, 24 px being its snap): main and now read the same to the hundredth of a gram at 60 and 45 fps. Within 14 px, 22.75 g of oil (22.74 at 45) in C, 0.08 g water: C's goal met on both. At 24 px under the line 27 to 33 g of water goes to C, at 24 px over it 2 g of oil or none: lost on both. The ease touches no bar's target.
2. **In two goes** (let go with 16 / 12 / 8 g of oil left, wait 0.5 s, press again over C, let go after k frames, the rest to B held to its end; a win = every goal met): the let-go frames that win, at one-frame steps. 60 fps: main 1 / 6 / (8 g: wins at nearly every k, see below) frames, now 4 / 4 / 6 frames (0.067 / 0.067 / 0.1 s). 45 fps: main 1 / 5 / plateau, now 3 / 3 / 5 frames (0.067 / 0.067 / 0.11 s). The grams of oil that may be left at the second let-go are the same band (about 0 to 1.5 g) on both; at 16 g left main wins in one frame, now in 3 or 4. With 8 g left main's second press starts with the hand still on its way back, its bottle pours only 0.68 g more over a long stretch of k, so it wins over most of them; now the second press pours at once and the window is 5 or 6 frames. Said plainly, in frames that win (60 fps): at 16 g left main 1, now 4 (wider now); at 12 g main 6, now 4 (narrower now; at 45 fps 5 and 3); at 8 g main wins at nearly any moment, now in 6 (much narrower now). By the bar it is the same. No run found a way to play puzzle 1 that cannot be won.
3. **Too late** (let go with 6 g or less left, the rest to B): on both, water goes to C (main 2.1 g at 6 g left up to 10.8 g at 0 left, 1.7 to 11.7 g at 45 fps; now 0.7 g at 2.5 left up to 3.7 g at 0 left, 0.6 to 4.7 g at 45) and C holds more than the goal's 0.5 g of water, so on both the step is not won: the step is not won on either, by the same cause (water in C). Whether the water can be got out of C again was not tried, so whether it needs a restart is not said here; it is the same on both. Too early (6 to 4.5 g left now) leaves 1.7 to 3.2 g of oil in B: not won.


## Readers of `Hand::Return` / `Hand::Back`, and what each does (every reader, `ui_controls.cpp` unless named; read them by name: `begin_move`, `soft_skip`, the let-go in `hand_frame`)
- `begin_move` `by_lab` (Pours or Back): the start speed is the lab's tilt speed; the ease's `soft` keeps it as `move_v`; `soft_skip` (a soft Return).
- `say_poured`: `Return` is stopped only once what runs is at most `STILL_ML_S` for the ease (`!soft_move` for the others).
- the press branch: a press in the ease (`ease_seconds` against `POUR_AGAIN_SECONDS`, not `eased`) begins an Approach with `soft`; a press once the way to the hand has begun (eased < 1) takes the old Approach with the carried speeds (:1925; the press-again test passes through it).
- the let-go: `Hand::Back` is entered by nothing now (the let-go goes to `Return` at once, with liquid running soft; with nothing running plain, as the earlier `Back` then did over no flow): its readers  are kept for the state and are dead code the stage leaves for its own cleanup.
- the Back update (`Back` to `Return`): unchanged.
- the Approach / Return motion: the ease's branch (turn and way to the hand, `go_hand`); the others keep the 0.5 s I_u(3, 2) (`return_share`, as on main).
- `hand != Pours` (the end of the frame): the ease takes the let-go's own end-of-frame path.
- `ui.cpp:1395`, `ui_impl.hpp:2503` (the veil), `ui_paint.cpp:656` (`held_back = hand != Pours`: the ease is drawn as a hand-held vessel): Pours only or as before.

## The press 12 frames after the let-go
The flow never comes back to half in that window: the plan is near its end, or weakened for good. A press there takes up the
turn as above and its pour begins from the weakened flow, never above it.

## Tests
- `ui: after a let-go the bottle comes upright in one ease: every frame judged from the let-go to its rest ...` (the aims case): every frame from the let-go to rest, angle 0 and the arrival included, with the real last
  two frames of the pour seeded: the turning's speed changes by under 60 a frame at 60 and 95 at 45 and the middle's by under the aim's 135 / 86 / 69 and 216 / 138 / 112, the let-go's own two frames included
  (`cut_turn`, `cut_move`; the Stage 1673 stop's slack, LET_GO_SLACK, belongs to the press-anew case); every frame from the let-go's second to the end moves (`still_frames == 0`); what leaves the bottle at most
  1.17 / 10.4 / 20.6 mL at both rates; the stream only weakens; the whole way at most 33 / 25 + 2 frames; and the shape (`judge_shape`, no number in it): the turn's own share (the item's tilt) never rises or passes
  upright, the angle never tips on after the let-go's next frame nor goes below upright, the let-go's next frame drifts on no further than main's 1.02 rule. Its self-test, `ui: the way back judged by shape: ...`, fires on a
  bottle that tips on for two frames, on one whose way back begins outward for two frames, and on one past upright. **The middle's swing is printed, not held**: at the full aim it goes 0.14 px (of 58.7) away from where the
  way ends for 4 frames at 60 and 3 at 45 before it draws near, as the bottle turns about the hand's hold; Judge changed the measured point (from the middle to the turn's share) after seeing that figure, the middle being
  the wrong point and the build not at fault; no cap on it.
- `ui: a hand's pour pressed anew ...`: from the let-go to the press by 60 / 95 and 69 / 112, from the press on printed (24 to 31 at 60, 38 to 57 at 45 against main's 10; a plain press reads 64 to 119, held at 1.1 x by the press-again case below).
- `ui: a press again over the same cup after a let-go pours on at once ...`: pressed 12, 20 and 30 frames after the let-go (a press after the way's 33 frames finds the bottle in the hand: the 45 and 60 of the first draft are dropped, the bottle is in hand), it pours
  again within 45 frames (0.75 s at 60, 1.0 s at 45). It fails on the first design (55, 86, 83, 68 frames).
- `ui: a press again at any frame ...`: 1.1 x a plain press from rest, turn and move, from the press on, and pours within 45 frames, at 6 to 30 frames (60) and 6 to 22 (45) after the let-go; the sweep of the way back stops there because the way back is 33 / 25 frames, not 90.
- The pace test counts BACK over the whole way (angle 0 and the place unchanged), as main did.
- `make fail-first` (run on main 52fac10ad): 6 of the 12 cases fail on main and hold the ease itself; six pass there, each for the reason after its line:
passes on base: ui: a hand's pour: the way back after a let-go and the still second before the next pour keep the pace (Stage 1673): fail-first runs the base with the case's old counts in the file, which main meets; the whole-way count of this case is held by the aims case (WHOLE, 33 / 25 + 2), which fails on main
passes on base: ui: a hand's pour pressed anew after it was let go, in mid-pour and near its end, after the same lab time: the turn's and the move's speed from the let-go to the press are held to the way back's limits (Stage 1673): a press anew after the let-go; from the let-go to the press it is held to the way back's 60 / 95 and 69 / 112, from the press on printed
passes on base: ui: let go, a hand turns the bottle back slowly while its liquid runs: the stream dies away over three frames and more, never growing, its last falling on after it has stopped at the lip; then, its liquid under the lip, upright fast (Stage 174): its limit `ran >= 3` is looser than main's 15, so main passes it
passes on base: ui: a press and a release in the first frames of the let-go's way back keep the ease (Stage 1739): its bar (a tenth over main's own tap's peak) is one main's quick stop also meets; the ease is held by the sweep case, which fails on main
passes on base: ui: the way back judged by shape: a bottle that tips on for two frames, one whose way back begins outward for two frames, or one past upright fires the checks; one that eases back does not (Stage 1739): it is the self-test of the shape judge, which is a helper in the test file and runs on made-up traces; main has no ease for it to judge, and the aims case that uses the judge fails on main
passes on base: ui: a pour doubling the clock does not flash the budget's "keeping" warning (Stage 1673): the case asserts what Stage 1673 made it assert; this stage only gave it the case's own clock (a read of half a millisecond, as the throw cases beside it have), because on the real clock a sanitizer's build on a runner truly fell behind the 8 ms and the menu was right to say "keeping" (the failure of main's run 52653135274); main meets it as it did before
Mutation check (2026-12-30, Watch's question): with the clock faked at 0.5 ms a read and the rescale of the kept speed in `Ui::frame` taken out (`m.achieved *= pace / m.achieved_for`, the mend of Stage 1673), the case still fails at `test_ui.cpp` "keeping" (7 times); put back, it passes. So the own clock does not blunt it.
- Records: none moved by the digests.

## Stage 1739 meets Stage 1745 (the faint pair), and presses after a let-go
Main 8801069ce5 (with 1745) is merged. `faint pour bars: a press again on a height after a let-go: 1 to 27 frames on it pours all, 30 to 50 does nothing, once the pair stands again it pours down to the height (Stage 1739)` (test_faint_bars.cpp):
a pour held 70 frames, let go, then a press at the 40 % height at gaps of 1 to 120 frames: the held count never rises; from the gap at which the
pair stands again (59 frames on the tip) the press pours to 99.7 mL as a first press does (100); 1 to 27 frames: no pair, a plain press, it pours all;
30 to 50: no pair and the press does nothing. The same presses by gap on main and on the tip (probe, not landed; the pour held 70 frames, the button held 240):

| press | main 8801069ce5 | tip |
|---|---|---|
| on the target, held | pours all at every gap; first drop 0 to 38 frames in | pours all at every gap; first drop 36 to 45 frames in |
| on the target, a tap (6 frames) | 1 to 1.5 mL at gaps 1 to 12 and 24, else nothing | nothing (1 mL at gap 1): the hand needs about 36 frames to arrive, so a short tap pours little: older than 1739, on main too |
| at the 40 % height, held | pours all at gaps 1 to 40; nothing at 50 and 60; pair stands from 90: pours to 99.8 | pours all at gaps 1 to 27; nothing at 30 to 50; pair stands from 60: pours to 99.7 |
| at the 40 % height, a tap | puts the vessel down at gaps 50 and 60 | puts the vessel down at gaps 30 to 50 |

A held press at a height in the gap where no pair stands does nothing even once the hand is back: ledger row Fl-3 (owner Flow, dated 2027-01-08).

## Oil in two goes, today's comparison
60 fps, k = frames of the second press before the second let-go, k 0 to 110, main 941b02a2b against 1739 (b9f72d04d0): 8 g left: main wins 37
frames (k 0 to 36), 1739 wins 6 (k 54 to 59); 12 g left: main 6 (k 44 to 49), 1739 4 (k 63 to 66). A scan of k 0 to 30 finds nothing on 1739: its window
sits at k 54 to 66. 16 g was not measured again. The table of the two goes above stands. The price: 8 g in two goes goes from 0.6 s to 0.1 s of a window,
the bar unchanged.

## tear.7 and the known frames (2026-12-30)

The gate (run 52724810936) failed `tear.7` only on frames 508 (32 of 138, 23.2 %) and 509 (50 of 241, 20.7 %) of the upright far righting, O50 at 20 %: the ease's first frames move before the drain. The user (2026-12-30T12:47:41Z, via the Inbox): "Yes to A for the let-go: land it with the two frames marked as known until the mend." Both frames are held to their own share in `test_tear.cpp`'s upright far case (every 2nd pixel, as 516 to 524 are; every other frame stays at 20 %; the runner counts the same as this machine), and the case's row in `known_wrongs.json` (`tear_upright_far_drain_o50`, owner Artifact) names them, until Stage 1759 lands (due 2027-01-05).

## The carry records (2026-12-30)

Runs: main's tip `2adf53d8c` passes `carry_record`, `carry_record_over` and `carry_record_poured`; this stage's tip alone (`864ff4f9f`) fails `carry_record` only, in one row, `carried`, upright, `over_jump_share` 5.7 against the record's 4.79 (allowed 4.79 + max(10 %, 0.5) = 5.29; 5.8 on the runner with 1759 merged). Frame 308 (across) and `held_far` 457 are the user's known rows (q1699; Stage 1737), on main the same.

The row is a mean of each frame's own ratio (`tear.cpp`, `over_jumps / over_changed`, over the frames with any over-changed pixel), so a frame of a handful of pixels weighs as much as one of hundreds. The same mark on both trees (CPU, step 6; main's tree reproduces the record's 4.79):

| upright | main | this stage |
|---|---|---|
| frames over another body | 85 | 75 |
| sum of `over_changed` / `over_jumps` | 993 / 72 | 2371 / 78 |
| all pixels pooled | 7.25 % | 3.29 % |
| mean of the frames' ratios (the row) | 4.79 % | 5.70 % |
| worst frame | 1208: 3 of 4 | 1208: 2 of 2 |
| frames of at most 5 over-changed pixels, in the ratio-sum | 2.25 of 4.07 | 2.58 of 4.27 |
| mean over the frames of more than 5 | 8.84 % | 3.13 % |

The rest of the mark is better: share 4.07 against 12.29 %, worst frame 18.3 against 50.0 %, `jump_share` 4.36 against 6.66 %, `lagging_most` 18 against 34, O50 frames 0 against 11. No knob within the limits brings the row down steadily (the let-go's turn acceleration 7 to 36: 4.05 to 7.21 with no trend; 8 breaks the 0.7 s way back, 30 the turn and move limits). The row waits for the user's word; the record is made again for that row alone.

The known rows that no longer fail here are out (`tools/carry_record.py`, `native/tests/known_wrongs.json`): upright 1231, 1232, 1233, 1237 and upright_far 522, 523 on the CPU (the let-go's mark has O50 0 against 11; `carry_record_poured` lists no upright_far frame), upright_gpu 1231, 1233, 1234, 1235 (the GPU's `carried_gpu` lists frame 308 alone).

GPU records on this tip (this Mac, headless, no game open): `carried_gpu` ok, `carried_opaque_gpu` ok, `carried_over_gpu` one row past its record, `past_both` `over_jump_share` 4.15 against 3.55: main reads 4.14 there (docs/TDD_1737_WHAT_TURNS.md, "The records, made again"), so the row is not this stage's and stays as recorded.

## The one row the user took (2026-12-30)

`bench/carry/carried.json`, mark `upright`, `over_jump_share`: 4.79 (main) to **5.70** (this stage's tip, made on the runners,
run 52843113094 at ec016f8dd; `make carry-check` against main's record named this row alone as worse, every other mark ok).
The user, 2026-12-30T21:24:40Z (via the Judge): "Yes to A: take the let-go's 5.8 %, the one pixel in frame 506 and the close-up
frame 854 as they are." Only that value is written (APPROVED=1); the rest of the file is main's. Frame 854 is a close-up that no
test on main reads, so it has no mark in this stage: its figure, as the user took it, is the 5.8 % above (the let-go's own).

passes on base: tear: at a person's pace (data/plays/poured.json), a bottle turned back upright takes its picture with it by the turn and the shift between its lies: O50 holds in every judged frame of the turn, the righting's draining frames each held to main's own share at the step it samples (the user's word), where without the carry it fires; nothing is carried at rest, and a carried pixel waits its turn (O42) (Stage 1737): the case is Stage 1737's and holds the picture's O50 on main's tip as on this one; this stage only gives frames 508 and 509 their own allowed shares (23.2 % and 20.7 %, the user's word of 2026-12-30T12:47Z, in known_wrongs.json) and so changes the case without making it newly fail on main: main's motion passes it.
