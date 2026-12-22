# TDD 793: pressed, in its place (Stage 793)

GAME_SPEC §13 (what is in hand), §12.8 (SM1). A fix forward of main's standing rows in charles (the inbox's order,
2026-12-22: a row is fixed, never kept standing, even one that is main's). Built on Stage 652.

## 1. What was seen

On Stage 652's code, charles kept two rows of its record: step 4 (Record it) and step 5 (Into the hot water), "the screen's
own" by 58.2, at screen 76.317 s, 76.700 s and 82.950 s, all at the lab's 63.51 s (the lab standing). The walk names the
syringe's plunger as body 29 at 76.317 s and body 3 at 76.700 s: the same body under two numbers, in a frame of 31.8 ns.

Traced frame by frame (a scratch test: charles to step 3, then step 4's gestures and step 5's at a person's pace, the
plunger's body and the vessels' each frame): at the right-click (frame 110) the plunger went from body 3 to 29 and the hot
beaker from 10 to 5, the syringe's barrel staying body 1; back at frame 133 (the click let go); again at the drag's press
(frame 508).

## 2. Why

Stage 588: what is pressed stays in its place in the order of what is drawn, drawn apart after all else only once the hand
has it, but only where it stands on the bench, on something or under something (`drag_stands`). One standing in a vessel
was the hand's as it was pressed: given after all, its barrel and its parts last. The scene joins a vessel's bodies into a
complex and cuts it in fours by how deep each stands and then by the order given (Stage 114); given last, the syringe's
parts fell into another four than its barrel, the plunger with the hot beaker's bodies: a ray through the cold beaker met
the plunger otherwise, at once. Stage 588's note gave the reason for leaving "in" out: one in a vessel is innermost by being
given after it. Since Stage 652 the depth in a complex is its level, not its order.

## 3. The change

`ui_compose.cpp`: `drag_stands` takes "in" too: pressed while standing in a vessel, it keeps its place until the hand has
it (`hand_has`: the drag carries it), as one on the bench does.

## 4. Tests and the walk

- `test_smooth_screen.cpp`, Stage 793: charles to step 3, then the right-click and the two records at a person's pace (398
  frames): the plunger's body the same in every frame (main's: elsewhere from the click to its let go).
- Stage 652's tests pass on it (5 of 5 with this one).
- The walk of what it reaches (an item pressed while it stands in a vessel; locally, `chem_tool smooth`): charles: no row
  stands, six gone (record made again); thermometer, thermometer_ideal: none; freezing_point: its four stand; ammine and
  alum: their rows of the bath (ammine 5 and 6, alum 4 and 5, alum 18), the same with and without this stage and on 720's
  code (main's): not this stage's, told apart.

## Phases

| Phase | What | State |
|---|---|---|
| 793.1 | The rows traced to the plunger's body changing number at a press | done |
| 793.2 | `drag_stands` takes "in"; the test | done |
| 793.3 | The walk of what it reaches; charles's record made again | done |
| 793.4 | The ask (request 386, signed by the inbox on the user's behalf) | signed |
| 793.5 | The train's gate: Stage 646's lifted flask (dumas) had its stopper 0.67 px apart from it the frame it went from standing to apart (the stopper placed by its holder's rect, then by the lift's). A pressed item in a vessel stands only when nothing is on it (a syringe; not a stoppered flask, drawn apart from its press as before). `smooth*` 35/35, charles 0 rows, dumas its record | done |
