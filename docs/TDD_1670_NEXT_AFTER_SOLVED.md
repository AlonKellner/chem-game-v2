# Stage 1670: a solved puzzle shows its next button

GAME_SPEC §13.7 "In sequence" (the new paragraph), §18 NX1. The user's play note 13: "After I complete a puzzle successfully,
I want the 'next' button to appear on screen somewhere."

## Why it was never seen

`puzzle:next` and `puzzle:previous` (Stage 1435) lived inside the puzzle's help card, which is folded to the tab
`booknote:help` (Stage 1382) and opens only under a resting hand, and they were drawn only with the order switch on (off by
default). A solved puzzle said nothing on the screen (only the goal chips and the list's "solved").

## The rule

One mechanism, order on or off. The button `puzzle:next_solved` is wanted while the puzzle shown is in `done` (the fact
`Ui::Impl::follow` sets when its goals first hold; a solved puzzle opened again has it too, and then the button comes
again from nothing: the one simple rule) and nothing covers the strip (`next_covered`: a menu, the notebook, a scene, a
replay, Storage, a circuit, the debug panel, a panel's chips, a card being written, a question). Its share eases up over
0.25 s and down over 0.15 s (SM1); it starts from nothing for each puzzle opened. It is told (located, in the tree, pressed)
once its share passes a half. The open help card (a hand resting on its tab) covers its place: it fades while the card is
open.

Pressed, it calls `open_in_order(next, why)` (the order switch only locks; this puzzle is solved, so the next is open
either way), and says the new title and goals (`speak_puzzle`, shared with `open_in_order`; with the order off the press
says it itself). On the last puzzle (`puzzle_beside(k, +1) < 0`, `copper_round`) it reads "back to the puzzles" and calls
`set_menu(true)`, which opens on the puzzles' page; the solving's spoken line adds "Back to the puzzles opens the list".

## Where it stands, and why

`NEXT_SOLVED` {860, 66, 220, 34} in the 1920 x 1080 design space (the HUD is not scaled by the window; `pass_scale` scales the
bench's pass only). The strip between the pills (they end at y 62) and the panels' tops (92); right of the goal chips (x 12
to 332 a column) and the shadow lab's switch; clear of the help tab (700 to 820); the help card, open under a resting hand,
spans 700 to 1240 from y 72 and so lies over it, which is why the button fades while that card is open; left of the pills' 1070, the details (1340) and the right-edge reference
tab (x > 1500, Stage 1649). Above the bench (440) by 330 px. The S1 look: `floating_card`.

## Tests (`test_puzzle_next_1670.cpp`, at a person's pace)

1. Order off: absent before the goals hold (tree, draw list); solved frame by frame: share rises by no more than a frame's
   part, from nothing; pressed after a 30-frame glide, `one_cup_short` opens, the button is gone.
2. The same with the order on.
3. An unsolved puzzle never shows it though an earlier one is solved; a solved one opened again shows it from nothing; the
   keys (focus, Enter) press it.
4. The last puzzle (shipped list, progress `done: [copper_round]`: the goals' 20-step solution is not replayed; the rule is
   `done`): "back to the puzzles", pressing it shows the puzzles' page of the menu and opens nothing.
5. A menu, the notebook and the open help card cover it.
6. NX1 over the screen's states, its self-test on a button put onto the bench, the pills and a goal chip.

Fail first: run `run/stage-1670/eb835cb45` (the base's sources with the tests): see the stage's report.

No behaviour moves a digest; the screen records are not remade here: no record pins a solved puzzle's top strip (grep of
`tests/records` for `puzzle:next` found none).
