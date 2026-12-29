# Stage 1592: the games a person plays, in a list

Watch, 2026-12-26; the Inbox: the user was about to play Minecraft, which `tools/playing.py` (Stage 1586) did not see.

Built: `tools/games.txt`, a line a game: a name and a part of its program's path. Minecraft has two, its launcher
(`/Applications/Minecraft.app/`) and the java it brings (`~/Library/Application Support/minecraft/runtime/`). This Mac's own
list, `~/Library/Caches/chem-game-v2/games.txt`, is read as well: a line there counts within seconds, with no land. Steam's games
and our own are seen as before, without a line. The program's own path is what counts, never a command line.

`slots.py play-hold` starts again where `playing.py` or `memory_cap.py` changes, as it did for its own file alone (Stage 1590).

Tests: `playing.py --self-test`: both of Minecraft's programs; another java, and a command that names Minecraft's, are none; a
line that would find every program is left out.

Left out: a game played in a browser has no program of its own; the flag file is for it.
