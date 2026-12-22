# Stage 738: what a thing in hand can do with what it is over, as chips beside it

GAME_SPEC §13.3 "What the pair can do". The user's requirement of 2026-12-22 (U14; R-UI-7, R-UI-8; roadmap T-UI-5),
part (a) of the design the inbox answered on the user's behalf (question 210, all as recommended). Built on Stage 691's
rule (`lab::pours_into`, `lab::in_reach`) and on Stage 679's screen.

## 1. The user's words

"when with an element in hand, and you hover over another element, their interaction HUD should pop up, with options
like "pour" which on a click immediately dumps all contents as if poured in an instant and when held starts the hand
pour for a specific quantity, or "inside" if it fits, or whatever else is possible between the held element and the
placed element."

## 2. One rule

`lab::actions(carried, placed, instruments)` (`lab/actions.hpp`) lists everything the pair can do, by name, the first
what a plain drop on it does; none: it is put down beside it. Each action has its words, a warning where it may not do
what is hoped (never a refusal: the user's rule), whether it goes on at a rate when held, and whether it is a chip of its
own (the pour menu's) or what a drop does.

| Carried | Placed | Actions |
|---|---|---|
| a vessel | a vessel it pours into | pour, pour gently (held: at a rate), tip each solid, to the mark, salt bridge, stand it in, on its mouth or tube to it, upside down |
| a burner | a vessel | heat; a spirit burner onto a balance's pan |
| a balance, a spectrophotometer | a vessel | onto (set on its pan, into its well) |
| an electrode | a vessel; a balance | stand it in; onto |
| a density meter | a vessel | sample |
| a vessel | a refractometer, a density meter | sample |
| a pipette or a burette | a vessel | fill (an empty pipette draws to its mark), deliver (its tip in the mouth) |
| a vessel | a balance, a spectrophotometer | onto |
| a vessel | an oven, a spirit burner; a burner | heat; a flame test of what it holds |
| a vessel | a rack, a centrifuge | load |
| a stopper, a balloon, a condenser | a vessel | attach |

The rows are the screen's `drop` and its pour menu as they were (Stages 27 to 691), read into one place. A pour of more
than the placed vessel holds is warned of on its chip.

## 3. The chips

The pour menu was a box of fixed size at the middle of the old screen. It is now a column of chips beside the placed
element (on its right, or its left where the lab's edge is near), the amount typed and the slider over them: one chip a
`lab::actions` chip, in its order, and "cancel". Their names in the element tree are the menu's as they were
(`panel:pour`, `panel:tip:<species>`, `panel:stand`, ...), so no tutorial and no play changes for them.

- **Hover.** Something carried over an element it can do something with, rested there a third of a second (passed over
  on the way to another, none: the bath's chips stood over the dish beside it, and the dish's press was theirs, in
  `test_over_brim.cpp`), shows the pair's chips beside all a press takes the element by; they stay while the
  pointer is on them, and go as it leaves both. Not in a guided step: its card names the gestures (Stage 691: "right-click
  the flask"), and a card that names the left button must still stop the player it misleads (`test_pour_reach.cpp`).
- **Click.** A press on a chip pins the chips as the right button does (Stage 691), and does what it says, all of it at
  once (the inbox's 2A): its pour drawn as every pour is, the arriving layer over 0.3 s (Stage 666).
- **Hold.** A press held on a chip that goes on at a rate (a pour) past 0.35 s is a hand's pour into the placed element,
  as the left button pours over it (Stage 27), counted as it goes ("12.5 mL poured" over it); let go, it stops. A tip
  held at a rate is a later stage's (the lab has no tip at a rate yet).
- **The right button, the keys, the tree.** The right button over a vessel pins the same chips (its default amount as it
  was, the slider's 50 mL); Shift+Enter is the right button for the keys (Stage 691); the element tree names each chip,
  so the text player and the agents reach every action the rule gives.

## 4. Tests

| Test | What it holds |
|---|---|
| `test_actions.cpp` | the rule over built benches: a pour first, held, gently, stand, bridge, invert; a pour past the brim warned, not refused; the mark; a drop's one action (heat, onto, attach); nothing (put down beside) |

## 5. Left for the next parts

- (b) the controls on the elements (valve, stir, tare, cap, centrifuge), with T-UI-2's widgets: mock-ups asked first.
- (c) every tube end a handle, the salt bridge's legs among them (T-UI-6).
- A held tip at a rate: the lab's.
