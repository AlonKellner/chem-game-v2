# TDD 1731: a tool's play leaves the player's own files alone

A fault a player meets: our tools wrote into the player's own progress. Found by Year1 on 2026-12-29; asked by the Judge from
Watch's ledger (reported:1798527903). The game is as it was: no default, limit
or test of the lab changes.

**What happened.** `ChemLab`'s `progress_path` is `user://progress.json` unless it is set (`native/hosts/godot/chem_lab.hpp`),
and `tools/play.gd` and `tools/screenshot.gd` never set it. So `make pass-cost`, `pass-times`, `compile-cost`, `carry-gpu`, the
glare's play and `make screenshots` read what the player has met and done, and wrote what the tool's own play met. Main's
holds run `carry-gpu` on the Mac after a land that changes how a carried body is shown, with nobody asking for it.

**What is not known.** Which entries of the player's file came from a tool. The file was last written at 00:16:49 UTC on
2026-12-29, within the minute main's holds ran there; that is no proof. The file is left as it is: what happens to it is the
user's decision.

| Phase | What | Test |
|---|---|---|
| 1 | The host's `authored_folder` and `pictures_path` can be set, as `progress_path` and `packs_folder` could. An empty one is off wherever it is used: nothing read, nothing written (it was joined to a name and became a path in the working folder) | GUT: `test_a_lab_with_no_folder_of_the_players_keeps_nothing_and_warns_of_nothing` |
| 2 | The three labs `play.gd` and `screenshot.gd` make have all four empty before they enter the tree, where `_ready` reads them | ctest `tool_scripts` |
| 3 | `tools/check_tool_scripts.py`: every script of `engines/godot/tools` that makes a `ChemLab`, or loads `scenes/main.tscn` (then its journals, resume and settings too); a form it cannot read is refused | ctest `tool_scripts_self_test`: nine scripts it must refuse, `play.gd` as it was among them |

The host's test makes the same gestures twice on a bench whose supply no file built ahead has a picture of: with a folder, a
captured picture and a kept bench are written there; with all empty, no file, no folder, no warning and no error. With phase
1's guards taken out it fails: the bench was written into the Godot project. On main's two scripts the check names four faults at each
of the three labs.

**The player's files.**

| File | A tool's script before | Now |
|---|---|---|
| `progress.json` | read at its start; written whenever something was met, looked at or done | off |
| `pictures.json` | read at its start; written when a supply's picture not built ahead was captured | off |
| `authored/` | read at its start; written only by the author mode's "keep", which no script presses | off |
| `packs/` | read at its start | off |
| `resume.json`, `settings.json`, `journals/` | not touched: only `scenes/main.tscn` sets them | as before |

**Who opens `scenes/main.tscn`.** `tools/sleep_cost.py` (`make sleep-cost`) and `tools/minimise_probe.py` (`make
minimise-probe`), both by hand, and `tools/package.py`'s `--smoke` of the packaged game. These run the game itself on the player's
folder, and are not mended here. No script of `engines/godot/tools` loads the scene.
