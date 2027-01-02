#!/usr/bin/env python3
"""The game ready to play (Stage 118, docs/WORKFLOW.md, "Landing"; CLAUDE.md's stage workflow): `make play-ready`
builds what `make run` needs (the extension, the data's copy, the supplies' pictures, the import) and stamps what it
was built from; `make run` opens the game at once while the stamp holds, and builds first only when it does not.
So an agent starts `make play-ready` in the background before it asks the user to play, and the user never waits.

  play_ready.py check     # 0 when what the game is built from is as stamped, 1 otherwise (and why)
  play_ready.py stamp     # (make play-ready, after the build) the stamp

What it is built from: the sources, the data and the Godot project as the working tree has them (their content, by
tools/gate_cache.py's fingerprint), the Godot binary, and what the build made (the extension, the pictures, the
copied data): a deleted or rebuilt output is not ready. The stamp: native/build/play_ready.json.
"""
import glob
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fronts  # noqa: E402
import gate_cache  # noqa: E402
import quiet_godot  # noqa: E402

STAMP = os.path.join(ROOT, "native", "build", "play_ready.json")
INPUTS = ["native/core", "native/game", "native/capi", "native/hosts/godot", "native/datagen", "native/CMakeLists.txt",
          "native/cmake", "data", "engines/godot", "tools/pictures.py", "Makefile"]


def outputs():
    out = {}
    for pattern in ("engines/godot/bin/*.dylib", "engines/godot/bin/*.so", "engines/godot/pictures/*.json",
                    "engines/godot/.godot/extension_list.cfg", "engines/godot/shaders/*"):
        for f in sorted(glob.glob(os.path.join(ROOT, pattern))):
            st = os.stat(f)
            out[os.path.relpath(f, ROOT)] = f"{st.st_size}:{int(st.st_mtime)}"
    return out


def state():
    godot = quiet_godot.real() or ""  # (Stage 516: the game's own, inside a run that holds the GPU too)
    return {"inputs": gate_cache.fingerprint(INPUTS), "godot": gate_cache.sha_file(godot) if godot else "",
            "outputs": outputs()}


def main(argv):
    cmd = argv[0] if argv else ""
    if cmd == "stamp":
        os.makedirs(os.path.dirname(STAMP), exist_ok=True)
        with open(STAMP, "w") as f:
            json.dump(state(), f, indent=1, sort_keys=True)
        fronts.mark()  # (Stage 1963) make run's game starts next: it is the person's (tools/fronts.py)
        return 0
    if cmd == "check":
        try:
            was = json.load(open(STAMP))
        except (OSError, ValueError):
            print("play-ready: never built here")
            return 1
        now = state()
        why = [k for k in ("inputs", "godot", "outputs") if was.get(k) != now[k]]
        if why:
            print("play-ready: " + ", ".join({"inputs": "the sources or data changed", "godot": "Godot changed",
                                              "outputs": "a built file changed"}[k] for k in why) + ": building first")
            return 1
        fronts.mark()
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
