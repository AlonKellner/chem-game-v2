# TDD 1274: in the details, no line is drawn over a control or a drawing

The details of a vessel drew its label into its buttons (stir, cap off, divider), and "absorbs most at" over the axis of its spectrum and the
caption "380-780 nm". Seen in Stage 1163's pictures; it was so before that stage.

**What was found.** The new test chooses each item on every bench of `data/benches`, opens the details, and holds each line against each
control, caption and other line of the draw list. On main's panel it found 966 overlaps on 690 items of 17 kinds: 359 were the spectrum's line,
nearly all the rest a line in the buttons over it, on vessels, balances and power supplies alike.

**The cause.** A line's `y` is its baseline: its letters stand over it. What a control or the spectrum moved `y` by (42, 40, 48 px, at some
fifteen places) was counted as if it were the line's top, so the letters reached 6 to 8 px into what was over them.

**The mend.** One rule in place of the fifteen: the details know the foot of the lowest control or drawing painted so far (`details_foot`, kept by
`button` and `paint_spectrum`), and a line stands at least `ROW_GAP` (6 px) under it, its letters' height counted (`paint_readout`'s `row`). A kind
that leaves more room is as it was; one that leaves less is moved down, by 10 px under a row of buttons and 10 px more under the spectrum (the acid bottle of `free_lab`, looked at). No control moves, so whatever
a hand or a test presses is where it was.

**Test**: `lab_tests` "details: whatever is chosen on whichever bench, no line is drawn over a control, a caption or another line" (`test_ui_kinds.cpp`).
It takes a letter's width as half its size, so a line that is only too long for the panel is not found by it. A slider's
track (18 px) is taken as a control; a thing drawn by lines alone is held by its captions.
