#!/usr/bin/env python3
"""A merge driver for an experiment's records (Stage 359, docs/WORKFLOW.md "Merging main"): what a build measured of
an experiment, kept per experiment, and made again by a run of that build.

  merge_records.py BASE OURS THEIRS PATH      # git's driver (%O %A %B %P): the result into OURS; 0 merged, 1 not
  merge_records.py --clear                    # the mark emptied: the marked experiments made again on the merged build
  merge_records.py --self-test

- data/pace.json, data/times.json, data/shares.json: an object of experiments ("experiments": {id: ...}). Two stages
  that each changed one experiment merge by value, as merge_tables.py merges them (its member by key). Where both
  changed the SAME experiment, and not alike, neither side's is the merged build's: one side's is taken whole (the
  one merge_tables puts first, main's when a branch merges main) and the experiment is marked. merge_tables alone left
  a conflict there (2026-12-09: Stage 340 left out of a train on calorimeter's pace floor, made again on both sides).
- bench/verify/ID.jsonl, ID.readings.jsonl, ID.points.jsonl: a golden record, its readings and points. Ours kept (the
  file well formed: its check holds the merged build to its readings, Stage 204's keep), the experiment marked.

The mark is the git directory's records_remake (CHEM_RECORDS_MARK: a probe's own file), a line a file and experiment:
the train makes those experiments' records again on the merged build (tools/land.py records_remade: the golden record
within its readings' resolution of the kept one, else left for the user; its time; its pace floor and parts), and in
a worktree `make remake` does (the gate says so while the mark stands). Shares are measured on the runners (hours):
a share both sides measured is main's, and ctest shares_drift holds it to the merged record.
"""
import importlib.util
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
VERIFY = re.compile(r"(?:^|/)bench/verify/([^/]+?)(?:\.readings|\.points)?\.jsonl$")


def tables():
    """merge_tables.py beside this file (the drivers run from the git directory's copy: python3 -I has no script
    directory on its path)."""
    spec = importlib.util.spec_from_file_location("merge_tables", os.path.join(HERE, "merge_tables.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def mark_file():
    if os.environ.get("CHEM_RECORDS_MARK"):
        return os.environ["CHEM_RECORDS_MARK"]
    d = subprocess.run(["git", "rev-parse", "--git-dir"], capture_output=True, text=True).stdout.strip() or ".git"
    return os.path.join(d, "records_remake")


def mark(path, ids):
    f = mark_file()
    try:
        have = set(open(f).read().splitlines())
    except OSError:
        have = set()
    with open(f, "a") as out:
        for i in ids:
            line = f"{path} {i}"
            if line not in have:
                out.write(line + "\n")
    print(f"merge_records: {path}: {', '.join(ids)} changed on both sides: one side's kept, to be made again on the "
          f"merged build ({f})", file=sys.stderr)


def marked(text):
    """The experiments a mark names (its lines' last words), in order, once each."""
    out = []
    for line in text.splitlines():
        words = line.split()
        if words and words[-1] not in out:
            out.append(words[-1])
    return out


def both_changed(b, o, t, same):
    """The experiments both sides changed, and not alike."""
    ids = sorted(set(b) | set(o) | set(t))
    return [i for i in ids if not same(b.get(i), o.get(i)) and not same(b.get(i), t.get(i)) and not same(o.get(i), t.get(i))]


def merge_experiments(btext, otext, ttext, main_is_ours=False):
    """(the merged text or None, the experiments taken whole from one side). The base given those experiments as ours
    has them, so the merge takes the other side's whole (main's, merge_tables' first, as the branch merges main)."""
    mt = tables()
    try:
        b, o, t = json.loads(btext), json.loads(otext), json.loads(ttext)
    except ValueError:
        return None, []
    ids = []
    if all(isinstance(x, dict) and isinstance(x.get("experiments"), dict) for x in (b, o, t)):
        ids = both_changed(b["experiments"], o["experiments"], t["experiments"], mt.same)
        if ids:
            other = o if not main_is_ours else t  # (merge_tables' first is theirs, or ours on main: the other's here)
            for i in ids:
                if i in other["experiments"]:
                    b["experiments"][i] = other["experiments"][i]
                else:
                    b["experiments"].pop(i, None)
            # (a side that removed one: its base the other's, so the removal stands; one that added one: its base it)
            btext = json.dumps(b, indent="\t", ensure_ascii=False) + "\n"
    return mt.merge_texts(btext, otext, ttext, main_is_ours), ids


def driver(argv):
    base, ours, theirs = argv[:3]
    path = argv[3] if len(argv) > 3 else ours
    read = lambda f: open(f, encoding="utf-8").read()
    v = VERIFY.search(path)
    if v:  # a golden record, its readings or points: ours kept, marked
        if read(ours) != read(theirs):
            mark(path, [v.group(1)])
        return 0
    mt = tables()
    text, ids = merge_experiments(read(base), read(ours), read(theirs), main_is_ours=mt.on_main())
    if text is None:
        return mt.main(argv)  # (a conflict outside the experiments: merge_tables' own, git's markers)
    with open(ours, "w", encoding="utf-8") as f:
        f.write(text)
    if ids:
        mark(path, ids)
    return 0


def self_test():
    import tempfile
    bad = []

    def doc(exps):
        return json.dumps({"format": "x/1", "experiments": exps}, indent="\t") + "\n"
    base = doc({"a": {"n": 1}, "b": {"n": 1}, "c": {"n": 1}})
    ours = doc({"a": {"n": 2}, "b": {"n": 1}, "c": {"n": 5, "m": 1}, "d": {"n": 1}})
    theirs = doc({"a": {"n": 1}, "b": {"n": 3}, "c": {"n": 6}, "e": {"n": 1}})
    text, ids = merge_experiments(base, ours, theirs)
    got = json.loads(text)["experiments"] if text else None
    if ids != ["c"]:
        bad.append(f"marked {ids}, not ['c']")
    if got != {"a": {"n": 2}, "b": {"n": 3}, "c": {"n": 6}, "d": {"n": 1}, "e": {"n": 1}}:
        bad.append(f"merged {got}: each side's own change, c theirs whole, d and e added")
    text, ids = merge_experiments(base, doc({"a": {"n": 2}}), doc({"a": {"n": 2}}))
    if ids or json.loads(text)["experiments"] != {"a": {"n": 2}}:
        bad.append("alike on both sides: not merged once, unmarked")
    text, ids = merge_experiments(base, doc({"a": {"n": 2}, "b": {"n": 1}}), doc({"a": {"n": 3}, "b": {"n": 1}, "c": {"n": 1}}))
    if ids != ["a"] or json.loads(text)["experiments"] != {"a": {"n": 3}, "b": {"n": 1}}:
        bad.append(f"ours removed c, both changed a: {ids} {text}")
    with tempfile.TemporaryDirectory() as d:
        m = os.path.join(d, "mark")
        os.environ["CHEM_RECORDS_MARK"] = m
        files = {}
        for k, t in (("b", "1\n"), ("o", "2\n"), ("t", "3\n")):
            files[k] = os.path.join(d, k)
            open(files[k], "w").write(t)
        rc = driver([files["b"], files["o"], files["t"], "bench/verify/ksp.readings.jsonl"])
        if rc != 0 or open(files["o"]).read() != "2\n":
            bad.append("a golden record's readings: not ours kept")
        for k, t in (("b", base), ("o", ours), ("t", theirs)):
            open(files[k], "w").write(t)
        driver([files["b"], files["o"], files["t"], "data/pace.json"])
        driver([files["b"], files["o"], files["t"], "data/pace.json"])  # (marked once)
        lines = open(m).read().splitlines()
        if lines != ["bench/verify/ksp.readings.jsonl ksp", "data/pace.json c"]:
            bad.append(f"the mark: {lines}")
        if marked("\n".join(lines + ["data/times.json c"])) != ["ksp", "c"]:
            bad.append("marked(): not each experiment once, in order")
        del os.environ["CHEM_RECORDS_MARK"]
    if VERIFY.search("bench/verify/parts.json") or VERIFY.search("bench/verify/alum.points.jsonl").group(1) != "alum":
        bad.append("the golden records' paths")
    print("merge_records --self-test:", "ok" if not bad else "; ".join(bad))
    return 1 if bad else 0


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--self-test"]:
        sys.exit(self_test())
    if a == ["--clear"]:
        f = mark_file()
        if os.path.exists(f):
            open(f, "w").close()
        sys.exit(0)
    if len(a) < 3:
        print(__doc__)
        sys.exit(2)
    sys.exit(driver(a))
