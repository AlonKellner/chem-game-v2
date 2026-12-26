# Stage 1580: what a search proves main fails is kept as main's known

Tooling (the train); no behaviour of the game, no record, no limit moves. Found by Watch on 2026-12-26.

## What happened

Main failed `shares_drift` from Stage 1393's land (12:33) on. Main's full run does not run that entry, so it was never among main's known failures.
The train of six stages (d36644612) failed on it alone among those new to main. Its search ran main 9315c741e alone at 14:03 and said so: "main's own
failure, not stage-1542's: none left out for it, halved" (Stage 1021). The finding was then forgotten: the half went out on the same main, bound to
fail on the same entry, then its first stage alone, which "failed alone: out of the queue". The mend (Stage 1576) waited behind them.
Nor could it be said by hand (`train.py known`, Stage 932): the guard against patterns asked for a dot in the name.

## The change

- `main_fails_told`: the entries that ctest's summary names `(Failed)` in the run on main alone, among those searched for, are kept in the by-hand list,
  by "the conductor", with main's commit. They are held as any of that list: until main's own verification passes them, 24 hours at most
  (`LAND_KNOWN_MOST_H`). One cut at its time limit is not kept: that may be the Mac's load.
- `hand_refused`: a name with no dot is taken where `native/CMakeLists.txt` adds a test of that very name. Patterns and parts of names are refused as before.

A stage that itself breaks the same entry in another way would be let past while main fails it. That is so for each of main's known failures
(Stage 337), and main's owner finds it when the first is mended.

## Tests

`train.py --self-test` (`self_test_932`): `shares_drift` taken, `shares`, `shares.*` and an empty name refused; of a log with one failed, one cut at its time and
one not searched for, only the first is kept, with main's commit; no log, nothing kept.
