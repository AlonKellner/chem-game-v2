# TDD 1026: three playtest faults (the black card, the stir)

Found by play (journals p-earths, v4, p-metals). Each is a card asking what the lab does not give.

| Phase | What | State |
|---|---|---|
| 1 | alkaline_earths' hydroxide step: the card after the pours, the Ca2+ tube stood on it, checked | done |
| 2 | The black card in the free lab's supplies | done |
| 3 | metal_unknown's last step: the stir taken, and checked | done |
| 4 | Records (not made in this stage's work) | open |
| N | Sign-off | |

## (a) The card refused at alkaline_earths' step 3

Repro, strict, at step 3: `hover booknote:supplies`, `click item:black_card`, `click square:46,6`: "Not now. The tutorial
asks: ...". A strict step takes only its own play's gestures, and the card was in the text (Stage 966) but not in them.
The step also passed at the fourth pour, before a player could look.

Fix: the play ends with the card set down on a free square and `ca_oh` carried onto it; a fifth check, "the Ca2+ tube on
the black card", `{"item": "ca_oh", "held_by": "black_card"}`; the card says to pour all four first.

No condition said that a holder holds an item (a rack's or a card's place leaves `place` "bench"), so `held_by` is new:
a condition key beside `on`, `under` and `drains_to` (`conditions.hpp`, `conditions_json.cpp`, `conditions.cpp`,
`schema_tables.cpp` and the two schemas, `recorder.cpp`'s words, `tutorial.cpp`'s watches).

## (b) The card not in the free lab

TDD 945 and 966 say the free lab offers it. The free lab's supplies are `data/benches/lab.json`'s items without "at", a
chosen list (not the author mode's palette), and the card was only in the palette. Fix: added to that list. That bench is
the demo's too, so the demo's cabinet holds it (its strict steps do not take it).

## (c) metal_unknown's stir

Repro: replay v4 or p-metals to the step "Iron comes out": "stir" is refused ("Not now: wait for the lab (Iron comes
out)"), "10x" is taken and the step passes unstirred. Its one check was waited on, so the step had no gestures: a step's
gestures are live only while a check that is not waited on is open. Fix: a check `{"item": "iron_sulfate", "stirred":
true}` before the waited one; the stir is taken, and the iron waited on after it. No report row changes.

## Records

The strict runs of alkaline_earths and metal_unknown now do what they did not (the card; the stir), and `lab.json`'s
supplies are part of the demo's digests. Those records (`bench/verify`, the demo's session, the times) are to be made
again. `data/times.json`'s reading time for alkaline_earths is set from the longer card (144.5 to 156 s, computed from the
text); its screen time is not.

## Records (verify made again on the runners)

- alkaline_earths and demo: digests moved, every reading unchanged (the card's gestures at step 3; the card in the lab bench's cabinet).
- metal_unknown: 65 readings at step 12 moved beyond their resolution because the stir now happens (iron at the step's end 0.0005 g -> 0.0029 g; pH and conductivity with it); every report row still passes. Listed for the user's approval (make approvals; Stage 597: land first, approve after).
