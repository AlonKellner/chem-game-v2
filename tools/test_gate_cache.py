#!/usr/bin/env python3
"""The result cache's key of the repo's data (tools/gate_cache.py, `fingerprint`; ctest `gate_cache_fingerprint`):
the content's, however git holds it. In a repository of its own: a file edited, the edit staged, the edit
committed are one fingerprint; a new file untracked, added and committed are one; a file deleted, and the deletion
committed, are one; and any change of content, a new file or a file gone is another."""
import contextlib
import importlib.util
import io
import json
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
mixed = ["lab_tests.a.1", "verify_golden.ksp", "chem_tests.b.2", "chem_tool_replay", "lab_tests.new.1"]
in_map = dict.fromkeys(mixed[:4])
check("the cover: a branch's gate chooses among the test cases alone, records and scripts all run (Stage 889)",
      gate_cache.cover_pool(mixed, in_map, "native/build-core") == ["lab_tests.a.1", "chem_tests.b.2"])
check("the cover: the sanitizers choose among all the map holds", gate_cache.cover_pool(mixed, in_map, "/x/native/build-asan") == mixed[:4])
check("the cover: what failed under the sanitizers when last run is not chosen among: it runs",
      gate_cache.cover_pool(mixed, in_map, "/x/native/build-asan", {mixed[1]}) == [mixed[0], *mixed[2:4]])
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

# (Stage 191) the CI's plan: fixture groups kept whole, the longest first to the least loaded, the same plan for the
# same input; a shard's results merged into the state
listing = {"tests": [
    {"name": "setup", "properties": [{"name": "FIXTURES_SETUP", "value": ["demo"]}]},
    {"name": "reads1", "properties": [{"name": "FIXTURES_REQUIRED", "value": ["demo"]}]},
    {"name": "reads2", "properties": [{"name": "FIXTURES_REQUIRED", "value": ["demo"]}]},
    {"name": "a"}, {"name": "b"}, {"name": "c"}, {"name": "d"}, {"name": "e"}]}
names = ["a", "b", "c", "d", "e", "reads1", "reads2", "setup"]
groups = gate_cache.fixture_groups(listing, names)
check("a fixture's setup and its readers one group", ["reads1", "reads2", "setup"] in groups)
check("every other entry a group of its own", sorted(g[0] for g in groups if len(g) == 1) == ["a", "b", "c", "d", "e"])
check("a reader without its setup in the run: its own group", gate_cache.fixture_groups(listing, ["reads1", "a"]) == [["a"], ["reads1"]])
cost = {"a": 100.0, "b": 60.0, "c": 50.0, "d": 10.0, "e": 5.0, "reads1": 20.0, "reads2": 20.0, "setup": 30.0}
parts, loads = gate_cache.shard_plan(groups, cost, {"c": 3}, 3, 3)
check("every entry in exactly one shard", sorted(n for p in parts for n in p) == sorted(names))
check("the fixture's group in one shard", any({"setup", "reads1", "reads2"} <= set(p) for p in parts))
check("the heaviest (three cores of 50 s: a whole runner's 50 s) alone sets the makespan, alone in its shard",
      max(loads) == 50.0 and ["c"] in parts)
check("an entry of three cores weighs its whole runner", abs(sum(loads) - (sum(cost.values()) - 50.0) / 3 - 50.0) < 1e-9)
check("the same input, the same plan", gate_cache.shard_plan(list(reversed(groups)), cost, {"c": 3}, 3, 3) == (parts, loads))
one, _ = gate_cache.shard_plan(groups, cost, {}, 1, 3)
check("one shard: everything", sorted(one[0]) == sorted(names))
many, many_loads = gate_cache.shard_plan(groups, cost, {}, 12, 3)
check("more shards than groups: some empty, none lost", sorted(n for p in many for n in p) == sorted(names) and many_loads.count(0.0) == 12 - len(groups))
# (Stage 192) as few shards as the work needs: the groups weigh 50 (c, three cores) + (100+60+10+5+70)/3 s
check("shards for the work: 131.7 s at 60 s a shard is 3", gate_cache.shards_needed(groups, cost, {"c": 3}, 8, 3, 60) == 3)
check("shards for the work: never more than asked", gate_cache.shards_needed(groups, cost, {"c": 3}, 2, 3, 60) == 2)
check("shards for the work: a little work one shard", gate_cache.shards_needed(groups, cost, {"c": 3}, 8, 3, 240) == 1)
check("shards for the work: nothing to run one (empty) shard", gate_cache.shards_needed([], cost, {}, 4, 3, 240) == 1)
# (Stage 307) a run's estimate, nothing run: its makespan here on its cores (fixture groups whole), its longest group,
# its longest shard as CI's plan cuts it
import types
chosen = types.SimpleNamespace(build="/x/build-core", listing=listing, run=names, ident={}, costs_for=lambda kind, seeded=True: cost)
got = gate_cache.estimate(chosen, 4, 8, 4)
check("estimate: every entry, their seconds summed", got["entries"] == 8 and got["cost_s"] == sum(cost.values()))
check("estimate: here, the work over the cores, never under its longest group (a: 100 s)",
      got["here_s"] == max(100.0, sum(cost.values()) / 4) and got["longest_s"] == 100.0)
check("estimate: CI's longest shard at least the longest group", got["ci_shard_s"] >= 100.0 / 4 and got["ci_shards"] >= 1)
none = gate_cache.estimate(types.SimpleNamespace(build="/x/build-core", listing=listing, run=[], ident={},
                                                 costs_for=lambda kind, seeded=True: cost), 4, 8, 4)
check("estimate: nothing to run, nothing to wait for", none["entries"] == 0 and none["here_s"] == 0 and none["ci_shards"] == 0)

# (Stage 308) a merge run takes a commit-level pass where both run alike (GATE_ANY_LEVEL, CI), else only a merge one
saved_level, saved_any = gate_cache.LEVEL, gate_cache.ANY_LEVEL
try:
    cache = {"ctest:build-core:a": ["k1"], "merge|ctest:build-core:b": ["k2"]}
    gate_cache.LEVEL, gate_cache.ANY_LEVEL = "merge", False
    check("a merge run: a commit-level pass not taken", not gate_cache.passed(cache, "ctest:build-core:a", "k1"))
    check("a merge run: a merge-level pass taken", gate_cache.passed(cache, "ctest:build-core:b", "k2"))
    gate_cache.ANY_LEVEL = True
    check("a merge run on CI: a commit-level pass taken", gate_cache.passed(cache, "ctest:build-core:a", "k1"))
    check("a merge run on CI: another key not", not gate_cache.passed(cache, "ctest:build-core:a", "k9"))
    gate_cache.LEVEL = "commit"
    check("a commit run: its own level's pass", gate_cache.passed(cache, "ctest:build-core:a", "k1"))
finally:
    gate_cache.LEVEL, gate_cache.ANY_LEVEL = saved_level, saved_any

# (Stage 390) an entry's reach and its binary: passed at either; a pass kept at both, the reach the newest; a failure
# takes both away
saved_level = gate_cache.LEVEL
try:
    gate_cache.LEVEL = "commit"
    cache = {"ctest:build-core:a": ["bin-a"]}
    both = ["reach:new", "bin-a"]
    check("two keys: passed at the binary's where the reach moved (a new map)", gate_cache.passed(cache, "ctest:build-core:a", both))
    check("two keys: neither passed is not passed", not gate_cache.passed(cache, "ctest:build-core:a", ["reach:x", "bin-x"]))
    check("one key: as before", gate_cache.passed(cache, "ctest:build-core:a", "bin-a"))
    gate_cache.record(cache, "ctest:build-core:b", ["reach:b", "bin-b"], True)
    check("a pass kept at both keys, the reach first", cache["ctest:build-core:b"] == ["reach:b", "bin-b"])
    gate_cache.record(cache, "ctest:build-core:b", ["reach:b2", "bin-b"], True)
    check("a pass again: the binary's not kept twice", cache["ctest:build-core:b"] == ["reach:b2", "bin-b", "reach:b"])
    gate_cache.record(cache, "ctest:build-core:b", ["reach:b2", "bin-b"], False)
    check("a failure takes both away", cache["ctest:build-core:b"] == ["reach:b"]
          and "bin-b" not in cache.get("merge|ctest:build-core:b", []))
    check("KEEP holds sixteen passes of two keys", gate_cache.KEEP >= 32)
finally:
    gate_cache.LEVEL = saved_level
# (Stage 390) the files an entry read outside data/ and bench/ (the map's): in its binary's key; none, no change
saved_fp = gate_cache.fingerprint
try:
    gate_cache.fingerprint = lambda paths, root=None: "fp:" + ",".join(paths)
    gate_cache._outside.clear()
    imap = {"t": {"data": ["data/x.json", "native/tests/data/c.jsonl", "bench/s.json"]}, "u": {"data": ["data/y.json"]}}
    check("read outside: the files the map has outside data/ and bench/",
          gate_cache.read_outside("t", imap) == ["fp:native/tests/data/c.jsonl"])
    check("read outside: none, nothing (the binary's key as before)", gate_cache.read_outside("u", imap) == []
          and gate_cache.read_outside("not.mapped", imap) == [])
    # (Stage 678) what the entry's own test source names, mapped or not, as the reads audit found
    with tempfile.TemporaryDirectory() as d:
        for f, text in (("native/tests/game/test_state.cpp", 'read("native/tests/data/a.json"); root / "native" / "game" / "src"; "native/gone.txt"; "data/b.json"'),
                        ("native/tests/data/a.json", "{}"), ("native/game/src/x.cpp", ""), ("data/b.json", "{}")):
            os.makedirs(os.path.dirname(os.path.join(d, f)), exist_ok=True)
            open(os.path.join(d, f), "w").write(text)
        named = gate_cache.named_outside("lab_tests.state.3", d)
        check("read outside: a test source's own paths, a file and a directory; not data/'s, nor one that is gone",
              named == ["native/game/src", "native/tests/data/a.json"])
        check("read outside: with the map's", gate_cache.read_outside("lab_tests.state.3", {"lab_tests.state.3": {"data": ["tools/z.py"]}}, d)
              == ["fp:native/game/src,native/tests/data/a.json,tools/z.py"])
        check("read outside: no test source, nothing", gate_cache.named_outside("pace_beer", d) == [])
finally:
    gate_cache.fingerprint = saved_fp
# (Stage 308) CI's plan by an entry's median recent seconds (GATE_PLAN_COST=median), its quietest otherwise
import types
saved_hist = gate_cache.history_path
saved_plan = os.environ.pop("GATE_PLAN_COST", None)  # (CI's gate.yml sets it: the default's case without it)
with tempfile.TemporaryDirectory() as h:
    json_ = __import__("json")
    json_.dump({"a": [10.0, 50.0, 60.0], "b": [5.0]}, open(os.path.join(h, "hist.json"), "w"))
    gate_cache.history_path = lambda kind: os.path.join(h, "hist.json")
    try:
        check("median costs: each entry's median", gate_cache.median_costs("build-core") == {"a": 50.0, "b": 5.0})
        planned = types.SimpleNamespace(build="/x/build-core", listing={"tests": [{"name": "a"}, {"name": "b"}]},
                                        run=["a", "b"], ident={"a": "a", "b": "b"}, costs_for=lambda k, seeded=True: {"a": 10.0, "b": 5.0})
        check("the plan: the quietest by default", gate_cache.plan_costs(planned, "build-core")["a"] == 10.0)
        # (Stage 363) an entry neither measured nor seeded: planned at its binary's median, its limit made from nothing
        guessed = types.SimpleNamespace(build="/x/build-core", listing={"tests": [{"name": "a"}, {"name": "c"}]},
                                        run=["a", "c"], ident={"a": "a", "c": "c"}, costs_for=lambda k, seeded=True: {"a": 10.0})
        check("the plan: a guess at the binary's median", gate_cache.plan_costs(guessed, "build-core").get("c") == 10.0)
        check("a limit's costs: the guess left out (the most, not ten times a median)",
              "c" not in gate_cache.plan_costs(guessed, "build-core", known_only=True))
        # (Stage 1154) a case put in above another took its name, and the seconds ctest kept by that name: a case's are its own
        numbers = {"t.column.2": 4.0, "golden": 90.0, "gone": 1.0}
        cases = {"t.column.2": "case:new", "golden": "golden"}
        check("costs by name: a case's never, a script's as before",
              gate_cache.by_name(numbers, cases) == {"golden": 90.0, "gone": 1.0})
        check("limit: a case at another's old name is not measured",
              gate_cache.limit_of(gate_cache.by_name(numbers, cases).get("t.column.2")) == gate_cache.LIMIT_MAX_S)
        # (Stage 662) a seed's cost plans an entry but sets no limit: under the sanitizers it was 9 to 46 times short
        seeded = types.SimpleNamespace(build="/x/build-core", listing={"tests": [{"name": "a"}, {"name": "s"}]},
                                       run=["a", "s"], ident={"a": "a", "s": "case:s"},
                                       costs_for=lambda k, seeded=True: {"a": 10.0, **({"s": 12.4} if seeded else {})})
        saved_seed = gate_cache.seed_of
        gate_cache.seed_of = lambda kind: {"case:s": 12.4}
        try:
            check("the plan: a seeded entry at its seed", gate_cache.plan_costs(seeded, "build-core").get("s") == 12.4)
            check("a limit's costs: the seed left out (the most, until measured)",
                  gate_cache.plan_costs(seeded, "build-core", known_only=True) == {"a": 10.0})
        finally:
            gate_cache.seed_of = saved_seed
        os.environ["GATE_PLAN_COST"] = "median"
        check("the plan on CI: the median", gate_cache.plan_costs(planned, "build-core")["a"] == 50.0)
    finally:
        os.environ.pop("GATE_PLAN_COST", None)
        if saved_plan is not None:
            os.environ["GATE_PLAN_COST"] = saved_plan
        gate_cache.history_path = saved_hist

with tempfile.TemporaryDirectory() as home:
    saved = gate_cache.CACHE, gate_cache.COSTS, gate_cache.LEVEL
    gate_cache.CACHE, gate_cache.COSTS = os.path.join(home, "gate_cache.json"), os.path.join(home, "costs")
    import json
    def results(name, ran, ok, level="merge"):
        path = os.path.join(home, name)
        json.dump({"version": 1, "kind": "build-core", "level": level, "ran": ran, "ok": ok,
                   "keys": {n: "k-" + n for n in ran}, "times": {"case:" + n: 1.5 for n in ok},
                   "costs": {n: [1, 1.5] for n in ran}}, open(path, "w"))
        return path
    plan = os.path.join(home, "plan.json")
    json.dump({"shards": [["a", "b"], ["c"], ["d"]]}, open(plan, "w"))
    r1, r2 = results("r1.json", ["a", "b"], ["a", "b"]), results("r2.json", ["c"], [])
    status = gate_cache.merge_state([r1, r2], plan, os.path.join(home, "summary.md"))
    cache = gate_cache.load()
    check("merged: a failure and a shard that never ran fail the run", status == 1)
    check("merged: what passed is a pass at its level, and a commit pass",
          cache.get("merge|ctest:build-core:a") == ["k-a"] and cache.get("ctest:build-core:a") == ["k-a"])
    check("merged: what failed is not", not cache.get("ctest:build-core:c"))
    check("merged: the history by case", gate_cache.quiet_costs("build-core").get("case:b") == 1.5)
    check("merged: the shared costs", gate_cache.costs_of(gate_cache.shared_costs("build-core")).get("c") == 1.5)
    # (Stage 379) an entry of no runs ("0 0": it never passed, a timeout) is not measured: never 0 s, and never in
    # place of a measured cost (the sanitizers' 16 entries held at 300 s, main's verification at f5a58d90e)
    zero = os.path.join(home, "zero.json")
    json.dump({"version": 1, "kind": "build-core", "level": "merge", "ran": ["c"], "ok": [], "keys": {"c": "k-c"},
               "times": {}, "costs": {"c": [0, 0.0]}}, open(zero, "w"))
    gate_cache.merge_state([zero])
    check("merged: a cost of no runs leaves the measured one",
          gate_cache.costs_of(gate_cache.shared_costs("build-core")).get("c") == 1.5)
    zero_txt = os.path.join(home, "zero.txt")
    open(zero_txt, "w").write("m 3 40\nz 0 0\n---\nz\n")
    check("costs: an entry of no runs is not measured", gate_cache.costs_of(zero_txt) == {"m": 40.0}
          and gate_cache.read_cost_file(zero_txt)[0] == {"m": (3, 40.0)})
    summary = open(os.path.join(home, "summary.md")).read()
    check("merged: the summary names the failure and the missing", "`c`" in summary and "never ran: `d`" in summary)
    # (Stage 1458) what the plan left out is the merge's last line and in its summary; the verdict is not moved by it
    json.dump({"shards": [["a", "b"]], "left": {"limit": ["l"], "cover": ["y", "z"]}}, open(os.path.join(home, "left.json"), "w"))
    with contextlib.redirect_stdout(io.StringIO()) as out1458:
        rc1458 = gate_cache.merge_state([results("r9.json", ["a", "b"], ["a", "b"])], os.path.join(home, "left.json"), os.path.join(home, "left.md"))
    check("merged: what was left out is the last line and in the summary, the verdict as it was", rc1458 == 0
          and "3 tests the change reaches were NOT run" in out1458.getvalue().strip().split("\n")[-1]
          and "3 tests the change reaches were NOT run" in open(os.path.join(home, "left.md")).read())
    check("merged: every entry passed, the plan whole: passes",
          gate_cache.merge_state([results("r3.json", ["a", "b", "c", "d"], ["a", "b", "c", "d"])], plan) == 0)
    check("merged: no results is a failure", gate_cache.merge_state([os.path.join(home, "none.json")]) == 1)
    # (Stage 224) a plan an OS's share: an entry of either that never ran fails the run
    plan_mac = os.path.join(home, "plan_mac.json")
    json.dump({"shards": [["m"]]}, open(plan_mac, "w"))
    check("merged: two plans, both whole: passes", gate_cache.merge_state(
        [results("r4.json", ["a", "b", "c", "d"], ["a", "b", "c", "d"]), results("r5.json", ["m"], ["m"])], [plan, plan_mac]) == 0)
    check("merged: two plans, the second's entry never ran: fails", gate_cache.merge_state(
        [results("r6.json", ["a", "b", "c", "d"], ["a", "b", "c", "d"])], [plan, plan_mac]) == 1)
    # (Stage 285) another run's state joined to this one: its passes added, this one's kept, none taken away
    other = os.path.join(home, "other.json")
    json.dump({"merge|ctest:build-core:a": ["k-a2"], "merge|ctest:build-core:e": ["k-e"], "ctest:build-core:c": [],
               "odd": {"not": "keys"}}, open(other, "w"))
    check("union: two new passes", gate_cache.union([other, os.path.join(home, "missing.json")]) == 2)
    cache = gate_cache.load()
    check("union: an entry's keys ours and theirs", cache.get("merge|ctest:build-core:a") == ["k-a", "k-a2"])
    check("union: an entry new to us taken", cache.get("merge|ctest:build-core:e") == ["k-e"])
    check("union: our passes kept where theirs has none", "k-c" in gate_cache.keys_of(cache, "merge|ctest:build-core:c"))
    check("union: the same again adds nothing", gate_cache.union([other]) == 0)
    # (Stage 846) full states joined together: the newest passes of each are left, not the last one's alone
    fulls = []
    for n in range(16):
        fulls.append(os.path.join(home, f"full{n}.json"))
        json.dump({"ctest:build-core:f": [f"s{n}-{k}" for k in range(gate_cache.KEEP)]}, open(fulls[-1], "w"))
    gate_cache.union(fulls)
    left = gate_cache.keys_of(gate_cache.load(), "ctest:build-core:f")
    check("union: of sixteen full states each one's two newest left", all(f"s{n}-{k}" in left for n in range(16) for k in range(2)))
    check("union: no more kept than said", len(left) <= gate_cache.UNION_KEEP)
    gate_cache.CACHE, gate_cache.COSTS, gate_cache.LEVEL = saved

# (Stage 191) a shard refuses a kit that is not its plan's: another binary, another environment, another level
with tempfile.TemporaryDirectory() as home:
    import json
    build = os.path.join(home, "build-core")
    os.makedirs(build)
    with open(os.path.join(build, "tool"), "wb") as f:
        f.write(b"the binary as planned")
    plan = {"version": 1, "kind": "build-core", "level": gate_cache.LEVEL, "env": [list(e) for e in gate_cache.rc_env()],
            "cores": 3, "binaries": {"tool": gate_cache.sha_binary(os.path.join(build, "tool"))}, "keys": {}, "ident": {},
            "cost": {}, "shards": [[]], "loads": [0.0]}
    def run_with(**changes):
        path = os.path.join(home, "plan.json")
        json.dump({**plan, **changes}, open(path, "w"))
        return gate_cache.run_plan(build, path, 0, 1, None)
    check("a shard on its plan's kit: runs (its empty shard passes)", run_with() == 0)
    # (Stage 938) a branch gate's quick checks: listed by their measured time, run as a part of the plan of their own
    known = {"lint": 0.5, "drift": 2.0, "slow": 9.0, "wide": 1.0, "fix": 0.1, "uses": 0.1, "lab_tests.a.1": 0.1, "godot_api_matches_binary": 0.1}
    names = ["uses", "lab_tests.a.1", "drift", "fix", "lint", "new", "slow", "wide", "godot_api_matches_binary"]
    groups_of = [[n] for n in names if n not in ("fix", "uses")] + [["fix", "uses"]]
    check("quick checks: short by a measured time, alone, of one core, no test case",
          gate_cache.quick_of(names, groups_of, known, {"wide": 2}) == ["drift", "lint"])
    many = {f"c{n:03d}": 2.9 for n in range(100)}
    held = gate_cache.quick_of(sorted(many), [[n] for n in sorted(many)], many, {})
    check("quick checks: no more than QUICK_ALL_S together", 0 < sum(many[n] for n in held) <= gate_cache.QUICK_ALL_S)
    # (Stage 1458) what the plan left out goes with its first shard's results, and with no other's
    was1458, out1458 = gate_cache.execute, os.path.join(home, "res.json")
    gate_cache.execute = lambda b, r, k, i, j, results_out, *a, **kw: json.dump({"ran": r}, open(results_out, "w")) or 0
    try:
        path = os.path.join(home, "left_plan.json")
        json.dump({**plan, "shards": [["a"], ["b"]], "loads": [0.0, 0.0], "left": {"limit": ["l"], "cover": []}}, open(path, "w"))
        lefts = [gate_cache.run_plan(build, path, n, 1, out1458) or json.load(open(out1458)).get("left") for n in (0, 1)]
        check("left out: in the first shard's results alone", lefts == [{"limit": ["l"], "cover": []}, None])
    finally:
        gate_cache.execute = was1458
    ran_first = []
    was = gate_cache.execute
    gate_cache.execute = lambda build, run, *a: ran_first.append(run) or 0
    try:
        path = os.path.join(home, "first.json")
        json.dump({**plan, "first": ["lint"]}, open(path, "w"))
        check("quick checks: the plan's first part runs alone", gate_cache.run_plan(build, path, "first", 1, None) == 0 and ran_first == [["lint"]])
        json.dump(plan, open(path, "w"))
        check("quick checks: a plan with none passes", gate_cache.run_plan(build, path, "first", 1, None) == 0 and len(ran_first) == 1)
    finally:
        gate_cache.execute = was
    check("a shard on another binary: refused", run_with(binaries={"tool": "0" * 64}) == 2)
    check("a shard in another environment: refused", run_with(env=[["LAB_SPARSE", "99"]]) == 2)
    # (Stage 364) the runner's image alone differs: run as the build's
    saved_image = os.environ.get("CHEM_CI_IMAGE")
    os.environ["CHEM_CI_IMAGE"] = "ubuntu-new"
    try:
        built = [list(e) for e in gate_cache.rc_env() if e[0] != "CHEM_CI_IMAGE"] + [["CHEM_CI_IMAGE", "ubuntu-old"]]
        check("a shard on another runner image alone: runs as the build's",
              run_with(env=sorted(built)) == 0 and os.environ["CHEM_CI_IMAGE"] == "ubuntu-old")
        os.environ["CHEM_CI_IMAGE"] = "ubuntu-new"
        other = sorted(built + [["LAB_SPARSE", "99"]])
        check("another image and another variable: refused", run_with(env=other) == 2)
    finally:
        if saved_image is None:
            os.environ.pop("CHEM_CI_IMAGE", None)
        else:
            os.environ["CHEM_CI_IMAGE"] = saved_image
    check("a shard at another level: refused", run_with(level="other") == 2)
    check("a shard of another tree: refused", run_with(kind="build-asan") == 2)
    check("a shard the plan has not: refused", run_with(shards=[]) == 2)

# (Stage 372) an entry over the commit gate's limit that the change reaches runs all the same, the cheapest first
cost = {"a.1": 30.0, "b.1": 200.0, "c.1": 60.0, "d.1": 900.0}.get
untold1299 = lambda changed, most: gate_cache.untold_chosen(["b.1", "a.1"], changed, {"a.1": 20.0, "b.1": 120.0}.get, most)
check("untold (Stage 1299): the cheapest run within the budget, the rest left; none for a change outside the game",
      untold1299(["native/game/src/ui.cpp"], 100.0) == (["a.1"], ["b.1"]) and untold1299(None, 300.0) == (["a.1", "b.1"], [])
      and untold1299(["tools/x.py"], 300.0) == ([], ["b.1", "a.1"]))
chosen, over, took = gate_cache.reached_chosen([("b.1", "k"), ("a.1", "k"), ("d.1", "k"), ("c.1", "k")], cost, 300.0)
check("reached: the cheapest first within the budget", (chosen, over, took) == (["a.1", "c.1", "b.1"], ["d.1"], 290.0))
check("reached: none within a budget of nothing", gate_cache.reached_chosen([("a.1", "k")], cost, 0.0)[0] == [])

# (Stage 899) a change that touches nothing of the game leaves main the long entries earlier lands left unproven
long899 = [("lab_tests.a.1", "k"), ("verify_golden.b", "k"), ("pass_limits", "k")]
reads899 = {"lab_tests.a.1": ["native/game/src/ui.cpp"], "verify_golden.b": ["bench/b.jsonl"], "pass_limits": ["tools/limits.py"]}.get
own899 = lambda changed: gate_cache.reached_by(long899, changed, reads899)
check("reached: a tooling change, main's debt left to main", own899(["tools/train.py", "docs/x.md"]) == ([], [n for n, _ in long899]))
check("reached: the one that reads the tool changed runs", own899(["tools/limits.py"]) == (long899[2:], ["lab_tests.a.1", "verify_golden.b"]))
for f in ("native/game/src/bench.cpp", "data/species.json", "bench/b.jsonl", "engines/godot/project.godot", "native/CMakeLists.txt"):
    check(f"reached: {f} changed, all as before", own899(["tools/train.py", f]) == (long899, []))
check("reached: a change not known, all as before", own899(None) == (long899, []) and gate_cache.changed_since(None) is None
      and gate_cache.changed_since("0" * 40) is None)
check("reached: the same commit, nothing changed is told from unknown", isinstance(gate_cache.changed_since("HEAD"), list))

# (Stage 1458) a change to the species or the reactions: the headless sessions are left out by no limit; no other change
listing1458 = {"tests": [{"name": n, "properties": []} for n in ("chemsim_folder", "chemsim_words", "lab_tests.a.1", "carry_record")]}
for changed, want in ((["data/species.json"], {"chemsim_folder", "chemsim_words"}), (["native/x.cpp", "data/reactions.json"], {"chemsim_folder", "chemsim_words"}),
                      (["data/liquids.json"], set()), ([], set()), (None, set())):
    check(f"species: {changed} asks for {len(want)}", gate_cache.species_must(listing1458, changed) == want)
# (Stage 1915) the gestures' shares where the screen's source changed: neither a limit nor the cover leaves them out of a release gate
listing1915 = {"tests": [{"name": n} for n in ("lab_tests.gestures_1.1", "lab_tests.gestures_4.1", "lab_tests.gestures.1", "lab_tests.ui.33")]}
shares1915 = {"lab_tests.gestures_1.1", "lab_tests.gestures_4.1"}
for changed, build, want in ((["native/game/src/ui_names.cpp"], "native/build-core", shares1915), (["docs/a.md", "native/game/src/ui_impl.hpp"], "native/build-core", shares1915),
                             (["native/game/src/ui_names.cpp"], "native/build-asan", set()), (["native/game/src/lab.cpp", "native/tests/game/test_ui.cpp"], "native/build-core", set()),
                             ([], "native/build-core", set()), (None, "native/build-core", set())):
    check(f"screen: {changed} in {build}: {len(want)}", gate_cache.screen_must(listing1915, changed, build) == want)
check("left out: nothing, no line", gate_cache.left_said({}) == "" and gate_cache.left_said({"limit": [], "cover": []}) == "")
said1458 = gate_cache.left_said({"limit": ["x"], "cover": ["y", "z"]}, 77)
check("left out: the count, split, never called passed, and how to list it", all(w in said1458 for w in (
    "3 tests", "NOT run", "1 over the time limit", "2 left out by the cover", "left out is not passed", "tools/ci.py left 77")))
# (Stage 815) a train's Gate-Must line: what it names, and the fixtures that needs, are left out by no limit
L815 = lambda n, **p: {"name": n, "properties": [{"name": k, "value": v} for k, v in p.items()]}
listing815 = {"tests": [L815("verify_golden.alum.0"), L815("verify_golden.alum.person", FIXTURES_REQUIRED=["alum_play"]),
                        L815("play_alum", FIXTURES_SETUP=["alum_play"], FIXTURES_REQUIRED=["deep"]), L815("deepest", FIXTURES_SETUP=["deep"]),
                        L815("pace_alum.1"), L815("verify_golden.alumina"), L815("lab_tests.ghost.1")]}
line815 = "Merge Stage 9: x\n\nGate-Level: commit\nGate-Must: ^(verify_golden\\.|pace_)(alum|solubility)(\\.|$)\n"
check("must: the entries named and what they need", gate_cache.must_names(listing815, gate_cache.must_of(line815))
      == {"verify_golden.alum.0", "verify_golden.alum.person", "play_alum", "deepest", "pace_alum.1"})
check("must: no line, nothing", gate_cache.must_of("Merge Stage 9\n\nsee Gate-Must: x") is None and gate_cache.must_names(listing815, None) == set())
for bad in ("Gate-Must: a;b", "Gate-Must:", "Gate-Must: (a", "Gate-Must: a\nGate-Must: b"):
    check(f"must: {bad!r} leaves nothing out", len(gate_cache.must_names(listing815, gate_cache.must_of(bad))) == 7)
check("reached: an entry that sets up or needs a fixture is not run alone",
      gate_cache.reached_key("f.1", {}, {"FIXTURES_SETUP": ["demo"]}, ["/x"], "/b", None, {}, [], {}, True) is None
      and gate_cache.reached_key("f.2", {}, {"FIXTURES_REQUIRED": ["demo"]}, ["/x"], "/b", None, {}, [], {}, True) is None)
check("reached: a script entry (no binary of the tree) is not",
      gate_cache.reached_key("s.1", {}, {}, ["/usr/bin/python3"], "/b", None, {}, [], {}, True) is None)

# (Stage 1543) a train plays every lesson its change reaches; a branch's gate and a change of the tools alone: as before
listing1543 = {"tests": [L815("verify_golden.ammine.person"), L815("verify_golden.alum.person"), L815("verify_golden.ammine.0"),
                         L815("verify_keys.ammine"), L815("lab_tests.a.1")]}
lessons1543 = {"verify_golden.ammine.person", "verify_golden.alum.person"}
for what, message, changed, want in (
        ("a train of the game", "Merge Stage 9: x", ["native/game/src/ui.cpp"], lessons1543), ("a train, its change not known", "Merge Stage 9: x", None, lessons1543),
        ("a train of the tools", "Merge Stage 9: x", ["tools/train.py", "docs/x.md"], set()),
        ("a branch's gate", "", ["native/game/src/ui.cpp"], set()), ("no message at all", None, ["data/species.json"], set())):
    check(f"lessons: {what}: {len(want)}", gate_cache.lessons_must(listing1543, message, changed) == want)

# (Stage 1299) chem_tool_play_puzzle: a script that runs the tree's own tool and names nothing it reads is told apart
with tempfile.TemporaryDirectory() as d:
    d = os.path.realpath(d)
    open(os.path.join(d, "chem_tool"), "w").write("x")
    runs1299 = ["/bin/sh", "-c", f'"{d}/chem_tool" play pour_apart']
    check("untold: a script that runs the tree's tool with no reads: label",
          gate_cache.reached_key("p.1", {}, {}, runs1299, d, None, {}, [], {}, True) == "")
    check("untold: a binary's entry the impact map has no row for",
          gate_cache.reached_key("p.2", {}, {}, [os.path.join(d, "chem_tool")], d, None, {}, [], {}, True) == "")

# (Stage 1520) a script entry is keyed by the scripts it runs, whatever its labels name: a small repository and ctest's own
# list of it, selected as a gate selects. 1453 and 1481 changed remote.py, and its self-test, whose labels name two
# other files, was a hit both times
with tempfile.TemporaryDirectory() as d:
    d = os.path.realpath(d)
    build = os.path.join(d, "native", "build-core")
    os.makedirs(build)
    os.makedirs(os.path.join(d, "tools"))
    os.makedirs(os.path.join(d, "data"))

    def put1520(path, text):
        with open(os.path.join(d, path), "w") as f:
            f.write(text)
        for table in (gate_cache._script_text, gate_cache.sha_file.__defaults__[0]):
            table.clear()  # (a gate is a process of its own)
    put1520("tools/check.py", "def main():\n    import helper\n    return helper.x\n# runs tools/run_by_path.sh\n")
    put1520("tools/helper.py", "from deeper import x\n")
    put1520("tools/deeper.py", "x = 1\n")
    put1520("tools/run_by_path.sh", "true\n")
    put1520("tools/other.py", "y = 1\n")
    put1520("data/told.json", "{}\n")
    put1520("native/build-core/CTestTestfile.cmake",
            f'add_test(own.1 "{sys.executable}" "-I" "{d}/tools/check.py" "--self-test")\n'
            'set_tests_properties(own.1 PROPERTIES LABELS "reads:data/told.json")\n'
            f'add_test(own.2 "/bin/sh" "-c" "python3 \\"{d}/tools/check.py\\" --x")\n'
            'set_tests_properties(own.2 PROPERTIES LABELS "reads:data/told.json")\n')
    for a in (["init", "-q"], ["add", "tools", "data"], ["-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", "x"]):
        subprocess.run(["git", "-C", d, *a], check=True, capture_output=True)
    was = gate_cache.ROOT, gate_cache.CACHE, os.environ.get("GATE_IMPACT")
    gate_cache.ROOT, gate_cache.CACHE = d, os.path.join(d, "cache.json")
    os.environ["GATE_IMPACT"] = "0"

    def runs1520(passes=False):
        with contextlib.redirect_stdout(io.StringIO()):
            got = gate_cache.select(build, 1, None, True)
        if passes:
            kept = gate_cache.load()
            for n in got.run:
                gate_cache.record(kept, gate_cache.entry_of(build, n), got.keys[n], True)
            with open(gate_cache.CACHE, "w") as f:
                json.dump(kept, f)
        return sorted(got.run)
    try:
        check("own script: never passed, both run", runs1520(passes=True) == ["own.1", "own.2"])
        check("own script: nothing changed, both are hits", runs1520() == [])
        put1520("tools/other.py", "y = 2\n")
        check("own script: a script neither uses changed: hits", runs1520() == [])
        for path, text in (("tools/check.py", "def main():\n    import helper\n    return 2\n# runs tools/run_by_path.sh\n"),
                           ("tools/helper.py", "from deeper import x\nz = 1\n"), ("tools/deeper.py", "x = 2\n"),
                           ("tools/run_by_path.sh", "false\n"), ("data/told.json", "[]\n")):
            put1520(path, text)
            check(f"own script: {path} changed is no hit, its labels on something else", runs1520(passes=True) == ["own.1", "own.2"])
            check(f"own script: {path} as it is now passed: hits", runs1520() == [])
        # (Stage 1543) over the limit: a script test runs where the change reaches it, and is a hit where it has passed; a
        # train runs the lesson past every budget. own.1 is 52 s, the lesson 94 s, the budget 60 s
        put1520("native/build-core/chem_tool", "x")
        open(os.path.join(build, "CTestTestfile.cmake"), "a").write(
            f'add_test(verify_golden.ammine.person "/bin/sh" "-c" "\\"{build}/chem_tool\\" verify ammine")\n'
            'set_tests_properties(verify_golden.ammine.person PROPERTIES LABELS "reads:data/told.json")\n')
        costs = os.path.join(d, "costs.txt")
        open(costs, "w").write("own.1 1 52.0\nown.2 1 1.0\nverify_golden.ammine.person 1 94.0\n---\n")
        most, gate_cache.REACHED_MOST_S = gate_cache.REACHED_MOST_S, 60.0
        os.environ["GATE_IMPACT"], told = "1", os.environ.pop("GATE_MESSAGE", None)
        # (a map of its own: a runner's shard has none, and with none nothing over the limit is told to be reached)
        maps, base = os.environ.get("IMPACT_FILE"), os.environ.pop("GATE_BASE", None)
        os.environ["IMPACT_FILE"] = os.path.join(d, "map.json")
        open(os.environ["IMPACT_FILE"], "w").write(json.dumps({"verify_golden.ammine.person": {
            "version": impact.VERSION, "sources": [], "data": ["data/told.json"], "test_file": None}}))
        limited = lambda: sorted(gate_cache.select(build, 1, None, True, limits=[(costs, 11.0)]).run)
        with contextlib.redirect_stdout(io.StringIO()):
            as_it_was = limited()
            put1520("tools/deeper.py", "x = 3\n")
            changed = limited()
            # (Stage 1950) gate 53278032316: its map could not be fetched, it left 747 entries out for their time and told none
            os.environ["IMPACT_FILE"] = os.path.join(d, "no_map.json")
            unmapped = gate_cache.select(build, 1, None, True, limits=[(costs, 11.0)])
            os.environ["IMPACT_FILE"] = os.path.join(d, "map.json")
            os.environ["GATE_MESSAGE"] = "Merge Stage 9: x"
            train = limited()
            # (Stage 1915) a share of the gestures, 120 s and past the budget: run where the screen's source changed
            os.environ.pop("GATE_MESSAGE")
            open(os.path.join(build, "CTestTestfile.cmake"), "a").write(f'add_test(lab_tests.gestures_2.1 "{build}/chem_tool" "x")\n')
            open(costs, "w").write("own.1 1 52.0\nown.2 1 1.0\nverify_golden.ammine.person 1 94.0\nlab_tests.gestures_2.1 1 120.0\n---\n")
            open(os.environ["IMPACT_FILE"], "w").write(json.dumps({"lab_tests.gestures_2.1": {"version": impact.VERSION, "sources": [], "data": ["data/told.json"], "test_file": None}}))
            real1915, by_file = gate_cache.changed_since, {}
            try:
                for f in ("native/game/src/lab.cpp", "native/game/src/ui_names.cpp"):
                    gate_cache.changed_since = lambda base, f=f: [f]
                    by_file[f] = "lab_tests.gestures_2.1" in limited()
            finally:
                gate_cache.changed_since = real1915
            os.environ["GATE_MESSAGE"] = "x"
        gate_cache.REACHED_MOST_S = most
        os.environ.pop("GATE_MESSAGE")
        os.environ.pop("IMPACT_FILE")
        for name, value in (("GATE_MESSAGE", told), ("IMPACT_FILE", maps), ("GATE_BASE", base)):
            if value is not None:
                os.environ[name] = value
        check(f"long script test: passed as it is, no run: {as_it_was}", "own.1" not in as_it_was)
        check(f"long script test: its script changed, it runs: {changed}", "own.1" in changed and "own.2" in changed)
        check(f"left out (Stage 1950): with no map, each entry over the limit is told: {unmapped.left}",
              sorted(unmapped.left["limit"]) == ["own.1", "verify_golden.ammine.person"] and unmapped.run == ["own.2"])
        check("lesson: past the budget, left out of a branch's gate", "verify_golden.ammine.person" not in as_it_was + changed)
        check(f"lesson: a train runs it: {train}", "verify_golden.ammine.person" in train)
        check(f"screen: a share of the gestures past the limit runs where the screen's source changed alone: {by_file}", list(by_file.values()) == [False, True])
        check("own script: one a label names already adds nothing (its passes stay)",
              gate_cache.reads_of([f"{d}/tools/deeper.py"], {"LABELS": ["reads:tools"]}, d) == ["tools"])
        check("own script: no label, no key (it always runs)", gate_cache.reads_of([f"{d}/tools/check.py"], {}, d) == [])
    finally:
        gate_cache.ROOT, gate_cache.CACHE = was[:2]
        os.environ.pop("GATE_IMPACT", None)
        if was[2] is not None:
            os.environ["GATE_IMPACT"] = was[2]

# (Stage 346) each entry's own time limit, from its cost: written at the end of ctest's file, made again each run
# (Stage 379) the limits' bounds as the release tree's: the sanitizers' tree runs this with GATE_LIMIT_MAX_S=7200
gate_cache.LIMIT_FACTOR, gate_cache.LIMIT_MIN_S, gate_cache.LIMIT_MAX_S = 10.0, 300.0, 900.0
with tempfile.TemporaryDirectory() as home:
    check("limit: ten times its seconds, 300 to 900", (gate_cache.limit_of(1.0), gate_cache.limit_of(60.0),
          gate_cache.limit_of(500.0), gate_cache.limit_of(None)) == (300.0, 600.0, 900.0, 900.0))
    f = os.path.join(home, "CTestTestfile.cmake")
    open(f, "w").write('add_test([=[a.1]=] "x")\nset_tests_properties([=[a.1]=] PROPERTIES  LABELS "c")\n'
                       'add_test([=[k.1]=] "x")\nset_tests_properties([=[k.1]=] PROPERTIES  TIMEOUT "900")\n'
                       'add_test([=[b.1]=] "x")\n')
    got = gate_cache.write_limits(home, ["a.1", "b.1", "k.1", "gone.1"], {"a.1": 45.0})
    check("limit: each entry asked for that is defined, its own TIMEOUT kept", got == {"a.1": 450.0, "b.1": 900.0})
    os.makedirs(os.path.join(home, "quoted"))
    open(os.path.join(home, "quoted", "CTestTestfile.cmake"), "w").write(  # (the runners' cmake quotes a name)
        'add_test("a.1" "x")\nset_tests_properties("a.1" PROPERTIES  LABELS "c")\n'
        'add_test("k.1" "x")\nset_tests_properties("k.1" PROPERTIES  TIMEOUT "900" LABELS "c")\n')
    check("limit: a quoted name as one in brackets", gate_cache.write_limits(os.path.join(home, "quoted"), ["a.1", "k.1"],
                                                                             {"a.1": 45.0}) == {"a.1": 450.0})
    gate_cache.write_limits(home, ["a.1"], {"a.1": 2.0})
    text = open(f).read()
    check("limit: written again, not added to", text.count(gate_cache.LIMIT_MARK) == 1 and "TIMEOUT 300" in text
          and "[=[b.1]=] PROPERTIES TIMEOUT" not in text and text.startswith('add_test([=[a.1]=]'))

# (Stage 1728) a shard's ctest starts the longest first, by the plan's own seconds; a plan made without the saved state says so
with tempfile.TemporaryDirectory() as home:
    names = ["a.1", "b.1", "c.1", "d.1"]
    open(os.path.join(home, "CTestTestfile.cmake"), "w").write("".join(f'add_test([=[{n}]=] "true")\n' for n in names))
    gate_cache.write_limits(home, names, {}, {"a.1": 1.0, "b.1": 30.0, "c.1": 2000.0, "d.1": 0.0})
    said = subprocess.run(["ctest", "--test-dir", home, "-j", "1"], capture_output=True, text=True).stdout
    started = [l.split()[-1] for l in said.splitlines() if " Start " in l]
    check(f"order: the longest planned first: {started}", started == ["c.1", "b.1", "a.1", "d.1"])
check("past the most: a shard and an entry alone, by name; nothing at the margin", gate_cache.past_most(
    [["a", "b"], ["c"]], [5041.0, 5040.0], {"a": 10.0, "b": 5050.0, "c": 5040.0}, 6300.0) ==
      ["shard 1 at 5041 s", "b alone 5050 s"] and gate_cache.past_most([["a"]], [9e9], {"a": 9e9}, 0.0) == [])
seeds_tool = importlib.util.spec_from_file_location("seed_costs", os.path.join(gate_cache.ROOT, "tools", "ci", "seed_costs.py"))
seed_costs = importlib.util.module_from_spec(seeds_tool)
seeds_tool.loader.exec_module(seed_costs)
check("seeds: the first run's seconds, then the next's; one only cut is a floor, its most; one never started none",
      seed_costs.seeds_of([[{"kind": "k", "times": {"x": 5.0}, "timeouts": {"cut": 90.0, "y": 7.0}}],
                           [{"kind": "k", "times": {"x": 9.0, "y": 8.0}, "timeouts": {"cut": 60.0}}]]) ==
      ("k", {"x": 5.0, "y": 8.0, "cut": 90.0}, ["cut"]))
# main's sanitizers with their saved state gone (run 52420123036 planned 290 s a shard from this Mac's seeds, and two of its
# ten were cut at 6300 s): from the runners' seeds, in the 24 parts they are dealt to, on their 3 cores
with tempfile.TemporaryDirectory() as home:
    saved, saved_most = (gate_cache.CACHE, gate_cache.COSTS), gate_cache.SHARD_MOST_S
    gate_cache.CACHE, gate_cache.COSTS, gate_cache.SHARD_MOST_S = os.path.join(home, "c.json"), os.path.join(home, "costs"), 6300.0
    try:
        seeds = gate_cache.seed_of("build-asan")
        names = sorted(seeds)
        lost = types.SimpleNamespace(build=os.path.join(home, "build-asan"), listing={"tests": [{"name": n} for n in names]},
                                     run=names, ident={}, keys={}, left={}, costs_for=lambda k, seeded=True: {})
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            gate_cache.write_plan(os.path.join(home, "plan.json"), lost, 24, 3)
        plan, whence = json.load(open(os.path.join(home, "plan.json"))), json.load(open(gate_cache.SEED))["from"]["build-asan"]
        check(f"state gone: no shard planned past 6300 s less a fifth (the longest {max(plan['loads']):.0f} s)",
              len(plan["shards"]) == 24 and max(plan["loads"]) <= 5040.0)
        long = [n for n in names if seeds[n] > 5040.0]
        check(f"state gone: an entry too long is named: {long}", all(f"{n} alone" in out.getvalue() for n in long))
        check("state gone: said, with the seeds' date and run", "no saved state: " in out.getvalue()
              and f"the seeds of {whence['date']} (run {whence['run']}" in out.getvalue())
        check("state gone: the plan's seconds order it, and set no limit", plan["cost"] == {} and len(plan["order"]) == len(names))
    finally:
        (gate_cache.CACHE, gate_cache.COSTS), gate_cache.SHARD_MOST_S = saved, saved_most

# (Stage 346) a failed entry run once more: a flake passes the run, is said, and its pass is not cached
with tempfile.TemporaryDirectory() as home:
    import json
    saved = gate_cache.CACHE, gate_cache.COSTS, gate_cache.run_ctest, gate_cache.RETRY, gate_cache.RETRY_MOST
    gate_cache.CACHE, gate_cache.COSTS = os.path.join(home, "gate_cache.json"), os.path.join(home, "costs")
    build = os.path.join(home, "build-core")
    os.makedirs(build)
    try:
        for first, again, retry, most, want_status, want_flaky, runs in (
                ({"a", "c"}, {"b"}, "1", 20, 0, ["b"], 2),             # b failed, then passed: a flake
                ({"a"}, set(), "1", 20, 1, [], 2),                      # b and c failed twice: failed
                ({"a"}, {"b"}, "1", 20, 1, ["b"], 2),                   # b a flake, c failed twice
                ({"a"}, {"b", "c"}, "0", 20, 1, [], 1),                 # no retry asked
                ({"a"}, {"b", "c"}, "1", 1, 1, [], 1)):                 # more failed than RETRY_MOST: none again
            calls = []

            def fake(build_, names, jobs, tag="", first=first, again=again, limits=None, stop_at=None):
                calls.append(list(names))
                ok = first if not tag else again & set(names)
                return (0 if set(names) <= ok else 8), set(names), set(ok) & set(names), {n: 1.0 for n in ok}, {}
            gate_cache.run_ctest, gate_cache.RETRY, gate_cache.RETRY_MOST = fake, retry, most
            out = os.path.join(home, "results.json")
            status = gate_cache.execute(build, ["a", "b", "c"], {n: "k-" + n for n in "abc"}, {}, 1, out)
            r = json.load(open(out))
            cache = gate_cache.load()
            check(f"retry {first}/{again}/{retry}/{most}: status {want_status}, flaky {want_flaky}",
                  (status != 0) == (want_status != 0) and r["flaky"] == want_flaky and len(calls) == runs
                  and all(n in r["ok"] for n in want_flaky)
                  and not any("k-" + n in gate_cache.keys_of(cache, gate_cache.entry_of(build, n)) for n in want_flaky))
        # merged: a shard's flake passes the run, never the cache
        gate_cache.CACHE = os.path.join(home, "gate_cache2.json")
        res = os.path.join(home, "shard.json")
        json.dump({"version": 1, "kind": "build-core", "level": "merge", "ran": ["a", "b"], "ok": ["a", "b"],
                   "flaky": ["b"], "keys": {"a": "k-a", "b": "k-b"}, "times": {}, "costs": {}}, open(res, "w"))
        check("merged: a flake passes the run", gate_cache.merge_state([res]) == 0)
        cache = gate_cache.load()
        check("merged: a flake's pass is not cached", cache.get("merge|ctest:build-core:a") == ["k-a"]
              and not cache.get("merge|ctest:build-core:b"))
    finally:
        gate_cache.CACHE, gate_cache.COSTS, gate_cache.run_ctest, gate_cache.RETRY, gate_cache.RETRY_MOST = saved

# (Stage 958) a shard that ends itself, by a real ctest: what passed is kept with its times, the entry cut is neither passed
# nor failed and has a floor, the one never started is "never ran", a real failure stays one, and the run fails
with tempfile.TemporaryDirectory() as home:
    import contextlib
    import io
    import json
    saved = gate_cache.CACHE, gate_cache.COSTS, gate_cache.RETRY, gate_cache.LIMITS_ON
    gate_cache.CACHE, gate_cache.COSTS = os.path.join(home, "gate_cache.json"), os.path.join(home, "costs")
    gate_cache.RETRY, gate_cache.LIMITS_ON = "1", "1"
    build = os.path.join(home, "build-asan")
    os.makedirs(build)
    open(os.path.join(build, "CTestTestfile.cmake"), "w").write("".join(
        f'add_test([=[{n}]=] "sh" "-c" "{c}")\n'
        for n, c in (("good", "exit 0"), ("bad", "exit 3"), ("long", "sleep 30"), ("late", "exit 0"))))
    try:
        run, out = ["good", "bad", "long", "late"], os.path.join(home, "r.json")
        keys = {n: "k-" + n for n in run}
        status = gate_cache.execute(build, run, keys, {}, 1, out, cost={n: 1.0 for n in run}, most_s=4.0)
        r = json.load(open(out))
        check("ends itself: the run fails, its results written", status != 0 and r["ok"] == ["good"])
        check("ends itself: the cut and the never started are not among those that ran", r["ran"] == ["good", "bad"])
        check("ends itself: the cut entry's floor, no other's",
              list(r["timeouts"]) == ["long"] and 1.0 < r["timeouts"]["long"] < 10.0)
        check("ends itself: its results name what it did not end (Stage 1659)", r["unended"] == ["late", "long"])
        plan = os.path.join(home, "plan.json")
        json.dump({"shards": [run]}, open(plan, "w"))
        gate_cache.CACHE, gate_cache.COSTS = os.path.join(home, "merged.json"), os.path.join(home, "costs2")
        said = io.StringIO()
        with contextlib.redirect_stdout(said):
            merged = gate_cache.merge_state([out], plan)
        said = said.getvalue()
        check("ends itself: merged, still a failure, naming what never ran", merged == 1 and "!! failed: bad" in said
              and "!! failed: long" not in said and "!! never ran: long, late" in said)
        check("ends itself: the next plan knows the floor", gate_cache.timeouts_of("build-asan").get("long", 0) > 1.0)
        gate_cache.execute(build, ["good", "late"], keys, {}, 1, out, cost={}, most_s=60.0)
        check("ends itself: a run inside its time is as any", json.load(open(out))["ok"] == ["good", "late"] and "unended" not in json.load(open(out)))
    finally:
        gate_cache.CACHE, gate_cache.COSTS, gate_cache.RETRY, gate_cache.LIMITS_ON = saved

# (Stage 385) an entry cut at its time limit: its cost's floor the seconds it was cut at, until it passes
with tempfile.TemporaryDirectory() as home:
    import json
    saved = (gate_cache.CACHE, gate_cache.COSTS, gate_cache.run_ctest, gate_cache.RETRY, gate_cache.LIMITS_ON,
             gate_cache.LIMIT_FACTOR, gate_cache.LIMIT_MIN_S, gate_cache.LIMIT_MAX_S)
    gate_cache.CACHE, gate_cache.COSTS = os.path.join(home, "gate_cache.json"), os.path.join(home, "costs")
    gate_cache.RETRY, gate_cache.LIMITS_ON = "0", "1"
    gate_cache.LIMIT_FACTOR, gate_cache.LIMIT_MIN_S, gate_cache.LIMIT_MAX_S = 10.0, 300.0, 7200.0
    build = os.path.join(home, "build-asan")
    os.makedirs(build)
    open(os.path.join(build, "CTestTestfile.cmake"), "w").write('add_test([=[a.1]=] "x")\nadd_test([=[b.1]=] "x")\n')
    try:
        check("timeouts: a failure at its limit is one, one well inside it is not",
              gate_cache.timed_out({"a.1": 599.0, "b.1": 100.0, "c.1": 9.0}, {"a.1": 606.0, "b.1": 606.0}) == {"a.1": 599.0})
        outcome = {"ok": set(), "times": {}, "failed": {"a.1": 606.1, "b.1": 5.0}}

        def fake(build_, names, jobs, tag="", limits=None, stop_at=None):
            return (8 if outcome["failed"] else 0), set(names), set(outcome["ok"]), dict(outcome["times"]), dict(outcome["failed"])
        gate_cache.run_ctest = fake
        out = os.path.join(home, "results.json")
        gate_cache.execute(build, ["a.1", "b.1"], {"a.1": "k-a", "b.1": "k-b"}, {"a.1": "case:a"}, 1, out,
                           cost={"a.1": 60.6, "b.1": 30.0})
        check("timeouts: the cut entry's floor, by its case; the failure inside its limit none",
              gate_cache.timeouts_of("build-asan") == {"case:a": 606.1})
        check("timeouts: in the shard's results", json.load(open(out))["timeouts"] == {"case:a": 606.1})
        check("failing: both kept, by case, and in the shard's results", gate_cache.failing_of("build-asan") == {"case:a", "b.1"}
              and json.load(open(out))["failing"] == ["b.1", "case:a"])
        gate_cache.record_failing("build-core", ["z.1"], [])
        check("failing: the release tree's are not kept", gate_cache.failing_of("build-core") == set())
        cost = gate_cache.floored({"a.1": 60.6, "b.1": 30.0}, {"a.1": "case:a", "b.1": "b.1"}, "build-asan")
        check("timeouts: the cost floored, and the next limit from it (ten times, at most the tree's most)",
              cost == {"a.1": 606.1, "b.1": 30.0} and gate_cache.limit_of(cost["a.1"]) == 6061.0)
        outcome.update(ok={"a.1", "b.1"}, times={"a.1": 1500.0, "b.1": 20.0}, failed={})
        gate_cache.execute(build, ["a.1", "b.1"], {"a.1": "k-a", "b.1": "k-b"}, {"a.1": "case:a"}, 1, None,
                           cost=cost)
        check("timeouts: a pass clears its floor", gate_cache.timeouts_of("build-asan") == {})
        check("failing: a pass takes each out", gate_cache.failing_of("build-asan") == set())
        res = os.path.join(home, "shard.json")
        json.dump({"version": 1, "kind": "build-asan", "level": "full", "ran": ["c.1"], "ok": [], "keys": {"c.1": "k-c"},
                   "times": {}, "costs": {}, "timeouts": {"case:c": 900.0}}, open(res, "w"))
        gate_cache.merge_state([res])
        json.dump({"version": 1, "kind": "build-asan", "level": "full", "ran": ["c.1"], "ok": [], "keys": {"c.1": "k-c"},
                   "times": {}, "costs": {}, "timeouts": {"case:c": 800.0}, "failing": ["case:c"]}, open(res, "w"))
        gate_cache.merge_state([res])
        check("failing: merged from a shard", gate_cache.failing_of("build-asan") == {"case:c"})
        check("timeouts: merged from a shard, the most kept", gate_cache.timeouts_of("build-asan") == {"case:c": 900.0})
        json.dump({"version": 1, "kind": "build-asan", "level": "full", "ran": ["c.1"], "ok": ["c.1"], "keys": {"c.1": "k-c"},
                   "times": {"case:c": 2000.0}, "costs": {}}, open(res, "w"))
        gate_cache.merge_state([res])
        check("timeouts: a shard's pass clears it (an older shard's results, no timeouts key)",
              gate_cache.timeouts_of("build-asan") == {})
        check("failing: a shard's pass takes it out", gate_cache.failing_of("build-asan") == set())
    finally:
        (gate_cache.CACHE, gate_cache.COSTS, gate_cache.run_ctest, gate_cache.RETRY, gate_cache.LIMITS_ON,
         gate_cache.LIMIT_FACTOR, gate_cache.LIMIT_MIN_S, gate_cache.LIMIT_MAX_S) = saved

# (Stage 346) another state's entry times taken where ours have none: a new entry planned by its own time
with tempfile.TemporaryDirectory() as home:
    import json
    saved = gate_cache.CACHE, gate_cache.COSTS
    gate_cache.CACHE, gate_cache.COSTS = os.path.join(home, "gate_cache.json"), os.path.join(home, "costs")
    try:
        os.makedirs(gate_cache.COSTS)
        json.dump({"case:old": [2.0]}, open(gate_cache.history_path("build-core"), "w"))
        other = os.path.join(home, "other")
        os.makedirs(os.path.join(other, "costs"))
        json.dump({}, open(os.path.join(other, "gate_cache.json"), "w"))
        json.dump({"case:old": [9.0], "case:new": [120.0, 130.0]}, open(os.path.join(other, "costs", "build-core.history.json"), "w"))
        check("times: a new entry's taken, ours kept", gate_cache.union_history([os.path.join(other, "gate_cache.json")]) == 1
              and gate_cache.median_costs("build-core") == {"case:old": 2.0, "case:new": 125.0})
        check("times: the same again takes nothing", gate_cache.union_history([os.path.join(other, "gate_cache.json")]) == 0)
    finally:
        gate_cache.CACHE, gate_cache.COSTS = saved

# (Stage 414) the local gates run the release tree's failed entries once more (GATE_RETRY=1 unless said), as CI's and
# the train's do; the sanitizers' tree never (make asan-gate, its own target)
gates_sh = open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "gates.sh")).read()
release = [l for l in gates_sh.splitlines() if "gate_cache.py ctest native/build-core" in l]
check("gates.sh: the release ctest retries by default", len(release) == 1 and 'GATE_RETRY="${GATE_RETRY:-1}"' in release[0])
check("gates.sh: the sanitizers' gate is not given a retry",
      not any("GATE_RETRY" in l for l in gates_sh.splitlines() if "asan" in l and not l.lstrip().startswith("#")))

# (Stage 459) a branch that changed the tooling runs its tool entries whatever the budget; one that did not, as before
cmds = {"merge_drivers": ["bash", "/r/tools/test_merge_drivers.sh"], "train_self_test": ["/usr/bin/python3", "-I", "/r/tools/train.py", "--self-test"],
        "lab_tests.a.1": ["/r/native/build-core/lab_tests", "-tc=a"], "slow_tool": ["python3", "/r/tools/slow.py"],
        "verify_golden.x": ["sh", "-c", "chem_tool verify x"]}
cost = {"merge_drivers": 3.0, "train_self_test": 8.0, "lab_tests.a.1": 1.0, "slow_tool": 120.0, "verify_golden.x": 4.0}.get
run = list(cmds)
check("a tool entry is told by its script", gate_cache.is_tool_entry(cmds["merge_drivers"]) and gate_cache.is_tool_entry(cmds["train_self_test"])
      and not gate_cache.is_tool_entry(cmds["lab_tests.a.1"]) and not gate_cache.is_tool_entry(cmds["verify_golden.x"]))
own, rest = gate_cache.tools_first(run, cmds, cost, ["tools/merge_lines.py"], most=60)
check("tooling changed: its tool entries first, none over the most", own == ["merge_drivers", "train_self_test"]
      and rest == ["lab_tests.a.1", "slow_tool", "verify_golden.x"])
check("tooling not changed: the budget's as before", gate_cache.tools_first(run, cmds, cost, [], most=60) == ([], run))
check("GATE_TOOL_MOST_S=0: never", gate_cache.tools_first(run, cmds, cost, ["tools/x.py"], most=0) == ([], run))

# (Stage 678) an entry whose own test or data file the branch changed runs whatever the budget; a file many read is no one's
reach = {"lab_tests.provenance.3": {"test_file": "native/tests/game/test_provenance.cpp", "data": ["data/sources.json", "data/wide.json"]},
         "lab_tests.beer.0": {"test_file": "native/tests/game/test_beer.cpp", "data": ["data/wide.json"]}}
reach.update({f"lab_tests.x.{i}": {"data": ["data/wide.json"]} for i in range(gate_cache.OWN_MOST)})
run = ["lab_tests.beer.0", "lab_tests.provenance.3", "lab_tests.new.0", "chem_tests.sim", "lints"]
one = lambda n: 2.0
check("own: the entry that reads the changed data file", gate_cache.own_first(run, reach, one, ["data/sources.json"], 9) ==
      (["lab_tests.provenance.3"], [n for n in run if n != "lab_tests.provenance.3"], 0))
check("own: a changed test file's, mapped or new", gate_cache.own_first(
    run, reach, one, ["native/tests/game/test_beer.cpp", "native/tests/game/test_new.cpp", "native/tests/test_sim.cpp"], 9)[0] ==
      ["lab_tests.beer.0", "lab_tests.new.0", "chem_tests.sim"])
walked, impact.walks = impact.walks, lambda f: False
check("own: a data file many read is no entry's own", gate_cache.own_first(run, reach, one, ["data/wide.json"], 9) == ([], run, 0))
impact.walks = lambda f: f == "native/tests/game/test_provenance.cpp"
check("own: a file added to data/, in no row: the entry whose test walks a directory (Stage 1340)",
      gate_cache.own_first(run, reach, one, ["data/models/dev/model.json"], 9)[0] == ["lab_tests.provenance.3"]
      and gate_cache.own_first(run, reach, one, ["docs/new.json"], 9)[0] == [])
impact.walks = walked
check("own: past the seconds given, said", gate_cache.own_first(run, reach, one, [
    "native/tests/game/test_beer.cpp", "native/tests/test_sim.cpp"], 3)[1:] == (
        [n for n in run if n != "chem_tests.sim"], 1))

# (Stage 1672) a quick test case is never left out by the cover: it judges what the lines say, not that they ran
quick_costs = {"lab_tests.schema.4": 0.02, "lab_tests.edge.1": 1.0, "lab_tests.slow.1": 1.01, "lab_tests.slow.2": 9.0}
quick_held = {"lab_tests.schema.4": {1, 2}, "lab_tests.edge.1": {3}, "lab_tests.slow.1": {1, 2, 3}, "lab_tests.slow.2": {3, 4}}
quick, others, ran = gate_cache.quick_first(list(quick_costs), quick_held, quick_costs.get, 1.0)
check("quick: those of the seconds given or fewer, the rest left to the cover, and what they run",
      (quick, others, ran) == (["lab_tests.schema.4", "lab_tests.edge.1"], ["lab_tests.slow.1", "lab_tests.slow.2"], {1, 2, 3}))
check("quick: the cover alone leaves such a one out", "lab_tests.schema.4" not in impact.cover_select(
    ["lab_tests.schema.4", "lab_tests.slow.1"], {"lab_tests.schema.4": {1}, "lab_tests.slow.1": {1, 2, 3}}, quick_costs.get))
check("quick: a slow one whose every line the quick ones run is not chosen beside them",
      impact.cover_select(others, quick_held, quick_costs.get, ran) == ["lab_tests.slow.2"])
check("quick: 0 leaves all to the cover", gate_cache.quick_first(list(quick_costs), quick_held, quick_costs.get, 0) == (
    [], list(quick_costs), set()))
check("quick: one never measured is not taken for quick", gate_cache.UNMEASURED_S > gate_cache.COVER_QUICK_S > 0)

# (Stage 678) the runners' costs: fetched from the newest full gate that has them, once a day, a failure tried again later
def runners_gh(calls, has):
    def gh(*args):
        calls.append(args[1])
        if args[1] == "list":
            return types.SimpleNamespace(returncode=0, stdout='[{"databaseId": 9}, {"databaseId": 8}]')
        d = os.path.join(args[args.index("-D") + 1], "costs")
        if int(args[2]) not in has:
            return types.SimpleNamespace(returncode=1, stdout="")
        os.makedirs(d)
        json.dump({"case:a": [0.4, 0.1], "case:b": []}, open(os.path.join(d, "build-core.history.json"), "w"))
        return types.SimpleNamespace(returncode=0, stdout="")
    return gh
saved_costs = gate_cache.COSTS
with tempfile.TemporaryDirectory() as d:
    gate_cache.COSTS, calls, day = os.path.join(d, "costs"), [], gate_cache.RUNNERS_EVERY_S
    check("the runners' costs: none fetched, none given", gate_cache.runners_costs("build-core") == {})
    check("the runners' costs: no run has them", not gate_cache.runners_fetch(now=day * 9, gh=runners_gh(calls, [])))
    calls.clear()
    check("the runners' costs: not asked again at once", not gate_cache.runners_fetch(now=day * 9 + 60, gh=runners_gh(calls, [8])) and not calls)
    check("the runners' costs: the newest that has them, each entry's least",
          gate_cache.runners_fetch(now=day * 9 + gate_cache.RUNNERS_RETRY_S, gh=runners_gh(calls, [8]))
          and gate_cache.runners_costs("build-core") == {"case:a": 0.1})
    calls.clear()
    check("the runners' costs: a day's kept", not gate_cache.runners_fetch(now=day * 9 + 9000, gh=runners_gh(calls, [8])) and not calls)
    check("the runners' costs: kept through a failure", not gate_cache.runners_fetch(now=day * 11, gh=runners_gh(calls, []))
          and gate_cache.runners_costs("build-core") == {"case:a": 0.1})
gate_cache.COSTS = saved_costs

# (Stage 668) a script's key takes the tree's binaries it names inside its strings (sh -c "\"BUILD/chem_tool\" ..."):
# a golden record's, carry's; another binary there moves it, and a path outside the tree or one not built does not
with tempfile.TemporaryDirectory() as d:
    b = os.path.join(d, "build-core")
    os.makedirs(b)
    open(os.path.join(b, "chem_tool"), "wb").write(b"one")
    inner = ["-c", f'"{b}/chem_tool" verify demo --check ../../bench/verify && "{b}/gone" x && /usr/bin/true']
    first = gate_cache.tree_binaries(inner, b)
    check("a binary named inside a string is the tree's", [r for r, _ in first] == ["chem_tool"])
    check("given apart, the same", gate_cache.tree_binaries([f"{b}/chem_tool", "--x"], b) == first)
    open(os.path.join(b, "chem_tool"), "wb").write(b"two")
    gate_cache.sha_binary.__defaults__[0].clear()  # (its memo: the same path, built again)
    check("the binary built again: the key's part moves", gate_cache.tree_binaries(inner, b) != first)
    check("none of the tree's: none", gate_cache.tree_binaries(["-I", "/r/tools/x.py"], b) == [])

check("a CPU floor missed is said from the junit, once, its text as it was", gate_cache.pace_said(
    "<system-out>golden e: the same\n!! pace: e: at 100x&apos;s cap: 99.1 (Until it&apos;s white), under 113\ne: 9 steps\n"
    "</system-out><system-out>!! pace: f: 1 &lt; 2</system-out>\n!! pace: f: 1 &lt; 2\n")
      == ["!! pace: e: at 100x's cap: 99.1 (Until it's white), under 113", "!! pace: f: 1 < 2"])

# (Stage 760) a hang names itself: an entry's process near its limit has its stacks taken, once, kept and said
check("stacks taken a tenth before a short limit, 30 s before a long one",
      gate_cache.stacks_at(300) == 270 and gate_cache.stacks_at(3600) == 3570)
listing = {"tests": [{"name": "a.1", "command": ["/b/lab_tests", "--first=1"]}, {"name": "b", "command": ["sh", "-c", "x"]},
                     {"name": "c", "command": ["/b/c"]}]}
commands = gate_cache.commands_of(listing, ["a.1", "b"])
check("an entry known by its command", commands == {("/b/lab_tests", "--first=1"): "a.1", ("sh", "-c", "x"): "b"})
running = {10: (("/b/lab_tests", "--first=1"), 0.0), 11: (("sh", "-c", "x"), 50.0), 12: (("/b/other",), 0.0)}
check("due: past its stacks' time alone", gate_cache.due(running, commands, {"a.1": 300, "b": 300}, 280.0) == [(10, "a.1", 280.0, 300)])
check("a tree: a process and those under it, parents first",
      gate_cache.tree_of(5, {5: (1, ()), 7: (5, ()), 9: (7, ()), 8: (1, ())}) == [5, 7, 9])
if os.path.isdir("/proc/self"):
    table = gate_cache.procs()
    check("this machine's processes read: this one's parent and argv", table[os.getpid()][0] == os.getppid() and "python" in table[os.getpid()][1][0])


# and on a machine with /proc and a debugger (GitHub's runners), a real process's stacks read
if os.path.isdir("/proc/self") and gate_cache.stack_command(os.getpid()) is not None:
    sleeper = subprocess.Popen(["sleep", "30"])
    try:
        got = subprocess.run(gate_cache.stack_command(sleeper.pid), capture_output=True, text=True, timeout=90)
        check("a real process's stacks read (" + " ".join(gate_cache.stack_command(sleeper.pid)[:3]) + ")",
              "#0" in got.stdout or "TID" in got.stdout or (print(got.stdout[-800:], got.stderr[-800:]) and False))
    finally:
        sleeper.kill()


class Fake:
    pid = 1


with tempfile.TemporaryDirectory() as d:
    said = []
    table = lambda: {20: (1, ("/b/lab_tests", "--first=1")), 21: (20, ("/b/helper",)), 22: (2, ("/b/lab_tests", "--first=1"))}
    watch = gate_cache.StackWatch(d, Fake(), commands, {"a.1": 0.3}, every=0.02, table=table,
                                  command=lambda pid: ["sh", "-c", f"echo '#0 frame of {pid}'"], say=lambda t, flush=True: said.append(t))
    import time as time_
    with watch:
        time_.sleep(0.6)
    text = open(os.path.join(d, "Testing", "hangs", "a.1.txt")).read() if watch.taken else ""
    check("a process near its limit: its stacks and its child's taken once, kept and said",
          len(watch.taken) == 1 and "#0 frame of 20" in text and "#0 frame of 21" in text and "#0 frame of 22" not in text
          and len(said) == 1 and said[0].startswith("!! gate_cache: a.1 still running at"))
    said.clear()
    none = gate_cache.StackWatch(d, Fake(), commands, {"a.1": 0.3}, every=0.02, table=table, command=lambda pid: None,
                                 say=lambda t, flush=True: said.append(t))
    with none:
        time_.sleep(0.5)
    check("no debugger: said so, not a failure", len(said) == 1 and "no gdb or eu-stack" in said[0])

sys.exit(1 if failed else 0)
