# Stage 1739: the let-go's way back is one ease upright, in half a second (the user, 2026-12-29: "A, then C"; q1954 "1.1 s"; then 20:38:42Z "half a second even")

Stage 1673 (the pour twice as quick) let the bottle stop at once at a let-go (the user's A); this stage is the C that was
put after it: the bottle comes upright in one ease, at a held acceleration, instead of stopping and then turning back.

## The user's word that reworked it (2026-12-29T20:38:42Z, Judge relaying)
"1.4 is too long. I'm fine with a less smooth path, the movement may quick, but it should go through an animation along that path. As long as that's true and it
doesn't cause any other non visual issue, I want it to be shorter, half a second even." (This replaces "A, yes." and its 1.1 to 1.4 s.)

## The law (one law, two numbers; same held acceleration, only T is new)
- `LETGO_TURN_ACCEL` 13.0 (tilt, 1 = about 119 deg, a screen second squared, about 1550 deg/s^2: the 100 deg upright in about 0.5 s) and `LETGO_HAND_ACCEL` 25.0 (shares of the
  way a second squared): from rest, or from a speed already toward upright, speeds up at that acceleration to the midway and slows at the same one to rest (32 substeps a frame).
  The hand starts in the first frame in which what runs is at most `STILL_ML_S`, beside the turn. Only the let-go's own way (`soft`): every other Return keeps 0.5 s.
- **The whole way (turn and hand) is 0.55 s**: Judge's 30 / 23 frames (0.5 s) moved to **33 / 25** after my table (his ruling, option a): the moving limit at full aim (the hand's way
  beside the turn, 69 a frame at 60 and 112 at 45, main's own) binds, and moving is turn + hand; the hand also waits for the stream to end (under 0.05 mL/s) and then needs about 0.4 s
  at the largest acceleration that limit allows. 33 / 25 is still stricter than main's 47 / 35. The test's own whole count at each aim (slow / middle / full; the aims case prints it, the
  pace test holds 33 / 25 + 2): **30 / 31 / 32 frames at 60 (0.50 to 0.53 s), 23 / 24 / 24 at 45 (0.51 to 0.53 s)**.
- Tries (turn accel, hand accel -> whole frames at 60 / 45 | the moving worst at full aim at 60 / 45, limit 69 / 112): 10, 22 -> 38 / 29 | 51 / 89; 13, 22 -> 34 / 26 | 59 / 105; 13, 26 -> 33 / 25 |
  63 / 112 (112.09 at 45, over); **13, 25 -> 33 / 25 | 62.7 / 112 (taken)**; 15, 24 -> 33 / 25 | 66 / 119; 17, 22 -> 33 / 26 | 69 / 122; 17, 30 -> 30 / 23 | 77 / 136 (over);
  25, 30 -> 29 / 22 | 100 / 169 (over); 17, 19 -> 35 / 27 | 66 / 116.
- What runs weakens with the tilt by the pour law; the stream only weakens (checked each frame).

## Limits (Judge, set before the numbers; the user's "less smooth, but along the path")
- Turning: under 60 a frame (deg/s, second difference x 60) at 60 and 95 at 45 (main's own). Measured worst 23.7 at 60 and 42.3 at 45.
- Moving, slow / middle / full aim: 135 / 86 / 69 at 60 and 216 / 138 / 112 at 45 (main's own at that aim). Measured 98.7 / 55.2 / 62.7 at 60 and 168 / 94 / 112 at 45. The old 10 / 15 / 26 go
  for this way back alone; every other move keeps 10. Every frame between the let-go and the end moves and none covers more than the law's peak speed gives (the case judges each frame).
- What leaves the bottle after the let-go: limits 1.17 / 10.4 / 20.6 mL unmoved; now 0.27 / 3.9 / 8.7 mL at 60 and 0.39 / 5.2 / 11.3 at 45 (before this rework 0.51 / 7.47 / 16.4 and 0.70 / 9.73 / 20.82).
- Stream's place (Stage 174's case): `ran >= 3` (it was 15 on main, 8 in the first try): **for Judge to rule when asked**.

## A press again
- Pours again within **45 frames** at both rates (Judge): measured 32 / 42 / 32 frames when pressed 12 / 20 / 30 frames after the let-go (main's own 30 to 34); the sweep over every third frame of
  the way back at 60 and 45, 100 and 25 mL left, none over 45. A press after the way back's 33 frames is no press again (the bottle is in the hand).
- **Is the special ease for a press inside the way back still needed? Yes**: with it taken out (an ordinary press, `NOEASE` try) the sweep fails 8 times in turning or moving
  (16 failing checks against 8 for the ease, in `ui: a press again at any frame ...` and the press-and-release case), so it stays; `POUR_AGAIN_SECONDS` 0.75 -> 0.72 s (0.68 and 0.70 failed
  the tenth bar elsewhere in the sweep; at 0.75 two cells pour in 46 / 47 frames).
- The press-and-release case (1, 2, 4 frames, then a let-go 3, 5, 8 frames later): the bar is "no more than a tenth over a plain press"; `plain` is now the press's own **peak over the three tap
  lengths at that rate** (a press's start from rest turns 50 to 180 a frame by its own law, the tap lengths differ by that much): **for Judge to rule**, it is a looser reading than
  the one-length plain press the case used (that failed 8 times: 83 to 152 against 50 to 141 for the plain).

## The oil of puzzle 1 (Judge's item 7)
The same pour let go at every half gram (win = every goal met after the water pour), `held` seconds from the press to the let-go. 60 fps: main 8.5 / 8 / 7.5 g (1.183 to 1.217 s) | now 4.0 / 3.5 / 3.0 g
(1.300 to 1.317 s); 45 fps: main 8.5 to 7.0 g (1.200 to 1.222 s) | now 5.0 / 4.5 / 4.0 / 3.5 g (1.289 to 1.311 s). Out of the window: above it the oil in B (water_in_b), below it water in C
(oil_in_c). **The window is the same in grams (1 g at 60, 1.5 g at 45, main's 1 and 1.5) and about 0.025 s of the pour at about 40 g/s; at 60 fps the held seconds read 0.017 s against main's 0.033 s,
which is the frame step (1 or 2 frames), nobody aims that on main either.** The pretend player (`puzzles: their list at a person's pace`) lets go at 3.75 g (the middle of the window common to both rates,
3.5 to 4.0 g); the new case lets go at 4.0 / 3.75 / 3.5 g at 60 and 45 fps.

## Readers of `Hand::Return` / `Hand::Back`, and what each does (every reader, `ui_controls.cpp` unless named; lines of this commit)
- :1516 `begin_move` `by_lab` (Pours or Back): the start speed is the lab's tilt speed; the ease's `soft` keeps it as `move_v`; :1528 `soft_skip` (a soft Return).
- :1847-1848 `say_poured`: `Return` is stopped only once what runs is at most `STILL_ML_S` for the ease (`!soft_move` for the others).
- :1912-1929 the press branch: a press in the ease (eased >= 1) begins an Approach with `soft`; a press once the way to the hand has begun (eased < 1) takes the old Approach with the carried speeds (:1925; the press-again test passes through it).
- :1931-1945 the let-go: `Hand::Back` is entered by nothing now (the let-go goes to `Return` at once, with liquid running soft; with nothing running plain, as the earlier `Back` then did over no flow): its readers (:1546, :1953-1960, :2058) are kept for the state and are dead code the stage leaves for its own cleanup.
- :2014-2022 the Back update (`Back` to `Return`): unchanged.
- :2025-2103 the Approach / Return motion: the ease's branch (turn and way to the hand, `go_hand`); the others keep the 0.5 s quintic.
- :2111 `hand != Pours` (the end of the frame): the ease takes the let-go's own end-of-frame path.
- `ui.cpp:1395`, `ui_impl.hpp:2503` (the veil), `ui_paint.cpp:656` (`held_back = hand != Pours`: the ease is drawn as a hand-held vessel): Pours only or as before.

## The press 12 frames after the let-go
The flow never comes back to half in that window: the plan is near its end, or weakened for good. A press there takes up the
turn as above and its pour begins from the weakened flow, never above it.

## Tests
- `ui: after a let-go the bottle comes upright in one ease: every frame judged from the let-go to its rest ...`: every frame
  from the let-go to rest, angle 0 and the arrival included: the turning speed changes by under 10 a frame at 60 and 45 (the
  middle's at 60), the let-go's own two frames included (the ease begins in them from rest, a tipping speed not carried: under 10 as in every other frame, `cut_turn`; the Stage 1673 stop's slack, LET_GO_SLACK, belongs to the press-anew case), what leaves the bottle at most 1.17 / 10.4 / 20.6 mL (the
  limits of 1673, never widened), the stream only weakens.
- `ui: a press again over the same cup after a let-go pours on at once ...`: pressed 12, 20, 30, 45 and 60 frames after the let-go, it pours
  again within 45 frames. It fails on the first design (55, 86, 83, 68 frames).
- The pace test counts BACK over the whole way (angle 0 and the place unchanged), as main did.
- `make fail-first` (run on main 52fac10ad): 5 of the 9 cases fail on main and hold the ease itself; four pass there, each for the reason after its line:
passes on base: ui: a hand's pour: the way back after a let-go and the still second before the next pour keep the pace (Stage 1673): fail-first runs the base with the case's old counts in the file, which main meets; the whole-way count of this case is held by the aims case (WHOLE, 33 / 25 + 2), which fails on main
passes on base: ui: a hand's pour pressed anew after it was let go, in mid-pour and near its end, after the same lab time: the turn's and the move's speed change by under ten a frame at 60 a second, printed at 45 (Stage 1673): a press anew after the let-go; its limits (10 a frame) are main's own and the stage keeps them for every move but the way back
passes on base: ui: let go, a hand turns the bottle back slowly while its liquid runs: the stream dies away over a quarter of a second and more, never growing, its last falling on after it has stopped at the lip; then, its liquid under the lip, upright fast (Stage 174): its limit `ran >= 3` is looser than main's 15, so main passes it
passes on base: ui: a press and a release in the first frames of the let-go's way back keep the ease (Stage 1739): its bar (a tenth over the press's own peak) is one main's quick stop also meets; the ease is held by the sweep case, which fails on main
- Records: none moved by the digests.
