#!/usr/bin/env python3
"""Whether a person plays on this Mac (Stage 1586, docs/TDD_1586_WHILE_A_PERSON_PLAYS.md): while one does, no GPU run of
ours starts and this machine's slots drop (tools/slots.py), and main's carry hold waits (tools/main_holds.py).

A person plays when
  - a program of Steam's games runs (under steamapps/common), by the path of the program itself, never by a word of a
    command line: a search for the game by its line finds the search;
  - a program of tools/games.txt runs, or of this Mac's own list, ~/Library/Caches/chem-game-v2/games.txt (Stage 1592:
    a new game is one line there, and counts at once), by its path too;
  - our own game or Godot's editor has its window open: a Godot with a window and no script of ours (Stage 1557);
  - the flag file is there: touch ~/Library/Caches/chem-game-v2/playing (rm it when done; forgotten, it counts for
    FLAG_MOST_S after its last touch).

  playing.py              # who plays, if anybody (exit 0 where somebody does, else 1)
  playing.py --self-test
"""
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import memory_cap  # noqa: E402

STEAM = re.compile(r"/steamapps/common/", re.I)
FLAG_MOST_S = float(os.environ.get("PLAYING_FLAG_MOST_S") or 12 * 3600)
ASKED_S = float(os.environ.get("PLAYING_ASKED_S") or 5)  # what the machine runs is listed this often at most
last = {"at": 0.0, "who": []}


def lists():
    return [os.path.join(os.path.dirname(os.path.abspath(__file__)), "games.txt"),
            os.environ.get("PLAYING_GAMES") or os.path.expanduser("~/Library/Caches/chem-game-v2/games.txt")]


def games(paths=None):
    """(Stage 1592) [(name, a part of its program's path, in small letters)] of the lists. A part shorter than eight
    letters, or with no folder in it, would find programs that are no game: that line is left out."""
    out = []
    for path in lists() if paths is None else paths:
        try:
            with open(path, encoding="utf-8") as f:
                lines = f.read().splitlines()
        except (OSError, ValueError):
            continue
        for line in lines:
            name, eq, part = (x.strip() for x in line.partition("="))
            if eq and name and not name.startswith("#") and "/" in part and len(part) >= 8:
                out.append((name, part.lower()))
    return out


def flag_path():
    return os.environ.get("PLAYING_FLAG") or os.path.expanduser("~/Library/Caches/chem-game-v2/playing")


def godot_of_a_person(cmd):
    """Our game or the editor, by its command: a Godot with a window and no script (every tool of ours gives it one, -s)."""
    return re.match(r"(\S*/)?[Gg]odot[^/ ]*( |$)", cmd) is not None and not re.search(r"\s(-s|--script|--headless)(\s|$)", cmd)


def who(programs, command, flag_age=None, listed=()):
    """[(pid, what)] of what a person plays: PROGRAMS [(pid, the program's path)], COMMAND(pid) its command line (asked of a
    Godot alone), FLAG_AGE the flag file's age, None without one, LISTED games()."""
    out = []
    for pid, p in programs:
        if STEAM.search(p):
            out.append((pid, p))
        elif name := next((n for n, part in listed if part in p.lower()), None):
            out.append((pid, name))
        elif re.match(r"godot", os.path.basename(p), re.I) and godot_of_a_person(c := command(pid)):
            out.append((pid, c))
    if flag_age is not None and flag_age < FLAG_MOST_S:
        out.append((0, f"the flag file {flag_path()}"))
    return out


def people(now=None):
    """who() of this machine, now (asked anew ASKED_S after the last time). A test's: PLAYING=0, nobody; PLAYING=flag, the
    flag file alone."""
    if os.environ.get("PLAYING") == "0":
        return []
    now = time.time() if now is None else now
    if now - last["at"] >= ASKED_S or now < last["at"]:
        try:
            age = now - os.path.getmtime(flag_path())
        except OSError:
            age = None
        programs = [] if os.environ.get("PLAYING") == "flag" else [(p, memory_cap.program(p)) for p in memory_cap.every()]
        last.update(at=now, who=who(programs, memory_cap.command, age, games()))
    return last["who"]


def said(found):
    """FOUND in a few words, without the machine's folders."""
    names = [re.sub(r".*/steamapps/common/([^/]+)/.*", r"\1", w) if STEAM.search(w) else w[:60] for _, w in found]
    return ", ".join(list(dict.fromkeys(names))[:3])


def self_test():
    sts = "/Users/x/Library/Application Support/Steam/steamapps/common/Slay the Spire 2/SlayTheSpire2.app/Contents/MacOS/Slay the Spire 2"
    godot = "/Applications/Godot.app/Contents/MacOS/Godot"
    lines = {1: godot + " --path engines/godot", 2: "godot --path engines/godot -s tools/pass_times.gd", 3: "godot --headless --path x",
             7: sts + " +connect_lobby 1 -nomod"}
    assert who([(7, sts)], lines.get) == [(7, sts)] and said(who([(7, sts)], lines.get)) == "Slay the Spire 2", "a Steam game"
    # a search for the game, or a tool given its folder, is no game: only the program counts
    for prog in ("/usr/bin/pgrep", "/bin/sh", "/opt/conda/bin/python3.13"):
        assert who([(8, prog)], lambda _: f"{prog} -f {sts}") == [], prog
    steam = "/Users/x/Library/Application Support/Steam/Steam.AppBundle/Steam/Contents/MacOS/steam_osx"
    assert who([(9, steam)], {9: steam}.get) == [], "Steam itself, open with no game"
    assert who([(1, godot)], lines.get) == [(1, lines[1])], "our game"
    assert who([(2, godot), (3, godot)], lines.get) == [], "our own runs"
    assert who([], None, flag_age=5) and not who([], None, flag_age=FLAG_MOST_S + 1) and not who([], None), "the flag, and one forgotten"
    # (Stage 1592) Minecraft, no game of Steam's: its launcher and the java it brings; another java is none
    mine = games(lists()[:1])
    java = "/Users/x/Library/Application Support/minecraft/runtime/java-runtime-epsilon/mac-os-arm64/java-runtime-epsilon/jre.bundle/Contents/Home/bin/java"
    both = who([(4, java), (5, "/Applications/Minecraft.app/Contents/MacOS/launcher")], lines.get, None, mine)
    assert [p for p, _ in both] == [4, 5] and said(both) == "Minecraft", both
    for prog in ("/Library/Java/JavaVirtualMachines/jdk-21/Contents/Home/bin/java", "/usr/bin/grep", "/bin/zsh"):
        assert who([(6, prog)], lambda _: f"{prog} {java}", None, mine) == [], prog
    import tempfile
    with tempfile.TemporaryDirectory() as d:  # a new game is a line; a line that would find every program is left out
        own = os.path.join(d, "games.txt")
        with open(own, "w") as f:
            f.write("# a word = /Applications/No.app/\nTetris = /Applications/Tetris.app/\nAll = /\nShort = java\nnothing\n= /x/y/z/w/\n")
        assert games([own, os.path.join(d, "none")]) == [("Tetris", "/applications/tetris.app/")], games([own])
        assert said(who([(6, "/Applications/TETRIS.app/Contents/MacOS/t")], lines.get, None, games([own]))) == "Tetris"
    was = os.environ.get("PLAYING")
    os.environ["PLAYING"] = "0"
    try:
        assert people() == []
    finally:
        os.environ.pop("PLAYING") if was is None else os.environ.update(PLAYING=was)
    print("playing.py: ok")
    return 0


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        sys.exit(self_test())
    found = people()
    print(f"plays: {said(found)}" if found else "nobody plays")
    sys.exit(0 if found else 1)
