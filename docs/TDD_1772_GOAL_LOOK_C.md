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
Main's `CHECK(chip.edge_radius == chip.radius)` and `CHECK(widest > 352)` stand as on main (the row's outline is drawn with radius 1, as its fill; one made bench more, its label of 40 wide letters, makes the list grow). Two probes read the new geometry more loosely than main read the old and are named for the ruling: `puzzle 2a` lost mark (reads the red share of the 40x22 tab, no longer a separate red cross) and the lost-line probe `c.x < 364` (was 300: the row ends at 12 + 352).
Text starts at 48 px (was 42); the row's width is 48 + text + 64; the fill bar read is the lower edge.

## Fail-first
fails on base: goal look: the row of the checklist and the label on the bench are one drawing: a blue tab with its #n, a white field, a lower edge that fills up
fails on base: card style: at a person's pace, a burner's knob card is the hover card's look, and a goal's chip is a square tab-and-edge with its own edge and no shadow (Stage 1652; the review's minor, Stage 1658)
fails on base: goal strip: at a person's pace: the handed-in goals stand as chips in the room's top-left corner, each told; the copper's fills to 60 % by frames, never at once; the box tells only not met; a press opens Storage at its slot and the strip fades out under it (Stage 1513)
fails on base: goal strip: with a shadow lab standing the strip stands under its switch, so "both" is pressed at a person's pace and the pair goes side by side; the chips are told where they are drawn (Stage 1574, Playtest's find on 1513)
fails on base: goal strip: every shipped puzzle's every goal row shows its label whole, inside its box, none ending in "..." (Stage 1722)
fails on base: at a person's pace: the goal row's box eases its lost mark (the case that holds the box's crossfade; formerly the pill), and never crosses in one frame (Stage 1644)
passes on base: at a person's pace: a lost goal's bar stays empty while its bars heal (Stage 1644): it guards that a lost goal's fill stays empty, which look C keeps (the lower edge stays empty); it reads the draw list's text order, not the geometry
passes on base: puzzle 2a: the top bar's first goal is the gear, and a goal of the person is a row with no slot to open (Stage 1713, Stage 1722): it guards the order of the rows and that a person's goal has no slot, which look C does not touch; main's test, edited only to look for the beaker after the gear
passes on base: hover outline: on a busy bench whose steps run on a thread and unwaited, frames being kept short, a vessel's outline still eases in and out with every frame (SM1) (Stage 1749): it guards the vessel outline's ease on a busy bench, which look C does not touch; the stage only mends its precondition (the keys' way tried up to 20 times), a test change that cannot fail on base.
fails on base: goal look: a met goal's tab is green and says done; the pointer on a row, or on the goal's label on the bench, makes the row's edge orange (Stage 1772)

## Left over from 1764 and a flaky case (the Judge)
`help()` (text_player) and GAME_SPEC §13.21 say that a card needs a rest: "wait 0.6 over a thing: its card". `hover outline: on a busy bench ...` (Stage 1749; seen failing once at its line `frames_kept() > kept`, 1 > 1: a fast runner kept no frame short) tries the keys' way in and out up to 20 times until one try has a frame kept short; every other check stands in every try, and the case fails if none had one. Its precondition was the machine's speed, not the game.
