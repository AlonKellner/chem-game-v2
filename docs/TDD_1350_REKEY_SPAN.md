# Stage 1350: the rekey case's span decided by what happens in it

The user, 2026-12-25 (through the inbox): "fix the span now, recommendation approved".

## What was wrong

`rekey: at a change of what lies in a tube of Le Chatelier's bath seen close ... (Stage 248)` (`native/tests/game/test_rekey.cpp`)
holds the pixels traced again at its changes to 8 % of those read. It watched until the first two changes of any kind.
Stage 946 (its walls' heat, carried whole from Stage 924) moves the bath's timeline a little, and so which changes came
first:

| | the window's changes | traced | of read | share |
|---|---|---|---|---|
| main at e609e6874 | the bath's own contents (232 px); tube 13's (801 px) | 1033 | 18054 | 5.7 % |
| Stage 946 at f21c2e911 | tube 13's (807 px); tubes 14 and 15's together (837 px) | 1644 | 18054 | 9.1 % |

A tube's change costs what it did (801 px against 807); only the pixels whose rays pass its rows (871 to 908) are traced
again, as the case promises; every change is a step of a tube's colour, none a wall's temperature. The share judged
which changes came, not the rekey.

**Said plainly: a tube's change alone costs about 8.9 % of the frame's reads today** (801 of some 9,000, on main at
e609e6874). The case's 8 % is met only by the average with the bath's cheaper change.

## The mend (A)

The span is decided by the events in it, never by what they cost: the case watches until a change of what lies in a
tube and a change of the bath's own contents have both been met, each at least once (1,200 frames at most), and fails if
either never comes. The ceiling stays 8 %; no limit moves.

## Owed (B)

A tube's change alone under 8 % (today about 8.9 %): which of its ~800 traced pixels are needed. In the backlog, and in
the case's comment.

## Records

No record moves: a test alone.
