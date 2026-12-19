# TDD 601: a slimmer context (Stage 601)

**In short:** each session's context carries less of what it does not use. No behaviour of the lab changes, and no
record does.
- CLAUDE.md is cut from 27.5 KB to 9.8 KB. Its command catalogue and per-header map move, verbatim, to the documents
  they summarise.
- Every make's banners are said once per worktree, not at every make.
- `make remote CMD=` passes its command through as written.

T-DEV; it was recommendation 3 after the measured pain points (2026-12-19), with the user's "proceed with your
recommendations".

## 1. What was found

Eleven sessions' transcripts, 2026-12-16 to 19, were measured:
- 88 compactions;
- an average turn carried 229k tokens of context;
- CLAUDE.md, 26.7 KB (about 7k tokens), was in every turn of every session;
- make's banners were printed 1,145 times.

Two parts of CLAUDE.md made up 80% of it:
- its command catalogue: 13.7 KB, some 50 targets, each with the stage that made it and every knob;
- its map of each directory's headers: 8.6 KB.
A session uses a few of the targets, and only the map of the layer it works in.

The banners were the same lines at every make: main's verification failed, a list waiting for the user, a sign-off's
verdict (up to 600 characters). Some sessions ran several hundred makes.

`make remote CMD='... > $OUT/x'` ran the redirect on this machine. The Makefile handed `$(CMD)` to the shell unquoted,
and make expanded `$OUT` as `$O` followed by `UT`. Two of this stage's runs were lost to it before it was found.

## 2. What changed

**CLAUDE.md** keeps:
- the stack;
- the layer rules (dependency direction, engine-free, the GDScript budget);
- a directory a line;
- the everyday commands: check, quick, gate, remote-check, records, sessions, approvals, ask, land, claim,
  play-ready;
- the standing rules (five minutes, bounded Godot, invariants, fetched data, regressions);
- the stage workflow, code style and references, unchanged.

**The moved text**, word for word:
- the full catalogue and the long rules (how tests become ctest entries, one full gate at a time, fetched data in full)
  go to `docs/WORKFLOW.md`, "Commands";
- the map goes to `docs/ARCHITECTURE.md`, "The map".

**`tools/said.py`**:
- The four banners (verify_main, train, approvals, inbox) run in one `$(shell)`, through a filter.
- Each line is said once per worktree, and again after an hour (`SAID_S`) or when it changes.
- `BANNERS=all` says every line at every make.
- The inbox's banner cuts the why to 120 characters; `make inbox-show` has all of it.

**`make remote`** passes `$(value CMD)` as one quoted word, so `$OUT`, `$?` and a redirect are the runner's.

## 3. What was checked

- `said.py --self-test` (ctest `said_self_test`) covers:
  - said once, then not again;
  - a changed line said;
  - another worktree's own;
  - an hour on, said again;
  - `BANNERS=all`.
- In a worktree:
  - the first make says main's failure;
  - the second says nothing;
  - `BANNERS=all` says it again.
- `make -n remote CMD='... > $OUT/check.txt 2>&1; echo "it'"'"'s $?"'` hands `remote.py` the command as written.
- `inbox.py --self-test`.
- The gate.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 601.1 | CLAUDE.md cut, the catalogue and the map moved verbatim | done |
| 601.2 | `tools/said.py`: the banners once per worktree | done |
| 601.3 | `make remote CMD=` as written | done |

## 5. Open

- 601.4: sessions that change CLAUDE.md's old map or catalogue meet a conflict when merging main. Their line goes to
  ARCHITECTURE.md "The map" or WORKFLOW.md "Commands" now.
