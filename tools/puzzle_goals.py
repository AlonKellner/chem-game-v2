#!/usr/bin/env python3
"""(Stage 1937; the Judge, audit 2027-01-02 decision 2: "the counts exact") native/tests/data/puzzle_goals.txt: every shipped puzzle
(data/puzzles.json) and its bench's goals, by their ids, a puzzle a line, sorted. So no puzzle and no goal goes unseen, and two stages that each add a puzzle
change no line of each other's (the merge driver `sections`).

  puzzle_goals.py             (ctest puzzle_goals) the list is what the data makes, line by line; and, where the tree's history has main (a
                              worktree; a runner's checkout has not), what the stage took away is named in its document (gone)
  puzzle_goals.py --write     the list written from the data
  puzzle_goals.py gone        what this branch took away of main's, as main was where the branch left it or last merged it: each goal that the
                              stage's docs/TDD_*.md must name as `puzzle.goal`, and each puzzle, as `puzzle`. A goal renamed is one gone. make ask runs it
  puzzle_goals.py --self-test
"""
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIST, PUZZLES = "native/tests/data/puzzle_goals.txt", "data/puzzles.json"
HEAD = ("# Each puzzle and its goals, written from data/puzzles.json and its benches: python3 -I tools/puzzle_goals.py --write\n")


def git(root, *args):
    r = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None


def goals(read):
    """{puzzle: its goals' ids}, each file by READ(path)."""
    return {e["id"]: [g["id"] for g in json.loads(read("data/" + e["bench"])).get("goals", [])] for e in json.loads(read(PUZZLES))["experiments"]}


def here(root):
    def read(path):
        with open(os.path.join(root, path), encoding="utf-8") as f:
            return f.read()
    return read


def listed(found):
    return HEAD + "".join(" ".join([p, *found[p]]) + "\n" for p in sorted(found))


def behind(root=ROOT):
    """The lines of the list that are not what the data makes, as words."""
    want, path = listed(goals(here(root))).splitlines(), os.path.join(root, LIST)
    have = here(root)(LIST).splitlines() if os.path.exists(path) else []
    out = [f"not in the list: {l}" for l in want if l not in have] + [f"in the list, not in the data: {l}" for l in have if l not in want]
    return out or ([] if have == want else ["a line twice, or out of its place"])


def gone(root=ROOT, main="origin/main"):
    """(what went from main's and no changed docs/TDD_*.md names, in words; why it was not looked at, or "")."""
    base = (git(root, "merge-base", "HEAD", main) or "").strip()
    if not base:
        return [], f"{main} is not known here"

    def read(path):
        text = git(root, "show", f"{base}:{path}")
        if text is None:
            raise LookupError(f"{base[:9]} has no {path}")
        return text
    try:
        was, now = goals(read), goals(here(root))
    except LookupError as e:  # (a base from before the puzzles)
        return [], str(e)
    lost = [p for p in was if p not in now] + [f"{p}.{g}" for p in was if p in now for g in was[p] if g not in now[p]]
    docs = [f for f in (git(root, "diff", "--name-only", base, "--", "docs") or "").split() + (git(root, "ls-files", "-o", "--exclude-standard", "--", "docs") or "").split()
            if re.match(r"docs/TDD_[^/]*\.md$", f) and os.path.exists(os.path.join(root, f))]
    said = "\n".join(here(root)(f) for f in docs)
    return [x for x in lost if not re.search(rf"(?<![\w.]){re.escape(x)}(?![\w]|\.\w)", said)], ""


def check(root=ROOT, main="origin/main"):
    wrong = [f"{LIST}: {w}: python3 -I tools/puzzle_goals.py --write" for w in behind(root)]
    lost, _ = gone(root, main)
    return wrong + [f"{x} was on main and is gone: name it in the stage's docs/TDD_*.md, as {x}, with why" for x in lost]


def self_test():
    with tempfile.TemporaryDirectory() as d:
        def put(path, text):
            os.makedirs(os.path.dirname(os.path.join(d, path)), exist_ok=True)
            with open(os.path.join(d, path), "w", encoding="utf-8") as f:
                f.write(text)

        def puzzles(**of):
            put(PUZZLES, json.dumps({"experiments": [{"id": p, "bench": f"puzzles/{p}.json"} for p in of]}))
            for p, ids in of.items():
                put(f"data/puzzles/{p}.json", json.dumps({"goals": [{"id": g} for g in ids.split()]}))

        def write():
            put(LIST, listed(goals(here(d))))
        run = lambda *a: subprocess.run(["git", "-c", "commit.gpgsign=false", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=d, capture_output=True, check=True)
        run("init", "-q", "-b", "main")
        puzzles(salt="dry clean", acid="weak", salt_2="x")
        assert behind(d) and len(behind(d)) == 4, behind(d)  # (its first line, and the three puzzles')
        write()
        assert here(d)(LIST) == HEAD + "acid weak\nsalt dry clean\nsalt_2 x\n" and behind(d) == []
        run("add", "-A")
        run("commit", "-qm", "main")
        run("checkout", "-qb", "stage")
        assert check(d, "main") == []
        # a goal out of one puzzle: the list is behind; written again, main still has it, and the stage must say so
        puzzles(salt="dry", acid="weak", salt_2="x")
        assert behind(d) == ["not in the list: salt dry", "in the list, not in the data: salt dry clean"], behind(d)
        write()
        assert behind(d) == [] and gone(d, "main")[0] == ["salt.clean"] and len(check(d, "main")) == 1
        # one put in beside it hides nothing: the sum is main's again
        puzzles(salt="dry", acid="weak strong", salt_2="x")
        write()
        assert gone(d, "main")[0] == ["salt.clean"]
        # another stage's document says nothing for this one; its own does, and not by half the name
        for text, left in (("salt.cleaner, xsalt.clean, salt", ["salt.clean"]), ("The goal `salt.clean` went, for it was asked twice.", [])):
            put("docs/TDD_1_A.md", text)
            assert gone(d, "main")[0] == left, (text, gone(d, "main"))
        # a whole puzzle: by its name, which salt_2 does not give
        puzzles(acid="weak", salt_2="x")
        write()
        put("docs/TDD_1_A.md", "salt_2 stays; salt.clean")
        assert gone(d, "main")[0] == ["salt"]
        put("docs/TDD_1_A.md", "The puzzle salt is taken out.")
        assert check(d, "main") == []
        run("add", "-A")
        run("commit", "-qm", "stage")
        # main goes on meanwhile: what it adds is not lost by the stage
        run("checkout", "-q", "main")
        puzzles(salt="dry clean", acid="weak", salt_2="x", new="n")
        run("add", "-A")
        run("commit", "-qm", "new")
        run("checkout", "-q", "stage")
        assert check(d, "main") == []
        # and a document of before the stage is none of its own
        run("checkout", "-qb", "later")
        puzzles(acid="", salt_2="x")
        write()
        assert gone(d, "stage")[0] == ["acid.weak"]
        assert gone(d, "nowhere") == ([], "nowhere is not known here")
        # a line twice
        put(LIST, here(d)(LIST) + "salt_2 x\n")
        assert behind(d) == ["a line twice, or out of its place"]
    print("puzzle_goals: self-test ok")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if argv == ["--write"]:
        found = goals(here(ROOT))
        with open(os.path.join(ROOT, LIST), "w", encoding="utf-8") as f:
            f.write(listed(found))
        print(f"{len(found)} puzzles, {sum(map(len, found.values()))} goals written")
        return 0
    if argv == ["gone"]:
        lost, why = gone()
        print(why or "\n".join(lost) or "nothing of main's went unnamed")
        return 1 if lost else 0
    if argv:
        print(__doc__)
        return 2
    wrong = check()
    print("\n".join(wrong) or "puzzle_goals: ok")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
