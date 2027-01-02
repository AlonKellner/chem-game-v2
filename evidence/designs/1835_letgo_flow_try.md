# Stage 1835: the let-go's flow carried (a try, left out)

`1835_letgo_flow_try.patch`: at the let-go of a planned pour the lab was told the plan's flow over the law's, fading to the law's over LETGO_GAIN_S
(0.25 s, then 0.12 s), instead of falling to the law's flow alone (poured.json, release 505 -> 506: 220.8 -> 137.6 mL/s, 38 % in one frame).

Read (Judge, 2027-01-01: left out, do not try it blind again):
- The flow then fell 220 -> 0 over about 16 frames.
- No carry row moved: poured far held_far over_share 9.55 (record 4.45), worst frame 466, jump_share 4.9 (3.45), over_jump_share 12.18 (4.62);
  all: jump 6.04 (5.38), over_jump 9.35 (7.17). Frame 466 is the last held frame, before the let-go.
- It made green tear checks red: test_tear.cpp:503 broke_with == 0 (O50 at the release frame 506, 21.8 % lagging of 87 pixels), :637 o42 == ""
  (frame 543, a pixel waited 8 frames); tear.9 (:706) worse, with_slip 0.1355 against without 0.1161 (0.0009 over without the try).
- At 0.25 s ui.81's `pours <= 45` failed; 0.12 s passed it.
