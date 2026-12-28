# TDD 1698: a refusal's reason is read on the screen (GAME_SPEC §13.26)

## The fault

`Ui::Impl::message`, the reason of a refused action ("flask" stands there, the trash is empty, ...), was painted only
inside the Details panel, which is shut by default. Every refusal's reason was set and never seen. Stage 1663 drew its own
line for one notice (`held_back`, "the solids stay packed in the beaker") and said so.

## The line

One notice line, the Stage 1663 one: `paint_held_back` at `BENCH.y - 20`, in S1's style, over the room and never over the
bars or the vessel in hand, eased half a second each way (SM1). It now tells both `LabView::held_back` and a new
`message`:

- a message is told once when it is first set (`message_seen`); the same refusal tried again after it has gone is told again;
- it stands by its length: 3 s, and 1 s more for every 15 characters past 40, 8 s at most (Judge, 12-28);
- a new reason while another stands does not jump: the standing one eases out and the new one eases in (`held_back_next`);
- cut to the bench's width at a word boundary with "...";
- `held_back_moving()` counts it in `at_rest()`, so a frame never keeps its time while the line moves.

## Tests (each fails first)

- `at a person's pace: a refusal's reason is read on the screen with the Details panel shut (Stage 1698)`: never readable
  before; first seen between 0.1 and 1 s, up at 2 s, gone at 5 s.
- `at a person's pace: a new refusal replaces the one shown by easing, and the same one is told again (Stage 1698)`: no
  frame moves by more than 14/255; the second reason arrives whole; the first, again after it has gone, is told again.
- `threaded: a frame keeps none of its time while the notice line stands or eases (Stage 1698)`: fails with the
  `held_back_moving()` term out of `at_rest()`.

## Mishap's leftovers (Stage 1663 and 1644)

The lost mark's easing is filled for every goal, not only the game's; a frame-by-frame check of Storage's "lost" word;
the "heal for 4 s" comment corrected; the CHANGELOG's quotation of the line corrected; the spill sweep counts benches that
stopped before any shake (none); the spill comment names the battery's two pots.

## Not done here

The text view's reading of the notice (it reads drawn text, so it is spoken as the line is drawn) is not asserted by its
own case; a picture of the line is in the ask.
