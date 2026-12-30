# Stage 1757: the four pour bars by nearness (GAME_SPEC §13.26)

**Why (the user, 2026-12-29):** "the bar nearest the cursor at full opacity, the other three at 50 %". A pour has four bars: the
pouring vessel's pair (above the press line) and the target's (below), each with its mL column (left) and its layers' column (right).

## Rules (Judge's, as built)
1. **Nearest:** the aim's own rule. The pair by the press line `stack_y`, the column by the pair's centre line, each kept with
   `SIDE_PLAY_PX` (5 px) of play: a pointer lying between two bars never flips the choice.
2. **Before the press** (the faint pair of Stage 1745, the pouring vessel's alone): the nearest column 62 % (FAINT_ALPHA), the other 31 %.
   Both read plainly on the light bench (the stills), so 40 % was not needed.
3. **At the press and after it** (nothing running): the nearest bar 100 %, the other three 50 % (`NEAR_VEIL`). **A running pour:** all four 25 %
   (`POUR_VEIL`). The target's line and the target's own words ("N mL after", "N mL left", "all") stay whole (alpha 255); the scale's figures (the marks, "max N mL", the held volumes) fade with their column.
4. The target reached with the button held is included (the pointer below the press line: the target's pair is the nearest).
5. Every change is eased: `bar_veil[pair][column]` goes to `veil_goals()` at `dt / VEIL_EASE_S * (1 - POUR_VEIL)` (about 5 % a frame at
   60 fps), on the screen's clock; `bars_easing()` counts it for `at_rest`. A pour begun in mid-ease goes on from the level it stands at.
6. **Let go:** the bars used to vanish in one frame (main). The last frame's commands (rectangles, lines, polygon points, words) are kept
   and played on at a level going from 1 to 0 over about a third of a second (`bars_gone`, no frame over 5 %). Three cases:
   - *pressed again while they go* (Stage 1739 makes it likely): for the same two vessels the live pair starts from the level the old one had
     and the kept one is dropped: no dip, no double;
   - *the view moved* (zoom, pan, fit), *the bench changed* (the lab's step went back: an undo; a load or resume: `set_screen_work`; a
     vessel gone) in those frames: the kept commands (screen pixels) are dropped at once;
   - *they take no press and give no name*: nothing in `locate`, hover or the screen reader while they go (they are draw commands only).
7. No pair standing, none going and none easing out: the veils are whole again, so the next press begins whole as before.

## The 1736 / 345 tests that read a colour with alpha (Judge: one table for the ask)
Each check stays as it stood; the reading is the colour without alpha (`c.color | 0xffu`) and the alpha is a check of its own beside it.
| file:line (this branch) | what it read | what it reads now |
|---|---|---|
| test_bar_boundaries.cpp:1713 (`mL_rails_x`) | rail rect colour with alpha 255 | colour without alpha |
| test_bar_boundaries.cpp:1835-1836 (`lines_take_the_rails_colour`) | the line's colour | colour without alpha; alpha one of 64 / 128 / 255 (a quarter, half, whole) |
| test_bar_boundaries.cpp:1873 (rails never crossed) | rail rect colour | colour without alpha |
| test_bar_boundaries.cpp:1963-1965 (`sweep_at`, the by-x rails) | rail rect colour, stored as the strip's colour | colour without alpha (stored too); alpha 255 or 128 at rest |
| test_bar_boundaries.cpp:2046 (`sweep_at`, polygon 0xecf0f6) | polygon colour | colour without alpha |
| test_bar_boundaries.cpp:2118 (aimed at an mL rail edge) | rail rect colour | colour without alpha |
| test_bar_boundaries.cpp:2140 (the 3 px black foot) | black rect, colour 0x000000ff | as on main (the target's line stays whole: a fainter one is not found) |
| test_ui.cpp:2398, 2404 (`bar_writing`) | the words' and their edge's colours | colour without alpha; new check: the target's own words alpha 255; the scale's figures 126 or more (nothing pours: half to whole as their column's veil eases); each of the eight edges within 2 of its own word's alpha |
| test_ui.cpp:2842-2847 (the red outline of an overflow, Stage 345) | outline colour 0xf05a5aff | colour without alpha; alpha 126 or more (nothing pours here: half to whole, read two frames after a move) |
| test_faint_bars.cpp:80-88, 308-313 (the carry past the target) | the strongest fill's alpha | the fills' sum (the crossfade moves the strongest bar, not the pair's total) |

**A wait made shorter, ordered 2026-12-29 21:24Z by Judge:** `test_ui.cpp:2338` (BM1's sweep) waits 20 frames where it waited 40, the
stricter way back.

## Tests (`test_bar_nearness.cpp`, 16 cases)
Every cell of the table read off the draw list (before the press 62/31, pressed 100/50, a running pour 25 all four); the pointer on the target's pair makes
its column the nearest with no bar stepping more than 5 % a frame; a pointer lying still at the centre line for 60 frames, a pixel's
shake and all, never flips the nearest bar, before or after the press; from the faint pair through the press into a running pour no
step over 5 %, a pour begun in mid-ease reaches a quarter; let go: the bars ease out over a third of a second, never a step over
5 %, gone after it; pressed again while they go (gaps of 1, 6, 15, 30 frames): no dip, no double of the pair; the view moved: the kept
pair is gone at once and gives no name.
Also run: the 1736 `pour rails*`, 1745 `faint pour bars*` (sweep A included: it needed the resume to drop the kept pair) and the 345 cases.

## Mended on the way
A veil of the faint pair's fade-out is never reset by the "nothing stands" rule while the fade runs (the carry-past sweep caught it).
A resume (`set_screen_work`) drops a kept pair: it is of the lab put away.

## Cases that pass on base

passes on base: pour rails: no line of the bars crosses a rail, at any aim on either column (Stage 1736): only its colour reads changed (without alpha, the alpha beside it); it guards that the rails still hold with the veils per bar.
passes on base: pour rails: aimed at an edge of the mL rail, the target's line in the layers column stands at that edge of the layers' rail (Stage 1736): the same, colour reads only.
passes on base: bars by nearness: pressed again while the last pair goes, the live pair rises from the level the old one had, never a dip or a double (Stage 1757): on main nothing goes (the bars vanish at once), so the live pair begins whole and has no dip or double either; the case holds that the kept ghost does not add one. The ghost's own fade is failed first by the let-go case.
passes on base: bars by nearness: the faint pair's own words ("all") stay whole (alpha 255); the aimed words are held in test_ui.cpp's bar_writing (Stage 1757): on main every word is whole at every state; the case keeps it so beside the veils.
passes on base: bars by nearness: the faint pair going out with nothing in the hand keeps its veil, no step over 5 % (Stage 1757): on main the faint pair has no veil to lose and fades by Stage 1745's own alpha; the case guards the veil staying on the pair as it goes.
passes on base: bars by nearness: pressed again while the last pair goes, the target's words rise from the old level too, no step over 5 % (Stage 1757): on main nothing goes (the bars vanish at once) and the target's words are whole throughout; the case guards the ghost's handoff.
passes on base: faint pour bars: a carry past the target is never caught, and leaving is by place alone, at every direction and speed (Stage 1745): its fill sum now reads through `Fills.sum`; it guards the 1745 rule against the new veil reset.
passes on base: ui: the pour bar's target line never turns back as the pointer sweeps both bars one pixel a frame, over a target the pour overflows too (Stage 1709): BM1's sweep made shorter 40 to 20 frames, a wait made shorter, ordered 12-29 21:24Z by Judge.
passes on base: ui: a pour that would overflow what it pours into says so: the target bar's line at its brim in red, its outline red, a warning over it, "N mL over the brim"; driven under its brim, none; the pour is not refused (Stage 381): colour reads without alpha, alpha beside; it guards the same colours.

## Alpha checks as they stand

- test_ui.cpp `bar_writing`: the target's line and own words read 255 exactly; the scale's figures follow their column's veil (the layered beaker's "83 mL", "166 mL" read 179 while it eased), so they read 126 or more, each edge within 2 of its word's alpha.
- test_ui.cpp Stage 381, the red outline: 126 or more mid-ease, in place of the three settled levels.
- test_bar_boundaries.cpp: the line is found by its colour at alpha 255 alone, so a fainter one is not found (the check is the find).

## The review's round (BLOCK, 8f6b7bb89) and the mends

- Rule 3 corrected (above); the target's line is held at 255 in test_bar_boundaries.cpp (both columns), its words at 255 in `bar_writing` and the faint pair's "all" in test_bar_nearness.cpp.
- The 'no yellow' check reads the colour without alpha; at rest a rail is whole in the nearest bar (a check).
- The press from the faint pair keeps its side (the layers' column with the 5 px play, the source pair); a press with no faint pair (a vessel already on the bars) reads the pointer's side and height with the play, as the aim does: test_bar_nearness.cpp ("the press keeps the faint pair's side", "pressed again low on the bench, no faint pair under the press").
- The faint pair easing out with nothing in the hand keeps its veil (a case).
- Pressed again while the last pair goes: the target's line and words rise from the ghost's level too (a case).
- No target pair drawn (no glass of a known shape): the pouring vessel's pair is the nearest.

## The review's second round (BLOCK, d47f6f48f) and the mends

- The faint pair's side is taken from the pointer as it moves (`Ui::pointer` calls `faint_follow`), not from a paint: a press with no frame between the move and the press, and a replay that draws none (`ScreenReplay`, `chem_tool replay --screen`), read the pointer's own side. Case: "a pointer across the centre line and pressed with no frame between: the column it stands on is the nearest".
- A new faint pair begins on the mL side and then reads the pointer's own (`chips_rest_frame`), so no side is kept from an earlier pour and a replay seeked past a checkpoint reads what a straight one did. Case: "a new faint pair after a pour on the layers' column begins on the mL side" (it reads the live screen: no replay from a checkpoint is recorded in it; the claim for the replay is by reading, checkpoints being written only with nothing in the hand).
- The Escape case presses twice (the first shuts the chips, the second puts the vessel down), so the faint pair goes with nothing in the hand.
- The low-press mend has its case: pressed, let go, pressed again low, so no faint pair stands under the press.
- The GAME_SPEC note stands after the sentence at the end of the bullet, the quoted words as on main; the two alpha checks that could not fail are gone; the old alpha section is corrected.
- Left: the unfinished `press_ease`/`solid_lift` carried through a second press after a click of a few frames (a one-frame step of the target's pair); not made worse by this stage, named for a later one.

passes on base: bars by nearness: pressed again low on the bench, no faint pair under the press, begins on the target's pair (Stage 1757): on main a press low on the bench already begins on the target's pair (the pointer's height read at the press); the case guards that the stage's faint-pair side does not take it from a press with no faint pair.

## Cases played at a person's pace

The cursor's path over the bars, frame by frame: "the pointer on the target's pair makes its column the nearest, and no bar steps more than 5 % a frame" (the pointer walks from the source pair to the target's across the press line), "from the faint pair through the press into a running pour no bar steps more than 5 % a frame", and "at a person's pace, a pointer lying at the centre line for 60 frames, a pixel's shake and all" (a still place, shaken 2 px a frame: the title's mark is for the ask's tool; the walks across the bars are the first two).
