# Stage 1209: a spoilt bench and its fresh start

Puzzle system 7 (`~/Library/Caches/chem-game-v2/inbox/puzzle-systems.md`): restart after a ruining mistake, a hint
offered. The inbox's answer to q1084 3(a): declared failures only. The user's iteration-2 notes (relayed by the inbox):
"a ruined bench offers a hint that fits the mistake"; hints always available (Puzzle's help layer). Walkthrough 2, "One
cup short": "the acid goes into A, onto the water ... neither can be had back. The bench starts again."

## What it does

- **The lab.** A bench may list `"spoils"` (GAME_SPEC §13.5): each an `id`, a `name`, a `hint`, a goal's `terms`, and
  optionally `item` and `for_s`, judged as a goal is (`goal_met`). They are kept apart from the goals (`Impl::spoils`,
  `LabView::spoils`), so no slot, no hand-in and no puzzle's "solved" sees them. Once one is met, `Goal::spoilt` is set
  for good, and a warning notice says "the bench is spoilt: <name>" once. They are saved (state field `spoils` since
  1209, written only where a bench has some; history, not digested).
- **The screen.** While a spoil is spoilt and not gone on from (`spoils_told`), a card stands over the bench, beside
  Stage 1124's question: "The bench is spoilt", the mistake's name, "Hint: ..." wrapped, and two buttons,
  `spoilt:again` ("start again") and `spoilt:on` ("go on"). It takes every press while it stands, and records none.
  "start again" calls `reset_bench`, the clock's reset (Stage 148) pulled out to be shared: the bench opened again as
  it was opened, a pair a pair again, a tutorial from its start, the hand emptied (the card may come up with a vessel in
  hand), its spoils untold. "go on" puts the card away and leaves the bench as it is.
- **Puzzle 2** declares its mistake in each of its cups: 50 g of water (more than one cup's 40: two waters met) with
  2 mmol of chloride, the hint "Water and acid never part once they touch. Only one liquid can wait in another's cup
  without mixing: which?". (Stage 1372: above 40 g and above 1 mmol, from the goals' limits; `docs/TDD_1372_GENTLE_SPOIL.md`.)

## Tests

`native/tests/game/test_puzzles.cpp`:
- the lab: puzzle 2's three spoils unspoilt at the start; a right move (the oil onto A's water) spoils nothing; the
  acid onto A's water spoils `mixed_cup_a` alone, said once; poured back out it stays spoilt; a save keeps it; a spoil
  without a hint is refused;
- at a person's pace (`lab::Pupil`, frame by frame through `Ui::locate`): puzzles opened from the list, the acid poured
  onto A's water by a held pour, the card drawn with the mistake and its hint, "start again" pressed (the bench fresh:
  no chloride in A, C's acid back, no spoil spoilt), the mistake again, "go on" pressed (the card gone, A as it was).

## Records

No record moves: no experiment's bench declares a spoil. The bench's, the catalogue's and the save's JSON Schemas gain
the key (`make schema`), a golden for the user after landing (the inbox's 1112).
