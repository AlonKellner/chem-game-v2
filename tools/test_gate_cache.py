#!/usr/bin/env python3
"""The result cache's key of the repo's data (tools/gate_cache.py, `fingerprint`; ctest `gate_cache_fingerprint`):
the content's, however git holds it. In a repository of its own: a file edited, the edit staged, the edit
committed are one fingerprint; a new file untracked, added and committed are one; a file deleted, and the deletion
committed, are one; and any change of content, a new file or a file gone is another."""
import os
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gate_cache  # noqa: E402

failed = []


def check(what, ok):
    print(("ok: " if ok else "FAIL: ") + what)
    if not ok:
        failed.append(what)


with tempfile.TemporaryDirectory() as root:
    def git(*args):
        subprocess.run(["git", "-C", root, "-c", "user.name=test", "-c", "user.email=test@example.invalid", "-c", "commit.gpgsign=false", *args],
                       check=True, capture_output=True)

    def write(path, text):
        full = os.path.join(root, path)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "w") as f:
            f.write(text)

    def fp():
        return gate_cache.fingerprint(["data", "bench"], root=root)

    git("init", "-q")
    write("data/a.json", "{\"a\": 1}\n")
    write("data/sub/b with a space.json", "{\"b\": 2}\n")
    write("bench/c.txt", "c\n")
    write("other/d.txt", "d\n")
    git("add", "-A")
    git("commit", "-q", "-m", "first")
    first = fp()

    write("data/a.json", "{\"a\": 3}\n")
    edited = fp()
    check("an edit is another fingerprint", edited != first)
    git("add", "data/a.json")
    check("the edit staged: the same", fp() == edited)
    git("commit", "-q", "-m", "edit")
    check("the edit committed: the same", fp() == edited)
    write("data/a.json", "{\"a\": 1}\n")
    check("the content back as it was: the first fingerprint", fp() == first)
    git("commit", "-q", "-am", "back")

    write("data/new.json", "{}\n")
    new = fp()
    check("a new untracked file is another fingerprint", new != first)
    git("add", "data/new.json")
    check("the new file added: the same", fp() == new)
    git("commit", "-q", "-m", "new")
    check("the new file committed: the same", fp() == new)

    os.remove(os.path.join(root, "data/sub/b with a space.json"))
    gone = fp()
    check("a file deleted is another fingerprint", gone != new)
    git("rm", "-q", "--cached", "data/sub/b with a space.json")
    check("the deletion staged: the same", fp() == gone)
    git("commit", "-q", "-m", "gone")
    check("the deletion committed: the same", fp() == gone)

    write("other/d.txt", "changed\n")
    check("a file outside the paths asked changes nothing", fp() == gone)
    write("bench/c.txt", "c\n")
    check("a file written again with the same content changes nothing", fp() == gone)

# (Stage 120) a land's budget: the cheapest first, as many as fit; none over the budget alone; the order kept
costs = {"a": 1.0, "b": 50.0, "c": 3.0, "d": 3.0, "e": 9.0}
chosen, deferred = gate_cache.budget_select(list("abcde"), lambda n: costs.get(n, gate_cache.UNMEASURED_S), 10.0, 1)
check("the budget: the cheapest that fit 10 s of one core", chosen == ["a", "c", "d"] and deferred == ["b", "e"])
chosen, deferred = gate_cache.budget_select(list("abcdef"), lambda n: costs.get(n, gate_cache.UNMEASURED_S), 10.0, 4)
check("the budget on four cores: all but one over the budget alone", chosen == ["a", "c", "d", "e", "f"] and deferred == ["b"])
chosen, deferred = gate_cache.budget_select(list("abcd"), lambda n: costs.get(n, gate_cache.UNMEASURED_S), 10.0, 4, 0.25)
check("the budget with a quarter of the cores free: as fit one core's 10 s", chosen == ["a", "c", "d"] and deferred == ["b"])
check("the budget: nothing to run, nothing chosen", gate_cache.budget_select([], lambda n: 1.0, 10.0, 4) == ([], []))

# (Stage 123) the cover: the cheapest entries that between them run every line the others run
import impact  # noqa: E402
items = {"long": {1, 2, 3, 4, 5, 6}, "a": {1, 2, 3}, "b": {4, 5}, "c": {6}, "d": {1, 6}, "own": {7}}
cost = {"long": 100.0, "a": 2.0, "b": 2.0, "c": 1.0, "d": 5.0, "own": 50.0}.get
pool = ["long", "a", "b", "c", "d", "own"]
chosen = impact.cover_select(pool, items, cost)
check("the cover: the short ones that run every line the long one runs, and one only it runs; in the pool's order",
      chosen == ["a", "b", "c", "own"])
check("the cover holds every line", set().union(*(items[n] for n in chosen)) == set().union(*items.values()))
check("the cover: what passed already ran is not run again", impact.cover_select(pool, items, cost, done={7}) == ["a", "b", "c"])
check("the cover: none of the dearest whose every line another chosen runs",
      impact.cover_select(["d", "a", "c"], items, {"d": 1.0, "a": 1.0, "c": 1.5}.get) == ["d", "a"])
check("the cover: nothing to run, nothing chosen", impact.cover_select([], items, cost) == [])
check("the cover: every line done, nothing chosen", impact.cover_select(pool, items, cost, done=set(range(10))) == [])
check("the cover's items as stored", impact.decode_items(impact.encode_items({5, 2**32 - 1, 0, 77})) == {0, 5, 77, 2**32 - 1})
with tempfile.TemporaryDirectory() as root:
    # a line known by its text and its neighbours, not its number: code added above it moves nothing
    old_root, impact.ROOT = impact.ROOT, root
    src = os.path.join(root, "native", "game", "src")
    os.makedirs(src)
    with open(os.path.join(src, "x.cpp"), "w") as f:
        f.write("int f() {\n\treturn 1;\n}\n}\n")
    lcov = f"SF:{src}/x.cpp\nDA:2,7\nDA:3,0\nBRDA:2,0,1,4\nBRDA:2,0,0,-\nend_of_record\nSF:{root}/native/tests/t.cpp\nDA:1,1\nend_of_record\n"
    before = impact.items_of_lcov(lcov)
    impact._line_keys.clear()
    with open(os.path.join(src, "x.cpp"), "w") as f:
        f.write("// added\nint g();\nint f() {\n\treturn 1;\n}\n}\n")
    after = impact.items_of_lcov(lcov.replace("DA:2,7", "DA:4,7").replace("BRDA:2,", "BRDA:4,"))
    impact._line_keys.clear()
    impact.ROOT = old_root
check("the cover's lines: one line run and one branch taken of the game's code, not the tests'", len(before) == 2)
check("the cover's lines: the same after code above them moved them", before == after)

sys.exit(1 if failed else 0)
