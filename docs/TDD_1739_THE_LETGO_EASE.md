# Stage 1739: the let-go's way back is one ease upright (the user, 2026-12-29: "A, then C"; q1954: "1.1 s")

Stage 1673 (the pour twice as quick) let the bottle stop at once at a let-go (the user's A); this stage is the C that was
put after it: the bottle comes upright in one ease, at a held acceleration, instead of stopping and then turning back.

## The law (one law, one number)
- `LETGO_TURN_ACCEL` 2.95 (the tilt, 1 = about 119 deg, a screen second squared; about 350 deg/s^2): from rest, or from a speed
  already toward upright (a tipping speed is not carried), the turn speeds up at that acceleration to the midway, slows at the
  same one to rest at the target (v^2 / 2x once the slowing begins, at most 1.3 times the acceleration), in 32 substeps a frame.
  T, the way from the pouring tilt to upright, is 1.07 s (the user's "1.1 s", Judge's instruction: no T of our own).
  The first version had 2.83 (T 1.09 s at the 100-degree way); 2.95 was chosen so that the pace test's count stays in step with the user's "A, yes." (2026-12-29T15:16:28Z, A's whole way back). The pace test counts BACK as 81 frames at 60 (1.35 s) and 62 at 45 (1.38 s), a little over the "1.2 to 1.3 s" the user was told: that figure is the ease itself (the turn and the way to the hand, 74 to 80 frames at 60 in the table, 1.23 to 1.33 s), while the test counts every frame from the let-go until the bottle is upright, the hand at rest and nothing leaving the lip, one frame of slack over the 80 at 60; at 45 the 62 is the measured count itself (the frames are coarser: the way to the hand begins in the first frame in which nothing leaves the lip, up to a frame of 22 ms after it). The limits are those of "A, yes." and no further.
- The way to the hand (`LETGO_HAND_ACCEL` 3.3 shares of the way a second squared = 4 / T^2, T 1.1 s) begins in the first frame in which
  nothing leaves the lip (what runs at most `STILL_ML_S`, 5 / 10 / 12 frames after the let-go at the slow / middle / full aim), beside
  the turn, on one held acceleration rest to rest, the same law and substeps as the turn (not a quintic: held acceleration needs
  4D/T^2 where the quintic needs 5.8D/T^2). Only the let-go's own way (`soft`): every other Return keeps 0.5 s.
  The whole way (angle 0 and place at rest) is 74 / 78 / 80 frames at 60 fps (1.23 to 1.33 s), 62 at 45; main 48 (0.80 s), before 1673 65.
- A press inside the ease (`begin_move(Approach, rate, soft)`): the turn slows, stops and goes forward again at the same
  acceleration (no jump: Stage 1673's first try, `evidence/designs/1673_choice_c.patch`, jumped).
- What runs weakens with the tilt by the pour law; the stream only weakens (checked each frame).

## User-visible changes (the user's words: q1954 "1.1 s"; 2026-12-29 "A, yes.")
- The acceleration 2.83 -> 2.95; the way to the hand beside the turn (whole way 0.80 s on main -> 1.2 to 1.3 s). The pace test's BACK is
  counted over the whole way again, as on main (47 / 35 there): limit 81 / 62 (+2 slack, measured at A 3.3); WAIT stays.
- The moving limit of the way back after a let-go only: 10 -> 15 a frame at 60 fps and 26 at 45 (else 10; turning stays 10 at both).
  Measured worst moving, px/s a frame, slow / middle / full: 60 fps 14.4 / 10.3 / 12.2; 45 fps 25.5 / 18.3 / 21.9; turning 5.4 (60), 9.6 (45).
  For the reading: main's own over the whole way is 135 / 86 / 69 at 60 (216 / 138 / 112 at 45), turning 60 (95 to 102 at 45); the pushed first
  design (turn, then the 1.3 s quintic) 8.6 / 8.8 / 9.1 at 60 and 15.3 / 15.5 / 16.4 at 45, the whole way 2.4 s.
- The stream after a let-go runs 5 / 10 / 12 frames (main 15 / 20 / 21; before 1673 20 / 37 / 38): the Stage 174 case's `ran >= 15` is `ran >= 8`.
- What leaves the bottle after a let-go, at 60: 0.51 / 7.47 / 16.4 mL (limits 1.17 / 10.4 / 20.6 of Stage 1673, not moved); at 45, printed: 0.70 / 9.73 / 20.82.
- What the player can do meanwhile: a press again over the same cup pours again within 45 frames of the press (0.75 s; 23 to 32 frames from 20 frames after the let-go on, 2 to 40
  before: as from rest; test below). A press while the way back goes on takes the let-go's own ease (turn slowing, stopping, going forward again; the hand's way turning round to the
  pouring place) when that ease needs at most `POUR_AGAIN_SECONDS` = 0.75 s from where both are and as fast as they go; else it is an ordinary press (the quick path, 0.5 s x sqrt(way)).
  Judge's own number 39 frames was moved to 45 after seeing the table (the worst press, 40 frames, is 60 fps, 25 mL left, 12 frames after the let-go, where the ease has to bring
  the turn back first): the user is told "pours in 0.5 to 0.75 s". The 12-frame press at 45 fps, 25 mL left (Stage 1673's case), reads 9.5 against 103.6 by the first quick path.
  Presses 20 or more frames after the let-go are the ordinary approach (it starts at 12 D/T^2, about 70 a frame at 60 and 110 at 45 for a press from rest; the limit of 10 covers
  the approach only from the pouring place on, as since 1673). Beside a plain press from rest (400 frames, turning 64.6 / 70.8 at 60 and 109 / 120 at 45, full / 25 mL), the
  carried speed made these worse by up to 30 % (82 / 91 / 81 and 86 / 97 / 89 at 60; 145 / 145 / 119 and 153 / 159 / 132 at 45, pressed 20 / 30 / 45 frames after), so (Judge,
  2026-12-29: "one try") the ordinary press that follows a let-go is lengthened from the speed it starts at: `begin_move` takes the shortest length (0.01 s steps, from
  0.5 s x sqrt(way) up to `POUR_AGAIN_SECONDS` - 0.05) at which the curve's peak acceleration of the turn and of the hand's way (`approach_peak`) is no more than 1.05 of a
  plain press from rest's (a twentieth: the frames read a little over the curve's own peak, the bar is a tenth). Turning / moving readings, pressed 20 / 30 / 40 / 50 frames
  after the let-go, main | the ease as first made | this: 60 fps full 23.5 / 22.6 | 82.1 / 75.9 | 58.7 / 54.2, 112.7 / 108.7 | 90.9 / 87.7 | 66.4 / 64.0, 110.9 / 116.0 |
  85.8 / 86.0 | 68.7 / 69.0, 65.2 / 69.0 | 76.9 / 79.6 | 66.8 / 69.2 (plain press from rest 65.2 / 69.0; the bar 71.1 / 75.2); 45 fps 25 mL left (bar 132.0 / 138.4): 153.4 / 136.4 |
  153.4 / 143.7 | 114.7 / 107.6, 211.5 / 217.9 | 159.2 / 159.1 | 123.9 / 123.9, 122.0 / 127.6 | 140.2 / 144.9 | 126.4 / 130.8, 122.0 / 127.6 | 124.6 / 131.0 | 126.4 / 130.8.
  No cell of the 32 (60 and 45 fps, 100 and 25 mL left, 20 / 30 / 40 / 50 frames, turning and moving) is over the bar; **worse than main** only where main happened to press
  at the pouring place before the carried speed built up: 60 fps pressed 20 frames after (58.7 against 23.5 full, 61.8 against 27.0 at 25 mL) and 2 to 3 % at 50 and 60 frames.
  The sweep test (`ui: a press again at any frame of the let-go's way back ...`) runs every third frame (every tenth in two of its four combinations); run once at every
  frame (5.9 min here, on purpose, over the local limit): 2480 checks, none over the bar, none pouring later than 45 frames.
  a press over another cup waits for the whole way (about 109 frames after the let-go, then 30); a put-down is 4 frames and never waits.
- **The held pour of puzzle 1's oil moves its let-go (for Judge, the user's "A, yes."):** the beaker pours on after the let-go while it turns back, and A turns back quicker than
  main did, so a let-go at 7.5 g left (where `puzzles: their list at a person's pace` let go, main's run-on) pours on 4.6 g (5.9 mL), not all 7.5 g, and C holds 19.82 g (the goal:
  20 g, with B's oil 1.5 g at most, so 21.1 g). The oil's window, the same pour let go at every half gram (win = every goal met after the water pour), `held` = seconds from
  the press to the let-go: 60 fps MAIN 8.5 / 8 / 7.5 g (1.183 to 1.217 s, 0.033 s) | A 6 / 5.5 / 5 / 4.5 g (1.250 to 1.283 s, 0.033 s); 45 fps MAIN 8.5 to 7.0 g (1.200 to 1.222 s,
  0.022 s) | A 5.5 / 5 / 4.5 g (1.267 to 1.289 s, 0.022 s). Out of the window: above it the oil in B (water_in_b: oil > 1.5 g), below it water comes into C (oil_in_c). The window
  is as wide in seconds as main's, 2 to 3 frames, since the layer pours at about 40 g/s: nobody aims that, on main too (the 1.5 s pour's design takes it up). The puzzle's
  limits are not moved; the pretend player lets go at 5.0 g, the middle of the common window 4.5 to 5.5 g, and a new case lets go at 5.5, 5.0 and 4.5 g at 60 and 45 fps.
- The first design (the 1.3 s quintic after the turn) made the press again over the same cup wait 55 to 86 frames: refused; its patch is
  `evidence/designs/1739_overlap_try.patch` (the overlap try, which is this design).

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
- `make fail-first`: 5 of the 7 changed cases fail on main; two pass there and say why: the pace test (Stage 1673) and the
  stream case (Stage 174) are the two limits the user's "A, yes." moves, each made looser (BACK 47/35 to 81/62 frames; the
  stream's `ran >= 15` to `>= 8`), so main passes a looser limit and no case of them can fail on main. What they hold on the
  branch is the new number; the cases that fail on main hold the ease itself.
passes on base: ui: a hand's pour: the way back after a let-go and the still second before the next pour keep the pace (Stage 1673)
passes on base: ui: let go, a hand turns the bottle back slowly while its liquid runs: the stream dies away over a quarter of a second and more, never growing, its last falling on after it has stopped at the lip; then, its liquid under the lip, upright fast (Stage 174)
- Records: none moved by the digests.
