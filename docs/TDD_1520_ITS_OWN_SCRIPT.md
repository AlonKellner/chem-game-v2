# Stage 1520: a script entry is keyed by its own script

Tooling; no behaviour, no record, no limit moves. Found by QA (the findings ledger's Q-22), asked by Watch.

## The hole

The gate skips a ctest entry that has passed at the same key (`tools/gate_cache.py`). An entry that runs a script and names what it reads
(`reads:PATH` labels, Stage 119) was keyed by those paths and its command's words. The script itself was in the key only where a label
named it. Stages 1453 and 1481 changed `tools/remote.py`; `remote_self_test`, labelled with two other files, was taken from main's pass
before them, and neither gate ran it.

Of the 235 labelled script entries, 5 lacked their own script or a module it imports: `remote_self_test`, `free_play_self_test`, `pace_self_test`,
`pace_points`, `pace_covered`. 9 more lacked a script that theirs names by path.

## The change

- **`reads_of`**: what an entry reads is its labels and the scripts it runs (`own_scripts`) that no label holds: those its command is
  given, whole or inside a word; the modules they import, at any depth and wherever in the script; and those that the given ones name
  by path (itself alone: it may be a word in a comment).
- **All three places** that key or judge such an entry read it: the key by its labels, the key by its reach (an entry given a built
  program has both, and either was a hit), and the entries over the time limit.
- An entry whose labels hold its scripts keeps its key, so its passes stay. One with no label has no key and runs always, as before.

Not covered, by a reading of the scripts' text (a path there may be a word in a comment):

- **A second step**: a script named by path only in one of the scripts above that the entry was not itself given, or imported by one
  that is named by path. It may touch `pace_self_test`, `pace_points`, `pace_covered`, `remote_self_test`, `smooth_record_self_test`,
  `smooth_blame_self_test`, `compile_cost_self_test`, `sleep_cost_self_test`, `pass_ab_self_test`, `pass_times_self_test`, `census_self_test`,
  `kit_unpack_self_test` and `asan_frames`. `kit_unpack_self_test`, for one, is keyed by `tools/ci.py`, not by the `tools/commit_gate.py`
  it imports.
- **A path put together at run time**: `pass_coverage_self_test` (`slots.py`) and `smooth_blame_self_test` (`ci.py`), found by a search for the
  usual forms.

## The cost

On the 785 stages landed in the 7 days to 2026-12-25, about 1,400 more runs of the 14 entries, 8 runner-minutes a week by their recorded
costs. `pace_self_test`, `pace_points`, `pace_covered` and `remote_self_test` are 1,240 of them, at about 310 landings each:
they import most of the landing tools. Reading the scripts adds about 3 s to a selection.

## Tests

`tools/test_gate_cache.py`, on a small repository and ctest's own list of it: a change of the script, of a module it imports inside a
function, of one that module imports, and of a script named by path is no hit, with the labels on something else; a change of a script
neither entry uses is a hit. On the code before, the four fail.
