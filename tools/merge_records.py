#!/usr/bin/env python3
"""A merge driver for an experiment's records (Stage 359, docs/WORKFLOW.md "Merging main"): what a build measured of
an experiment, kept per experiment, and made again by a run of that build.

  merge_records.py BASE OURS THEIRS PATH      # git's driver (%O %A %B %P): the result into OURS; 0 merged, 1 not
  merge_records.py --newer OURS THEIRS PATH   # (Stage 1442) "ours" or "theirs": main's own of now, the other an older one
  merge_records.py --clear                    # the mark emptied: the marked experiments made again on the merged build
  merge_records.py --self-test

- data/pace.json, data/times.json, data/shares.json: an object of experiments ("experiments": {id: ...}). Two stages
  that each changed one experiment merge by value, as merge_tables.py merges them (its member by key). Where both
  changed the SAME experiment, and not alike, neither side's is the merged build's: one side's is taken whole (the
  one merge_tables puts first, main's when a branch merges main) and the experiment is marked. merge_tables alone left
  a conflict there (2026-12-09: Stage 340 left out of a train on calorimeter's pace floor, made again on both sides).
  (Stage 1095) A pace entry's work ceilings and why they were accepted (WORK) go together, three-way: where one side
  alone changed them they are that side's, whichever side the rest is. 909's battery, accepted at 16.35 G, landed at
  main's old 10.57 G as main had changed that entry's `worst` alone, a CPU's figure; no run makes an acceptance again.
  (Stage 1263) An accepted debt (`owed`) likewise, by itself, and steps accepted with a why (`steps_why`).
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


def git_out(*args):
    r = subprocess.run(["git", *args], capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else ""


def newer(ours, theirs, path):
    """(Stage 1442, docs/TDD_1442_MAINS_OLDER_RECORD.md) "ours" or "theirs" where that side is PATH as main has it now and
    the other is one main had before: neither side made it, and main's of now is the later. Else "" (both sides' own: one
    kept and marked, as before). 2026-12-25: Stage 1368 held main's demo session of before a train, brought in by the
    branch it stood on; merging main kept it, and its gate failed after half an hour."""
    if not path or os.path.isabs(path):
        return ""
    o, t = git_out("hash-object", ours), git_out("hash-object", theirs)
    if not o or not t or o == t:
        return ""
    for ref in ("origin/main", "main"):
        now = git_out("rev-parse", "--verify", "-q", f"{ref}:{path}")
        for side, one, other in (("ours", o, t), ("theirs", t, o)):
            if now == one and git_out("log", "-1", "--format=%H", f"--find-object={other}", ref, "--", path):
                return side
    return ""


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


WORK = ("work_all", "work_most", "work_why")
STEPS = ("all_steps", "most_steps", "steps_why")  # (Stage 1263) kept together only where a branch says why (`steps_why`)


def work_of(e, keys=WORK):
    """A pace entry's work ceilings and why (WORK), at 10x and at 100x; or its other KEYS."""
    return [{k: x[k] for k in keys if k in x} for x in (e or {}, (e or {}).get("x100") or {})]


WORK_NOISE = 0.005  # (Stage 1144) an instruction count measured again on the same code: 0.02 to 0.2 % off, on 12-24


def measured_again(e, base):
    """(Stage 1144) Whether E's work ceilings are BASE's but for a measurement's noise: the same why, the same figures
    there, none off by more than WORK_NOISE. Main's are measured again as nearly every train lands."""
    for now, was in zip(work_of(e), work_of(base)):
        if now.keys() != was.keys() or now.get("work_why") != was.get("work_why"):
            return False
        if any(abs(now[k] - was[k]) > WORK_NOISE * abs(was[k]) for k in was if k != "work_why"):
            return False
    return True


def work_kept(entry, base, branch, main):
    """(Stage 1095) ENTRY, one side's pace entry taken whole, with the work ceilings of the side that alone changed
    them since BASE (BRANCH's or MAIN's entry); where both did, or neither, main's. A copy; ENTRY itself where its
    ceilings are those already, or a side has no such entry. (Stage 1144) A side that only measured them again
    (`measured_again`) has not changed them; one whose code moved them has, and main's stand, as an acceptance beside
    another cost says nothing. (Stage 1263) An accepted debt (`owed`: why, and the figures it was accepted at) goes by
    itself: the side's that alone changed it, main's where both did. Its figures are a ceiling of their own, not beside
    main's, so it lets nothing past that was not accepted, whatever main's ceilings became."""
    if not all(isinstance(e, dict) for e in (entry, base, branch, main)):
        return entry
    want = work_of(branch if measured_again(main, base) else main)
    side = branch if main.get("owed") == base.get("owed") and main.get("paid") == base.get("paid") else main
    debt = (branch if main.get("owed") == base.get("owed") else main).get("owed")
    paid = None if debt is not None else side.get("paid")  # (Stage 1501) who last owed it goes with its debt
    # (Stage 1263) steps accepted with a why, main's steps and why the base's still: the branch's. Any others: ENTRY's own
    said = branch.get("steps_why") != base.get("steps_why") and work_of(main, STEPS) == work_of(base, STEPS)
    steps = work_of(branch if said else entry, STEPS)
    if work_of(entry) == want and entry.get("owed") == debt and entry.get("paid") == paid and work_of(entry, STEPS) == steps:
        return entry
    out = json.loads(json.dumps(entry))
    out.pop("owed", None)
    out.pop("paid", None)
    if debt is not None:
        out["owed"] = json.loads(json.dumps(debt))
    if paid is not None:
        out["paid"] = json.loads(json.dumps(paid))
    for at, work, step in ((out, want[0], steps[0]), (out.get("x100"), want[1], steps[1])):
        if isinstance(at, dict):
            for k in WORK + STEPS:
                at.pop(k, None)
            at.update({**work, **step})
    return out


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
            whole = t if not main_is_ours else o  # (main's)
            kept = {i: work_kept(whole["experiments"].get(i), b["experiments"].get(i), other["experiments"].get(i),
                                 whole["experiments"].get(i)) for i in ids}
            if any(kept[i] is not whole["experiments"].get(i) for i in ids):  # (Stage 1095)
                whole["experiments"].update({i: e for i, e in kept.items() if e is not None})
                text = json.dumps(whole, indent="\t", ensure_ascii=False) + "\n"
                otext, ttext = (otext, text) if not main_is_ours else (text, ttext)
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
            side = newer(ours, theirs, path)
            if side == "theirs":
                with open(ours, "w", encoding="utf-8", newline="") as f:
                    f.write(open(theirs, encoding="utf-8", newline="").read())
            if side:
                print(f"merge_records: {path}: main's of now, the other side's being an older one of main's", file=sys.stderr)
            else:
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
    # (Stage 1095) 909's battery: main changed `worst` alone, the branch's accepted ceilings and why stay, on either side
    was = {"worst": 162.5, "work_all": 10, "work_most": 6, "x100": {"worst": 406.3, "work_all": 2}}
    accepted = dict(was, work_all=16, work_most=9, work_why="accepted", x100={"worst": 406.3, "work_all": 4})
    noise = dict(was, worst=40.2, x100={"worst": 137.5, "work_all": 2})
    want = dict(accepted, worst=40.2, x100={"worst": 137.5, "work_all": 4})
    for name, o_, t_, on_main in (("a branch merges main", accepted, noise, False), ("main merges a branch", noise, accepted, True)):
        text, ids = merge_experiments(doc({"battery": was}), doc({"battery": o_}), doc({"battery": t_}), on_main)
        got = json.loads(text)["experiments"]["battery"] if text else None
        if ids != ["battery"] or got != want:
            bad.append(f"{name}: an accepted ceiling lost: {ids} {got}")
    mains = dict(was, work_all=12, work_why="main's")
    for name, args, want in (("main's alone", (dict(was, all_steps=1), was, dict(was, all_steps=1), mains), (12, "main's")),
                             ("both sides'", (mains, was, accepted, mains), (12, "main's")),
                             ("neither's", (noise, was, dict(was, all_steps=1), noise), (10, None))):
        got = work_kept(*args)
        if (got["work_all"], got.get("work_why")) != want:
            bad.append(f"the ceilings, {name}: {got}")
    # (Stage 1144) 946's yield: main measured its ceiling again (602057904, then 601935329): no change of it, the accepted
    # one stays; where main's own code made it dearer or cheaper, or main has a why of its own, main's
    y = {"work_all": 7711049857, "work_most": 602057904, "x100": {"work_all": 3544103658, "work_most": 406888897}}
    paid = dict(y, work_most=800789729, work_why="q1048")
    for name, mains_, want_ in (("measured again", dict(y, work_most=601935329, x100=dict(y["x100"], work_all=3537000000)), paid),
                                ("made cheaper", dict(y, work_most=560000000), None),
                                ("made cheaper at 100x", dict(y, x100=dict(y["x100"], work_most=380000000)), None),
                                ("accepted there", dict(y, work_most=601935329, work_why="main's"), None),
                                ("a figure gone", {k: v for k, v in y.items() if k != "work_all"}, None)):
        got = work_kept(mains_, y, paid, mains_)
        if work_of(got) != work_of(want_ or mains_):
            bad.append(f"main's ceiling {name}: {got}")
    # (Stage 1263) 1167's separate: main made it 3 % cheaper, the branch's accepted debt was dropped and its cost read as new
    sep, debt = {"work_all": 4363790371, "work_most": 589047896}, {"why": "Chem owes the fix", "work_most": 953130524}
    cheaper, older = {"work_all": 4229630067, "work_most": 580615557}, {"why": "older", "work_most": 7}
    for name, b_, branch_, mains_, want_ in (
            ("the branch's debt, main cheaper", sep, dict(sep, owed=debt), cheaper, dict(cheaper, owed=debt)),
            ("the branch's debt paid", dict(sep, owed=older), sep, dict(cheaper, owed=older), cheaper),
            ("main's debt alone", sep, dict(sep, n=1), dict(cheaper, owed=older), dict(cheaper, owed=older)),
            ("main's paid", dict(sep, owed=older), dict(sep, owed=older, n=1), cheaper, cheaper),
            ("both sides'", sep, dict(sep, owed=debt), dict(cheaper, owed=older), dict(cheaper, owed=older)),
            # (Stage 1501) who last owed it goes with the debt: kept where it was paid, dropped beside a debt
            ("the branch's debt paid, its owner kept", dict(sep, owed=older), dict(sep, paid={"why": "older"}), dict(cheaper, owed=older),
             dict(cheaper, paid={"why": "older"})),
            ("main's paid, its owner kept", dict(sep, owed=older), dict(sep, owed=older, n=1), dict(cheaper, paid={"why": "older"}),
             dict(cheaper, paid={"why": "older"})),
            ("a debt again beside an owner", dict(sep, paid={"why": "older"}), dict(sep, owed=debt), dict(cheaper, paid={"why": "older"}),
             dict(cheaper, owed=debt))):
        for way, args in (("a branch merges main", (branch_, mains_, False)), ("main merges a branch", (mains_, branch_, True))):
            text, ids = merge_experiments(doc({"separate": b_}), doc({"separate": args[0]}), doc({"separate": args[1]}), args[2])
            got = json.loads(text)["experiments"]["separate"] if text else None
            if ids != ["separate"] or got != want_:
                bad.append(f"{name}, {way}: {ids} {got}")
    # 830's charles: steps accepted with a why, main's `worst` alone changed; no why, or main's steps moved: main's
    ch = {"most_steps": 78, "worst": 277.3, "x100": {"all_steps": 143, "worst": 563.9}}
    more, slow = {"most_steps": 82, "x100": {"all_steps": 159, "worst": 563.9}}, {"worst": 203.8, "x100": {"all_steps": 143, "worst": 485.8}}
    for name, branch_, mains_, want_ in (
            ("accepted", dict(ch, **more, steps_why="q694"), dict(ch, **slow),
             {"most_steps": 82, "steps_why": "q694", "worst": 203.8, "x100": {"all_steps": 159, "worst": 485.8}}),
            ("no why", dict(ch, **more), dict(ch, **slow), dict(ch, **slow)),
            ("main's moved", dict(ch, **more, steps_why="q694"), dict(ch, **slow, most_steps=70), dict(ch, **slow, most_steps=70))):
        got = work_kept(mains_, ch, branch_, mains_)
        if got != want_:
            bad.append(f"steps {name}: {got}")
    whole = dict(ch, **more)  # (the branch's entry taken whole, tools/land.py one_side: its own steps stay)
    if work_kept(whole, ch, whole, dict(ch, **slow)) != whole:
        bad.append("steps of an entry taken whole from the branch: not its own")
    if work_kept(mains, None, accepted, mains) is not mains:
        bad.append("no base: not main's as it is")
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
    if a[:1] == ["--newer"] and len(a) == 4:
        print(newer(*a[1:]))
        sys.exit(0)
    if len(a) < 3:
        print(__doc__)
        sys.exit(2)
    sys.exit(driver(a))
