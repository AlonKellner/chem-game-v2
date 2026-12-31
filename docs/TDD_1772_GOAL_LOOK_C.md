# Stage 1772: goal look C, one tab-and-edge drawing for the checklist and the bench label (GAME_SPEC §13.5)

The user's pick (Judge, 2027-01-02 picture `goal_look_C.png`). A goal is drawn by ONE function, `Ui::Impl::paint_goal_look`
(`src/ui_goal_strip.cpp`), for the checklist's row and for the bench's goal label; the label adds only its arrow.

## Rules
1. A blue tab (row 40 px, label 50 px) with the target sign and `#n`; a white field with the words; the percent (or "done", "lost") at the right; the lower edge a 4 px track that fills with the share (in segments for a goal of several terms).
2. Met: the tab eases to green and the sign to a tick, the tail says "done". Lost: red and a cross, "lost". Hovered: the outline eases to orange. Every state is an eased share (SM1).
3. A goal label under the pointer lights its row (`goal_hover_now`), and the other way.
4. The old pill, bar, tick box and the label's second line "lost" are gone.

## Parts
| part | what | test |
|---|---|---|
| 1 | one drawing: tabs 40x22 in the row, 50x30 on labels, tracks under each | `goal look: the row of the checklist and the label on the bench are one drawing...` |
| 2 | the row's fill is the lower edge | `goal strip` fill test (read at the edge) |
| 3 | the lost goal's red tab | `puzzle 2a` lost probe |
| 4 | the card is a square tab-and-edge | `card style` goal chip |

## Moved tests (readings, not waits)
Text starts at 48 px (was 42); the row's width is 48 + text + 64; the fill bar read is the lower edge.

## Fail-first
fails on base: goal look: the row of the checklist and the label on the bench are one drawing: a blue tab with its #n, a white field, a lower edge that fills up
