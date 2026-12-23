#!/usr/bin/env python3
"""ctest impact_keys (Stage 118): an entry's key by what it reached (tools/impact.py) moves exactly when something it
reached moved. In a scratch repository-like tree: a map of one entry that reached a.cpp (with its header a.hpp) and
read data/x.json; its key unchanged by an edit to b.cpp (not reached) or data/y.json (not read); changed by a.cpp,
by a.hpp, by data/x.json, by a generated source, by a generated header a reached source includes (and by no other: Stage 389), by its compile command; none at all once its test file changed (its
cases may have moved) or its map is of another version.
"""
import hashlib
import json
import os
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import impact  # noqa: E402

failed = 0


def say(ok, what):
    global failed
    print(("ok: " if ok else "FAIL: ") + what)
    failed |= not ok


root = tempfile.mkdtemp(prefix="impact_test.")
try:
    impact.ROOT = root
    for f, text in {"native/core/src/a.cpp": "int a;", "native/core/include/a.hpp": "#pragma once",
                    "native/core/src/b.cpp": "int b;", "data/x.json": "{}", "data/y.json": "{}",
                    "native/tests/test_t.cpp": "TEST_CASE(\"t\") {}", "native/build-core/generated/tables.cpp": "1",
                    "native/build-core/generated/lab_include/lab/x_data.hpp": "1",
                    "native/build-core/generated/lab_include/lab/y_data.hpp": "1"}.items():
        os.makedirs(os.path.dirname(os.path.join(root, f)), exist_ok=True)
        open(os.path.join(root, f), "w").write(text)

    class FakeDeps(impact.Deps):
        def __init__(self, command="c++ -O3 a.cpp"):
            self.build = os.path.join(root, "native", "build-core")
            self.root = os.path.realpath(root)
            self.lines = {}
            self.of = {"native/core/src/a.cpp": [os.path.join(root, "native/core/src/a.cpp"),
                                                  os.path.join(root, "native/core/include/a.hpp"),
                                                  "generated/lab_include/lab/x_data.hpp"]}
            self.command = {"native/core/src/a.cpp": command}
            self.compiler = "clang 21"
            self.generated = sorted(os.path.join(self.build, "generated", g) for g in (
                "tables.cpp", "lab_include/lab/x_data.hpp", "lab_include/lab/y_data.hpp"))

    entry = "chem_tests.t.1"
    mapped = {entry: {"sources": ["native/core/src/a.cpp", "native/tests/test_t.cpp"], "data": ["data/x.json"],
                      "test_file": "native/tests/test_t.cpp",
                      "test_sha": hashlib.sha256(open(os.path.join(root, "native/tests/test_t.cpp"), "rb").read()).hexdigest(),
                      "version": impact.VERSION}}
    args = ["--source-file=*test_t.cpp", "--first=1", "--last=1"]

    def key(deps=None):
        impact._sha.clear()
        return impact.key_of(entry, mapped, deps or FakeDeps(), args, ["LAB_THREADS=1"], [])

    def edit(f, text):
        open(os.path.join(root, f), "w").write(text)

    k0 = key()
    say(k0 is not None and k0 == key(), "a mapped entry has a key, the same each time")
    edit("native/core/src/b.cpp", "int b = 2;")
    say(key() == k0, "unchanged by a source it did not reach")
    edit("data/y.json", "{\"y\": 1}")
    say(key() == k0, "unchanged by data it did not read")
    edit("native/build-core/generated/lab_include/lab/y_data.hpp", "2")
    say(key() == k0, "unchanged by a generated header no source it reached includes (Stage 389)")
    for f, text, what in (("native/core/src/a.cpp", "int a = 1;", "a source it reached"),
                          ("native/core/include/a.hpp", "#pragma once\nint h;", "a header of a source it reached"),
                          ("data/x.json", "{\"x\": 2}", "data it read"),
                          ("native/build-core/generated/lab_include/lab/x_data.hpp", "2",
                           "a generated header a source it reached includes (Stage 389)"),
                          ("native/build-core/generated/tables.cpp", "2", "a generated source")):
        before = key()
        edit(f, text)
        say(key() != before, f"changed by {what}")
    say(key(FakeDeps("c++ -O2 a.cpp")) != key(), "changed by a source's compile command")
    edit("native/tests/test_t.cpp", "TEST_CASE(\"new\") {}\nTEST_CASE(\"t\") {}")
    say(key() is None, "none once its test file changed (an entry is its case's place in the file)")
    mapped[entry]["version"] = "old"
    say(impact.key_of(entry, mapped, FakeDeps(), args, [], []) is None, "none for a map of another version")
    say(impact.key_of("not.mapped", mapped, FakeDeps(), args, [], []) is None, "none for an entry not mapped")
    # (Stage 772) an experiment's replay's key: its own row of the files that hold every experiment's, the rest whole
    for name, rows in (("experiments", '[{"id": "e1", "bench": "a"}, {"id": "e2", "bench": "b"}]'), ("times", '{"e1": 1, "e2": 2}')):
        edit(f"data/{name}.json", '{"format": "f", "experiments": %s}' % rows)
    replay = {e: {"sources": ["native/core/src/a.cpp"], "data": ["data/experiments.json", "data/times.json", "data/x.json"],
                  "test_file": None, "test_sha": None, "version": impact.VERSION}
              for e in ("verify_golden.e1", "verify_golden.e1.person", "verify_keys.e1", "lab_tests.t.1")}

    def keys(also=()):
        impact._sha.clear()
        return [impact.key_of(e, replay, FakeDeps(), ["-c", root + "/native/build-core/chem_tool"], [], [], also) for e in sorted(replay)]
    was = keys()  # (sorted: lab_tests.t.1 first)
    edit("data/experiments.json", '{"format": "f", "experiments": [{"id": "e0"}, {"id": "e1", "bench": "a"}, {"id": "e2", "bench": "c"}]}')
    edit("data/times.json", '{"format": "f", "experiments": {"e1": 1, "e2": 3}}')
    say(keys()[1:] == was[1:] and keys()[0] != was[0], "a replay's key unmoved by another experiment's row; a test's moved")
    edit("data/times.json", '{"format": "f", "experiments": {"e1": 5, "e2": 3}}')
    say(all(a != b for a, b in zip(keys()[1:], was[1:])), "a replay's key moved by its own row")
    was = keys()
    edit("data/times.json", '{"format": "g", "experiments": {"e1": 5, "e2": 3}}')
    say(all(a != b for a, b in zip(keys(), was)), "a replay's key moved by the file's other fields")
    edit("tools_check.py", "1")
    was = keys(["tools_check.py"])
    edit("tools_check.py", "2")
    say(all(a != b for a, b in zip(keys(["tools_check.py"]), was)), "a key moved by a file its labels say it reads")
    # (Stage 772) the binaries of the tree a script entry runs, and the shares: every entry in one, the longest apart
    tree = os.path.join(root, "native", "build-core")
    open(os.path.join(tree, "chem_tool"), "w").close()
    os.chmod(os.path.join(tree, "chem_tool"), 0o755)
    tool = os.path.join(tree, "chem_tool")
    say(impact.binaries_of(["/bin/sh", "-c", f'"{tool}" verify e1; c=$?'], tree) == [tool]
        and impact.binaries_of([tool, "verify"], tree) == [tool] and impact.binaries_of(["/bin/sh", "-c", "true"], tree) == [],
        "a script entry's binaries of the tree, by name inside its command")
    tests = [{"name": n} for n in "abcdef"]
    shares = [impact.share_of(tests, i, 3, {"a": 100, "b": 90}) for i in range(3)]
    say(sorted(t["name"] for s in shares for t in s) == list("abcdef") and not any({"a", "b"} <= {t["name"] for t in s} for s in shares),
        "the shares hold every entry once, the longest apart")
    # (Stage 126) mapped again though it did not run: no map, an old one, or one made before its test file changed
    now = impact.sha_file(os.path.join(root, "native/tests/test_t.cpp"))
    fresh = {"version": impact.VERSION, "test_sha": now}
    lines = {"version": impact.COVER_VERSION, "test_sha": now}
    say(not impact.stale(entry, args, {entry: fresh}, {entry: lines}), "not stale: both maps made at its test file as it is")
    say(impact.stale(entry, args, {}, {entry: lines}), "stale: no map of its reach")
    say(impact.stale(entry, args, {entry: fresh}, {}), "stale: no map of its lines")
    say(impact.stale(entry, args, {entry: dict(fresh, test_sha="before")}, {entry: lines}), "stale: its test file changed since")
    say(impact.stale(entry, args, {entry: fresh}, {entry: dict(lines, version="cover-0")}), "stale: its lines' map of another version")
    # (Stage 879) one that ran long and gave no map: not run again for it, until its test file changes or a week passes
    gave_none = {entry: {"version": impact.STOPPED, "test_file": fresh.get("test_file"), "test_sha": fresh["test_sha"], "at": 1000}}
    say(not impact.stale(entry, args, gave_none, {}, now_s=1000 + 6 * 86400), "not stale: it gave no map six days ago")
    say(impact.stale(entry, args, gave_none, {}, now_s=1000 + 7 * 86400), "stale: it gave no map a week ago")
    say(impact.stale(entry, args, {entry: dict(gave_none[entry], test_sha="before")}, {}, now_s=1001), "stale: it gave no map, its test file changed since")
    say(impact.key_of(entry, gave_none, None, args, None, {}) is None, "one that gave no map is keyed as before")

    # (Stage 919) a case by its own text: its file's other cases added, changed or moved leave its key and its map
    T = "native/tests/game/test_two.cpp"
    os.makedirs(os.path.join(root, "native/tests/game"), exist_ok=True)
    top = '#include "a.hpp"\n\nstatic int two() { return 2; }\n'
    one, other = 'TEST_CASE("one") {\n\tCHECK(two() == 2);\n}\n', '\n// ctest: parts 2\nTEST_CASE("other") {\n\tCHECK(true);\n}\n'

    class CaseDeps(FakeDeps):
        def __init__(self):
            super().__init__()
            self.of[T] = [os.path.join(root, T), os.path.join(root, "native/core/include/a.hpp")]

    def cased(first, m, part=None, entry="lab_tests.two.9"):
        impact._sha.clear(), impact._cases.clear(), impact._by_case.clear()
        return impact.case_key_of(entry, m, CaseDeps(), ["--source-file=*test_two.cpp", f"--first={first}", f"--last={first}"], part, [])

    def two_map():
        impact._sha.clear(), impact._cases.clear()
        sha = impact.sha_file(os.path.join(root, T))
        e = {"sources": ["native/core/src/a.cpp", T], "data": ["data/x.json"], "test_file": T, "test_sha": sha, "version": impact.VERSION}
        m = {"lab_tests.two.1": e, "lab_tests.two.2.1": {**e, "data": []}, "chem_tests.two.1": e}
        told = impact.cases_told(m)
        say(sorted(told) == ["lab_tests.two.1", "lab_tests.two.2.1"], "the entries of a map told their case, another binary's not")
        return {**m, **told}
    edit(T, top + one + other)
    mapped2 = two_map()
    k, k2 = cased(1, mapped2), cased(2, mapped2, ["LAB_PART=1/2"])
    say(k and k2 and k != k2 and cased(2, mapped2, ["LAB_PART=0/2"]) is None, "a case and a part have keys of their own; a part not mapped none")
    edit(T, top + "\n// a note\n" + 'TEST_CASE("new") {\n\tCHECK(1);\n}\n' + one + other.replace("true", "false"))
    say(cased(2, mapped2) == k and cased(1, mapped2) is None and cased(3, mapped2, ["LAB_PART=1/2"]) is None,
        "a case moved by one added above it: its key as it was; the new and the changed have none")
    say(impact.key_of("lab_tests.two.1", mapped2, CaseDeps(), [], [], []) is None, "(its file's change took every case's key by its file)")
    edit("native/core/src/a.cpp", "int a = 9;")
    say(cased(2, mapped2) not in (k, None), "a source it reached changed: another key")
    edit(T, top.replace("2; }", "3; }") + one)
    say(cased(1, mapped2) is None, "a helper of its file changed: none")
    edit(T, top.replace("a.hpp", "b.hpp") + one)
    say(cased(1, mapped2) is None, "a header of its file changed: none")
    # (Stage 929) its map and its lines are its own at its new name, and it is not mapped again; the changed and the new are
    edit(T, top + one + other)
    mapped3 = two_map()
    sha = mapped3["lab_tests.two.1"]["test_sha"]
    held = {n: {"items": n, "test_sha": sha, "version": impact.COVER_VERSION} for n in mapped3}
    at = lambda n, part=None: ("lab_tests.two." + n, ["--source-file=*test_two.cpp", "--first=" + n.split(".")[0], "--last=" + n.split(".")[0]], part)
    listed = [at("1"), at("2"), at("3.1", ["LAB_PART=1/2"])]

    for e in mapped3.values():
        e["at"] = 1000

    def carry(cover, m=None, now_s=2000):
        impact._sha.clear(), impact._cases.clear()
        return impact.carried(listed, m or mapped3, cover, now_s)
    say(carry(held) == ({}, {}), "nothing carried where no test file changed")
    edit(T, top + 'TEST_CASE("new") {\n\tCHECK(1);\n}\n' + one + other)
    maps, covers = carry(held)
    say(sorted(maps) == sorted(covers) == ["lab_tests.two.2", "lab_tests.two.3.1"]
        and [covers[n]["items"] for n in sorted(covers)] == ["lab_tests.two.1", "lab_tests.two.2.1"], "a case moved: its map and its lines at its new name; the new has none")
    say(not any(impact.stale(n, a, {**mapped3, **maps}, {**held, **covers}) for n, a, _ in listed[1:])
        and impact.stale(*listed[0][:2], {**mapped3, **maps}, {**held, **covers}), "they are not mapped again; the new is")
    say(set(impact.newer(maps, mapped3)) == set(maps), "(the join takes them over the map before)")
    late = 1000 + impact.MAP_OLD_S
    say(all((e["at"], e["mapped"]) == (2000, 1000) for e in maps.values()) and carry(held, now_s=late)[0]
        and carry(held, now_s=late + 1) == ({}, {}), "a map kept says when it was measured, and is measured again after two days")
    edit(T, top + 'TEST_CASE("newer") {\n\tCHECK(2);\n}\n' + 'TEST_CASE("new") {\n\tCHECK(1);\n}\n' + one + other)
    listed = [at("3")]
    again = carry({**held, **covers}, {**mapped3, **maps})[0]
    say(again["lab_tests.two.3"]["mapped"] == 1000 and carry({**held, **covers}, {**mapped3, **maps}, late + 1) == ({}, {}),
        "one kept twice: measured when it was first")
    listed = [at("1"), at("2"), at("3.1", ["LAB_PART=1/2"])]
    say(carry({n: {**c, "test_sha": "before"} for n, c in held.items()}) == ({}, {}), "lines of another moment than the map's: mapped again")
    edit(T, top.replace("2; }", "3; }") + one + other)
    say(carry(held) == ({}, {}), "a helper of its file changed: every case mapped again")
    for bad, what in ((top + one.replace("\n}\n", "\nint x;\n}\n"), "a line of no case's shape"),
                      (top + one.replace("\tCHECK", "\t#define X\n\tCHECK"), "a directive in a case"),
                      (top + "  " + one, "a case not at its line's start")):
        say(impact.cases_of(bad) is None, what + ": the file has no cases")
    edit("native/tests/test_two.cpp", "")
    say([impact.test_file_of(["--source-file=*test_two.cpp"], e) for e in ("lab_tests.two.1", "chem_tests.two.1")]
        == [T, "native/tests/test_two.cpp"], "a file of both binaries: each entry's its own binary's")
    kept = os.path.join(root, "stopped.json")
    impact.save({**gave_none, "other": fresh}, kept)
    say(set(impact.load(kept)) == {"other"} and set(impact.load_all(kept)) == {entry, "other"}, "a reader sees none that gave no map; the map's makers do")
    log = """1/3 Testing: a.1
1/3 Test: a.1
Test time =   0.02 sec
2/3 Testing: carry_record
Test time = 8990.96 sec
"""
    say(impact.seconds_in(log) == {"a.1": 0.02, "carry_record": 8990.96}, "what each entry a run began took, by ctest's log")
    # (Stage 210) the runners' map into this machine's: an entry where it is newer, or where ours has none
    ours = {"a": {"at": 10}, "b": {"at": 30}}
    theirs = {"a": {"at": 20}, "b": {"at": 20}, "c": {"at": 5}}
    say(sorted(impact.newer(theirs, ours)) == ["a", "c"], "fetched: the newer entries and the new ones, not the older")
    say(sorted(impact.newer({"a": {"test_sha": "x", "version": "cover-1"}, "b": {"test_sha": "y", "version": "cover-1"}},
                            {"a": {"test_sha": "x", "version": "cover-1"}, "b": {"test_sha": "z", "version": "cover-1"}}))
        == ["b"], "fetched: a cover where its test file or version differs")
    # (Stage 305) the fetch: the map alone unless the cover is asked; a failure said, stamped, tried again after
    # FETCH_RETRY_S and not before; a map over MAP_OLD_S old said
    os.environ["IMPACT_FILE"] = os.path.join(root, "cache", "impact.json")
    import subprocess
    asked = []

    def fake(ok, artifacts, empty=()):
        def gh(*args, timeout=0):
            asked.append(args)
            if args[:2] == ("run", "list"):
                runs = [{"databaseId": r, "createdAt": "2026-12-09"} for r in empty] + [{"databaseId": 7, "createdAt": "2026-12-08"}]
                return subprocess.CompletedProcess(args, 0, json.dumps(runs) if ok else "", "")
            d = args[args.index("-D") + 1]
            if args[2] in {str(r) for r in empty}:  # (a run that mapped nothing: no artifact)
                return subprocess.CompletedProcess(args, 1, "", "no valid artifacts found to download")
            for name, content in artifacts.items():
                if any(args[i] == "-p" and name.startswith(args[i + 1].rstrip("*")) for i in range(len(args) - 1)):
                    os.makedirs(os.path.join(d, name), exist_ok=True)
                    json.dump(content, open(os.path.join(d, name, "impact.json" if name.startswith("impact") else "cover.json"), "w"))
            return subprocess.CompletedProcess(args, 0, "", "")
        return gh
    arts = {"impact-0": {"e1": {"at": 1000}}, "cover-0": {"e1": {"version": "cover-1"}}}
    say(impact.fetch(True, False, now=1000, gh=fake(True, arts)) == 0 and impact.load() == {"e1": {"at": 1000}}
        and not os.path.exists(impact.cover_file()) and ["-p", "cover-*"] != list(asked[-1][3:5]),
        "fetch: the map alone, not the cover")
    say(impact.fetch(True, True, now=1000, gh=fake(True, arts)) == 0 and os.path.exists(impact.cover_file()),
        "fetch: the cover where asked")
    # (Stage 772) a run named: its map alone asked, no list
    asked.clear()
    say(impact.fetch(True, False, now=1000, gh=fake(True, {"impact-whole": {"e9": {"at": 1000}}}), run="12") == 0
        and "e9" in impact.load() and [a[:3] for a in asked] == [("run", "download", "12")], "fetch: the run named")
    # (Stage 415) the newest run that mapped nothing (main mapped already): the one before it, which holds a map
    say(impact.fetch(True, False, now=1000, gh=fake(True, {"impact-0": {"e2": {"at": 1000}}}, empty=(9, 8))) == 0
        and "e2" in impact.load(), "fetch: past the newest runs that hold no map")
    say(impact.fetch(True, False, now=1000, gh=fake(True, {}, empty=(9,))) == 1, "fetch: no run holds a map: a failure")
    os.remove(os.path.join(os.path.dirname(impact.map_file()), "impact_fetched.json"))
    asked.clear()
    say(impact.fetch(False, now=1000 + impact.FETCH_EVERY_S + 1, gh=fake(False, {})) == 1, "fetch: a failure is 1")
    say(impact.fetch(False, now=1000 + impact.FETCH_EVERY_S + 2, gh=fake(False, {})) == 0 and len(asked) == 1,
        "fetch: a failure not tried again before FETCH_RETRY_S")
    say(impact.fetch(False, now=1000 + impact.FETCH_EVERY_S + impact.FETCH_RETRY_S + 2, gh=fake(False, {})) == 1
        and len(asked) == 2, "fetch: a failure tried again after FETCH_RETRY_S")
    say("days old" in impact.age_said(1000 + impact.MAP_OLD_S + 86400) and impact.age_said(1000 + 60) == "",
        "fetch: a map over two days old said")
finally:
    os.environ.pop("IMPACT_FILE", None)
    shutil.rmtree(root, ignore_errors=True)
sys.exit(failed)
