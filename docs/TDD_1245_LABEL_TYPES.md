# TDD 1245: label types and their HUD labels

`docs/roadmap/PUZZLES.md` §9 "Label types" (on branch stage-677), approved by the user as q1181, with Screen's review;
R-LESSON-2. Built on Stage 1170.

## What it does

- A bench's vessel may declare `"labels": [{"type": "given"|"mystery"|"marker", "text": "...", "right": true}]`
  (GAME_SPEC §13.10). A goal with `"item"` (Stage 1169) gives that vessel a goal label; Stage 1170's second label is
  the player's own.
- Every label is a HUD label above its vessel's mouth, tied to it by a thin line.
- The element tree names each `label:<item>:<type>` (`:2` for a second of a type), after `item:<id>`.

## The table

`lab/label_types.hpp` has one entry a type: name, spoken word, shape, texture, sign, colours, and whether an item
declares it, it asks (a "?" and `"right"`) or it is ticked. The schema, the reading of a bench, the element tree and
the placing read it. A new type is one entry; only a new shape, texture or sign needs drawing in `ui_labels.cpp`.

| Type | Shape | Texture | Sign |
|---|---|---|---|
| goal | arrow tag pointing down | dotted | target; a tick box |
| given | white rectangle | solid | flask, on a dark bar |
| mystery | pill | hatched, dashed edge | "?" disc; its text ends in "?" |
| marker | yellow disc | solid | its mark, bold |
| own | folded card | ruled | pencil |

## Choices

- **The stack**, from the mouth up: goal, given, mystery, marker, the player's own (as in the approved picture); the
  table's order.
- **Placing**: a vessel's labels are one stack with one line, straight down from its lowest label to its mouth. The
  stacks are placed from the left: each takes the free place nearest over its mouth (still over it), short of the next
  mouth, or goes up past what is in its way. So no line crosses a label (Screen's rule; a line may cross glass).
- **Where that cannot hold**: two mouths one over the other (a vessel in a bath), no room under the top bar or at the
  view's side, and in the frames a stack is easing to a new place.
- **Easing**: a label keeps its offset from its vessel's mouth, which eases (most of the way in 0.15 s, at most
  1500 px/s); the mouth is followed exactly, with the carried picture's own ease. A new label and one taken off fade
  over 0.15 s; the tick fades in. A bench just opened shows them at once.
- **Under panels**: a label an open panel would cover is not drawn and not told. One under the pair's ring of chips
  fades out; while the pour bar is held, the two vessels' labels fade to a quarter.
- **Textures** are approximated with lines and small circles. Text widths are estimated at 0.55 of the size a
  character; a text over 40 characters (a goal's name) is cut on screen and told whole.
- **A label takes no press**: a press goes to what lies under it.

## Left

- Stage 1246: the ring of actions on a focused label (compendium, what counts, edit and remove), the mystery's right or
  wrong once solved.
- Later: the physical sticker on the glass (Screen); the hazard type (Mishap).
- Stage 1247: puzzles 1, 2 and 22 relabelled.

## Tests

`native/tests/game/test_label_types.cpp`: loading, saving and refusals; the goal's and the player's labels; size and
anchor at three zooms; no overlap and no line across a label on a crowded bench; a secret bench; carried at a person's pace past another vessel's labels.

## Records

Labels are not digested and written only where there are any: no record moves. `data/schema` is made again.
