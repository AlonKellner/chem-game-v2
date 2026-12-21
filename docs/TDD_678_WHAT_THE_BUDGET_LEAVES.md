# TDD 678: what the budget leaves (Stage 678)

**In short:** the commit gate runs the entries a change reaches, the cheapest first, within a budget. An entry this Mac had never
timed was guessed at 5 s, so it went last and was left out, most of them entries of a tenth of a second. The runners' own
times now stand in. An entry whose own test or data file the branch changed runs first. The gate says how many it left and
where their names are. The long experiments' instructions, which no land holds, are held once a day on this Mac.

No behaviour of the lab changes, and no record does.

The inbox (2026-12-21): the runners' costs where this Mac has none; "short entries whose own data or test file changed always
run, whatever the budget"; the gate prints how many affected entries it left out, with the names in its log; the gate's time
before and after; "If other entries read data files their key doesn't name, fix them in the same stage and tell me how many".
And of Stage 676: "The eleven long experiments and the two in parts are outside make land's hold: run them once a day where
this Mac is quiet ... so a slowdown there isn't found by chance."

## 1. What was wrong

- Of 3,320 entries, 484 had no time on this Mac (2026-12-21): new ones, renumbered ones, ones no gate here had reached.
  `UNMEASURED_S` made each 5 s. The runners had timed all of them: 0.12 s at the median, 319 under a second.
- Stage 674 added numbers to `data/sources.json`. The entry that reads that file, `lab_tests.provenance.3`, was left out of
  its commit gate and failed on its train.

## 2. What was made (`tools/gate_cache.py`)

- **The runners' costs** (`runners_fetch`, `runners_costs`): the newest passed full gate's history (`preland.yml`'s artifact
  `gate-state-core-full`), fetched once a day at most into the shared costs, each entry's least time, by its case (a
  renumbered entry keeps it). They stand under this Mac's own: where both exist, the runner's over the Mac's is about 1.0.
  A fetch that fails is said, tried again after an hour, and costs nothing: the last ones stay.
- **An entry's own files first** (`own_first`): outside the budget, the entries whose test file the branch changed, or a
  data file they read (the impact map's), the cheapest first within one more budget. A file over 150 entries read is no
  entry's own (`data/benches/lab.json`: 352). What does not fit is said and stays in the budget's queue.
- **What was left is named**: the line at the gate's end says how many and where: `native/build-core/Testing/left_out.txt`,
  a name and its cost a line.

## 3. The long experiments, once a day (`tools/pace_daily.py`)

- **Which:** what `make pace-hold` leaves: the eleven of over 30 s and the parts of the two in parts, eighteen plays
  (`check_pace.py --hold TOOL long`).
- **Tried** on this Mac under others' load (2026-12-21): 18 of 18 held, 1,163 s of CPU, five of them known since Stage 591.
- **When:** at a `make`, in a process of its own, where main has moved since the last hold, twenty hours have passed and no slot
  is held or waited for; after two days whether the Mac is quiet or not. Instructions do not depend on the load; the quiet
  is for the others' sake (`nice`, four slots).
- **On what:** main's tip, built in a tree of its own (`~/Library/Caches/chem-game-v2/pace/tree`).
- **A miss** is an alarm put to the Inbox (`tools/alarms.py`): the experiments, and the stages landed since the last hold that
  passed that changed the game or its data. One slowdown is one alarm, until a hold passes. A run that came to nothing (a
  build that failed) is no verdict, and is tried again after two hours.

## 4. Measured (2026-12-21)

A change that reaches every entry, within the commit gate's budget (30 s on 6 cores):

| | Before | Now |
|---|---|---|
| Entries within 10 s, by their cost | 3,068 | 3,019 |
| Without a time | 431 | 1 |
| Chosen | 1,984 | 2,246 |
| Left to main's verification | 1,084 | 773 |
| The chosen's measured cost | 180 s | 179 s |

The gate of this stage's own tree at 18:22 (622 entries reached, the tooling's 41 among them): 445 run, 107 s in all (its
tests 104 s, 323 s of them summed); 177 left, each named. Stage 682's an hour before, without this: 666 entries run, 114 s (its
tests 100 s, 281 s summed). The reach of the two differs, so the times say that the gate costs what it did, not that it is
faster: the budget is the same, and what changes is which entries it is spent on.

## 5. What a cached entry reads beside its key

`tools/reads_audit.py` runs each cached entry under strace on a Linux runner and holds the repository's files it opened to
those its key names (its `reads:` labels; for `chem_tests` and `lab_tests` the data).

Every cached entry was run under `strace` on a runner (run 50866124605, 2026-12-21, 39 runner-minutes; `--most 20`), and
what it opened of the repository was held to its key. **19 of 3,225 entries read a file their key does not name:**

| Entries | What they read | The fix |
|---|---|---|
| 13 of the test binaries' (`corpus.1`–`3`, `equilibrium.3`, `.4`, `kept_tiles.4`, `.5`, `lean.4`, `schema.5`, `state.1`–`4`) | the corpus, two old saves, the pass's host, the lab's sources | `named_outside`: a binary's key holds what the entry's own test source names in its strings, whether or not the impact map holds the entry |
| `pass_limits` | every bench | its label: `data` whole |
| `pass_profile_self_test`, `smooth_record_self_test`, `census_self_test`, `table_cost`, `pace_converge` | the shader; the experiments; the times and `quiet_godot.m`; `parts.json` (two) | a label each |

The 13 had been right wherever the impact map holds them (Stage 390) and wrong for an entry it does not. Held to the audit's
own list, the new keys leave none of the 19.

What the audit does not say: 237 entries were stopped after 20 s, and what they read later was not seen; 4 did not pass under
`strace` (`compare.3`, `compare.4`, `refraction.12`, `asan_frames`), so what they read may be short. An entry whose
source makes a path up at run time from a variable is not seen by `named_outside`; the audit, run again, would show it.

## 6. Met on the way

- **The conductor's tools** (`tools/train.py` `own_tools`). It started again on main's new `train.py` or `land.py` alone, and
  runs `ci.py` in its own process. Stage 667 (landed 16:26) taught `ci.py` main's failures that a remote run showed; the
  conductor of 15:07 never read it, and Stage 668 failed its train at 18:12 on `carry_record`, main's own failure. It now
  watches every module it has loaded from `tools/`.
- **How long such a failure is known** (`ci.py` `remote_known`). It read the newest thirty remote runs, four hours of a busy
  day, so the run that proved it would have left the list while main still failed. It reads a hundred. Their commits come
  from this machine's git, so GitHub is asked no more than before. A list that cannot be read is no longer "none": what was
  known before stands, and it is said.
- **An alarm answered** (`tools/alarms.py`) is not asked again for a day (it was twelve hours), or until a stage its answer
  names has landed and main's run on it still fails. One that stopped holding for a moment (a newer run under way) forgot
  its answer: request 134 asked what 131 had answered 22 minutes before.
- **A text through make.** `$(SUMMARY)` between double quotes lost the "$1" of "$10" to make and ran what stood between
  backquotes in the shell. `$(call text,NAME)` passes it as given (question 133's answer said "a 0 limit").
- **One full smooth walk a stage** (the user, 2026-12-21). `smooth_record.py walk` warns of a second. What a walk can leave out:
  a stage whose digests all hold and that changes no drawing needs none at all. Fourteen of the 93 experiments take half
  the cost (`flames` alone 11 %), so the first few are worth choosing by what the change touches.

## Phases

| Phase | Status |
|---|---|
| The runners' costs, own files first, what is left named | done |
| The long experiments once a day | done |
| What a cached entry reads, audited | done: 19 of 3,225 keys missed a file, all 19 fixed |
| The gate's time before and after | done |
| The gate of the final tree (the audit's keys, main merged) | ok, 2026-12-21: 1,638 entries run, 725 left and named, 92 s |
