# Stage 1338: a pour goes where the hand is

Playtest on main bff954172 (the inbox, 2026-12-25), three faults of the screen, each tested first at a person's pace
(`native/tests/game/test_puzzle_help.cpp`, `(Stage 1338)`).

## 1. A pour into the cup the hand has left

Puzzle 1 by hand: the oil and water carried to cup C and poured three seconds, let go, the pointer at cup B half a second
later and pressed four seconds: all of it went into C, the pointer over B. A press while the vessel came back from its
pour (`pouring` still set: Back, what ran dying away, then Return) was taken as "pressed again: it tilts again", over the
vessel it had left, wherever the pointer was. With 0.8 s the vessel was back in the hand and the press poured into B.

Now (`Ui::Impl::pour_next`): a press while it comes back is the last pour's again only over the vessel it poured into.
Over another vessel it can pour into, the last pour is let go (what runs dies away into the vessel it ran into, as it
does on any let go), the vessel comes back to the hand, and once there, the button still held and the pointer still over
that vessel, a new pour begins from the hand (`begin_pour`, the press's own code). Let go before it is back: nothing is
poured where the hand went. The test plays 0.2, 0.5 and 0.8 s between the cups: C takes no more than what was running as
it was let go, B takes the second press's.

## 4. Reset with a beaker in hand

Puzzle 1: the layers taken up, reset, the acid clicked and cup A held: the acid was never taken up and the oil and water
went into A. Reset opens the bench again (`Ui::Impl::begin`), and the hand kept the index of what it held. `begin` now
empties the hand (`stop_pouring(false)`: nothing told to the new lab; carrying, the pour panel, a drain's line).

## 5. The cabinet's parts unnamed in the tree

Six "item (no name)" and one "button (no name)" in puzzle 1's cabinet: the parts' boxes (`drawer:*`) and the glass
tubing's (`tubing:new`) have their names painted under their boxes (`ui_paint.cpp`), and the tree read only what is
drawn inside an element's box. For these the name under the box is their label, as painted.

## Records

No record moves: the screen's hand only (no play presses again while a pour comes back, and no play resets with a vessel
in hand); no limit is moved.
