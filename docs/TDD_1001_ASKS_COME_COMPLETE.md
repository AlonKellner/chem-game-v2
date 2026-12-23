# Stage 1001: a sign-off is asked complete

The inbox, 2026-12-23 (the bottleneck is landing; late findings are its fourth cause): 768 landed 26.5 % dearer and
was found on main after the land. 827's pace was found at its train, and 924 and 946 asked three times piecemeal. 779,
a screen stage, was rejected three times for want of person-paced control tests. What the train or main would find
late is found before the ask.

## What

`tools/ask_complete.py`, called by `inbox.py ask` for a sign-off (`make ask`, or the tool itself):

- **A behaviour stage** is one whose branch changes what an experiment's pace reads: `native/core`, `native/game`,
  `native/tables`, `native/datagen` or `data/`. The records `make records` writes after the hold are left out
  (`data/pace.json`, `data/times.json`, `data/sources.json`). It is asked only after `make pace-hold` ran over every short
  experiment, on exactly what is asked, and held. `check_pace.py --hold` stamps what it held in
  `native/build-core/pace_held.json`, for this tree's own build only. The stamp records the content of those paths as a
  tree id, so it is the same before and after the commit that takes it. A later change to them, a hold of some
  experiments only, or a failed hold, each refuses the ask. Only the Mac counts instructions; CI counts none.
- **A screen stage** is one whose branch changes `native/game/src/ui*`, `lab/ui*`, `native/hosts/godot` or
  `engines/godot`. It is asked only when its branch adds or changes lines inside a `TEST_CASE` named "at a person's pace"
  (the name the lab's person-paced tests already carry) or "person-paced". The inbox still judges whether that test moves
  the cursor as a person would; the name alone does not pass it there.
- **Refused**: `!! ask: ...` for each lack, and nothing is put in the inbox. `INCOMPLETE='why'` (`--incomplete`) asks
  anyway, with what is lacking and why written into the request's summary, for the inbox to judge.

Tooling stages, docs and tests alone are asked as before.

## Self-tests

`ask_complete.py --self-test` runs in a scratch repository:
- nothing changed, or tooling only: complete;
- the lab changed: refused until held;
- some experiments held, or the hold failed: refused;
- held: complete, and still complete after the records and the commit;
- changed after the hold: refused;
- a test changed after the hold: still complete;
- a screen file: refused until a person-paced case's lines are changed; a test that is not person-paced does not count.

No limit loosened and no test weakened. Tooling only: no behaviour of the lab and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `ask_complete.py`, the stamp in check_pace's hold, the refusal in `inbox.py ask`, `make ask INCOMPLETE=` | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
