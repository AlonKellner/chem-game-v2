# TDD 1164: a water tap

Puzzle system 10 (the puzzle walkthroughs' 9 "Clean sand, from the tap" and 42 "Clean up the spill"; the inbox's order of
2026-12-24, on the user's word): water enough for any rinsing (90 L; Stage 1234 says so on the screen), so that a small dish and many rinses are the puzzle, not the
bottle.

## Design

- **No matter from nowhere.** The world is closed (GAME_SPEC §1.9): what the tap gives comes from a cell, the water main's,
  as a burner's gas comes from the gas main's. It holds 90 L at the room's temperature, a quarter of an hour of it full open. (First 900 L,
  whose enthalpy no cell's integer holds, then 360 L, whose enthalpy as a float64 is rounded by 5e-7 J, over 293 K some 2e-9 J/K:
  T2 saw it, and T2 stays as it is.) Its
  water is counted in the totals like any other, and M1, E1 and the entropy's checks hold with it as they stand.
- **Pure water.** The lab's water is pure everywhere; a tap's salts would be a second water with a name of its own. Said on
  its card, and in `data/simplifications.json`.
- **Nothing is joined.** The tap stands on the bench, its spout three squares (10 cm) out past its foot. What it lets out
  leaves through the air as an outlet's water does (Stage 174: in drops while little passes) into what stands under the
  spout: the highest open vessel its squares are over, no taller than the nozzle. A vessel is slid under it and away, as
  at a sink; nothing open there, its water is on the floor, a puddle. (First designed as a burette, set on a vessel's
  mouth: a tap that is carried to the dish is not a tap.)
- **Its handle** is the stopcock's control (`cap`, 0 to 1, a slider in Details): open all the way 100 mL a second, in
  proportion between. How much to take is judged by eye or by the vessel's marks; no amount is asked for.
- **On a bench**: `{"id": "tap", "kind": "water_tap", "at": [col, row]}`; also in the author's palette.
- **Its readout**: how much it gives a second, what it is over, and that its water is the main's.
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
| 1 | The main's cell, its water through the air into what is under it; `cap`; its spec, its number's source | written |
| 2 | Its picture, its stream's, its handle in Details, its reader's text | written |
| 3 | Its look, a play at a person's pace, the gate | done |

## Found on the way

A quantity a kind reads is read of no other thing (Stage 184). The tap reads `tap`, how far it is open, and so with it in the
game every burette's own `tap` read nothing: titration waited for ever at "Open the tap". `a11y.10` and `a11y_gaps.2` caught it.
A vessel's own is read beside it now, with a test.
