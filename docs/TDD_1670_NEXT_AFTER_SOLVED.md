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
again from nothing: the one simple rule) and nothing covers it (`next_modal`, `next_under`, below). Its share eases up over 0.25 s and down over 0.15 s
(SM1); it starts from nothing for each puzzle opened. It is told (located, in the tree, pressed) once its share passes a
half. The open help card does not cover it: the button is painted over the card's blank tab row.

Pressed, it calls `open_in_order(next, why)` (the order switch only locks; this puzzle is solved, so the next is open
either way), and says the new title and goals (`speak_puzzle`, shared with `open_in_order`; with the order off the press
says it itself). On the last puzzle (`puzzle_beside(k, +1) < 0`, `copper_round`) it reads "back to the puzzles" and calls
`set_menu(true)`, which opens on the puzzles' page; the solving's spoken line adds "Back to the puzzles opens the list".

## Where it stands, and why

Home `NEXT_SOLVED` {860, 66, 220, 34} in the 1920 x 1080 design space (the HUD is not scaled by the window; `pass_scale`
scales the bench's pass only): the strip between the pills (they end at y 62) and the panels' tops (92); right of the
chips' corner (x 12 to 332) and the shadow lab's switch; right of the help tab (700 to 820); left of the pills' 1070, the
details (1340) and the right-edge reference tab (x > 1500, Stage 1649). The S1 look: `floating_card`.

The one rule for its place (`next_rect`): home, or 16 px right of the goal strip's chips as they stand (the strip's eased
x, its columns of four): with Supplies open the strip stands from x 584 (review of bfc8e5fb5: the home lay under the
chip), a chip 584 to 904, so the button stands at x 920; the shipped puzzle with most slot goals, `make_solids` (5, two
columns), gives a right end of 1236 and the button 1252 to 1472, still left of 1500. The strip's x eases, so the button's does.

The open help card (pinned, or under a hand) spans x 700 to 1240 from y 72 with its tab row blank right of the tab:
the button is painted over it (after `paint_help`) and pressed before it, as a floating card over the room; it is not
hidden while the card is pinned (review: it was, for the session).

What covers it: `next_modal` (a menu, the notebook, a scene, a replay, a question: another screen, at once), and
`next_under` (the rects of the debug view, the notices, the editor, an open Supplies, Storage, details or circuit, the chip
ring, tested by intersection with the button's rect: one rule), which fades it over 0.15 s as the goal strip fades. Storage (y 760 down)
and the other panels that lie elsewhere do not cover it: they did, outright, before the review.

What NX1 holds, and does not: the button's rect is over no goal chip, booknote, help tab or item of the bench at the first
view; a bench zoomed in may lie under it: the room's view fills the screen under the bar, and a floating card lies over the
room. The fade by rects is tested with the goal editor (opened from Storage's slot 4, over the home) and the notices panel (over a button pushed right by two columns of chips); the chip ring is by the rule alone, not tested. Three columns of chips (9 slot goals; none ships: the most is 5) would push the button past the right-edge tab at 1500 and no rule moves it back.

What lies under the button is covered: `next_at` joins `under_panel`, `Ui::covered` and `a11y_regions`, so a bench item panned or zoomed under it is told covered and left out of the tree as under the help card, and a press there is the button's (it is on top; `next_press` comes first). The press guard is `hand_busy` (a thing in hand, a drag, a part being made; the card's own press keeps its older guard, a carried thing, a drag or a part being made, so a tube being laid is ended by a press off the bench as before, not held by the card): a press with something in hand goes where the thing goes. Not only the press: with the hand busy the button does not cover the pointer's own point either (`under_panel` leaves `next_at` out), so on a zoomed view `Ui::pointer` still turns the point into the room's layout and a vessel let go over the button's place lands under the pointer; the tree and `Ui::covered` still tell an item under it covered. A HUD label that meets the button (`label_covered` reads `a11y_regions`) leaves the tree as under any floating card: that is how covers work; NX1 and its sweep now name `label:` as well, and the sweep finds no label in the tree over the button in any shipped puzzle (a covered label leaves the tree, so this shows the cover holds, not that none is covered). A label whose stack rises to the button's row is covered, not moved.

## Tests (`test_puzzle_next_1670.cpp`, at a person's pace)

1. Order off, and on: absent before the goals hold; solved frame by frame: the share rises by no more than a frame's part,
   from nothing; the solving said ("Solved. Next is open: ..."); pressed after a 30-frame glide, `one_cup_short` opens, the
   button is gone.
2. An unsolved puzzle never shows it though an earlier one is solved; a solved one opened again shows it from nothing; the
   keys (focus, Enter) press it.
3. The last puzzle, `copper_round`, solved by replaying its solution of `puzzle_solutions.json` (92 steps, as PZ1 does):
   the line "Solved: the last puzzle. Back to the puzzles opens the list", the label "back to the puzzles", and its press
   shows the puzzles' page and opens nothing.
4. A menu and the notebook cover it; the open help card does not.
5. NX1 over every shipped puzzle opened with all solved (the sweep), and on a bench with a slot goal (`copper_round`'s chip) with Supplies shut and open (the chip and the button both
   required present), on a bench with none, both in the tree (which is in reading order: the button's row, the strip's top, comes first); and its self-test, entering each of the
   three families (chip, booknote, item) and requiring it to fire.
6. The card pinned: the button stands and opens the next puzzle; the hand to Storage's booknote at a person's pace: no frame
   moves the button by more than the ease's step, and Storage open and pinned by a chip's press leave it standing.

## Fail first

Run `run/stage-1670/eb835cb45` (the base's sources with the first tests: all 7 failed by assertion) is a remote ref, not in
the tree. For this round the new and changed tests were run on the round's first tip (see the stage's report).

## Records

No digest moves: the draw list and the tree only. Checked, by looking at what each holds: `bench/verify/*.jsonl` (digests of
the lab's experiments, no puzzle's screen); `bench/smooth/*.json` (109 SM1 walks of experiments' pictures: the room's pass,
not the HUD's draw list; none is named for a puzzle or walks a solved one); `bench/o4/screenshots.json` (the host's demo
shots, no puzzle); `bench/carry`, `bench/states`, `bench/estimates`, `bench/sessions`, `bench/smell` (neither pictures of
a solved puzzle's strip). A grep for `puzzle:next` proves nothing (the name is new); this is what each record is of. The
tests that read the tree or the draw list of a solved puzzle (`puzzle sequence*`, `puzzle help*`, the a11y entries) ran
and passed.
