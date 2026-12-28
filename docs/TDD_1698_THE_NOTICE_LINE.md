# TDD 1698: a refusal's reason is read on the screen (GAME_SPEC §13)

## The fault

`Ui::Impl::message`, the reason of a refused action ("flask" stands there, the trash is empty, ...), was painted only
inside the Details panel, which is shut by default. Every refusal's reason was set and never seen. Stage 1663 drew its own
line for one notice (`held_back`, "the solids stay packed in the beaker") and said so.

## The line

One notice line, the Stage 1663 one: `paint_held_back` at `BENCH.y - 20`, in S1's style, over the room and never over the
bars or the vessel in hand, eased half a second each way (SM1). It now tells both `LabView::held_back` and a new
`message`:

- a message is told once as it is SET: `message` is a `ReasonWords`, a string whose every setting is stamped, and the line takes a stamp higher than the last it read (review: a repeat with nothing between told again; a face swapped in does not make an old reason new; a rollback of the lab does not wipe the line, `begin()` for another bench does);
- the line's time does not run while a menu covers it (a refusal in the list of experiments);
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

- No case of its own (named by the review, left): a supply's rollback leaving a standing line alone, a refusal queued while a held-back line stands, a pair's face swapped away and back, and the line standing through an author's reopening of the same file. Each is by reading and by the review; they are the next cases of a notice-line follow-up.

The text view's reading of the notice (it reads drawn text, so it is spoken as the line is drawn) is not asserted by its
own case; a picture of the line is in the ask.

## Fail-first: cases that pass on main

passes on base: at a person's pace: with Storage open a lost slot says lost, and the corner card fades away (Stage 1644): the case gains a frame-by-frame reading of the slot's "lost" word, and every goal of that bench is a game goal, so the dropped `g.game` filter changes nothing it can see; the reading guards the easing (a quarter second) that already stood, and Stage 1644's own case would fail if the easing were removed.

passes on base: every bench and puzzle, every vessel shaken at once, is quiet (Stage 1663): it gains a count of benches that stopped before any shake, and on main there are none (every bench opens and stands); the count is a guard for a bench written after today, and a comment fix (the battery's two pots) that no run can fail.

## Review round 3 (mended)

- the stamp counter is atomic (the author's test and the recorder run screens on other threads); `held_back_moving()` counts a stamp only of words; the alpha stays down under a menu so the line eases in when the list is shut (new case: a refusal made under the experiments' list); `begin()` for "author" leaves the line standing; stale comments mended.
