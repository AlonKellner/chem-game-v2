#!/usr/bin/env python3
"""ctest impact_keys (Stage 118): an entry's key by what it reached (tools/impact.py) moves exactly when something it
reached moved. In a scratch repository-like tree: a map of one entry that reached a.cpp (with its header a.hpp) and
read data/x.json; its key unchanged by an edit to b.cpp (not reached) or data/y.json (not read); changed by a.cpp,
by a.hpp, by data/x.json, by a generated source, by its compile command; none at all once its test file changed (its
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
                    "native/tests/test_t.cpp": "TEST_CASE(\"t\") {}", "native/build-core/generated/tables.cpp": "1"}.items():
        os.makedirs(os.path.dirname(os.path.join(root, f)), exist_ok=True)
        open(os.path.join(root, f), "w").write(text)

    class FakeDeps(impact.Deps):
        def __init__(self, command="c++ -O3 a.cpp"):
            self.build = os.path.join(root, "native", "build-core")
            self.root = os.path.realpath(root)
            self.lines = {}
            self.of = {"native/core/src/a.cpp": [os.path.join(root, "native/core/src/a.cpp"),
                                                  os.path.join(root, "native/core/include/a.hpp")]}
            self.command = {"native/core/src/a.cpp": command}
            self.compiler = "clang 21"
            self.generated = [os.path.join(self.build, "generated", "tables.cpp")]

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
    for f, text, what in (("native/core/src/a.cpp", "int a = 1;", "a source it reached"),
                          ("native/core/include/a.hpp", "#pragma once\nint h;", "a header of a source it reached"),
                          ("data/x.json", "{\"x\": 2}", "data it read"),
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
    # (Stage 126) mapped again though it did not run: no map, an old one, or one made before its test file changed
    now = impact.sha_file(os.path.join(root, "native/tests/test_t.cpp"))
    fresh = {"version": impact.VERSION, "test_sha": now}
    lines = {"version": impact.COVER_VERSION, "test_sha": now}
    say(not impact.stale(entry, args, {entry: fresh}, {entry: lines}), "not stale: both maps made at its test file as it is")
    say(impact.stale(entry, args, {}, {entry: lines}), "stale: no map of its reach")
    say(impact.stale(entry, args, {entry: fresh}, {}), "stale: no map of its lines")
    say(impact.stale(entry, args, {entry: dict(fresh, test_sha="before")}, {entry: lines}), "stale: its test file changed since")
    say(impact.stale(entry, args, {entry: fresh}, {entry: dict(lines, version="cover-0")}), "stale: its lines' map of another version")
    # (Stage 210) the runners' map into this machine's: an entry where it is newer, or where ours has none
    ours = {"a": {"at": 10}, "b": {"at": 30}}
    theirs = {"a": {"at": 20}, "b": {"at": 20}, "c": {"at": 5}}
    say(sorted(impact.newer(theirs, ours)) == ["a", "c"], "fetched: the newer entries and the new ones, not the older")
    say(sorted(impact.newer({"a": {"test_sha": "x", "version": "cover-1"}, "b": {"test_sha": "y", "version": "cover-1"}},
                            {"a": {"test_sha": "x", "version": "cover-1"}, "b": {"test_sha": "z", "version": "cover-1"}}))
        == ["b"], "fetched: a cover where its test file or version differs")
finally:
    shutil.rmtree(root, ignore_errors=True)
sys.exit(failed)
