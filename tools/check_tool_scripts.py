#!/usr/bin/env python3
"""(Stage 1731, docs/TDD_1731_THE_PLAYERS_FILES.md) A tool's run is not the player's: a script of engines/godot/tools that
makes a ChemLab turns off what its defaults keep in the player's folder (user://), before the node enters the tree, where
ChemLab::_ready reads them.

    python3 -I tools/check_tool_scripts.py
    python3 -I tools/check_tool_scripts.py --self-test

Read by their text: after each `X = ChemLab.new()` and before X is given to `add_child`, `X.NAME = ""` for each of NODE's
names. A script that loads scenes/main.tscn sets the scene's names too (SCENE). A lab made in a form not read here is refused.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
FOLDER = ROOT / "engines" / "godot" / "tools"
NODE = ("progress_path", "packs_folder", "authored_folder", "pictures_path")  # chem_lab.hpp's defaults under user://
SCENE = NODE + ("journals_folder", "resume_path", "settings_path")  # and what scenes/main.tscn sets
MADE = re.compile(r"(?:\bvar\s+)?\b(\w+)\s*(?::\s*\w*\s*)?=\s*ChemLab\.new\(\)")
LOADED = re.compile(r"(?:\bvar\s+)?\b(\w+)\s*(?::\s*\w*\s*)?=[^\n]*main\.tscn[^\n]*instantiate\(\)")


def code(text):
    """TEXT with its comments blanked, its strings kept, its lines where they were."""
    return re.sub(r"(\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*')|#[^\n]*", lambda m: m[1] or "", text)


def faults(name, text):
    """What of the script NAME (its TEXT) leaves a lab on the player's files: [] where nothing."""
    text, out = code(text), []
    for what, pattern, word, names in (("ChemLab", MADE, r"\bChemLab\.new\b", NODE), ("main.tscn", LOADED, r"main\.tscn", SCENE)):
        made = list(pattern.finditer(text))
        if len(made) != len(re.findall(word, text)):
            out.append(f"{name}: a lab made of {what} in a form this check does not read (X = ... on one line)")
        for m in made:
            line, lab = text.count("\n", 0, m.start()) + 1, m[1]
            entered = re.search(r"\badd_child\(\s*%s\b" % lab, text[m.end():])
            before = text[m.end():m.end() + entered.start()] if entered else text[m.end():]
            for n in names:
                if not re.search(r"\b%s\.%s\s*=\s*\"\"" % (lab, n), before):
                    out.append(f"{name}:{line}: {lab}.{n} = \"\" is not set before {lab} enters the tree: the player's own is used")
    return out


def self_test():
    off = "; ".join(f'lab.{n} = ""' for n in NODE)
    good = f"var lab := ChemLab.new(); {off}\nview.add_child(lab)\n"
    assert faults("a", good) == [], faults("a", good)
    assert faults("a", "extends SceneTree\n") == []
    assert faults("a", "# ChemLab.new() and main.tscn, in a comment\n") == []
    for bad, said in (("var lab := ChemLab.new()\nview.add_child(lab)\n", len(NODE)),                        # as play.gd was
                      (good.replace('lab.progress_path = ""; ', ""), 1),
                      (good.replace('progress_path = ""', 'progress_path = "user://progress.json"'), 1),
                      (f"var lab := ChemLab.new()\nview.add_child(lab)\n{off}\n", len(NODE)),                # set after _ready has read
                      (f"var lab := ChemLab.new()\n# {off}\nview.add_child(lab)\n", len(NODE)),              # in a comment
                      (good + "lab = ChemLab.new()\nview.add_child(lab)\n", len(NODE)),                      # a second lab, as screenshot.gd's
                      ("view.add_child(ChemLab.new())\n", 1),                                        # a form not read
                      ('var g: Node = load("res://scenes/main.tscn").instantiate()\nroot.add_child(g)\n', len(SCENE)),
                      ('change_scene_to_file("res://scenes/main.tscn")\n', 1)):
        assert len(faults("a", bad)) == said, (bad, faults("a", bad))
    typed = f"var lab: ChemLab = ChemLab.new(); {off}\nview.add_child(lab)\n"
    assert faults("a", typed) == [], faults("a", typed)
    print("check_tool_scripts: the self-test passes")
    return 0


def main(argv):
    if "--self-test" in argv:
        return self_test()
    files = sorted(FOLDER.rglob("*.gd"))
    if not files:
        print(f"check_tool_scripts: no script under {FOLDER}")
        return 1
    found = [f for p in files for f in faults(str(p.relative_to(ROOT)), p.read_text())]
    print("\n".join(found) or f"check_tool_scripts: {len(files)} scripts leave the player's files alone")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
