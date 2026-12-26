#!/usr/bin/env python3
"""(Stage 816, docs/TDD_816_RECORDS_SCOPE.md; the inbox, q398, 2026-12-22) A stage's records touch only its own
experiments: those whose digests it moved (bench/verify/ID.jsonl or ID.readings.jsonl) or that it adds. Another
experiment's points (bench/verify/ID.points.jsonl), pace entry (data/pace.json) or times entry (data/times.json)
changed on the branch is refused at `make ask` (a sign-off) and at `make land`, unless REASON names it.

Year1's 759 added henry alone, and its records step also re-picked alum's and solubility's points and re-recorded alum's
pace parts (+14% on part 0), across Gate's 810: points are placed by the machine's CPU share (Stage 801), so a records
step on a busy Mac re-picks the points of experiments it never touched.

    records_scope.py check [--base REV]   # exit 1 with the experiments named, where one is not the stage's own
    records_scope.py own                  # the experiments whose digests the tree moved from main (pace-parts' ids)
    records_scope.py keep                 # points made again of experiments whose digests did not move: put back
    records_scope.py --self-test
"""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIGEST = re.compile(r"^bench/verify/([A-Za-z0-9_]+)\.(jsonl|readings\.jsonl)$")
POINTS = re.compile(r"^bench/verify/([A-Za-z0-9_]+)\.points\.jsonl$")
ENTRIES = ("data/pace.json", "data/times.json")
HISTORY = ("paid",)  # (Stage 1501) what an entry says of its history, no figure of a record: who last owed its pace


def git(*args, cwd=None):
    r = subprocess.run(["git", *args], cwd=cwd or ROOT, capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None


def entries_changed(path, base, tip, show):
    """The experiments whose entry in PATH (its "experiments") differs from BASE to TIP."""
    try:
        old, new = (json.loads(show(r, path) or "{}").get("experiments", {}) for r in (base, tip))
    except ValueError:
        return set()
    bare = lambda e: {k: v for k, v in e.items() if k not in HISTORY} if isinstance(e, dict) else e
    return {k for k in set(old) | set(new) if bare(old.get(k)) != bare(new.get(k))}


def foreign(files, base, tip, show, added=None):
    """The experiments FILES (the branch's change, BASE to TIP) re-records but does not own: {id: [what]}. Its own: a
    digest or readings file changed, or an experiment added (in ADDED, or none of its digest at BASE)."""
    own = {m.group(1) for f in files for m in [DIGEST.match(f)] if m}
    touched = {}
    for f in files:
        m = POINTS.match(f)
        if m:
            touched.setdefault(m.group(1), []).append("points")
    for path in ENTRIES:
        if path in files:
            for i in entries_changed(path, base, tip, show):
                touched.setdefault(i, []).append(os.path.basename(path).split(".")[0])
    new = set(added or ())
    return {i: what for i, what in sorted(touched.items()) if i not in own and i not in new
            and show(base, f"bench/verify/{i}.jsonl") is not None}


def named(ids, reason):
    """The ids of IDS that REASON does not name (each a word of it)."""
    words = set(re.findall(r"[A-Za-z0-9_]+", reason or ""))
    return [i for i in ids if i not in words]


def check(base=None, tip="HEAD", reason=None, cwd=None):
    """What `make ask`/`make land` say (None: nothing foreign, or each named)."""
    main = "origin/main" if git("rev-parse", "-q", "--verify", "origin/main", cwd=cwd) else "main"
    base = base or (git("merge-base", main, tip, cwd=cwd) or "").strip()
    if not base:
        return None
    files = (git("diff", "--name-only", f"{base}..{tip}", cwd=cwd) or "").split()
    got = foreign(files, base, tip, lambda r, p: git("show", f"{r}:{p}", cwd=cwd))
    left = named(got, reason)
    if not left:
        return None
    return ("records: this branch changes the records of experiments it does not own (their digests did not move): "
            + "; ".join(f"{i} ({', '.join(got[i])})" for i in left)
            + ". A records step on a busy Mac re-picks points by its CPU share (Stage 816). Restore them "
            "(git checkout origin/main -- bench/verify/ID.points.jsonl, and the entries of data/pace.json and "
            "data/times.json), or name each in REASON='id: why' if the stage means to change them")


def own_ids(cwd=None):
    """The experiments whose digest or readings file the working tree changed from its merge base with main."""
    main = "origin/main" if git("rev-parse", "-q", "--verify", "origin/main", cwd=cwd) else "main"
    base = (git("merge-base", main, "HEAD", cwd=cwd) or "").strip()
    files = (git("diff", "--name-only", base, cwd=cwd) or "").split() + \
        (git("ls-files", "--others", "--exclude-standard", "bench/verify", cwd=cwd) or "").split()
    return sorted({m.group(1) for f in files for m in [DIGEST.match(f)] if m})


# (Stage 1000, docs/TDD_1000_TIMES_IN_SCOPE.md; the inbox, 2026-12-23: the Mac is the landing's bottleneck) what moves a
# time with no digest moving: the screen's person run (its hand, the frames it takes: Pupil, the screen's code) and the
# catalogue; a tutorial's own text moves its reading
SCREEN = ("native/game/src/ui", "native/game/include/lab/ui", "native/game/src/verify.cpp", "native/game/include/lab/verify.hpp",
          "native/game/src/times.cpp", "native/game/include/lab/times.hpp", "native/hosts/headless/verify.cpp",
          "data/experiments.json")


def times_ids(files, catalogue, own):
    """(Stage 1000) The experiments whose times a branch's change (FILES, from its merge base) can move: None for every one
    (the screen's person run or the catalogue changed), else OWN (their digests moved) and those whose tutorial changed
    (CATALOGUE: {id: its tutorial's path under data/}). Since Stage 936 a time is the run's own (nominal frames, the
    tutorial's text), the same on any machine; main's full verification holds every experiment's (verify_golden.*)."""
    if any(f.startswith(SCREEN) for f in files):
        return None
    tutorials = {f"data/{t}": i for i, t in catalogue.items() if t}
    return sorted(set(own) | {tutorials[f] for f in files if f in tutorials})


# (Stage 1107) the record's own word (`chem_tool verify`, kept by `make verify-record`) that a kept point is not one this
# build stands at
CHOSEN = re.compile(r"^points\s+(\S+): the record's kept do not hold", re.M)
SAID = os.path.join("native", "build-core", "verify_record.txt")


def chosen_again(cwd=None):
    """(Stage 1107) The experiments whose kept points the record just made found not to hold on this build."""
    try:
        return set(CHOSEN.findall(open(os.path.join(cwd or ROOT, SAID), errors="replace").read()))
    except OSError:
        return set()


def keep_points(cwd=None):
    """Each points file the working tree changed whose experiment's digests it did not: put back as HEAD has it. Its ids.
    (Stage 1107) Not those the record found not to hold: put back, an experiment's parts never reach their points, play on
    to the run's end and are refused as two or three times dearer (946's solubility, 2026-12-24)."""
    changed = (git("diff", "--name-only", "HEAD", "--", "bench/verify", cwd=cwd) or "").split()
    moved = {m.group(1) for f in changed for m in [DIGEST.match(f)] if m}
    moved |= chosen_again(cwd)
    back = [m.group(1) for f in changed for m in [POINTS.match(f)] if m and m.group(1) not in moved]
    if back:
        git("checkout", "HEAD", "--", *[f"bench/verify/{i}.points.jsonl" for i in back], cwd=cwd)
    return back


def self_test():
    shows = {
        ("B", "bench/verify/alum.jsonl"): "d", ("B", "bench/verify/solubility.jsonl"): "d",
        ("B", "data/pace.json"): '{"experiments": {"alum": {"p": 1}, "henry": null}}',
        ("T", "data/pace.json"): '{"experiments": {"alum": {"p": 2}, "henry": {"p": 1}}}',
    }
    show = lambda r, p: shows.get((r, p))
    files = ["bench/verify/henry.jsonl", "bench/verify/henry.points.jsonl", "bench/verify/alum.points.jsonl",
             "bench/verify/solubility.points.jsonl", "data/pace.json", "data/experiments.json"]
    # (Stage 1000) the times a change can move: the screen's or the catalogue's, every one; else its own and its tutorials'
    cat = {"alum": "tutorials/alum.json", "kc": "tutorials/kc.json", "demo": None}
    assert times_ids(["native/game/src/ui_controls.cpp"], cat, ["alum"]) is None
    assert times_ids(["data/experiments.json"], cat, []) is None
    assert times_ids(["native/game/src/lab_boilover.cpp", "data/tutorials/kc.json"], cat, ["alum"]) == ["alum", "kc"]
    assert times_ids(["tools/x.py"], cat, []) == []
    got = foreign(files, "B", "T", show)
    assert got == {"alum": ["points", "pace"], "solubility": ["points"]}, got  # (759's case: henry its own)
    assert foreign(files + ["bench/verify/alum.jsonl"], "B", "T", show) == {"solubility": ["points"]}, "alum moved: its own"
    assert foreign(["data/pace.json"], "B", "T", show) == {"alum": ["pace"]}, "810's case: alum's parts alone"
    said = lambda r, p: json.dumps({"experiments": {"alum": {"work_all": 1, **({"paid": {"why": "Stage 591"}} if r == "T" else {})}}})
    assert entries_changed("data/pace.json", "B", "T", said) == set(), "(Stage 1501) who last owed it is no record's figure"
    assert named(["alum", "solubility"], "alum: Gate's 810, main red") == ["solubility"]
    assert named(["alum"], None) == ["alum"] and named([], "") == []
    import tempfile
    with tempfile.TemporaryDirectory() as d:  # keep_points: a points file put back where its digests did not move
        g = lambda *a: subprocess.run(["git", *a], cwd=d, check=True, capture_output=True)
        g("init", "-q")
        os.makedirs(os.path.join(d, "bench", "verify"))
        for f in ("alum.jsonl", "alum.points.jsonl", "ksp.jsonl", "ksp.points.jsonl"):
            open(os.path.join(d, "bench", "verify", f), "w").write("1\n")
        g("add", ".")
        g("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-qm", "r")
        for f in ("alum.points.jsonl", "ksp.jsonl", "ksp.points.jsonl"):
            open(os.path.join(d, "bench", "verify", f), "w").write("2\n")
        assert keep_points(d) == ["alum"], "alum's digests did not move: its points put back"
        assert open(os.path.join(d, "bench", "verify", "alum.points.jsonl")).read() == "1\n"
        assert open(os.path.join(d, "bench", "verify", "ksp.points.jsonl")).read() == "2\n"
        # (Stage 1107) the record said the kept ones do not hold: the new ones stay; another's word is not alum's
        os.makedirs(os.path.join(d, os.path.dirname(SAID)))
        for who, back in (("solubility", ["alum"]), ("alum", [])):
            open(os.path.join(d, "bench", "verify", "alum.points.jsonl"), "w").write("2\n")
            open(os.path.join(d, SAID), "w").write(
                f"ok         ksp\npoints     {who}: the record's kept do not hold (point 1 not stood at): chosen again, taken by a second run\n")
            assert keep_points(d) == back, f"{who}'s kept points do not hold: {back} put back"
    print("records_scope: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if argv[:1] == ["own"]:
        if "--parted" in argv:  # (Stage 833) those of bench/verify/parts.json, comma-joined: their points the Mac's
            parted = json.load(open(os.path.join(ROOT, "bench", "verify", "parts.json")))
            print(",".join(i for i in own_ids() if i in parted))
            return 0
        print(" ".join(own_ids()))
        return 0
    if argv[:1] == ["times"]:  # (Stage 1000) "all", or the ids comma-joined ("" none)
        main = "origin/main" if git("rev-parse", "-q", "--verify", "origin/main") else "main"
        base = (git("merge-base", main, "HEAD") or "").strip()
        files = (git("diff", "--name-only", base) or "").split()
        catalogue = {e["id"]: e.get("tutorial") for e in json.load(open(os.path.join(ROOT, "data", "experiments.json")))["experiments"]}
        got = times_ids(files, catalogue, own_ids())
        print("all" if got is None else ",".join(got))
        return 0
    if argv[:1] == ["keep"]:
        back = keep_points()
        if back:
            print(f"records: {', '.join(back)}'s points put back: their digests did not move (a busy Mac re-picks points "
                  "by its CPU share; Stage 816)")
        return 0
    if argv[:1] != ["check"]:
        print(__doc__)
        return 2
    base = argv[argv.index("--base") + 1] if "--base" in argv else None
    said = check(base, reason=os.environ.get("REASON"))
    if said:
        print(said, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
