#!/usr/bin/env python3
"""(Stage 1118, docs/TDD_1118_PACE_IN_THE_GATE.md) A branch's short experiments held to data/pace.json in its commit gate, on
GitHub's ARM runner (gate.yml's `pace` job; Stage 997's counts and ratios).

  pace_arm.py due MAIN        go=true/false (GITHUB_OUTPUT): whether what HEAD changes since MAIN can move a count
                              (tools/land.py pace_moved, as the Mac's hold at a land)
  pace_arm.py hold MAIN [ID...]  the branch's experiments held; where some are dearer than their record, main itself is built
                              on this same runner, those alone counted, and the branch's held again beside them (Stage
                              1074): as dear as main is main's own. Exits 1 where the branch is dearer than that
  pace_arm.py ratios [--write]  (Stage 1317) the table of ratios (tools/ci/pace_arm.json) made again on the Mac: the median, over
                              main's newest tips counted on both machines, of ARM's count over the Mac's own
  pace_arm.py --self-test
"""
import json
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = "native/build-core"
OUT = ".ci/pace"


def run(argv, env=None):
    """ARGV run at the root: (its exit, what it said), said as it is but for the figures' line."""
    got = subprocess.run(argv, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)
    print("\n".join(l for l in got.stdout.splitlines() if not l.startswith("check_pace: figures")), flush=True)
    return got.returncode, got.stdout


def owned(moved, base, land=None, shorts=None):
    """(Stage 1161) The short experiments that MOVED (the files that can move a count) are the own files of, by the Mac's
    rule (tools/land.py pace_owned, Stage 1153): None where any of them is not an experiment's own (every one held)."""
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    if land is None:
        import land
    got = land.pace_owned(moved, land.git_json("HEAD"), land.git_json(base))
    if got is None:
        return None
    if shorts is None:
        import check_pace
        with open(os.path.join(ROOT, "data", "pace.json")) as f:
            shorts = check_pace.shorts(json.load(f)["experiments"])
    return [i for i in shorts if i in got[0]]


def due(main):
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import land
    base = subprocess.run(["git", "merge-base", "HEAD", main], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()
    subprocess.run(["git", "branch", "-f", "main", base], cwd=ROOT, check=True)  # (land.branch_lines asks of `main`)
    files = subprocess.run(["git", "diff", "--name-only", base, "HEAD"], cwd=ROOT, capture_output=True, text=True, check=True).stdout.split()
    moved = land.pace_moved(files)
    print("pace_arm: " + (f"{len(moved)} files can move a count: {', '.join(moved[:5])}" if moved else "nothing changed can move a count: not counted"))
    ids = owned(moved, base) if moved else None
    if ids is not None:
        print("pace_arm: they are experiments' own files alone: " + (f"held: {' '.join(ids)}" if ids else "no short experiment's: not counted"))
    with open(os.environ.get("GITHUB_OUTPUT", os.devnull), "a") as f:
        f.write(f"go={'true' if moved and ids != [] else 'false'}\n")
        f.write(f"only={' '.join(ids or [])}\n")
    return 0


def dearer_of(text):
    m = re.search(r"^check_pace: dearer: (.+)$", text, re.M)
    return m[1].split() if m else []


def figures_of(text):
    m = re.search(r"^check_pace: figures (\{.*\})$", text, re.M)
    return json.loads(m[1]) if m else {}


def uncounted(said, only=(), pace=None, ratios=None):
    """(Stage 1272) Those that SAID, a hold's words, should have counted and did not: of ONLY (none named: every short
    experiment) the ones the record and the ratios have a count of. check_pace passes over what it cannot count, and says so;
    on the Mac main's own hold stands behind it, here a runner whose counter did not open would have been a green gate."""
    if pace is None or ratios is None:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import check_pace
        with open(os.path.join(ROOT, "data", "pace.json")) as f:
            pace = check_pace.shorts(json.load(f)["experiments"])
        with open(os.path.join(ROOT, check_pace.ARM)) as f:
            ratios = json.load(f)["ratios"]
    got = figures_of(said)
    return [i for i in pace if i in ratios and (not only or i in only) and i not in got]


def hold(main, only=(), run=run, keep=None, missing=uncounted):
    """0 where the branch's experiments (ONLY those; none named: every one) hold, or are no dearer than main's own (KEEP: this build's tool put aside)."""
    check = [sys.executable, "-I", "tools/check_pace.py", "--hold"]
    tool = f"{BUILD}/chem_tool"
    rc, said = run([*check, tool, *only, "--arm"])
    lost = missing(said, only)
    if lost:
        print(f"pace_arm: {len(lost)} not counted on this runner, so nothing holds them: {', '.join(lost[:12])}"
              + (", ..." if len(lost) > 12 else ""))
        return 1
    ids = dearer_of(said)
    if rc == 0 or not ids:
        return rc  # (it held; or what failed is no count: a record to be made again, which main cannot excuse)
    print(f"pace_arm: dearer than the record: {' '.join(ids)}; main's own counted beside them", flush=True)
    base = run(["git", "merge-base", "HEAD", main])[1].strip()
    mine = os.path.join(ROOT, OUT, "chem_tool")
    (keep or (lambda: (os.makedirs(os.path.dirname(mine), exist_ok=True), shutil.copy2(os.path.join(ROOT, tool), mine))))()
    head = run(["git", "rev-parse", "HEAD"])[1].strip()
    if run(["git", "checkout", "-q", "--detach", base])[0] != 0:
        print("pace_arm: main not checked out: the branch held to the record alone")
        return 1
    try:
        built = run(["cmake", "--build", BUILD, "-j", "4", "--target", "chem_tool"])[0] == 0
        mains = figures_of(run([*check, tool, *ids, "--arm"])[1]) if built else {}
    finally:
        back = run(["git", "checkout", "-q", "--detach", head])[0]
    if back != 0 or not mains:
        print("pace_arm: main's own not counted: the branch held to the record alone")
        return 1
    beside = os.path.join(ROOT, OUT, "main.json")
    os.makedirs(os.path.dirname(beside), exist_ok=True)
    with open(beside, "w") as f:
        json.dump({"sha": base, "said": "counted on this runner", "figures": mains}, f)
    # what failed for another reason than its count (a record to be made again) fails whatever main counts
    if re.search(r"!! pace: .*: not compared:", said):
        return 1
    return run([*check, os.path.relpath(mine, ROOT), *ids, "--arm"], env=dict(os.environ, PACE_BESIDE=beside))[0]


WORK = ("work_all", "work_most", "x100_work_all", "x100_work_most")
RATIO_TIPS = 5  # one count in some tens reads 3 to 5 % off (boiling_point, either machine): the median of five passes over it
MOVED = 0.01


def ratios_of(pairs, had):
    """(Stage 1317) The table made of PAIRS, a tip's (ARM's figures, the Mac's) each: every figure's median ratio; one that
    fewer than three tips have on both keeps what HAD says."""
    out = {i: dict(q) for i, q in had.items()}
    for i in sorted({i for arm, mac in pairs for i in arm if i in mac}):
        for q in WORK:
            got = sorted(arm[i][q] / mac[i][q] for arm, mac in pairs if arm.get(i, {}).get(q) and mac.get(i, {}).get(q))
            if len(got) >= 3:
                out.setdefault(i, {})[q] = round((got[(len(got) - 1) // 2] + got[len(got) // 2]) / 2, 4)
    return dict(sorted(out.items()))


def pairs_of_main():
    """Main's newest RATIO_TIPS tips that this Mac's hold and pace-arm.yml have both counted: [(sha, ARM's, the Mac's)]."""
    import tempfile
    with open(os.path.expanduser("~/Library/Caches/chem-game-v2/verify/holds.json")) as f:
        macs = {p["sha"]: p["figures"] for p in json.load(f)["paces"]}
    gh = [sys.executable, "-I", os.path.join(ROOT, "tools", "ci.py"), "gh"]
    runs = json.loads(subprocess.run([*gh, "run", "list", "--workflow", "pace-arm.yml", "--branch", "main", "--limit", "30", "--json",
                                      "databaseId,headSha,conclusion"], capture_output=True, text=True, check=True).stdout)
    pairs = []
    for r in runs:
        if len(pairs) < RATIO_TIPS and r["conclusion"] == "success" and r["headSha"] in macs and r["headSha"] not in [p[0] for p in pairs]:
            with tempfile.TemporaryDirectory() as d:
                subprocess.run(["gh", "run", "download", str(r["databaseId"]), "-n", "pace-arm", "-D", d], check=False)
                short = os.path.join(d, "short.txt")
                arm = figures_of(open(short).read()) if os.path.exists(short) else {}
            if arm:
                pairs.append((r["headSha"], arm, macs[r["headSha"]]))
    return pairs


def ratios(write=False):
    path = os.path.join(ROOT, "tools", "ci", "pace_arm.json")
    with open(path) as f:
        table = json.load(f)
    pairs = pairs_of_main()
    if len(pairs) < RATIO_TIPS:
        print(f"pace_arm: {len(pairs)} tips counted on both machines, {RATIO_TIPS} needed: the table is left as it is")
        return 1
    had, new = table["ratios"], ratios_of([p[1:] for p in pairs], table["ratios"])
    print(f"pace_arm: of {', '.join(p[0][:9] for p in pairs)}")
    for i in new:
        said = [f"{q} {had.get(i, {}).get(q, 'none')} -> {v}" for q, v in new[i].items()
                if not had.get(i, {}).get(q) or abs(v / had[i][q] - 1) > MOVED]
        if said:
            print(f"  {i}: {', '.join(said)}")
    if write:
        table["ratios"] = new
        with open(path, "w") as f:
            f.write(json.dumps(table, indent=1, sort_keys=True) + "\n")
    return 0


def self_test():
    import contextlib
    import io
    import tempfile
    global ROOT
    kept_root = ROOT

    def fake(first, second=(0, ""), mains='check_pace: figures {"a": {"work_all": 9}}\n', builds=0):
        asked = []

        def r(argv, env=None):
            asked.append((argv, bool(env and env.get("PACE_BESIDE"))))
            if argv[0] == "cmake":
                return builds, ""
            if argv[0] == "git":
                return 0, "abc\n"
            if env:
                return second
            return first if len([a for a, _ in asked if "--hold" in a]) == 1 else (1, mains)
        return r, asked

    dear = (1, "  !! pace: a: x\ncheck_pace: dearer: a\n")
    with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
        ROOT = d
        try:
            for what, first, kw, want, builds in (
                    ("it holds: main is not built", (0, "ok"), {}, 0, 0),
                    ("dearer, main as dear", dear, {}, 0, 1),
                    ("dearer than main", dear, {"second": (1, "")}, 1, 1),
                    ("main does not build", dear, {"builds": 2}, 1, 1),
                    ("main plays to no figures", dear, {"mains": ""}, 1, 1),
                    ("another beside it was not compared", (1, dear[1] + "  !! pace: b: not compared: x\n"), {}, 1, 1),
                    ("nothing dearer: a record to make again", (1, "  !! pace: b: not compared: x\n"), {}, 1, 0)):
                r, asked = fake(first, **kw)
                got = hold("main", run=r, keep=lambda: None, missing=lambda *a: [])
                assert got == want, (what, got)
                assert sum(a[0] == "cmake" for a, _ in asked) == builds, (what, asked)
                if builds:  # (the branch's tree is put back)
                    assert sum(a[:2] == ["git", "checkout"] for a, _ in asked) == 2, (what, asked)
        finally:
            ROOT = kept_root
    with contextlib.redirect_stdout(io.StringIO()):  # (Stage 1161) the first count is of those named alone
        r, asked = fake((0, "ok"))
        assert hold("main", ["alum"], run=r, keep=lambda: None, missing=lambda *a: []) == 0 and asked[0][0][-2:] == ["alum", "--arm"], asked
        hold("main", run=(got := fake((0, "ok")))[0], keep=lambda: None, missing=lambda *a: [])
        assert got[1][0][0][-2:] == [f"{BUILD}/chem_tool", "--arm"], got[1]

    # (Stage 1272) nothing counted, or one missing, is no pass, whatever the hold returned; one with no ratio is the Mac's
    ok = 'check_pace: figures {"alum": {"work_all": 1}, "ksp": {"work_all": 1}}\n'
    short, rated = ["alum", "ksp", "new"], {"alum": 1, "ksp": 1}
    assert uncounted(ok, (), short, rated) == [] and uncounted("Traceback", (), short, rated) == ["alum", "ksp"]
    assert uncounted('check_pace: figures {"alum": {}}\n', (), short, rated) == ["ksp"]
    assert uncounted('check_pace: figures {"alum": {}}\n', ["alum"], short, rated) == []
    with contextlib.redirect_stdout(io.StringIO()):
        for said, want in ((ok, 0), ("check_pace: figures {}\ncheck_pace: 0 of 2 held: ok\n", 1)):
            assert hold("main", run=fake((0, said))[0], keep=lambda: None, missing=lambda s, o: uncounted(s, o, short, rated)) == want, said

    # (Stage 1317) the median passes over one count that reads off; a figure too few tips have keeps the table's
    def tip(x, y=None):
        return {"alum": {"work_all": x}, **({"new": {"work_all": y}} if y else {})}
    five = [(tip(90), tip(100)), (tip(91), tip(100)), (tip(99, 8), tip(100, 10)), (tip(90, 8), tip(100, 10)), (tip(92), tip(100))]
    assert ratios_of(five, {"alum": {"work_all": 0.5}, "ksp": {"work_all": 0.7}}) == {"alum": {"work_all": 0.91}, "ksp": {"work_all": 0.7}}
    assert ratios_of([five[2]] * 3, {})["new"] == {"work_all": 0.8}

    class Land:  # (tools/land.py's rule is its own self-test's; here what is made of its answer)
        git_json = staticmethod(lambda rev: rev)
        answer = None
        pace_owned = staticmethod(lambda files, tip, base: Land.answer)
    assert owned(["native/core/x.cpp"], "b", Land, ["alum", "ksp"]) is None
    Land.answer = ({"alum", "a_long_one"}, [])
    assert owned(["data/tutorials/alum.json"], "b", Land, ["alum", "ksp"]) == ["alum"]
    Land.answer = (set(), ["data/sessions/pressure.json"])
    assert owned(["data/sessions/pressure.json"], "b", Land, ["alum", "ksp"]) == []
    print("pace_arm: self-test ok")
    return 0


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--self-test"]:
        sys.exit(self_test())
    if len(a) == 2 and a[0] == "due":
        sys.exit(due(a[1]))
    if len(a) >= 2 and a[0] == "hold":
        sys.exit(hold(a[1], a[2:]))
    if a in (["ratios"], ["ratios", "--write"]):
        sys.exit(ratios("--write" in a))
    print(__doc__)
    sys.exit(2)
