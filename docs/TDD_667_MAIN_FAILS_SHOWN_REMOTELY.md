# TDD 667: a failure shown on main's own tip by a remote run is main's (Stage 667)

**In short:** a train is let past an entry main itself fails (Stage 337), but only where main's verification
(`main.yml`, `verify-main.yml`) ran the entry and saw it fail. An entry main's verification does not run is never
known, even after a session shows main's tip fails it. Now a remote run (`make remote-check`) on main's own tip
counts too: it is main's verification of the entries it ran.

No behaviour of the lab changes, and no record does.

The inbox (2026-12-21): "Haze's 653 can't land: the train counts known failures only from main's verification runs,
and none has run carry_record since 588. Haze has proved main's tip fails it identically (run 50823635509) ... when a
train's failure is reproduced on main's own tip by a remote run, it should count as main's known failure, with that
run's evidence and an owner, without waiting for the daily verification."

## 1. Why main's verification did not see it

`carry_record` runs `chem_tool` inside `sh -c "..."`, labelled `reads:data`, `reads:bench/carry` and
`reads:tools/carry_record.py`. gate_cache keys such a script by those paths and any binary of the tree given to it as
an argument of its own (Stage 119), so not by the `chem_tool` named inside the string. A change to the game's code
alone leaves its key as it was, and its cached pass skips it on main and in every train. Stage 653 changed
`data/pace.json`, its key moved, and its train ran it and failed it. Main fails it the same (run 50823635509), and no
run of main's has. The key is the next stage's (668).

## 2. What changes

- **`tools/ci.py`**:
  - `remote_known(main_sha, ...)` reads the newest `REMOTE_RUNS` (30) finished runs of `remote.yml` and keeps those
    on main's own tip: the run's commit has one parent, a commit of main's first-parent line up to `main_sha`
    (`git rev-list --first-parent`), and adds only `.remote/` files (GitHub's commit API: a branch's run, or one with
    a change of its own, is not main's).
  - Of those, newest first, each entry's verdict is the newest run's that ran it: a failure there is known
    (`workflow` `remote.yml`, the run, its commit as `since`). A newer run that passes it clears it.
  - `known_failures` adds them where main's verification knows nothing of the entry; what it does know stands.
  - `run_failures` reads a remote run's results from its `out-*` artifacts (`results-*.json`), as a gate's are read from
    `results-*`.

## 3. Verification

| Phase | What | Result |
|---|---|---|
| 1 | `tools/ci.py --self-test`: a remote run on main's tip that failed an entry is known; a branch's run, one at main's commit with a file of its own, and an entry a newer run passed are not | pass |
| 2 | `tools/ci.py known` on main's tip (433820b9f) | `carry_record` alone: `remote.yml`, run 50823635509, since 433820b9f |
| 3 | `make gate SKIP_GODOT=1` | ok (181 entries, 102 s) |
