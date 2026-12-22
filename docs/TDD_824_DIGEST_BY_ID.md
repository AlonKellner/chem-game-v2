# TDD 824: the digest names species and reactions by id

Behaviour: none; every digest moves once, 0 readings.

## Why

Adding one listed reaction to `data/reactions.json` moved the lab's digest, and with it every session's and golden
record's, though no reading moved. Stage 800's three equilibria sat ahead of the equilibria the data's families make
(precipitations, acidities), which moved three places on. The digest (Stage 181) wrote:

- each list by reaction (`remainders.reaction`, `remainders.nucleation`: a cell and rated reaction an entry;
  `flows.extent`: a cell and reaction) by its places not nought, and the count of its places (`nums`, `plain`), and
  `flows.reactions`, the count of reactions itself;
- each list by species by the species' place: a cell's amounts and grains, its size classes (`grades`), a flow
  carried over (its key's low 16 bits), a front, what lies on a wall (`lying`, `lying_out`, `floor_out`), what an
  outlet carries (`solids_from`, `carried_of`, `carried_sizes`).

A species added to `species.json` moved it too: the data's listed species come before the phases made of its liquids
(Stage 532, `estimators.json`), so even one appended at the file's end moves every made phase a place on. Stage 43's
"the tables grow only at their end" has not held since.

The save was never the cause: it names its species and reactions by id (Stage 177) and lays its lists in the lab's
tables by them (Stage 544).

## The change

The digest alone (`Ctx::digest`); the save's bytes, its schema, `migrate_save`, the C API (`cg_lab_digest` is a
string) and the Godot host are as they were.

- `state::Ctx::ids` (`state::DigestIds`): the lab's species, its simulation's own rated reactions and equilibria
  (`Simulation::rated()`, `equilibria()`: a reaction made instant or inert by a law, Stage 386, is in the lists the
  step keeps), each in its order. `species_id`, `reaction_id` name a place by them ("#N" where none).
- `Field::digest_as`: a field's digest form, written in place of its save's. Every list above is written as a JSON
  object keyed by id (so sorted), its entries not nought, with no count: a reaction's
  `{id: [[cell, value]...]}`, a cell's amounts `{id: n}`, a carried flow `"key-without-species:id"`.
- `flows.reactions` is no longer digested (`object` leaves out a part not digested, as `some` does).
- `Lab::digest_by_place`: the same digest with no ids (each place "#N"), D6's self-test's.

What can still move a digest when chemistry is added: the step itself where it reads a table's order. Inserting keeps
the others' order, and a species absent or a reaction idle adds exact noughts, so none was found: the sessions on the
put-in tables give the same digests command for command.

## Phases

| Phase | What | Test |
|---|---|---|
| 1 | `DigestIds` in `Ctx`; `Field::digest_as`; every list by species or reaction digested by id, sorted, sparse, no count; `Lab::digest` from the lab's species and the simulation's lists; `Lab::digest_by_place` | `table set: a species and reactions put in before others move no digest ... (Stage 824)`: two gases after the listed species (the made phases two places on) and a rate law and an equilibrium halfway down the reactions (every made reaction two places on): the pressure and demo sessions, the same digest after every command, the same report; self-test: by places they differ (16 of 18, 25 of 29 commands) |
| 2 | A save loaded on the build's reactions reversed | `state: a save names its species by id ... on reactions in another order, the same digest (Stage 177, 824)` |
| 3 | The records made again: every digest moved, no reading | `test_state.cpp`'s three old saves' digests (053ad509..., e3af8efd..., 72f5c596... before); `make sessions` (demo, pressure: 0 readings moved); `make verify-record` (on the runners); alum's and solubility's points (`records_fan.py record --ids alum,solubility`, the Mac's) and `make pace-parts` |
| 4 | Docs | GAME_SPEC §13 The digest, §18 D6, Ions as species ("grows only at its end" gone); ARCHITECTURE; CHANGELOG |
| 5 | The sign-off: the inbox's, on the user's behalf (request 449); landed at the quiet moment Flow named (q418) | — |

## The cost, once

Every recorded digest: the 96 golden records' digests (`bench/verify/*.jsonl`), the two sessions', the two parted
experiments' points (alum, solubility), three pinned in `test_state.cpp`. No reading moved, so nothing is listed for
the user (`make approvals`). Times, shares and the plays hold no digest.
