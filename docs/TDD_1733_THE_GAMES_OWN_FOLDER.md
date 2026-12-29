# TDD 1733: the game opened by a tool has a folder of its own

Stage 1731 kept our tools' own labs off the player's files. Three tools open the game itself (`scenes/main.tscn`), which reads and
writes the player's progress, settings, journals and the bench to go on with: `tools/sleep_cost.py` (`make sleep-cost`),
`tools/minimise_probe.py` (`make minimise-probe`) and the smoke of `tools/package.py`. Asked by the Judge on 2026-12-29. A player's
game is as it was.

| Phase | What | Test |
|---|---|---|
| 1 | `tools/own_user.py`: a temporary folder in which Godot puts `user://`: by `HOME` on macOS, `XDG_DATA_HOME` on Linux, `APPDATA` on Windows. The three tools open the game in one | ctest `own_user_self_test` |
| 2 | The host ends the game (exit 3), with nothing read, where `LAB_USER_UNDER` names a folder and `user://` is not in it. Unset, as for a player, it does nothing | `tools/own_user.py --try`, run by `run_tests_parallel.sh` on macOS and Linux: on its own folder the game opens its lab; put in another it ends 3, none of its files written |
| 3 | `tools/check_tool_scripts.py` reads the tools of `tools/` too: a command that opens the game with no script of its own is given `own_user()`'s folder | ctest `tool_scripts_self_test`; it names each of the three tools as they were on main |
| 4 | `make screenshots` that stops early fails: a wait given up on now makes the exit code 1 (it was 0) | read from its exit code by `tools/o4_record.py --status` |

**What the check does not read.** Commands written in the Makefile, in shell scripts and in the workflows; and one put together other
than as a list in the code. `make run` is the player's own game on purpose. The package's smoke for the web runs in
a browser's temporary profile.

**On Windows** the smoke of the package is what holds phase 2 (the Godot suite's try is macOS's and Linux's).

**Not mended.** Why `make screenshots` stops after its fourth shot (the solution does not boil down in the frames it is given;
the ledger's reported:1798528751).

**Tried on the Mac.** With the player's folder listed before and after (424 files, by size and time): the try of phase 2, `sleep_cost.py`
to its end (asleep 0 frames, 0.6 % of a core; woken in 23 ms) and the Godot suite (34 of 34) changed none of it. Another job's `play.gd`
wrote Godot's own log there in the same minutes: the engine keeps that for any script run on the player's `user://`; the game reads
nothing from it, and it is left as it is. `minimise_probe.py` was not run: it takes the focus from whoever is at the Mac.
