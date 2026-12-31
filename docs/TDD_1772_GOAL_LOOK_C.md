# Stage 1772: goal look C, one tab-and-edge drawing for the checklist and the bench label (GAME_SPEC §13.5)

The user's pick (Judge, 2027-01-02 picture `goal_look_C.png`). A goal is drawn by ONE function, `Ui::Impl::paint_goal_look`
(`src/ui_goal_strip.cpp`), for the checklist's row and for the bench's goal label; the label adds only its arrow.

## Rules
1. A blue tab (row 40 px, label 50 px) with the target sign and `#n`; a white field with the words; the percent (or "done", "lost") at the right; the lower edge a 4 px track that fills with the share (in segments for a goal of several terms).
2. Met: the tab eases to green and the sign to a tick, the tail says "done". Lost: red and a cross, "lost". Hovered: the outline eases to orange. Every state is an eased share (SM1).
3. A goal label under the pointer lights its row (`goal_hover_now`), and the other way.
4. The old pill, bar, tick box and the label's second line "lost" are gone.
5. Rows stand 5 px apart (was 2; Judge's ask, 22 px high, a 27 px pitch).
6. The label's 52 px tail is there only while it has something to say (a share over 0, done, lost), 3 px wider than main's label at most for a plain goal (text + 69 against text + 66). Where the goal has a row, the row's eased shares (met, lost, share) say how much of the tail is wanted and the label's look takes them too: row and label are one look at one pace (Judge, request 2098; before, the label's own faster `tick` and `lost_share` overwrote the row's). With no row (the author mode) the label's own shares stand, as before. Why: the count below.

## Count (Judge's ask, every puzzle's opening view at 1920x1080 after the ease; native, remote runs)
Main (e808865bf): 80 puzzles, 239 labels, 3 overlapping pairs, 1 label under the checklist by more than a fifth of its width.
1772 before the tail's cure (c5fc37b76): the same 3 pairs, 2 under the checklist (carry_safely one more). With the tail's cure (412dc4eec): 239 labels, the same 3 overlapping pairs, 1 under the checklist: equal to main in both. Stills of the built game (1920x1080) beside the mock: `pictures/p1772/a_` to `e_`. The `zz count` test that made these counts was temporary and is not in the tree.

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

Also moved: `at a person's pace: nothing of a lost goal appears or vanishes in one frame` (test_puzzle_2a.cpp) reads, besides the chip's "lost" as on main (`y < 200`, letter for letter), a bench label's own "lost" outside it, held to 0.14 a frame (newly watched). With the label on the row's share, a label that climbs to the room's top fades at the row's pace and the chip's 0.12 holds.

## Fail-first
fails on base: goal look: the row of the checklist and the label on the bench are one drawing: a blue tab with its #n, a white field, a lower edge that fills up
fails on base: card style: at a person's pace, a burner's knob card is the hover card's look, and a goal's chip is a square tab-and-edge with its own edge and no shadow (Stage 1652; the review's minor, Stage 1658)
fails on base: goal strip: at a person's pace: the handed-in goals stand as chips in the room's top-left corner, each told; the copper's fills to 60 % by frames, never at once; the box tells only not met; a press opens Storage at its slot and the strip fades out under it (Stage 1513)
fails on base: goal strip: with a shadow lab standing the strip stands under its switch, so "both" is pressed at a person's pace and the pair goes side by side; the chips are told where they are drawn (Stage 1574, Playtest's find on 1513)
fails on base: goal strip: every shipped puzzle's every goal row shows its label whole, inside its box, none ending in "..." (Stage 1722)
fails on base: at a person's pace: the goal row's box eases its lost mark (the case that holds the box's crossfade; formerly the pill), and never crosses in one frame (Stage 1644)
passes on base: at a person's pace: a lost goal's bar stays empty while its bars heal (Stage 1644): it guards that a lost goal's fill stays empty, which look C keeps (the lower edge stays empty); it reads the draw list's text order, not the geometry
passes on base: puzzle 2a: the top bar's first goal is the gear, and a goal of the person is a row with no slot to open (Stage 1713, Stage 1722): it guards the order of the rows and that a person's goal has no slot, which look C does not touch; main's test, edited only to look for the beaker after the gear
passes on base: at a person's pace: nothing of a lost goal appears or vanishes in one frame (Stage 1644): it guards that the chip's word and the corner's reason fade, never jump, which look C keeps; the chip's reading is main's; a bench label's own "lost" is newly held to 0.14 a frame; on main without the stage's tail it passes, and with the label's own faster share unmended it failed (puzzle_2a.12 on a42a42d7c, run 52914261800)
fails on base: goal look: a met goal's tab is green and says done; the pointer on a row, or on the goal's label on the bench, makes the row's edge orange (Stage 1772)

## Left over from 1764
`help()` (text_player) and GAME_SPEC §13.21 say that a card needs a rest: "wait 0.6 over a thing: its card". The busy-bench outline case (Stage 1749) flaked once on a fast runner (`frames_kept() > kept`, 1 > 1); its mend is a stage of its own (the Judge), and this stage leaves test_hover_outline.cpp as on main.
