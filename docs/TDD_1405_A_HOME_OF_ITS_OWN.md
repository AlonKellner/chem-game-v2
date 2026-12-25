# TDD 1405: the Godot suite has a home of its own

Tooling only. No behaviour of the game, no test and no limit changes.

`run_tests_parallel.sh` ran the Godot host's suite in the player's own folder (`user://`: on this Mac
`~/Library/Application Support/Godot/app_userdata/Chem Game v2`). From 2026-12-25 09:06 that held an experiment authored in the
game, "tap". It lengthened the Experiments list, the replay that
`test_a_journal_is_kept_only_with_the_players_approval_and_watched_again` presses was off the screen, and every local run
failed at `test_host_smoke.gd:431` (13:41, 13:56, 14:43), whatever the branch. GitHub's runners start with no such folder and
passed. The suite also wrote there, in `saves/` and `exports/`.

One build, three runs:

| `user://` | Pass | Fail |
|---|---|---|
| the player's | 31 | 1 |
| an empty home | 32 | 0 |
| the empty home, "tap" copied in | 31 | 1 |

The suite now runs with `HOME` a new empty folder, removed after it, and `XDG_DATA_HOME` unset (Linux's Godot reads that
first), its scripts' parse check too. The home's path is written as it really is: with a `//` in it, as macOS's `TMPDIR` gives,
four tests fail. Two suites at once pass, each in its own. It fails if nothing was written there, so a Godot that finds the player's folder another way is noticed. Windows keeps
`user://` by `APPDATA`: as before there, where only GitHub's runners run it.

## Only what mktemp made is removed

The first version (0e04254fa) took the home as `$(cd "$(mktemp -d ...)" && pwd -P)`. The inbox's review found that with
`mktemp` failing (a full disk, a wrong `TMPDIR`) `cd ""` stays where it is: the home was the repository, and the exit trap
removed it. It never happened. Now `mktemp`'s own output is kept and must be a directory `chem_gut_home.*` in `TMPDIR`;
otherwise the script exits 1 before Godot is run, and the trap asks the same of the path again before it removes it. `TMPDIR` is
taken by its real path first: the runners' `mktemp` tidies a `//` and this Mac's keeps it, and the guard's second version
refused every run there.

ctest `suite_home` (`tools/test_suite_home.sh`) runs the script in a throwaway project with a stand-in for Godot: `TMPDIR`
not there, not writable, `mktemp` answering nothing, another folder, a path with `..`, a home that is not there (each: exits
nonzero, Godot not run, no file touched); a good run, `TMPDIR` with a last slash and with a `//`, by either
`mktemp` (passes, its home gone); nothing
written in the home (fails). Given the first version it fails at the first five, the project or the folder beside it removed,
and at the sixth, Godot having run.

**Not looked into**: whether a player with authored experiments has to scroll to reach their own replays. The test says only
that the row is not in view at once.
