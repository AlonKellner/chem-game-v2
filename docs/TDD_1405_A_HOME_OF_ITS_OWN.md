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

**Not looked into**: whether a player with authored experiments has to scroll to reach their own replays. The test says only
that the row is not in view at once.
