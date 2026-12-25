# TDD 1170: secret vessels and the player's own label

Puzzle system 3 (the inbox's table of puzzle systems, 2026-12-24); R-LESSON-2; `docs/roadmap/PUZZLES.md` §9 (on branch
stage-677). Design asked of the inbox as q1088 and answered on the user's behalf: build as recommended, the goal term that
reads a second label goes to Flow's goals schema; pH stays shown until q707; person-paced Ui tests for the label's typing.

## What it does

- A bench, tutorial or entry may say `"limits": {"secret": true}` (GAME_SPEC §13.10). While it holds and the bench is
  not solved, a vessel tells its label, what an eye sees and its temperature (and pH, until q707), never what it holds.
- Solved: once every game goal is met at once, a saved latch (`secret_solved`) opens the bench for good.
- Any vessel takes a second label of the player's (`relabel`, at most 24 characters), typed on its readout's "label"
  button, saved, shown and spoken.
- On a secret bench a goal of the player's own may not name a substance: it would probe what a vessel holds.

## Where it is told, and so where it is withheld

`Ui::Impl::told_of`, the one door the readout and the element tree (and so the text player and the automatic beginner)
read, drops on a secret bench: substance lines, pressure, conductivity, the spectrum and its peak. Also withheld:
`described` and the provenance lines under the readout; a search by what a vessel holds (`search.cpp`); the lab report's
contents; species in pour chips, sensing pickers and notices (a reaction's notice is not given at all); the pressure and
conductivity record buttons; the debug panel. Optics and the picture still draw from what a vessel holds: colour, solids
and layers are what an eye sees.

**Not withheld, by intent:** the C API's view, saves and journals (the truth, as every limit leaves them); a game goal's
text (the author's); the cabinet's themes (what is in the cabinet is labelled stock); a copy of the bench edited in the
author mode.

## Phases

| Phase | What | Test |
|---|---|---|
| 1 | `Limits::secret`: read, written only when true, the strictest holds it, the schema takes it | `secret: the limit is read...` |
| 2 | `told_of` and the readout on a secret bench: label, colour, temperature; no substance, no kPa | `secret: a vessel tells its label...` |
| 3 | the latch: solved once the game goals are met, kept when one stops, saved and loaded | `secret: opened once the goals are met...` |
| 4 | `relabel`: set, cleared, 25 characters refused, saved, told | `secret: the player's own label...` |
| 5 | search by labels alone | `secret: a search finds a secret vessel...` |
| 6 | notices name nothing held | `secret: what is noticed of a secret vessel...` |
| 7 | a goal of the player's own names no substance until solved | `secret: a goal of the player's own...` |
| 8 | typed at a person's pace: the vessel clicked, "label", "acid?" key by key, Enter; readout and element tree say it | `test_ui.cpp` (Stage 1170) |

All in `native/tests/game/test_hidden_contents.cpp` (its name holds no "secret": the remote run's file filter passes such
names over) and `test_ui.cpp`.

## Records

No bench on main is secret, and the new fields are written only when set and not digested: no record moves. The JSON
schemas (`data/schema`) are made again for the new limit and command.
