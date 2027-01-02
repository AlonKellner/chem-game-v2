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
  smooth_record.py shard K N            # the K-th of N shares of the experiments, of like cost by the record's samples;
                                        # (Stage 1688) K `long1` to `long7`: the walks measured past WALK_LIMIT_S, which no numbered share holds
  smooth_record.py limit ID             # (Stage 1136) the seconds ID's walk may take
  smooth_record.py not-walked           # (Stage 695) the experiments the walk leaves out, and why
  smooth_record.py walk [--ids A,B] [--write [--approved]] [--again WHY]
      the experiments (every one where none is named) walked on GitHub's runners on this worktree's code, and held to
      the record or written to it (make smooth-check, make smooth-record). (Stage 724) A stage's second full walk is
      refused, naming what its changes since the last reach, unless --again gives why (make ... AGAIN='why')
  smooth_record.py --self-test
"""
import json
import math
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
            "million_samples": max(1, round(sum(w["samples"] for w in halves) / 1.0e6)), "rows": rows_of(halves),
            **({"no_number": none} if (none := [w["no_number"] for w in halves if w.get("no_numbers")]) else {})}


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
    more += [f"NO NUMBER {x}" for x in now.get("no_number", [])]  # (Stage 1738: never the record's)
    return more, less


def cut_of(halves):
    """(Stage 1688) (the first step not walked to its end, what is said) of a walk cut by its limit; (None, "") of a whole one."""
    cut = [w for w in halves if w.get("cut")]
    if not cut:
        return None, ""
    said_ = [(f"{w['half']}: " if w.get("half") else "") + f"not seen past {w['seconds']:.0f} s of walking: cut in step "
             f"{w['cut']['step']} of {w['cut']['steps']}, {w['cut']['walked_s']:.0f} s into its play" for w in cut]
    return min(w["cut"]["step"] for w in cut), "; ".join(said_)


def seams(each):
    """A walk's parts without what two of them saw: a part looks a second past its last step, and what the next part found
    in that step too is the next part's (else a row at the seam counts its frames twice)."""
    def key(w, f):
        return w.get("half", ""), f["step"], f["body"]
    own = {key(w, f) for w in each for f in w["found"] if not w.get("part") or f["step"] <= w["part"][1]}
    def begun(w, f):
        """A part's very first frame has no frame looked at before it, and may find what is none there (yield's step 14):
        the part before looked at that frame too, with what came before it, and says whether it is one."""
        return w.get("part") and f.get("screen_s", 1.0) < 0.004 and any(
            b.get("part") and b["part"][1] == w["part"][0] - 1 and b.get("half", "") == w.get("half", "") and not b.get("cut") and b.get("played", True)
            and not any(key(b, g) == key(w, f) for g in b["found"]) for b in each)
    return [dict(w, found=[f for f in w["found"] if not begun(w, f) and (not w.get("part") or f["step"] <= w["part"][1] or key(w, f) not in own)]) for w in each]


def id_of(item):
    return item.split("@")[0]


def item_at(path):
    """The item a walk's file is of: out/ITEM.json (smooth.yml), or ITEM/walk.json (tools/remote.py's)."""
    base = os.path.splitext(os.path.basename(path))[0]
    return os.path.basename(os.path.dirname(path)) if base == "walk" else base


def run(paths, write, approved, kept_dir, out=print, walked_on=None):
    bad = 0
    unseen = []  # (Stage 1688) the experiments not walked to their end: named together, last
    together, lost = {}, {}  # (Stage 1688) a walk in parts read as one: {experiment: its parts' halves}, {it: the parts with no walk}
    for path in paths:
        item = item_at(path)
        try:
            each = walks(path)
        except (OSError, ValueError) as e:
            out(f"{path}: no walk to read ({e})")
            unseen.append(item)
            bad += 1
            if "@" in item:
                lost.setdefault(id_of(item), []).append(item)
            continue
        together.setdefault(id_of(item) if "@" in item else path, []).extend(each)
    for name, each in together.items():
        wants = {i for i in items_of([name]) if "@" in i} if name in PARTS else set()
        has = {f"{name}@{w['part'][0]}-{w['part'][1]}" for w in each if w.get("part")} | set(lost.get(name, []))
        if has and wants - has:  # (a part that no file came of at all)
            lost.setdefault(name, []).extend(sorted(wants - has))
            unseen += sorted(wants - has)
            bad += 1
    for path, each in together.items():
        each = seams(each)
        for name in dict.fromkeys(w["id"] for w in each):
            halves = [w for w in each if w["id"] == name]
            wrong = [f"not played to its end: {w['why']}" for w in halves if not w["played"]]
            wrong += ["its walk saw no picture: nothing was judged" for w in halves if w["played"] and not w["shown"]]
            if wrong:
                out(f"{name}: {wrong[0]}")
                unseen.append(name)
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
            step, cut = cut_of(halves)
            if lost.get(name):
                step = min([int(i.split("@")[1].split("-")[0]) for i in lost[name]] + ([step] if step else []))
                cut = "; ".join(([cut] if cut else []) + [f"{i}: no walk" for i in lost[name]])
            if cut and kept:  # (Stage 1688: a row of a step it did not finish is not gone; what it did see is judged)
                kept = dict(kept, rows=[r for r in kept["rows"] if r["step"] < step or (r["step"], r["thing"]) in {(n["step"], n["thing"]) for n in now["rows"]}])
            more, less = compare(now, kept) if kept else ([] if write else ["no record"], [])
            for line in more + less:
                out(f"{name}: {line}")
            if cut:  # (never a pass, and never a record)
                out(f"{name}: CUT, {cut}")
                unseen.append(name)
                bad += 1
                continue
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
    if unseen:
        out(f"NOT SEEN TO THE END ({len(set(unseen))}), so not clean: {', '.join(sorted(set(unseen)))}")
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


def stale_said(branch, stale, every=None):
    ids = ",".join(k for k, _ in stale)
    # (Stage 724) every experiment stale is a whole walk, which the one-walk guard holds: its reason given here, so
    # the two never point at each other
    whole = set(k for k, _ in stale) >= set(experiments() if every is None else every)
    return ([f"land: {branch}: {k}'s smooth record {why}" for k, why in stale]
            + [f"land: a smooth record walked before the main it lands on may hide main's rows (Stage 588): walk them again "
               f"on this tip, make smooth-record ID={ids}" + (" AGAIN='records walked before main merged (Stage 696)'"
                                                              if whole else "")
               + " (APPROVED=1 only for rows the user approved), commit, and make "
               f"land again (LAND_SMOOTH_STALE=1: queued all the same)"])


# (Stage 695; the inbox, question 172) every experiment with a bench is walked, one with no tutorial left to itself
# (`chem_tool smooth`: the clock sped up, its watch_s of the lab's watched); these alone are not, by name
NOT_WALKED = {"free_lab": "the demo's bench with no steps: supplies alone, nothing on it happens by itself",
              "drop_plumes": "a free bench for trying the plumes, every tap shut: nothing on it happens by itself"}


def catalogue():
    with open(os.path.join(ROOT, "data", "experiments.json")) as f:
        return json.load(f)["experiments"]


def experiments(entries=None):
    return [e["id"] for e in (entries or catalogue()) if e.get("bench") and e["id"] not in NOT_WALKED]


def not_walked(entries=None):
    """(Stage 695) Every experiment of the catalogue the walk leaves out, and why: no gap read as a pass."""
    return {e["id"]: NOT_WALKED.get(e["id"], "a scene of the optics alone, no bench" if e.get("scene") else "no bench")
            for e in (entries or catalogue()) if e["id"] not in experiments(entries)}


def guidances(entries=None, folder=None):
    """(Stage 1748; reported:1798416443) The tutorials of no experiment (a puzzle's guidance of the hand: pour_apart): the walk is of the
    catalogue's experiments, so it sees none of them, and says so."""
    have = {e["id"] for e in (entries or catalogue())}
    return {f[:-5]: "a puzzle's guidance, no experiment of the catalogue: its puzzle's own tests play it"
            for f in os.listdir(folder or os.path.join(ROOT, "data", "tutorials")) if f.endswith(".json") and f[:-5] not in have}


def said_not_walked(entries=None):
    left = {**not_walked(entries), **(guidances() if entries is None else {})}
    return ("smooth_record: not walked (" + str(len(left)) + "): " + "; ".join(f"{k} ({v})" for k, v in sorted(left.items()))) if left else ""


def shared(costs, n):
    """The ids in N shares of like cost: the dearest first, each to the lightest share."""
    shares = [[0.0, []] for _ in range(n)]
    for name, cost in sorted(costs.items(), key=lambda c: (-c[1], c[0])):
        least = min(shares, key=lambda s: s[0])
        least[0] += cost
        least[1].append(name)
    return [s[1] for s in shares]


# (Stage 1688, docs/TDD_1688_A_CUT_WALK_SAYS_SO.md) A walk's limit is LIMIT_X times what it was measured to take
# (tools/ci/walk_seconds.json: a runner's pace varies by a third), WALK_LIMIT_S at the least and LIMIT_MOST_S at the most;
# one measured past WALK_LIMIT_S is walked in the shards LONGS, a thread each as the rest
WALK_LIMIT_S = 4500
LIMIT_X = 1.35
LIMIT_MOST_S = 10800
LONGS = tuple(f"long{k}" for k in range(1, 8))  # four walks at most in each, as a runner has threads (Stage 1748: three; Stage 1896: 26 walks are long now)
SHARDS = 6  # (Stage 1896; before, eight) smooth.yml's numbered shares


# (Stage 1688) a walk past three hours is cut in parts by the tutorial's steps, each walked by itself (`chem_tool smooth
# ID@A-B`) and read as one: the first step of each part
# (Stage 1748) ksp and triiodide, which had a shard and limits of their own (Stage 1136) and were cut there all the same, and
# four more the daily walk cut at 75 minutes: cut where run 52483729929 says their time goes
PARTS = {"extraction": (1, 13, 18, 24, 30, 36, 44), "job": (1, 13, 17), "ksp": (1, 14, 20, 21, 22, 23, 26), "triiodide": (1, 15, 21, 27, 33, 35, 41, 43),
         "precipitate": (1, 3), "copper_ore": (1, 22), "vinegar": (1, 9), "buffer": (1, 10)}


def items_of(ids):
    """IDS with a walk in parts as its parts: ID@A-B."""
    out = []
    for i in ids:
        firsts = PARTS.get(i)
        out += [f"{i}@{a}-{b - 1}" for a, b in zip(firsts, (*firsts[1:], 1000))] if firsts else [i]
    return out


def limit_of(item, seconds=None):
    took = (measured() if seconds is None else seconds).get(item, 0)
    return min(LIMIT_MOST_S, max(WALK_LIMIT_S, int(math.ceil(LIMIT_X * took / 100) * 100)))


def shard_of(k, n, ids=None, costs=None, seconds=None):
    """The K-th of N shares of IDS' items but the long ones; K one of LONGS: those measured past WALK_LIMIT_S."""
    items = items_of(experiments() if ids is None else ids)
    seconds = measured() if seconds is None else seconds
    long_ = [i for i in items if seconds.get(i, 0) > WALK_LIMIT_S]
    if k in LONGS:
        return shared({i: seconds[i] for i in long_}, len(LONGS))[LONGS.index(k)]
    rest = [i for i in items if i not in long_]
    return shared(costs or costs_of(rest, KEPT), n)[int(k)]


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


def measured():
    """(Stage 1688) The repository's measure alone: the same limits and long shards on every machine."""
    return walk_seconds(kept=os.devnull)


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
    ids, again, i = None, None, 0
    while i < len(argv):
        if argv[i] == "--ids" and i + 1 < len(argv):
            ids, i = [x for x in re.split(r"[ ,]+", argv[i + 1]) if x], i + 2
        elif argv[i] == "--again" and i + 1 < len(argv) and argv[i + 1].strip():  # (Stage 724) its reason
            again, i = argv[i + 1].strip(), i + 2
        elif argv[i] in ("--write", "--approved"):
            i += 1
        else:
            raise SystemExit(f"smooth_record: walk does not know {argv[i]} (--ids A,B, --write, --approved, --again WHY); "
                             "nothing was walked")
    unknown = sorted(set(ids or []) - set(experiments()))
    if unknown:
        raise SystemExit(f"smooth_record: no experiment {', '.join(unknown)}; nothing was walked")
    return experiments() if ids is None else ids, "--write" in argv, "--approved" in argv, again


def walks_path():
    return os.path.join(os.path.expanduser("~/Library/Caches" if sys.platform == "darwin" else "~/.cache"),
                        "chem-game-v2", "remote", "full_walks.json")


def walk_reach(last, head="HEAD", main="origin/main", git_=None, ids=None):
    """(Stage 724) What the stage changed since its last full walk (of LAST) that a walk runs: (the experiments named by
    a changed file of theirs, the code and data it changed that name none, which may reach any). A file as main has it
    came with a merge of main, not the stage; documents, tests and tools are run by no walk."""
    git_ = git_ or (lambda *a: subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True).stdout.strip())
    ids = experiments() if ids is None else ids
    named, code = set(), []
    for f in git_("diff", "--name-only", last, head).split():
        if (f.startswith(("docs/", "tools/", "native/tests/", ".github/", "engines/")) or f.endswith(".md")
                or (f.startswith("native/hosts/") and not f.startswith("native/hosts/headless/"))):
            continue  # (a walk is chem_tool's, headless: the other hosts and Godot's project run in none)
        if git_("rev-parse", "-q", "--verify", f"{head}:{f}") == git_("rev-parse", "-q", "--verify", f"{main}:{f}"):
            continue  # main's
        hits = [i for i in ids if re.search(rf"(^|[/._-]){re.escape(i)}([/._-]|$)", f)]
        named.update(hits)
        if not hits and f.startswith(("native/", "data/")):
            code.append(f)
    return sorted(named), code


def full_walk_guard(branch, sha, now, again=None, path=None, reach=None):
    """(Stage 724; the user's rule, Stage 678: one full walk a stage, on its final commit) (whether this full walk of
    SHA goes, what to say). (Stage 787) A stage's first is refused too, but with AGAIN; a second is refused, naming what the changes since the
    last reach (REACH(last sha): walk_reach), unless AGAIN gives the reason, noted with it and said. Main's, and any
    branch not a stage's, go unnoted."""
    path = path or walks_path()
    if not branch.startswith("stage-"):
        return True, ""
    try:
        with open(path) as f:
            kept = json.load(f)
    except (OSError, ValueError):
        kept = {}
    before = kept.get(branch, [])
    last = before[-1] if before else None
    head = (f"{branch} had a full walk already ({len(before)}, the last of {last['sha'][:9]}, "
            f"{(now - last['at']) / 3600:.1f} h ago)") if last else ""
    if last and not again:
        try:
            named, code = (reach or walk_reach)(last["sha"])
        except Exception as e:  # (a commit gone: said, refused all the same)
            named, code = [], [f"(not read: {e})"]
        if not named and not code:
            since = "nothing a walk runs changed since (documents, tests, tools or main's alone): no walk is needed"
        else:
            since = ("since it the stage changed " + (f"what names {', '.join(named)}" if named else "")
                     + (" and " if named and code else "")
                     + (f"{len(code)} file(s) of code or data that may reach any experiment ({', '.join(code[:6])}"
                        + (", ..." if len(code) > 6 else "") + ")" if code else ""))
            since += (f": walk those alone (make smooth-check ID={','.join(named)})" if named else
                      ": walk what the fix reaches alone (make smooth-check ID=a,b)")
        return False, (f"!! smooth: refused: {head}. One a stage, on its final commit (docs/WORKFLOW.md); {since}; "
                       "a whole walk again only with its reason: make smooth-check AGAIN='why' (said in the ask)")
    if not last and not again:  # (Stage 787; the user, 2026-12-22: main walks them all, a stage its own few)
        return False, ("!! smooth: refused: no stage walks every experiment before it lands (docs/WORKFLOW.md): main does, "
                       "every six hours, and each row it finds is told to the land that made it, fixed forward. Walk the "
                       "few this change reaches: make smooth-check ID=a,b; every one only with a reason: AGAIN='why'")
    kept = {b: w for b, w in kept.items() if now - w[-1]["at"] < 30 * 86400}
    kept[branch] = before + [dict({"at": now, "sha": sha}, **({"again": again} if again else {}))]
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + ".tmp", "w") as f:
        json.dump(kept, f, indent=1, sort_keys=True)
    os.replace(path + ".tmp", path)
    return True, (f"!! smooth: {head}; walked again: {again}" if last else "")


def full_walk_here(ids, again=None):
    """(Stage 724) The guard for a walk of IDS from this worktree: (goes, said); a walk of some experiments always goes."""
    if set(ids) != set(experiments()):
        return True, ""
    branch, sha = [subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True).stdout.strip()
                   for a in (("symbolic-ref", "--short", "-q", "HEAD"), ("rev-parse", "HEAD"))]
    return full_walk_guard(branch, sha, time.time(), again)


def walk(ids, write, approved, again=None):
    """Walked on the runners (tools/remote.py), their files fetched, held to the record or written to it."""
    command = ("L=$(python3 -I tools/smooth_record.py limit {item}); timeout $((L + 600)) $(find . -name chem_tool -type f -perm -u+x | head -n 1) smooth {item} --json --seconds $L > $OUT/walk.json "
               "|| echo \"{item}: exit $?\"")
    items = items_of(ids)  # (Stage 1688: one too long for a runner, in parts)
    cost = MIN_PER_COST * sum(costs_of(items, KEPT).values())
    print(f"smooth_record: {len(ids)} experiments to walk: about {cost:.0f} runner-minutes"
          + (f", {cost / 20:.0f} min of all twenty runners (--ids A,B: those alone)" if cost > 60 else ""), flush=True)
    if set(ids) == set(experiments()):
        print(said_not_walked(), flush=True)
    goes, said = full_walk_here(ids, again)
    if said:
        print(said, flush=True)
    if not goes:
        return 2
    head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()  # (Stage 696)
    p = subprocess.Popen([sys.executable, "-I", "tools/remote.py", "cmd", "--build", "chem_tool", "--shards", str(min(8, len(items))),
                          "--items", " ".join(items), "--costs", json.dumps(costs_of(items, KEPT)), "--", command], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                         env=dict(os.environ, SMOOTH_GUARDED="1"))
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
    missing = [i for i in items if i not in found]
    for i in missing:
        print(f"{i}: no walk came back")
    return run([found[i] for i in items if i in found], write, approved, KEPT, walked_on=head or None) or (1 if missing else 0)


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
        # (Stage 1738) a scene that held no number fails, whatever else, and approved once it fails again
        for _ in range(2):
            assert go(walk(*base["found"], no_numbers=2, no_number="row 3")) == 1 and any("NO NUMBER row 3" in x for x in lines)
            go(walk(*base["found"], no_numbers=2, no_number="row 3"), write=True, approved=True)
        assert go(base, write=True) == 0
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
        # every experiment once, the long ones in shares of their own
        cut = [shard_of(k, SHARDS) for k in (*range(SHARDS), *LONGS)]
        assert sorted(sum(cut, [])) == sorted(items_of(experiments())), cut
        assert limit_of("nothing") == WALK_LIMIT_S
        with open(os.path.join(ROOT, ".github", "workflows", "smooth.yml")) as f:  # (every long shard has its job there)
            text = f.read()
            assert "shard: [" + ", ".join(LONGS) + ", 0, 1," in text
            assert "shard: [" + ", ".join([*LONGS, *map(str, range(SHARDS))]) + "]" in text and f"${{{{ matrix.shard }}}} {SHARDS} |" in text, "(Stage 1896) every numbered one too"
        assert set(PARTS) <= set(experiments()) and all(f[0] == 1 and list(f) == sorted(set(f)) for f in PARTS.values())
        # (Stage 1688) a limit by what was measured; the shards that walk the long ones stay inside their job's minutes, by
        # the measure and by the limits: four at once on a runner, so no more than four in one
        assert [limit_of("x", {"x": v}) for v in (100, 4000, 9900)] == [4500, 5400, 10800]
        assert all(len(c) <= 4 for c in cut[8:]), [len(c) for c in cut[8:]]
        # (Stage 1896) and by their own place behind the numbered shards, however many those are
        assert all(len(c) <= 4 for c in cut[SHARDS:]), [len(c) for c in cut[SHARDS:]]
        # (Stage 748) by a walk's seconds where known, kept over the seed's, half each
        assert costs_of(["x", "y"], kept, seconds={"x": 132}) == {"x": 10.0, "y": 30}
        seed, mine = os.path.join(d, "seed.json"), os.path.join(d, "mine.json")
        json.dump({"seconds": {"x": 100, "y": 50}}, open(seed, "w"))
        seconds_kept({"x": 200, "z": 10}, kept=mine)
        seconds_kept({"x": 100}, kept=mine)
        assert walk_seconds(seed, mine) == {"x": 150.0, "y": 50, "z": 10}
        assert all(walk_seconds().get(i) for i in ("separate", "extraction@1-12"))  # (the seed's)
        # (Stage 1688) a walk cut by its limit: what it saw is judged, a later step's row is not "gone", it writes no
        # record and passes nothing; one that left no file is named with it
        cut = {"cut": {"step": 2, "steps": 5, "walked_s": 40.0}, "seconds": 4500.0}
        assert go(base, write=True, approved=True) == 0
        assert go(walk(found(1, "flask", 22.0, 9), **cut)) == 1
        assert not any("gone" in x for x in lines) and "not seen past 4500 s of walking: cut in step 2 of 5" in lines[-2]
        assert lines[-1] == "NOT SEEN TO THE END (1), so not clean: x"
        assert go(walk(**cut)) == 1 and [x for x in lines if "gone" in x and "step 1" in x]
        assert go(walk(found(1, "beaker", 22.0, 9), **cut)) == 1 and any("NEW" in x for x in lines)
        was = open(os.path.join(kept, "x.json")).read()
        assert go(walk(found(1, "flask", 1.0, 1), **cut), write=True, approved=True) == 1
        assert open(os.path.join(kept, "x.json")).read() == was
        assert go(base) == 0 and not any("NOT SEEN" in x for x in lines)
        none = os.path.join(d, "ksp.json")
        open(none, "w").close()
        assert run([none], False, False, kept, lines.append) == 1 and lines[-1].endswith("not clean: ksp")
        # a walk in parts is one: its rows together, no record or pass with a part cut, without a file, or not there
        PARTS["x"] = (1, 3)
        try:
            assert items_of(["x", "y"]) == ["x@1-2", "x@3-999", "y"]
            two = [os.path.join(d, "x@1-2.json"), os.path.join(d, "remote", "x@3-999", "walk.json")]
            os.makedirs(os.path.dirname(two[1]))

            def parts(a, b, ps=two):
                for p, w in zip(two, (a, b)):
                    with open(p, "w") as f:
                        f.write(json.dumps(w) if w else "")
                lines.clear()
                return run(ps, False, False, kept, lines.append)
            a, b = walk(found(1, "flask", 20.0, 10), part=[1, 2]), walk(found(3, "lid", 9.0, 1), part=[3, 999])
            assert parts(a, walk(part=[3, 999])) == 0 and any("gone  step 2" in x for x in lines), lines
            assert parts(a, b) == 1 and any("NEW   step 3" in x for x in lines) and not any("NOT SEEN" in x for x in lines)
            seam = [dict(a, found=a["found"] + [found(3, "lid", 9.0, 1)]), b]  # (both saw the lid: once; the first alone: kept)
            assert [r["frames"] for r in record_of(seams(seam))["rows"]] == [1, 1]
            assert [r["thing"] for r in record_of(seams([seam[0], dict(b, found=[])]))["rows"]] == ["flask", "lid"]
            first = dict(b, found=[dict(found(3, "body", 118.0, 1), screen_s=0.0)])  # (a part's first frame: the part before says whether it is one)
            named = lambda ps: [r["thing"] for r in record_of(seams(ps))["rows"]]
            assert named([a, first]) == ["flask"] and named([first]) == ["body"] and named([dict(a, cut={"step": 1, "steps": 3}), first]) == ["flask", "body"]
            assert named([dict(a, found=[found(3, "body", 118.0, 1)]), first]) == ["body"]
            assert parts(a, None) == 1 and any("x@3-999: no walk" in x for x in lines) and any("gone  step 2" in x for x in lines)
            assert parts(None, b) == 1 and not any("gone" in x for x in lines) and any("NEW   step 3" in x for x in lines)
            assert parts(a, b, two[:1]) == 1 and lines[-1].endswith("not clean: x, x@3-999")
            assert parts(dict(a, **cut), walk(part=[3, 999])) == 1 and "cut in step 2" in lines[-2]
        finally:
            del PARTS["x"]
        # a pair's two halves, one experiment; a walk that saw no picture is not a clean one
        pair = [walk(found(1, "flask", 9.0, 2), half="the real lab"), walk(half="the ideal lab", shown=0)]
        with open(path, "w") as f:
            json.dump(pair, f)
        assert run([path], False, False, kept, lines.append) == 1 and "no picture" in lines[-2]
        pair[1]["shown"] = 9
        assert [(r["thing"], r["eye"]) for r in record_of(pair)["rows"]] == [("flask, the real lab", 9.0)]
        # (Stage 682) an argument `walk` does not know, or an experiment there is not, walks nothing
        assert walk_args(["--ids", "beer,ksp", "--write"]) == (["beer", "ksp"], True, False, None)
        assert walk_args([]) == (experiments(), False, False, None)
        assert walk_args(["--again", "a fix of the screen's paths"])[3] == "a fix of the screen's paths"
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
        assert "AGAIN" not in stale_said("stage-9", got, every=["a", "b", "c"])[-1]  # (Stage 724) a narrow re-walk
        assert "ID=a,c AGAIN='records walked before main merged (Stage 696)'" in stale_said("stage-9", got, every=["a", "c"])[-1]
        # (Stage 695) one with no tutorial walked, left to itself; what is not walked named, with why
        entries = [{"id": "a", "bench": "a.json", "tutorial": "a.json"}, {"id": "b", "bench": "b.json", "tutorial": None},
                   {"id": "free_lab", "bench": "lab.json", "tutorial": None}, {"id": "prism", "scene": "prism"}]
        assert experiments(entries) == ["a", "b"], experiments(entries)
        assert not_walked(entries) == {"free_lab": NOT_WALKED["free_lab"], "prism": "a scene of the optics alone, no bench"}
        assert "pour_apart" in guidances() and "pour_apart (" in said_not_walked() and not set(guidances()) & set(experiments())
        assert said_not_walked(entries).startswith("smooth_record: not walked (2): free_lab (")
        assert set(experiments()) | set(not_walked()) == {e["id"] for e in catalogue()} and "dew" in experiments()
        for bad in (["--help"], ["beer"], ["--ids"], ["--ids", "beer,bear"], ["--again"], ["--again", " "]):
            try:
                walk_args(bad)
                raise AssertionError(bad)
            except SystemExit as e:
                assert "nothing was walked" in str(e)
        # (Stage 724) a stage's second full walk is refused, naming what its changes reach; with its reason it goes;
        # main's, another stage's first, go
        walks_kept = os.path.join(d, "walks", "full.json")
        reach = lambda last: (["beer"], ["native/game/src/ui.cpp"])
        g = lambda b, sha, at, again=None, r=reach: full_walk_guard(b, sha, at, again, walks_kept, r)
        goes, said = g("stage-9", "a" * 40, 1e9)  # (Stage 787) nor its first, but with a reason; main's goes
        assert not goes and "no stage walks every experiment" in said and not os.path.exists(walks_kept), said
        assert g("stage-9", "a" * 40, 1e9, "asked") == (True, "") and g("main", "b" * 40, 1e9) == (True, "")
        goes, said = g("stage-9", "c" * 40, 1e9 + 7200)
        assert not goes and "refused: stage-9 had a full walk already (1, the last of aaaaaaaaa, 2.0 h ago)" in said, said
        assert "names beer" in said and "ui.cpp" in said and "ID=beer" in said and "AGAIN=" in said
        goes, said = g("stage-9", "c" * 40, 1e9 + 7200, r=lambda last: ([], []))
        assert not goes and "no walk is needed" in said
        goes, said = g("stage-9", "d" * 40, 1e9 + 7300, "the full walk's fix reaches every experiment")
        assert goes and "walked again: the full walk's fix" in said and "(1, the last of aaaaaaaaa" in said
        assert json.load(open(walks_kept))["stage-9"][-1]["again"].startswith("the full walk's fix")
        assert g("stage-10", "e" * 40, 1e9 + 40 * 86400, "asked") == (True, "") and "stage-9" not in open(walks_kept).read()
        # what a walk runs, the stage's own since the last walk: an experiment's file names it; code names none;
        # documents, tests, tools and main's files are none
        files = {"bench/smooth/beer.json": ("x", "m"), "data/ksp_tables.json": ("y", "m"), "native/game/src/ui.cpp": ("z", "m"),
                 "native/lab/main_same.cpp": ("w", "w"), "docs/TDD_9.md": ("v", "m"), "native/tests/game/test_ui.cpp": ("u", "m"),
                 "tools/x.py": ("t", "m"), "data/sources.json": ("s", "m"), "native/hosts/chemsim/x.cpp": ("r", "m"),
                 "engines/godot/x.gd": ("q", "m")}
        def fake_git(*a):
            if a[0] == "diff":
                return "\n".join(files)
            ref, f = a[-1].split(":", 1)
            return files[f][0 if ref == "HEAD" else 1]
        assert walk_reach("l", git_=fake_git, ids=["beer", "ksp", "rate"]) == (
            ["beer", "ksp"], ["native/game/src/ui.cpp", "data/sources.json"])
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
        print(" ".join(shard_of(argv[1], int(argv[2]))))
        return 0
    if len(argv) == 2 and argv[0] == "limit":
        print(limit_of(argv[1]))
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
