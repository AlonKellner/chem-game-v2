# TDD 1164: a water tap

Puzzle system 10 (the puzzle walkthroughs' 9 "Clean sand, from the tap" and 42 "Clean up the spill"; the inbox's order of
2026-12-24, on the user's word): water that never runs dry, so that a small dish and many rinses are the puzzle, not the
bottle.

## Design

- **No matter from nowhere.** The world is closed (GAME_SPEC §1.9): what the tap gives comes from a cell, the water main's,
  as a burner's gas comes from the gas main's. It holds so much water that no play empties it, at the room's temperature; its
  water is counted in the totals like any other, and M1, E1 and the entropy's checks hold with it as they stand.
- **Pure water.** The lab's water is pure everywhere; a tap's salts would be a second water with a name of its own. Said on
  its card, and in `data/simplifications.json`.
- **A tap runs as a burette runs.** It stands on the bench over a square; a vessel under it is filled by the stream its outlet
  gives, at a tap's rate, while it is open; an amount may be asked for, and it shuts at that. A vessel left under an open tap
  overflows as under any other stream, into the tray, and with nothing under it it runs into the tray too. No new pour: the
  outlet, the stream's picture and its sound are those there are.
- **Not a vessel to a player**: it cannot be picked up, poured into, heated, or put away with something in it. By instruments
  or not, its readout says "water main", open or shut, and how much it has given since it was reset.
- **On a bench**: `{"id": "tap", "kind": "vessel", "glassware": "water_tap"}`; also in the supplies, among the glass.
- **Reached as a hand reaches it** (GAME_SPEC §13.18): pointer, keys and reader's text, tested at a person's pace.

## Checks

- The totals before and after a hundred fillings, by the ledger: the main's loss is what stands in the vessels, the tray and
  the room's air.
- The four rinses of walkthrough 9, in salt left in a dish, against the dilution worked by hand; the sand's own held liquid is
  system 14's, so here a dish's last drops stand for it.
- A vessel left under it overflows; one asked for 50 mL holds 50 mL within the outlet's own step.
- Saved and loaded with the tap open, it goes on as the one not saved.
- No golden record moves: no bench there is has one.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The main's cell and the outlet, engine side | next |
| 2 | The commands, the bench, the supplies | |
| 3 | Its picture, its controls, its reader's text | |
