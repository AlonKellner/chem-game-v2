# Stage 1349: what the hand is over while it holds something, and a panel pinned, told

Playtest round 2 on main bff954172 (the inbox, 2026-12-25), two faults of the tree, each tested first at a person's
pace with a hand player's lines (`native/tests/game/test_hand_player.cpp`, `(Stage 1349)`).

## (a) The hand on a vessel, with something in it

job: the iron's pipette taken up, the hand on cuvette m5 and then m1: both said "Nothing that can be told changed";
with an empty hand the same pointing said "empty cuvette, for x = 0.5". A vessel's value in the tree is what the details
tell of it (`told_of`, through the one door, Stage 679), given to the item the details show (`told_shown`): the item
hovered with an empty hand, the item carried while one is carried. So the vessel under a full hand was told only by its
headline, which held no label.

Now (`ui_a11y.cpp`, `carried_over`): while the hand carries something, the vessel on the bench under it (never what it
carries) is told as the hovered one is with an empty hand: its label and what may be told of it. A sighted player sees
the cuvette and its label sticker as before; the details, open, still show what is carried.

## (b) A panel pinned

An open panel and a pinned one both read "selected", and the press that pins or unpins said nothing changed (the job
player pinned the supplies without knowing, and they covered step 5's beaker). A booknote's value now says it: "pinned
open: a press unpins it", "open, not pinned", or "shut, not pinned"; the press that pins or unpins changes it, and so it
is told.

## Records

No record moves: the tree only. No limit is moved.
