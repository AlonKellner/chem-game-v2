# TDD 1246: a focused label's ring of actions, and a mystery's answer

`docs/roadmap/PUZZLES.md` §9 (on branch stage-677), approved as q1181; R-LESSON-2. Built on Stages 1245 and 1170.

## What it does

- A press on a HUD label, or Enter on it (Tab stops at each label), opens a ring of chips about it; its vessel takes
  the focus outline. Both fade over 0.15 s. The pointer leaving label and ring, Escape, or the keyboard's focus going
  on closes it.
- The chips by type (`labels::Type::actions`; elements `label:<item>:<type>:<action>`):

| Type | Chips |
|---|---|
| own | `edit` (Stage 1170's field, where the label stands), `remove` |
| goal | `counts` (its terms, in the slot's words, and its hold time), `progress` (a percent, "met") |
| mystery | `answer`: "a guess, to check", then "right" or "wrong: it held ..." |
| given, marker | none; a text cut on the label is shown in full over it |

- A chip's element tells its value without a press; a press shows it in the box over the ring.
- A solved secret bench's mystery label: a tick, or a cross and "it held ..." under its text (formulas; grams in the
  element and the box). The element: `guess, right: "..."` or `guess, wrong: "..."; it held ...`.

## Choices

- **One ring**: `chip_ring`'s layout is `ring_about`, used by both; the pair's is as it was.
- **The box's room** is reserved for the longest it may read, so no chip moves when one is pressed.
- **Labels under the open ring** fade out on screen but stay in the element tree and Tab's order.
- **Solved** is Stage 1170's latch (`LabView::solved`): on a bench that is not secret a mystery stays a guess.
- **What it held** is what the vessel holds as it is told: after a pour, what is in it then, not what it began with.

## Left

- A "card" chip to a substance's page of the compendium (Year1's, once there is one).
- The hazard type (Mishap).

## Tests

`native/tests/game/test_label_actions.cpp`. No record moves.
