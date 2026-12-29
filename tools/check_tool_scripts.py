#!/usr/bin/env python3
"""(Stage 1731, docs/TDD_1731_THE_PLAYERS_FILES.md) A tool's run is not the player's: a script of engines/godot/tools that
makes a ChemLab turns off what its defaults keep in the player's folder (user://), before the node enters the tree, where
ChemLab::_ready reads them.

    python3 -I tools/check_tool_scripts.py
    python3 -I tools/check_tool_scripts.py --self-test

Read by their text: after each `X = ChemLab.new()` and before X is given to `add_child`, `X.NAME = ""` for each of NODE's
names. A script that loads scenes/main.tscn sets the scene's names too (SCENE). A lab made in a form not read here is refused.

(Stage 1733, docs/TDD_1733_THE_GAMES_OWN_FOLDER.md) And a tool of tools/ (Python) that opens the game itself, a command with no
script of its own (`-s`), does it inside `with own_user() as X` (tools/own_user.py) and gives the command X's words or X.env.
"""
import ast
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
FOLDER = ROOT / "engines" / "godot" / "tools"
TOOLS = ROOT / "tools"
OPENS = ("--path", "--smoke", "--sleep-probe", "--minimise-probe")  # a command that holds one starts Godot or the packaged game
NOT_THE_GAME = ("-s", "--script", "--import", "--export-release", "--export-debug", "--export-pack")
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


def opens_the_game(name, text):
    """The commands of the Python tool NAME (its TEXT) that open the game itself on the folder of who runs it: [] where none.
    A command is a list written in the code; X's words are in it (`*X.words`) or its call has `env=X.env`, X own_user()'s: made by
    a `with` in that function, or handed to it as a parameter by every call of it."""
    tree, out = ast.parse(text), []
    up = {c: n for n in ast.walk(tree) for c in ast.iter_child_nodes(n)}

    def given(node, asked=()):  # the names own_user()'s folder has, at NODE
        have, inside = set(), None
        while node in up:
            node = up[node]
            if isinstance(node, ast.With):
                have |= {i.optional_vars.id for i in node.items if isinstance(i.context_expr, ast.Call) and
                         ast.unparse(i.context_expr.func).split(".")[-1] == "own_user" and isinstance(i.optional_vars, ast.Name)}
            if isinstance(node, ast.FunctionDef) and inside is None:
                inside = node
        calls = [c for c in ast.walk(tree) if inside is not None and inside not in asked and isinstance(c, ast.Call) and ast.unparse(c.func) == inside.name]
        for k, parameter in enumerate(inside.args.args if calls else []):
            if all(k < len(c.args) and isinstance(c.args[k], ast.Name) and c.args[k].id in given(c, (*asked, inside)) for c in calls):
                have.add(parameter.arg)  # (every call hands it one)
        return have

    for node in ast.walk(tree):
        if not isinstance(node, ast.List):
            continue
        said = {e.value for e in node.elts if isinstance(e, ast.Constant) and isinstance(e.value, str)}
        if not said & set(OPENS) or said & set(NOT_THE_GAME):
            continue
        own = {f"*{x}.words" for x in given(node)} & {ast.unparse(e) for e in node.elts}
        call = up.get(node)
        if isinstance(call, ast.Call):
            own |= {k.arg for k in call.keywords if k.arg == "env" and ast.unparse(k.value) in {f"{x}.env" for x in given(node)}}
        if not own:
            out.append(f"{name}:{node.lineno}: the game is opened on the folder of who runs it: with own_user() (tools/own_user.py)")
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
    words = 'def run():\n    with own_user() as own:\n        go([*own.words, godot, "--path", p, "--", "--sleep-probe"])\n'
    apart = 'def run():\n    with own_user() as own:\n        return on(g, own)\ndef on(g, o):\n    go([*o.words, g, "--path", p])\n'
    held = 'def smoke():\n    with own_user() as own:\n        run([binary, "--", "--smoke"], env=own.env)\n'
    for fine in (words, apart, held, 'go([godot, "--path", p, "-s", "tools/play.gd"])\n', 'go([godot, "--headless", "--path", p, "--import"])\n'):
        assert opens_the_game("a", fine) == [], (fine, opens_the_game("a", fine))
    for bad in (words.replace("*own.words, ", ""), held.replace(", env=own.env", ""), held.replace("own.env", "os.environ"), apart.replace("on(g, own)", "on(g, None)"), apart + "on(g, None)\n",
                words.replace("own_user()", "other()"), 'def f(o):\n    go([*o.words, g, "--path", p])\n    f(o)\n', 'def run():\n    go([godot, "--path", p, "--", "--minimise-probe"])\n'):
        assert len(opens_the_game("a", bad)) == 1, (bad, opens_the_game("a", bad))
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
    tools = sorted(TOOLS.rglob("*.py"))
    found += [f for p in tools for f in opens_the_game(str(p.relative_to(ROOT)), p.read_text())]
    print("\n".join(found) or f"check_tool_scripts: {len(files)} scripts and {len(tools)} tools leave the player's files alone")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
