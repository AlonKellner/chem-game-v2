# Stage 1669 handover (Torch asked 11:28Z: stop at 12:00Z, hand to Screen if the cause is not found)

State: branch stage-1669, tip = the commit "the view that is owed is paid by the threaded and the kept frame too" (on top of
58c63496f2). Design as in GAME_SPEC §13.1 and docs/TDD_1669_FIT_CLOSER.md. No gate has passed on a tip after 432149e7a/9b3013f0c:
52268676053 (abf7102ad1) failed only lab_tests.a11y_colour.7 (not run again by me; not looked at: see below).

Rest.8: the free lab's opening view became the grid's floor, so the shimmer plays' relative zooms shifted; the plays are
expressed at the same scale (TDD). fit_closer.8 / the fizz gesture scripts: tests/scripts mended, TDD table.

## The GPU pictures: the fit press did nothing in the Godot run (Judge's arithmetic)
main 15.3x -> 16.0x = 4.0 x 1.25^6 (fit 4.0x); tip 7.6x -> 11.9x = 2.0 x 1.25^6: the tip's view stayed 2.0x (EMPTY_SCALE).
Rule (c) out: shots made again from abf7102ad1's tree (tip2_raw, same picture: scale 4.9x text bottom right, "fit" still shown).
Native path (Play::next + Ui::frame at 1/120, clock set; test "fit: a play's press on fit rests at the fit..."): scale after the
press, per 10 frames: 2.006 (0), 2.609, 3.568, 3.999999 (30) and 3.999999 to frame 260 - fit works, in 30 frames, unthreaded.
The Godot host differs: lab on its own thread (set_threaded 1) and unwaited frames (LAB_UNWAITED, Stage 586), a budget.
Two places where a frame never reached Ui::frame's `m.view_owed_pay()` (ui.cpp ~1443): the threaded branch returns before it, and
the Stage 586 kept frame (`keep_frame`, when at_rest and the batch not done) returns before it. Both mended in the tip
(pay in the threaded branch; no kept frame while something is owed). BUT the test (threaded + unwaited, the same play) passes
WITHOUT the mend too (12 of 12 with ui.cpp at HEAD): the test does not reproduce the Godot failure, so the mend is NOT proven
the cause. Not done: re-run the GPU shots (make -f /tmp/shots.mk view-shots) on the mended tip; if the fit then reaches 4.0x
(15.3x before the zoom) the cause is found; if not, print the view's scale per frame from the host (chem_lab.cpp's frame) after
the press, and check whether Ui::pointer's press is kept_for_later (Stage 527) while a batch is in flight, or the host's
frames carry seconds 0 (m.clock += seconds > 0 ? seconds : 0): a clock that does not advance never pays an owed glide.
Evidence: ~/Library/Caches/chem-game-v2/evidence/stage-1669/{main,tip,tip2_raw}.

## a11y_colour.7 (fizz by keyboard, D29, frame 2144, "greenish blue, lightness 61"): not investigated; fizz opens at the grid's
floor now; whether the closer view or an owed pull is paid at the reading is open. Run it filtered on the tip, then on main.
