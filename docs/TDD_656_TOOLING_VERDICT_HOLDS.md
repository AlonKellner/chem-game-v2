# TDD 656: a tooling train keeps its verdict over a game land (Stage 656)

**In short:** a tooling train (Stage 375's lane) was gated again whenever main moved by more than the versions. Game
trains land every 30–60 minutes, and a tooling train's gate takes 40–60, half of it waiting for runners, so a tooling
train landed only when the game lane was quiet. Now its verdict holds over a game land where no entry its change
reaches also reaches what main changed. That is the same question a game train is already asked over a tooling land,
answered by the gate's own keys. Scripts both changes reach are run again here in seconds. Main's verification stays
the backstop.

No behaviour of the lab changes, and no record does.

The inbox's answer to q97 (2026-12-21, on the user's behalf): "(a) first, as recommended ... Keep it safe: a
self-test where a game land that does reach a gated entry still re-gates, and main's verification remains the
backstop."

## 1. The measurement (make kpi, 24 h to 2026-12-21 09:00)

- 5.36 h wasted per landed stage. The queue is 77.9 h of the 124.2 h of delay.
- Ten tooling trains passed CI and were made again: "main moved while the train was gated (a tooling train over N
  files main changed)". That is 1,133 runner-minutes, 24% of all CI waste (77.8 runner-h).
- 628, 632, 641 and 642 rode one train, which passed at 21:00, 22:42, 23:47, 00:26, 01:07 and 01:57 and landed at
  02:16, once the game lane had gone quiet. 634 and 612 were stacked on it and were dropped each time.
- Those six stages hold 41.6 h of the delay, a third of it.

## 2. What changes

- **`carried_over`, a tooling train.** The rule applies to the train's own files (`own`) and main's (`moved`), the
  versions and the added documents aside.
  - **Files both changed.** One that both made the same (`same_file`: one blob at both tips) does not count. Nor does
    a document under `docs/`, or `native/CMakeLists.txt`, where the tooling lane's lines are its self-tests' alone:
    those are looked at as main's changes. Any other file both changed gates it again; `Makefile` too, since it
    drives every gate.
  - **The listing** (`gated_reached`): the tip's scratch is configured in `native/build-listing` (about a second,
    nothing built) and its ctest listing read with the impact map. No scratch at the tip, or a failed configure:
    gated again.
  - **An entry's reach** (`entry_reach`), as the gate keys it:
    - its `reads:` labels and its map's files read;
    - the repository's paths its command names, with a tools/ script's modules at any depth
      (`workflow_imports.imports`);
    - an unlabelled shell script under tools/: all of tools/;
    - an entry that runs a binary of the tree: any file of the game's (`GAME`);
    - an unlabelled script under tools/ that is no self-test: anything (its reads are not known).
  - **Both reach it** (`reached_both`): `own` reaches an entry by its paths; `moved` by its paths, by any game file
    where it runs a binary, or by anything where its reads are not known.
    - An entry that runs a binary: gated again.
    - Scripts, each measured at most `LAND_RECHECK_MOST_S` (300 s; gate_cache's costs, 60 s where unmeasured): the
      verdict holds, and `settle` runs them on the new tip after `remade_on` (`recheck_here`: ctest of those entries
      under `slots.py`, a minute's wait at most). A failure, or no slots, gates it again.
- **`make_train`** writes the shares measured after a land (`data/shares.json`, `bench/verify/shares_pending.txt`) into
  the game's trains alone (`tooling_scratch`). They are read by every `reads:data` entry, and in a tooling train they
  made it reach most of the game's.
- **`LAND_TOOLS_CARRY=0`** restores the rule before Stage 656.

## 3. Verification

| Phase | What | Result |
|---|---|---|
| 1 | the night's eight re-gated tooling trains replayed through the rule as first written | 2 of 8 hold: `pass_limits` (a labelled shell script taken as all of tools/), the shares and `native/CMakeLists.txt` both changed, entries reading `native` reached by the train's CMakeLists |
| 2 | a labelled script is keyed by its labels (as the gate keys it); CMakeLists of the train's and the shares left out | 6 of 8 hold. 4 run 3 to 9 scripts again here (gate_queue, merge_drivers, workflow_imports, ...: at most 26 s measured); 2 hold with none; 2 gated again (`Makefile` both changed). The first, 5b3f21bd3 at 20:20, would have landed 628/632/641/642 six hours sooner |
| 3 | `gated_reached` on this worktree (a configure, the listing, the map) | 1.6 s; a tip with no scratch: None (gated again) |
| 4 | `recheck_here` of gate_queue, merge_drivers, workflow_imports, for real under the slots | passed, 26 s |
| 5 | `train.py --self-test` (`self_test_656`: reach by labels, imports, shell, binary, unknown; a game land that does reach a gated entry is named, the inbox's case; held, scripts run again, gated again over a binary, a long script, not listed, code both changed, Makefile; same blob, documents and CMakeLists both changed; `LAND_TOOLS_CARRY=0`; `recheck_here` passed and failed; the shares in game trains alone) | ok |
| 6 | `make gate SKIP_GODOT=1` | ok (175 entries run, 89 s) |

## 4. What it leaves to main's verification

- An entry whose reach the listing and the map do not show: a binary entry that reads a file the map has not seen
  yet, or a script whose labels are incomplete. The gate keys these the same way, so it would miss them too.
- A semantic clash inside a document both changed, which no entry reads.
