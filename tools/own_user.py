#!/usr/bin/env python3
"""(Stage 1733, docs/TDD_1733_THE_GAMES_OWN_FOLDER.md) The game itself (scenes/main.tscn) opened by a tool, on a folder of
its own: never the player's (progress, resume, settings, journals; Godot's own logs too).

    with own_user() as own:
        subprocess.run([*own.words, godot, ...])     # macOS and Linux: `env NAME=VALUE ... godot`
        subprocess.run([binary, ...], env=own.env)   # any system

user:// is under HOME on macOS (where no XDG_DATA_HOME is set), XDG_DATA_HOME on Linux and APPDATA on Windows. LAB_USER_UNDER
names the folder it must then be in: ChemLab::_ready ends the game, before it reads anything, where it is not.

    python3 -I tools/own_user.py --self-test
    python3 -I tools/own_user.py --try GODOT     # the game itself, headless, both ways (run_tests_parallel.sh)
"""
import contextlib
import os
import re
import subprocess
import sys
import tempfile
import types


def names(folder, platform):
    """What is set for a game whose user:// is to be under FOLDER, on PLATFORM (sys.platform's)."""
    home = {"darwin": "HOME", "win32": "APPDATA"}.get(platform, "XDG_DATA_HOME")
    return {home: folder, "LAB_USER_UNDER": folder}


@contextlib.contextmanager
def own_user():
    with tempfile.TemporaryDirectory(prefix="chem-own-user-", ignore_cleanup_errors=True) as d:
        d = os.path.realpath(d)
        set_, unset = names(d, sys.platform), ["XDG_DATA_HOME"] if sys.platform == "darwin" else []
        if sys.platform == "darwin":
            os.makedirs(os.path.join(d, "Library", "Application Support"))
        yield types.SimpleNamespace(folder=d, env={**{k: v for k, v in os.environ.items() if k not in unset}, **set_},
                                    words=["env"] + [w for u in unset for w in ("-u", u)] + [f"{k}={v}" for k, v in set_.items()])


def self_test():
    assert names("/t", "darwin") == {"HOME": "/t", "LAB_USER_UNDER": "/t"}
    assert names("/t", "linux") == {"XDG_DATA_HOME": "/t", "LAB_USER_UNDER": "/t"}
    assert names("T", "win32") == {"APPDATA": "T", "LAB_USER_UNDER": "T"}
    with own_user() as a, own_user() as b:
        assert os.path.isdir(a.folder) and a.folder != b.folder and a.env["LAB_USER_UNDER"] == a.folder
        assert a.words[0] == "env" and f"LAB_USER_UNDER={a.folder}" in a.words
    assert not os.path.exists(a.folder)
    for said, left in (("WARNING: 1 ObjectDB instance was leaked at exit (run with `--verbose` for details).", True), ("WARNING: 3 ObjectDB instances were leaked at exit", True),
                       ("WARNING: 2176 ObjectDB instances leaked at exit", True), ("ERROR: 1 resources still in use at exit", True), ("ChemLab: smoke: opened", False)):
        assert left_at_exit(said) == left, said
    print("own_user: the self-test passes")
    return 0


def left_at_exit(said):
    """(Stage 1985) Godot's word that objects or resources were left as it ended: "1 ObjectDB instance was leaked", "2176 ObjectDB instances leaked"."""
    return bool(re.search(r"ObjectDB instances? (was |were )?leaked|resources? still in use", said))


def opened(godot, at, under):
    """The game itself, headless, its user:// in AT's folder and told that it must be in UNDER's: (exit code, what it said, what of
    the game's own files it wrote)."""
    project = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "engines", "godot")
    r = subprocess.run([*at.words, f"LAB_USER_UNDER={under.folder}", "LAB_SOUND=1", godot, "--headless", "--audio-driver", "Dummy", "--path", project, "--", "--smoke"],
                       capture_output=True, text=True, timeout=120)
    wrote = [f for _, _, files in os.walk(at.folder) for f in files if f in ("progress.json", "settings.json", "resume.json")]
    return r.returncode, r.stdout + r.stderr, wrote


def tried(godot):
    """On a folder of its own the game opens its lab and ends 0, its sound playing and nothing of it left at exit (Stage 1985: one object
    was, each time a player closed the game); put in one folder and told to be in another (both ours), it ends 3
    with none of its files written."""
    wrong = []
    with own_user() as own, own_user() as other:
        code, said, _ = opened(godot, own, own)
        if code != 0 or "ChemLab: smoke:" not in said:
            wrong.append(f"!! own_user: on its own folder the game ended {code}:\n{said[-1500:]}")
        if "its sound was let go" not in said:
            wrong.append(f"!! own_user: the game ended with its sound held, or played none:\n{said[-1500:]}")
        if left_at_exit(said):
            wrong.append(f"!! own_user: the game left something at exit:\n{said[-1500:]}")
        code, said, wrote = opened(godot, other, own)
        if code != 3 or "not in LAB_USER_UNDER" not in said or wrote:
            wrong.append(f"!! own_user: out of the folder it was told, the game ended {code} (3 expected), wrote {wrote}:\n{said[-1500:]}")
    print("\n".join(wrong) or "own_user: the game keeps to the folder it is given, and ends where it is not in it")
    return 1 if wrong else 0


if __name__ == "__main__":
    if "--try" in sys.argv:
        sys.exit(tried(sys.argv[sys.argv.index("--try") + 1]))
    sys.exit(self_test() if "--self-test" in sys.argv else __doc__)
