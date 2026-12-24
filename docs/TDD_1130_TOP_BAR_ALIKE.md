# Stage 1130: what covers the bench hides all of it alike

GAME_SPEC §13 (the screen), §18 SM1. Watch's split of main's walk (smooth-split/artifact.txt): the burettes' and
pipettes' rows, carbonate_curve 4 by 99.4 the largest.

## 1. What was wrong

A tall thing's top over the top bar (y < 64) was drawn in one frame and gone the next. While the view is closer the
shader hides the bench's bodies past the view (`beyond_view`: the top bar and an open panel, Stage 290), but not a body
in hand (layer 1, `of_view` false). A burette carried over a flask and let go was in hand for 0.15 s more
(`lands_in_hand`), then of the view: its top over the bar went at once. So did a pipette let go, and a bottle as its pour
ended (`to_pour`). At 1x, Stage 679 cut every body at the room's top while a panel was open (`clip_rectangles`), so the
same top came and went with the drawers.

## 2. The rule

No flag decides at once whether a body is drawn (Screen's word, 2026-12-24). `hidden_at`: a body in hand is hidden past
the view as all else, but over the panels (it is carried over them: what is dropped into the cabinet). At 1x the room's
clip is made only while the view is closer (Stage 290's), not because a panel is open.

## 3. Tests

`smooth: a burette carried at a person's pace and let go over a flask keeps its top over the top bar as it was (Stage 1130)`
(`test_smooth_screen.cpp`): titration's burette carried over the flask (a click picks it up, a click puts it down) and
let go; over the second after, of the top bar's tiles none moved at once in a frame. Without the shader's rule: 26
samples in one frame (run on a branch without it); with it: 0.

## 4. The walk

On GitHub's runners, carbonate_curve, vinegar, titration, titration_curve, buffer, partial_molar_volume, antacid: every
row of the bar gone (carbonate_curve 3, 5; titration, titration_curve 5, 6; vinegar 4, 6, 8, 9, 10; antacid 13;
partial_molar_volume 5); carbonate_curve 4's acid by 99.4 to 11.7 and vinegar 9's base by 97.3 to 9.7: what is left is
the burette's level as it fills (another cause, the "level rising while it fills" group). titration_curve 11 (the screen's
own, 131.6) and buffer 9 (87.3, 4 tiles) are other causes, as on main.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1130.1 | the cause found: in hand shown over the bar while zoomed; 679's clip with a panel open | done |
| 1130.2 | `hidden_at` and the 1x clip; the test, failing without | done |
| 1130.3 | the seven walked (§4) | done |
| 1130.4 | asked (request 1096), signed; land | done |
