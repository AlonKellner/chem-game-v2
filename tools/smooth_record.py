#!/usr/bin/env python3
"""What changes at once in each experiment, against the record of what stands (Stage 545, SM1; GAME_SPEC §12.8).

`chem_tool smooth ID --json` walks an experiment played as a person plays it and tells each change at once it found.
Many stand today and are mended a family at a time, so they are recorded (bench/smooth/ID.json) and a run fails only
where there is more: a ratchet. A row is a step of the tutorial (one with no tutorial watched left to itself, its one step
"Left to itself": Stage 695) and the thing that changed (an item of the bench, or
"the screen's own", whose numbers mean nothing between two builds); it keeps how many frames it was found in, the most
a sample moved on the eye metric and the most tiles one frame of it changed. A run fails where

  - a row is not in the record: something new changes at once;
  - a row is worse: moved by over a quarter more (and 2 more), or over half as many tiles again (and 4 more);
  - a frame was left unresolved, or the experiment was not walked to its end, where the record's was.

How many frames a row was found in is told and fails nothing (a flicker is counted by the frames looked at). A row the
run no longer finds is told: the record is made again without it.

(Stage 645) A row may name its owner (`"owner"`: the stage or session that is to mend it), written into the record by hand
once its row is taken; the record made again keeps it on the row while the row stands.

  smooth_record.py check WALK.json...   # held to bench/smooth/; 1: something new, worse, or no record
  smooth_record.py write WALK.json...   # written there; a row new or worse is refused unless --approved
  smooth_record.py shard K N            # the K-th of N shares of the experiments, of like cost by the record's samples
  smooth_record.py not-walked           # (Stage 695) the experiments the walk leaves out, and why
  smooth_record.py walk [--ids A,B] [--write [--approved]]
      the experiments (every one where none is named) walked on GitHub's runners on this worktree's code, and held to
      the record or written to it (make smooth-check, make smooth-record)
  smooth_record.py --self-test
"""
import json
import os
import re
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEPT = os.path.join(ROOT, "bench", "smooth")
OWN = "the screen's own"


def walks(path):
    """The experiments a walk's output holds (one, or a list)."""
    with open(path) as f:
        doc = json.load(f)
    return doc if isinstance(doc, list) else [doc]


def rows_of(halves):
    """An experiment's findings as rows (its walk's, or its two halves' where a pair is shown side by side): what is
    declared to change at once is left out."""
    rows = {}
    for half, f in [(w.get("half", ""), f) for w in halves for f in w["found"]]:
        if f.get("excluded"):
            continue
        thing = OWN if not f["body"] or re.fullmatch(r"body \d+", f["body"]) else f["body"]
        thing += f", {half}" if half else ""
        r = rows.setdefault((f["step"], thing), {"step": f["step"], "title": f["title"], "thing": thing, "frames": 0, "eye": 0.0, "tiles": 0})
        r["frames"] += 1 + f.get("alike", 0)
        r["eye"] = max(r["eye"], round(f["eye"], 1))
        r["tiles"] = max(r["tiles"], f["tiles"])
    return [rows[k] for k in sorted(rows)]


def record_of(halves):
    return {"format": "chem-smooth-record/1", "id": halves[0]["id"], "unresolved": sum(w["unresolved"] for w in halves),
            "million_samples": max(1, round(sum(w["samples"] for w in halves) / 1.0e6)), "rows": rows_of(halves)}


def said(r):
    return f"step {r['step']} ({r['title']}), {r['thing']}: by {r['eye']:g}, {r['tiles']} tiles, {r['frames']} frames"


def more_rows(now, kept):
    """(Stage 657) The rows of NOW more than the record KEPT: [(kind "new" | "worse", row, the record's row or None)]."""
    was = {(r["step"], r["thing"]): r for r in kept["rows"]}
    out = []
    for r in now["rows"]:
        k = was.get((r["step"], r["thing"]))
        if k is None:
            out.append(("new", r, None))
        elif r["eye"] > 1.25 * k["eye"] + 2.0 or r["tiles"] > 1.5 * k["tiles"] + 4:
            out.append(("worse", r, k))
    return out


def compare(now, kept):
    """(what is more than the record, what is less): each a list of lines."""
    more, less = [], []
    for kind, r, k in more_rows(now, kept):
        more.append("NEW   " + said(r) if kind == "new" else f"WORSE {said(r)}; the record's by {k['eye']:g}, {k['tiles']} tiles")
    now_keys = {(r["step"], r["thing"]) for r in now["rows"]}
    less += ["gone  " + said(r) for r in kept["rows"] if (r["step"], r["thing"]) not in now_keys]
    if now["unresolved"] > kept["unresolved"]:
        more.append(f"UNRESOLVED {now['unresolved']} frames, the record's {kept['unresolved']}")
    return more, less


def run(paths, write, approved, kept_dir, out=print, walked_on=None):
    bad = 0
    for path in paths:
        try:
            each = walks(path)
        except (OSError, ValueError) as e:
            out(f"{path}: no walk to read ({e})")
            bad += 1
            continue
        for name in dict.fromkeys(w["id"] for w in each):
            halves = [w for w in each if w["id"] == name]
            wrong = [f"not played to its end: {w['why']}" for w in halves if not w["played"]]
            wrong += ["its walk saw no picture: nothing was judged" for w in halves if w["played"] and not w["shown"]]
            if wrong:
                out(f"{name}: {wrong[0]}")
                bad += 1
                continue
            now = record_of(halves)
            if walked_on:
                now["walked_on"] = walked_on  # (Stage 696) the commit its walk was made of, held by make land
            file = os.path.join(kept_dir, name + ".json")
            kept = None
            if os.path.exists(file):
                with open(file) as f:
                    kept = json.load(f)
            more, less = compare(now, kept) if kept else ([] if write else ["no record"], [])
            for line in more + less:
                out(f"{name}: {line}")
            if more and not (write and approved):
                bad += 1
                continue
            if write:
                owners = {(r["step"], r["thing"]): r["owner"] for r in (kept or {}).get("rows", []) if r.get("owner")}
                for r in now["rows"]:
                    if (r["step"], r["thing"]) in owners:
                        r["owner"] = owners[(r["step"], r["thing"])]
                os.makedirs(kept_dir, exist_ok=True)
                with open(file, "w") as f:
                    f.write(json.dumps(now, indent="\t", ensure_ascii=False) + "\n")
            out(f"{name}: ok, {len(now['rows'])} rows stand{', ' + str(len(less)) + ' gone' if less else ''}")
    return 1 if bad else 0


# (Stage 696; the inbox, question 173) A record names the commit its walk was made of (`walked_on`), and make land refuses
# a branch whose changed record was walked before the branch last merged main: Stage 588's records, walked on a base
# without four stages landed before it, read their rows as new on main. A record that differs from main's by its
# owners alone (written by hand, Stage 645) was not walked again, and passes.
def without_owners(record):
    return {k: ([{a: b for a, b in r.items() if a != "owner"} for r in v] if k == "rows" else v)
            for k, v in (record or {}).items() if k != "walked_on"}


def records_stale(paths, base, at_main, here, is_ancestor):
    """Of PATHS (the files the branch changes), each smooth record walked before BASE (the main the branch last merged):
    [(experiment, why)]. AT_MAIN and HERE read a record (None: there is none), IS_ANCESTOR(a, b) asks git."""
    stale = []
    for path in paths:
        m = re.fullmatch(r"bench/smooth/([^/]+)\.json", path)
        mine = here(path) if m else None
        if mine is None:
            continue
        if without_owners(mine) == without_owners(at_main(path)):
            continue
        walked = mine.get("walked_on")
        if not walked:
            stale.append((m.group(1), "names no commit its walk was made of (written before Stage 696)"))
        elif not is_ancestor(base, walked):
            stale.append((m.group(1), f"walked on {walked[:9]}, before the branch last merged main ({base[:9]})"))
    return stale


def stale_said(branch, stale):
    ids = ",".join(k for k, _ in stale)
    return ([f"land: {branch}: {k}'s smooth record {why}" for k, why in stale]
            + [f"land: a smooth record walked before the main it lands on may hide main's rows (Stage 588): walk them again "
               f"on this tip, make smooth-record ID={ids} (APPROVED=1 only for rows the user approved), commit, and make "
               f"land again (LAND_SMOOTH_STALE=1: queued all the same)"])


# (Stage 695; the inbox, question 172) every experiment with a bench is walked, one with no tutorial left to itself
# (`chem_tool smooth`: the clock sped up, its watch_s of the lab's watched); these alone are not, by name
NOT_WALKED = {"free_lab": "the demo's bench with no steps: supplies alone, nothing on it happens by itself"}


def catalogue():
    with open(os.path.join(ROOT, "data", "experiments.json")) as f:
        return json.load(f)["experiments"]


def experiments(entries=None):
    return [e["id"] for e in (entries or catalogue()) if e.get("bench") and e["id"] not in NOT_WALKED]


def not_walked(entries=None):
    """(Stage 695) Every experiment of the catalogue the walk leaves out, and why: no gap read as a pass."""
    return {e["id"]: NOT_WALKED.get(e["id"], "a scene of the optics alone, no bench" if e.get("scene") else "no bench")
            for e in (entries or catalogue()) if e["id"] not in experiments(entries)}


def said_not_walked(entries=None):
    left = not_walked(entries)
    return ("smooth_record: not walked (" + str(len(left)) + "): " + "; ".join(f"{k} ({v})" for k, v in sorted(left.items()))) if left else ""


def shared(costs, n):
    """The ids in N shares of like cost: the dearest first, each to the lightest share."""
    shares = [[0.0, []] for _ in range(n)]
    for name, cost in sorted(costs.items(), key=lambda c: (-c[1], c[0])):
        least = min(shares, key=lambda s: s[0])
        least[0] += cost
        least[1].append(name)
    return [s[1] for s in shares]


SECONDS_SEED = os.path.join(ROOT, "tools", "ci", "walk_seconds.json")


def seconds_path():
    """(Stage 748) The walks' seconds this Mac's walks brought back, over the seed's (the land's cache, every worktree's)."""
    return os.path.join(os.environ.get("CHEM_CACHE") or os.path.expanduser("~/Library/Caches/chem-game-v2"), "walk_seconds.json")


def walk_seconds(seed=SECONDS_SEED, kept=None):
    """(Stage 748) {experiment: a walk's seconds on a runner}: the seed's, and the walks brought back since over them."""
    out = {}
    for p in (seed, kept or seconds_path()):
        try:
            with open(p) as f:
                out.update(json.load(f).get("seconds") or {})
        except (OSError, ValueError, AttributeError):
            pass
    return out


def seconds_kept(walked, kept=None):
    """(Stage 748) WALKED ({experiment: seconds}) kept over what was (half each: a runner's pace varies by a third)."""
    p = kept or seconds_path()
    try:
        with open(p) as f:
            was = json.load(f).get("seconds") or {}
    except (OSError, ValueError, AttributeError):
        was = {}
    for k, v in walked.items():
        if isinstance(v, (int, float)) and v > 0:
            was[k] = round((was[k] + v) / 2 if k in was else v, 1)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p + ".new", "w") as f:
        json.dump({"seconds": was}, f, indent=1, sort_keys=True)
    os.replace(p + ".new", p)


def costs_of(ids, kept_dir, seconds=None):
    """Each walk's cost, in MIN_PER_COST's units: (Stage 748) by its seconds on a runner where they are known (its
    samples foretold them badly: beer 53, separate 16, for 47 s and 312 s), else by its samples."""
    seconds = walk_seconds() if seconds is None else seconds
    out = {}
    for name in ids:
        if seconds.get(name):
            out[name] = round(seconds[name] / 60 / MIN_PER_COST, 1)
            continue
        try:
            with open(os.path.join(kept_dir, name + ".json")) as f:
                out[name] = 5 + json.load(f)["million_samples"]  # (playing it costs too)
        except (OSError, ValueError, KeyError):
            out[name] = 30
    return out


MIN_PER_COST = 0.22  # (Stage 682) runner-minutes for a unit of costs_of: 474 of 2,108 (smooth.yml's run 50715737092)


def walk_args(argv):
    """(Stage 682) (the experiments, write, approved) of `walk`'s arguments; an argument it does not know is refused: `walk
    --help` walked every experiment on the runners, 2026-12-21."""
    ids, i = None, 0
    while i < len(argv):
        if argv[i] == "--ids" and i + 1 < len(argv):
            ids, i = [x for x in re.split(r"[ ,]+", argv[i + 1]) if x], i + 2
        elif argv[i] in ("--write", "--approved"):
            i += 1
        else:
            raise SystemExit(f"smooth_record: walk does not know {argv[i]} (--ids A,B, --write, --approved); nothing was walked")
    unknown = sorted(set(ids or []) - set(experiments()))
    if unknown:
        raise SystemExit(f"smooth_record: no experiment {', '.join(unknown)}; nothing was walked")
    return experiments() if ids is None else ids, "--write" in argv, "--approved" in argv


def full_walk_before(branch, sha, now, path=None, note=True):
    """(Stage 678; the user, 2026-12-21: one full walk a stage, on its final commit) What to say where BRANCH had a full
    walk already ("" where none), this one of SHA noted. A warning: nothing is refused."""
    path = path or os.path.join(os.path.expanduser("~/Library/Caches" if sys.platform == "darwin" else "~/.cache"),
                                "chem-game-v2", "remote", "full_walks.json")
    if not branch.startswith("stage-"):
        return ""
    try:
        with open(path) as f:
            kept = json.load(f)
    except (OSError, ValueError):
        kept = {}
    before = kept.get(branch, [])
    if note:
        kept = {b: w for b, w in kept.items() if now - w[-1]["at"] < 30 * 86400}
        kept[branch] = before + [{"at": now, "sha": sha}]
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path + ".tmp", "w") as f:
            json.dump(kept, f, indent=1, sort_keys=True)
        os.replace(path + ".tmp", path)
    if not before:
        return ""
    return (f"!! smooth: {branch} had a full walk already ({len(before)}, the last of {before[-1]['sha'][:9]}, "
            f"{(now - before[-1]['at']) / 3600:.1f} h ago). One a stage, on its final commit (docs/WORKFLOW.md): after a narrow fix "
            "walk what it reaches alone (make smooth-check ID=a,b) and say so in the ask; a merge of main alone needs none")


def walk(ids, write, approved):
    """Walked on the runners (tools/remote.py), their files fetched, held to the record or written to it."""
    command = ("timeout 3000 $(find . -name chem_tool -type f -perm -u+x | head -n 1) smooth {item} --json > $OUT/walk.json "
               "|| echo \"{item}: exit $?\"")
    cost = MIN_PER_COST * sum(costs_of(ids, KEPT).values())
    print(f"smooth_record: {len(ids)} experiments to walk: about {cost:.0f} runner-minutes"
          + (f", {cost / 20:.0f} min of all twenty runners (--ids A,B: those alone)" if cost > 60 else ""), flush=True)
    if set(ids) == set(experiments()):
        print(said_not_walked(), flush=True)
    if set(ids) == set(experiments()):
        at = [subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True).stdout.strip()
              for a in (("symbolic-ref", "--short", "-q", "HEAD"), ("rev-parse", "HEAD"))]
        said = full_walk_before(*at, time.time())
        if said:
            print(said, flush=True)
    head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()  # (Stage 696)
    p = subprocess.Popen([sys.executable, "-I", "tools/remote.py", "cmd", "--build", "chem_tool", "--shards", str(min(8, len(ids))),
                          "--items", " ".join(ids), "--costs", json.dumps(costs_of(ids, KEPT)), "--", command], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    out = None
    for line in p.stdout:
        sys.stdout.write(line)
        sys.stdout.flush()
        m = re.search(r"files in (\S+?);", line)
        out = m.group(1) if m else out
    if p.wait() != 0 or out is None:
        print("smooth_record: the walks did not run to their end on the runners")
        return 1
    found = {}
    for where, _, files in os.walk(out):
        if "walk.json" in files:
            found[os.path.basename(where)] = os.path.join(where, "walk.json")
    try:  # (Stage 748) each walk's seconds kept, its shards dealt by them next time
        got = {}
        for i, p in found.items():
            with open(p) as f:
                d = json.load(f)
            for w in (d if isinstance(d, list) else [d]):
                if isinstance(w, dict) and w.get("seconds"):
                    got[i] = got.get(i, 0) + w["seconds"]
        seconds_kept(got)
    except (OSError, ValueError):
        pass
    missing = [i for i in ids if i not in found]
    for i in missing:
        print(f"{i}: no walk came back")
    return run([found[i] for i in ids if i in found], write, approved, KEPT, walked_on=head or None) or (1 if missing else 0)


def self_test():
    def found(step, body, eye, tiles, **more):
        return {"step": step, "title": "t", "body": body, "eye": eye, "tiles": tiles, "alike": 0, "excluded": "", **more}

    def walk(*f, **more):
        return {"id": "x", "played": True, "why": "", "unresolved": 0, "samples": 2000000, "shown": 9, "found": list(f), **more}

    with tempfile.TemporaryDirectory() as d:
        kept, path, lines = os.path.join(d, "kept"), os.path.join(d, "w.json"), []

        def go(w, write=False, approved=False):
            with open(path, "w") as f:
                json.dump(w, f)
            lines.clear()
            return run([path], write, approved, kept, lines.append)

        base = walk(found(1, "flask", 20.0, 10, alike=3), found(1, "flask", 24.0, 8), found(2, "body 28", 78.0, 5))
        assert go(base) == 1 and "no record" in lines[0]
        assert go(base, write=True) == 0
        assert go(base) == 0
        rows = json.load(open(os.path.join(kept, "x.json")))["rows"]
        assert [(r["thing"], r["frames"], r["eye"], r["tiles"]) for r in rows] == [("flask", 5, 24.0, 10), (OWN, 1, 78.0, 5)]
        # the screen's own body under another number, a flicker counted more often, a little more: the same
        assert go(walk(found(1, "flask", 30.0, 18, alike=300), found(2, "body 31", 78.0, 5))) == 0
        # something new; worse by the eye; worse by its area; unresolved
        for f, word in ((found(3, "flask", 5.0, 1), "NEW"), (found(1, "flask", 33.0, 10), "WORSE"), (found(1, "flask", 24.0, 20), "WORSE")):
            assert go(walk(*base["found"], f)) == 1 and any(word in x for x in lines), word
        assert go(walk(*base["found"], unresolved=1)) == 1
        # what is declared fails nothing; what is gone is said
        assert go(walk(*base["found"], found(5, "lamp", 90.0, 99, excluded="room_lights"))) == 0
        assert go(walk(base["found"][0])) == 0 and any("gone" in x for x in lines)
        # a write refuses more unless approved, and takes less
        worse = walk(*base["found"], found(3, "flask", 5.0, 1))
        assert go(worse, write=True) == 1 and go(worse) == 1
        assert go(worse, write=True, approved=True) == 0 and go(worse) == 0
        assert go(base, write=True) == 0 and go(worse) == 1
        # (Stage 645) a row's owner, written by hand, is kept while its row stands, and goes with it
        record = os.path.join(kept, "x.json")
        doc = json.load(open(record))
        doc["rows"][0]["owner"] = "Stage 999"
        with open(record, "w") as f:
            json.dump(doc, f)
        assert go(walk(found(1, "flask", 22.0, 9), found(3, "flask", 5.0, 1)), write=True, approved=True) == 0
        assert [r.get("owner") for r in json.load(open(record))["rows"]] == ["Stage 999", None]
        assert go(walk(found(3, "flask", 5.0, 1)), write=True) == 0
        assert all("owner" not in r for r in json.load(open(record))["rows"])
        assert go(base, write=True, approved=True) == 0
        # shares: every experiment once, of like cost
        shares = shared({"a": 90, "b": 40, "c": 30, "d": 20, "e": 1}, 2)
        assert sorted(sum(shares, [])) == list("abcde") and shares[0] == ["a", "e"]
        assert costs_of(["x", "y"], kept, seconds={}) == {"x": 7, "y": 30}
        # (Stage 748) by a walk's seconds where known, kept over the seed's, half each
        assert costs_of(["x", "y"], kept, seconds={"x": 132}) == {"x": 10.0, "y": 30}
        seed, mine = os.path.join(d, "seed.json"), os.path.join(d, "mine.json")
        json.dump({"seconds": {"x": 100, "y": 50}}, open(seed, "w"))
        seconds_kept({"x": 200, "z": 10}, kept=mine)
        seconds_kept({"x": 100}, kept=mine)
        assert walk_seconds(seed, mine) == {"x": 150.0, "y": 50, "z": 10}
        assert all(walk_seconds().get(i) for i in ("separate", "extraction"))  # (the seed's)
        # a pair's two halves, one experiment; a walk that saw no picture is not a clean one
        pair = [walk(found(1, "flask", 9.0, 2), half="the real lab"), walk(half="the ideal lab", shown=0)]
        with open(path, "w") as f:
            json.dump(pair, f)
        assert run([path], False, False, kept, lines.append) == 1 and "no picture" in lines[-1]
        pair[1]["shown"] = 9
        assert [(r["thing"], r["eye"]) for r in record_of(pair)["rows"]] == [("flask, the real lab", 9.0)]
        # (Stage 682) an argument `walk` does not know, or an experiment there is not, walks nothing
        assert walk_args(["--ids", "beer,ksp", "--write"]) == (["beer", "ksp"], True, False)
        assert walk_args([]) == (experiments(), False, False)
        # (Stage 696) a record names the commit it was walked on; one walked before the branch last merged main is stale
        with open(path, "w") as f:
            json.dump(walk(found(1, "flask", 9.0, 2)), f)
        assert run([path], True, True, kept, lines.append, walked_on="c" * 40) == 0
        assert json.load(open(os.path.join(kept, "x.json")))["walked_on"] == "c" * 40
        rec = {"million_samples": 1, "rows": [{"step": 1, "thing": "flask", "eye": 9.0}], "walked_on": "a" * 40}
        owned = {"million_samples": 1, "rows": [{"step": 1, "thing": "flask", "eye": 9.0, "owner": "Wall"}], "walked_on": "a" * 40}
        files = {"bench/smooth/a.json": rec, "bench/smooth/b.json": dict(rec, walked_on="b" * 40),
                 "bench/smooth/c.json": {"million_samples": 1, "rows": []}, "bench/smooth/d.json": owned, "data/x.json": rec}
        mains = {"bench/smooth/d.json": dict(rec, walked_on=None), "bench/smooth/b.json": {"million_samples": 2, "rows": []}}
        older = {("m" * 40, "a" * 40): False, ("m" * 40, "b" * 40): True}
        got = records_stale(sorted(files) + ["bench/smooth/gone.json"], "m" * 40, mains.get, files.get, lambda a, b: older[(a, b)])
        assert got == [("a", "walked on aaaaaaaaa, before the branch last merged main (mmmmmmmmm)"),
                       ("c", "names no commit its walk was made of (written before Stage 696)")], got  # (b: walked after; d: owners alone)
        assert "make smooth-record ID=a,c" in stale_said("stage-9", got)[-1]
        # (Stage 695) one with no tutorial walked, left to itself; what is not walked named, with why
        entries = [{"id": "a", "bench": "a.json", "tutorial": "a.json"}, {"id": "b", "bench": "b.json", "tutorial": None},
                   {"id": "free_lab", "bench": "lab.json", "tutorial": None}, {"id": "prism", "scene": "prism"}]
        assert experiments(entries) == ["a", "b"], experiments(entries)
        assert not_walked(entries) == {"free_lab": NOT_WALKED["free_lab"], "prism": "a scene of the optics alone, no bench"}
        assert said_not_walked(entries).startswith("smooth_record: not walked (2): free_lab (")
        assert set(experiments()) | set(not_walked()) == {e["id"] for e in catalogue()} and "dew" in experiments()
        for bad in (["--help"], ["beer"], ["--ids"], ["--ids", "beer,bear"]):
            try:
                walk_args(bad)
                raise AssertionError(bad)
            except SystemExit as e:
                assert "nothing was walked" in str(e)
        # (Stage 678) a stage's second full walk is warned of; main's, another stage's first, are not
        walks_kept = os.path.join(d, "walks", "full.json")
        assert full_walk_before("stage-9", "a" * 40, 1e9, walks_kept) == "" == full_walk_before("main", "b" * 40, 1e9, walks_kept)
        assert "had a full walk already (1, the last of aaaaaaaaa, 2.0 h ago)" in full_walk_before("stage-9", "c" * 40, 1e9 + 7200, walks_kept)
        assert "(2, the last of ccccccccc" in full_walk_before("stage-9", "d" * 40, 1e9 + 7300, walks_kept, note=False)
        assert full_walk_before("stage-10", "e" * 40, 1e9 + 40 * 86400, walks_kept) == "" and "stage-9" not in open(walks_kept).read()
        # a walk that did not end, and a file that holds none
        assert go(walk(played=False, why="stuck")) == 1
        with open(path, "w") as f:
            f.write("")
        assert run([path], False, False, kept, lines.append) == 1
    print("smooth_record: self-test passed")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if "--help" in argv or "-h" in argv:
        print(__doc__)
        return 0
    if argv == ["not-walked"]:
        print(said_not_walked() or "smooth_record: every experiment walked")
        return 0
    if len(argv) == 3 and argv[0] == "shard":
        print(" ".join(shared(costs_of(experiments(), KEPT), int(argv[2]))[int(argv[1])]))
        return 0
    approved = "--approved" in argv
    if argv and argv[0] == "walk":
        return walk(*walk_args(argv[1:]))
    rest = [a for a in argv if a != "--approved"]
    if len(rest) < 2 or rest[0] not in ("check", "write") or any(a.startswith("-") for a in rest):
        print(__doc__)
        return 2
    head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    return run(rest[1:], rest[0] == "write", approved, KEPT, walked_on=(head or None) if rest[0] == "write" else None)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
