#!/usr/bin/env python3
"""(Stage 597, docs/TDD_597_LAND_FIRST.md; the user, 2026-12-19: "land first, approve after") A reading that moved
beyond its instrument's resolution is recorded, not waited for, and listed here for the user to look at when back: a
stage lands first and its moved readings are approved after. A reading the user does not take becomes a fix-forward
stage, as main's other failures do.

    approvals.py list [--full] [--all]  # what waits for the user, one a move on main (make approvals; FULL=1; ALL=1:
                                      # those of stages not landed named too)
    approvals.py bisect N[,M] | all   # (Stage 631) who moved a train's lists, on GitHub's runners (make approvals BISECT=)
    approvals.py done N[,M] | all     # those the user has looked at and taken (make approvals DONE=)
    approvals.py drop stage-N WHY     # (Stage 1474) a stage given up: its lists put in withdrawn/ (make approvals DROP=N)
    approvals.py banner               # at every make: how many lists wait
    approvals.py add WHAT [WHO]       # a list from stdin (the Makefile's sessions)
    approvals.py --self-test

The lists are this Mac's (records are made here alone, Stage 263), in ~/Library/Caches/chem-game-v2/approvals/
(CHEM_APPROVALS: another): pending/ what waits, done/ what was taken. APPROVE_LATER=0: as before Stage 597, a reading
beyond its resolution refuses the record until APPROVED=1.

(Stage 631, docs/TDD_631_APPROVALS_RANKED.md; the inbox's backlog item 1) Each list is attributed and ranked. Who moved
it: the stage whose land on main changed the record (its merge, on main's first-parent line), the branch itself where
it has not landed, and where a train's records commit made it again after several merges, the merge that moved it found
on the runners (`bisect`: each merge built with the record before, a binary search). What moved: the record before and
after compared as chem_tool does (record.cpp's record_compare), each reading's moves over the steps collapsed to one
line, ranked: the experiment's own measured quantity first (its report's answers, its results' quantities), then a
warning or danger newly fired, then a move past ten of its resolutions (APPROVALS_BIG), the rest counted. The lists in
that order too: the one whose answer moved first.
"""
import hashlib
import json
import math
import os
import re
import subprocess
import sys
import tempfile
import time

LATER = os.environ.get("APPROVE_LATER", "1") != "0"
# chem_tool verify --record's line for a record kept, a reading beyond its resolution (native/hosts/headless/verify.cpp)
KEPT = "(kept: --approved"


def root():
    return os.environ.get("CHEM_APPROVALS") or os.path.expanduser("~/Library/Caches/chem-game-v2/approvals")


def where(cwd=None):
    """(branch, head) of the worktree at CWD: who made the record again."""
    def git(*a):
        r = subprocess.run(["git", *a], cwd=cwd, capture_output=True, text=True)
        return r.stdout.strip() if r.returncode == 0 else ""
    return git("symbolic-ref", "--short", "-q", "HEAD") or "(detached)", git("rev-parse", "--short=9", "HEAD")


def listed(what, lines, who=None, cwd=None, id=None):
    """LINES (what moved) of WHAT (the record made again: "golden records", "sessions", ...) put on the list, by WHO (a
    branch, "the train of ..."; else CWD's branch). The same list again (the same who, what and lines: a train made
    again) is one list. Its path, or None where nothing moved."""
    lines = [l.rstrip() for l in lines if l and l.strip()]
    if not lines:
        return None
    branch, head = where(cwd)
    who = who or branch
    key = hashlib.sha1(json.dumps([who, what, lines]).encode()).hexdigest()[:12]
    d = os.path.join(root(), "pending")
    os.makedirs(d, exist_ok=True)
    path = os.path.join(d, f"{key}.json")
    if not os.path.exists(os.path.join(root(), "done", f"{key}.json")) and not os.path.exists(path):
        entry = {"at": time.time(), "who": who, "head": head, "branch": branch, "what": what, "lines": lines}
        if id or id_of(entry):  # (Stage 631) the experiment, for its attribution and ranking
            entry["id"] = id or id_of(entry)
        with open(path + ".tmp", "w") as f:
            json.dump(entry, f, indent=1)
        os.replace(path + ".tmp", path)
        print(f"!! approvals: {what} recorded with {len(lines)} lines beyond their resolution, listed for the user "
              "(make approvals): the stage goes on", file=sys.stderr)
    return path


def moved_of(output):
    """chem_tool verify --record's lines for the records it kept (a reading beyond its resolution), with their reports."""
    out, keep = [], False
    for line in output.splitlines():
        if line.startswith("MOVED "):
            keep = True
            out.append(line)
        elif keep and line.startswith(" ") and KEPT not in line:
            out.append(line)
        else:
            keep = False
    return out


def pending():
    """The lists waiting, oldest first: [(n, path, entry)], N counted from 1."""
    d = os.path.join(root(), "pending")
    got = []
    for name in sorted(os.listdir(d)) if os.path.isdir(d) else []:
        if name.endswith(".json"):
            try:
                with open(os.path.join(d, name)) as f:
                    got.append((os.path.join(d, name), json.load(f)))
            except (OSError, ValueError):
                continue
    got.sort(key=lambda pe: pe[1].get("at", 0))
    return [(n + 1, p, e) for n, (p, e) in enumerate(got)]


# ---------------------------------------------------------------- (Stage 631) attributed and ranked

BIG = float(os.environ.get("APPROVALS_BIG", "10"))  # a move past BIG of its resolutions: among the first
NOTICE = re.compile(r"^(warning|danger) (\d+) s$")  # record.cpp's record_readings: the Nth notice's time
MERGE = re.compile(r"^Merge Stage (\w+):")
SHOWN = 8  # big moves shown a list (FULL: every moved reading)


def repo():
    """The repository the lists' commits are looked up in: this file's (its refs every worktree's)."""
    return os.environ.get("CHEM_APPROVALS_REPO") or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def _git(*a, cwd=None):
    r = subprocess.run(["git", "-C", cwd or repo(), *a], capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None


def id_of(entry):
    """The experiment a list is of: its own, else the one its WHAT or its first line names (lists before 631)."""
    if entry.get("id"):
        return entry["id"]
    m = re.search(r"golden records \(([\w.+-]+)\)", entry.get("what") or "")
    if m:
        return m.group(1)
    for line in (entry.get("lines") or [])[:1]:
        m = re.match(r"MOVED\s+([\w.+-]+):", line)
        if m:
            return m.group(1)
    return None


def record_lines(text):
    """[(do, {name: (value, resolution, relative)})] of a readings record's TEXT; None where it is not one."""
    out = []
    for row in (text or "").splitlines():
        if not row.strip():
            continue
        try:
            j = json.loads(row)
            r = j["readings"]
            out.append((j.get("do", ""), {k: (float(v[0]), float(v[1]), len(v) > 2 and bool(v[2])) for k, v in r.items()}))
        except (ValueError, KeyError, TypeError, IndexError):
            return None
    return out


def resolutions(res, relative, was, now):
    """record.cpp's resolutions_between: a move in its reading's resolutions (a relative one's, a share of the larger)."""
    r = max(max(abs(was), abs(now)) * res, 1e-9) if relative else res
    return abs(now - was) / r if r > 0 else (0.0 if now == was else math.inf)


def moves(old, new):
    """record.cpp's record_compare: [(step, do, name, was, now, resolutions)] of every reading that moved (by any
    amount; one only a record has is nought in the other), or None where the two are not to be compared."""
    a, b = record_lines(old), record_lines(new)
    if a is None or b is None or len(a) != len(b):
        return None
    out = []
    for k, ((do, ra), (_, rb)) in enumerate(zip(a, b)):
        for name in sorted(set(ra) | set(rb)):
            scale = ra.get(name) or rb[name]
            was, now = (ra[name][0] if name in ra else 0.0), (rb[name][0] if name in rb else 0.0)
            if was != now:
                out.append((k, do, name, was, now, resolutions(scale[1], scale[2], was, now)))
    return out


def notices(text):
    """{level: [count at each command]} of a record: how many warnings and dangers had fired by each."""
    out = {}
    for k, (_, r) in enumerate(record_lines(text) or []):
        for name in r:
            m = NOTICE.match(name)
            if m:
                counts = out.setdefault(m.group(1), [])
                counts.extend([0] * (k + 1 - len(counts)))
                counts[k] = max(counts[k], int(m.group(2)))
    return out


def measured_of(tutorial):
    """(the experiment's own measured quantity) whether a reading's name is one: its report's answers, or one of its
    results' quantities (the item's reading whose words hold the quantity's)."""
    pairs = []
    for r in (tutorial or {}).get("results", []) if isinstance(tutorial, dict) else []:
        q = r.get("quantity") or {}
        if q.get("item") and q.get("what"):
            pairs.append((q["item"], set(re.split(r"[_\s/]+", str(q["what"]).lower())) - {""}))

    def measured(name):
        if name.startswith("report: ") and name.endswith(" answer"):
            return True
        words = name.split()
        rest = set(re.split(r"[_\s/]+", " ".join(words[1:]).lower())) if words else set()
        return any(words[0] == item and want <= rest for item, want in pairs)
    return measured


def tutorial_of(eid, rev=None):
    """The experiment EID's tutorial (data/experiments.json's entry's), at REV (else the checkout), or None."""
    def read(path):
        if rev:
            return _git("show", f"{rev}:{path}")
        try:
            with open(os.path.join(repo(), path)) as f:
                return f.read()
        except OSError:
            return None
    try:
        for e in json.loads(read("data/experiments.json") or "{}").get("experiments", []):
            if e.get("id") == eid and e.get("tutorial"):
                return json.loads(read(os.path.normpath(os.path.join("data", e["tutorial"]))) or "null")
    except ValueError:
        pass
    return None


def ranked(old, new, measured=lambda name: False):
    """OLD and NEW (a readings record's texts) compared, each reading's moves over the steps collapsed to one, ranked:
    {"moved", "beyond", "worst", "measured": [...], "fired": [...], "big": [...], "shifted": x, "rest": n}; None where
    the two are not to be compared. A reading: {name, steps, first, last, was, now, x (its worst, in resolutions), do}."""
    mv = moves(old, new)
    if mv is None:
        return None
    by, shifted = {}, 0.0
    for k, do, name, was, now, x in mv:
        if NOTICE.match(name):
            shifted = max(shifted, x if was and now else 0.0)  # (one newly fired: below)
            continue
        g = by.setdefault(name, {"name": name, "steps": 0, "first": k, "last": k, "x": -1.0})
        g["steps"] += 1
        g["last"] = k
        if x > g["x"]:
            g.update(x=x, was=was, now=now, step=k, do=do)
    fired = []
    before, after = notices(old), notices(new)
    for level in sorted(set(before) | set(after)):
        a, b = before.get(level, []), after.get(level, [])
        n = max(len(a), len(b))
        a, b = a + [a[-1] if a else 0] * (n - len(a)), b + [b[-1] if b else 0] * (n - len(b))
        grew = [k for k in range(n) if b[k] > a[k]]
        if grew and max(b) > max(a):  # (more by the end: newly fired; the same by the end, fired earlier: shifted)
            fired.append({"level": level, "was": a[-1], "now": b[-1], "step": grew[0], "first": a[grew[0]] == 0})
    order = sorted(by.values(), key=lambda g: -g["x"])
    return {"moved": len(mv), "beyond": sum(1 for m in mv if m[5] > 1.0), "worst": max([m[5] for m in mv] or [0.0]),
            "measured": [g for g in order if measured(g["name"])], "fired": fired,
            "big": [g for g in order if g["x"] > BIG and not measured(g["name"])], "shifted": shifted,
            "rest": sum(1 for g in order if g["x"] <= BIG and not measured(g["name"])),
            "beyond_only": [g for g in order if 1.0 < g["x"] <= BIG and not measured(g["name"])][:SHOWN]}


def landed_by(r, path):
    """Commit R of main's line, which moved the record PATH, attributed: its merge's stage, or (a train's records commit)
    the merges since the record last changed."""
    moved, changed = movers(path), set((_git("log", "--first-parent", "--diff-merges=first-parent", "--format=%H", r, "--", path) or "").split())
    line = []  # (main's first-parent line back from the records' commit to the one before that changed them)
    for c, _, subj in (l.partition(" ") for l in (_git("log", "--first-parent", "--format=%H %s", "-n",
                                                        str(LOOK_BACK), r) or "").splitlines()):
        if c != r and c in changed:
            break
        line.append((c, subj))
    merges = [(c, MERGE.match(subj).group(1)) for c, subj in reversed(line) if MERGE.match(subj)]
    subject = (_git("log", "-1", "--format=%s", r) or "").strip()
    own = MERGE.match(subject)
    stages = [(r, own.group(1))] if own else merges
    if len(stages) == 1:
        mover = f"Stage {stages[0][1]} (its land on main changed the record: {r[:9]})"
    elif stages:
        mover = (f"one of Stages {', '.join(s for _, s in stages)} (a train's records, {r[:9]}): "
                 "make approvals BISECT=n finds which")
    else:
        mover = f"its records commit {r[:9]} on main, after no stage's merge"
    return {"state": "landed", "mover": mover, "stages": stages, "old": moved.get(r) or f"{r}^1", "new": r, "records": r,
            "path": path}


def attributed(entry):
    """Who moved list ENTRY's record, from git: {"state": landed | branch | unknown, "mover": a sentence, "stages":
    the candidates [(sha, stage)] oldest first (one: it), "old"/"new": the revisions its record is read at, "records": the
    commit that made it again}. Landed: the first commit on main's first-parent line after the list's head that changed
    the record; its merge's stage, or (a train's records commit) the merges since the record last changed."""
    eid, head = id_of(entry), entry.get("head") or ""
    path = f"bench/verify/{eid}.readings.jsonl"
    full = (_git("rev-parse", "-q", "--verify", f"{head}^{{commit}}") or "").strip() if head else ""
    main = "origin/main" if _git("rev-parse", "-q", "--verify", "origin/main") else "main"
    if eid and full and _git("merge-base", "--is-ancestor", full, main) is not None:
        after = (_git("rev-list", "--first-parent", "--reverse", f"^{full}", main) or "").split()
        r = next((c for c in after if c in movers(path)), None)
        if r:
            return landed_by(r, path)
    branch = entry.get("branch") or ""
    tip = (_git("rev-parse", "-q", "--verify", f"refs/heads/{branch}") or "").strip() if branch else ""
    if eid and full and tip and _git("merge-base", "--is-ancestor", full, tip) is not None:
        base = (_git("merge-base", main, tip) or "").strip()
        new = tip
        for block in (_git("worktree", "list", "--porcelain") or "").split("\n\n"):  # (a record made, not committed)
            where_ = re.search(r"^worktree (.+)$", block, re.M)
            if where_ and re.search(rf"^branch refs/heads/{re.escape(branch)}$", block, re.M) and \
                    os.path.exists(os.path.join(where_.group(1), path)):
                new = os.path.join(where_.group(1), path)
        return {"state": "branch", "mover": f"{branch}'s own build (not landed yet)", "stages": [(tip, branch)],
                "old": base or main, "new": new, "records": tip, "path": path}
    return {"state": "unknown", "mover": "a stage not known here (its commit is on no branch of this repository)",
            "stages": [], "path": path}


LOOK_BACK = 400  # first-parent commits looked back for the one before that changed a record


def judged(path, entry, full=False):
    """ENTRY (its file PATH) attributed and ranked: its attribution kept in the file once landed (a bisect's too), its
    ranking kept beside the two records' blobs it was made from."""
    a = entry.get("attributed")
    if not a or a.get("state") != "landed":
        a = attributed(entry)
        if a.get("state") == "landed" or entry.get("attributed", {}).get("state") != a.get("state"):
            entry["attributed"] = {**a, **({"mover": entry["attributed"]["mover"], "bisected": True}
                                          if entry.get("attributed", {}).get("bisected") else {})}
            _keep(path, entry)
            a = entry["attributed"]
    if a.get("state") == "unknown" or not a.get("path"):
        return a, None
    texts = [_text(at, a["path"]) for at in (a["old"], a["new"])]
    blobs = [hashlib.sha1(t.encode()).hexdigest() if t is not None else "" for t in texts]
    r = entry.get("ranked")
    if not r or r.get("blobs") != blobs:
        if not all(blobs):
            return a, None
        r = ranked(texts[0], texts[1], measured_of(tutorial_of(id_of(entry))))
        if r is None or not r["moved"]:  # (not to be compared, or the same: the list's own lines say what moved)
            return a, None
        r["blobs"] = blobs
        entry["ranked"] = r
        _keep(path, entry)
    return a, r


def _text(at, path):
    """The record PATH at AT: a revision, or a file (a worktree's record made and not yet committed)."""
    if os.path.isabs(at):
        try:
            with open(at) as f:
                return f.read()
        except OSError:
            return None
    return _git("show", f"{at}:{path}")


def _keep(path, entry):
    try:
        with open(path + ".tmp", "w") as f:
            json.dump(entry, f, indent=1)
        os.replace(path + ".tmp", path)
    except OSError:
        pass


def rank_key(r):
    """A list's place: its answer moved beyond its resolution, then a notice newly fired, then a big move, its worst."""
    if not r:
        return (0, 0, 0, 0.0)
    return (int(any(g["x"] > 1.0 for g in r["measured"])), int(bool(r["fired"])), int(bool(r["big"])), r["worst"])


def _g(v):
    return f"{v:.6g}"


def _reading(g, mark):
    steps = f"step {g['first'] + 1}" if g["steps"] == 1 else f"steps {g['first'] + 1}-{g['last'] + 1} ({g['steps']})"
    return (f"    {mark} {g['name']:44s} {steps:18s} {_g(g['was']):>12s} -> {_g(g['now']):<12s} "
            f"{g['x']:.3g} of its resolution")


def summary(r, full=False):
    """The ranked lines of R (ranked()'s)."""
    lines = [f"    {r['moved']} readings moved, {r['beyond']} beyond their resolution, the most by {r['worst']:.3g}"]
    for g in r["measured"]:
        lines.append(_reading(g, "*" if g["x"] > 1.0 else "="))
    for f in r["fired"]:
        lines.append(f"    ! {f['level']}s {f['was']} -> {f['now']} by the end"
                     + (f", {'the first' if f['first'] else 'more'} from step {f['step'] + 1}"))
    big = r["big"] if full else r["big"][:SHOWN]
    for g in big:
        lines.append(_reading(g, "#"))
    more = len(r["big"]) - len(big)
    beyond = r.get("beyond_only", [])[:max(0, SHOWN - len(big))]  # (beyond its resolution, within BIG: the first few)
    for g in beyond:
        lines.append(_reading(g, "-"))
    if r["shifted"] > 1.0:
        lines.append(f"    . the notices' times shifted, the most by {r['shifted']:.3g} of their resolution")
    if more:
        lines.append(f"    . {more} more past {BIG:g} of their resolution (make approvals FULL=1: every one)")
    rest = r["rest"] - len(beyond)
    if rest:
        lines.append(f"    . {rest} more readings, each within {BIG:g} of its resolution")
    return lines


# ---------------------------------------------------------------- (Stage 1474) what of them is the user's to see

# A list is written each time a record is made again, by the branch (or the train) that made it: 461 waited on
# 2026-12-25, 367 of them of branches not landed (one branch's alone 110), the rest several times the same move. The user
# sees one entry for each experiment and landing: what main's record moved by, under the stage whose land moved it.
# Nothing is deleted: superseded/ and withdrawn/ hold what is put aside, each with its `why`.

STAGE = re.compile(r"\bstage-(\d+)\b")
_LINE, _HEADS, _MOVES = {}, {}, {}


def head_at(head):
    """The first commit of main's line that holds commit HEAD, HEAD itself where it is on the line; None where main does
    not hold it. Each head asked once: a branch's hundred lists are of a few heads."""
    line = main_line()
    key = (repo(), line[-1][0] if line else "", head)
    if key not in _HEADS:
        got = None
        full = (_git("rev-parse", "-q", "--verify", f"{head}^{{commit}}") or "").strip() if head else ""
        if full and _git("merge-base", "--is-ancestor", full, main_ref()) is not None:
            # (every descendant, then the earliest on the line: with --first-parent git finds a merge's own tip alone)
            holds = set((_git("rev-list", "--ancestry-path", f"{full}..{main_ref()}") or "").split())
            got = full if any(sha == full for sha, _, _ in line) else next((sha for sha, _, _ in line if sha in holds), None)
        _HEADS[key] = (full, got)
    return _HEADS[key]


BACK = 8  # records of main looked back at, for one brought back


def movers(path):
    """{commit: the one its record is compared with} of main's line whose record PATH was new to main: beyond a reading's
    resolution of each of the BACK records main had before. A merge may bring an older record back and a later train make
    the newer again (648 and 3c5ccdede did, 2026-12-23): neither is a move, and the next is compared with the last that
    was new, not with what stood there by mistake (Critic's triage, 2026-12-25). Asked once a path."""
    line = main_line()
    key = (repo(), line[-1][0] if line else "", path)
    if key not in _MOVES:
        had, before, got, stood = [], None, {}, None  # (STOOD: main's record before the last mover)
        records = {sha for sha, _, stage in line if stage is None}  # (a train's records commits)
        said = _git("log", "--first-parent", "--diff-merges=first-parent", "--reverse", "--raw", "--no-abbrev", "--format=%H",
                    f"--since={SINCE}", main_ref(), "--", path) or ""
        sha = None
        for l in said.splitlines():
            if not l.startswith(":"):
                sha = l.strip() or sha
                continue
            was, blob = l.split()[2:4]
            if not had and was.strip("0"):  # (what stood before the first looked at)
                had.append((was, _git("cat-file", "blob", was)))
            if any(blob == b for b, _ in had) or not blob.strip("0"):
                continue
            text = _git("cat-file", "blob", blob)
            if not any(same_within(t, text) for _, t in had[-BACK:]):
                got[sha], before, stood = before, sha, had[-1][1] if had else None
            elif sha in records and before in got and stood is not None and same_within(stood, text):
                before = got.pop(before)  # (a merge's record its own train made good at once: it never stood on main)
            had.append((blob, text))
        _MOVES[key] = got
    return _MOVES[key]


SINCE = "2026-12-19"  # (Stage 597's day: before it, a move waited for the user before its land)


def same_within(old, new):
    """Whether two records' texts hold the same readings, each within its resolution."""
    mv = moves(old, new)
    return mv is not None and not any(m[5] > 1.0 for m in mv)


_REF = {}


def main_ref():
    if repo() not in _REF:
        _REF[repo()] = "origin/main" if _git("rev-parse", "-q", "--verify", "origin/main") else "main"
    return _REF[repo()]


def main_line():
    """Main's first-parent line, oldest first: [(sha, commit time, the stage its merge landed or None)]."""
    if repo() not in _LINE:  # (once a run: main moving meanwhile is the next run's)
        tip = (_git("rev-parse", main_ref()) or "").strip()
        got = []
        for l in reversed((_git("log", "--first-parent", "--format=%H %ct %s", tip) or "").splitlines()):
            sha, at, subject = (l.split(" ", 2) + [""])[:3]
            m = MERGE.match(subject)
            got.append((sha, int(at), m.group(1) if m else None))
        _LINE[repo()] = got
    return _LINE[repo()]


def stages_of(entry):
    """The stages a list is of: its branch's, else those its WHO names (a train's); [] where none is named."""
    m = STAGE.fullmatch(entry.get("branch") or "")
    return [m.group(1)] if m else STAGE.findall(entry.get("who") or "")


def landings(entry):
    """Where on main's line (indices) the stages of ENTRY landed after it was listed, and the stages not landed."""
    line, at = main_line(), entry.get("at", 0)
    where_ = {sha: k for k, (sha, _, _) in enumerate(line)}
    full, first = head_at(entry.get("head") or "")
    stages = stages_of(entry)
    got, waits = [], []
    for s in stages:
        k = next((k for k, (_, t, n) in enumerate(line) if n == s and t >= at - 1), None)
        if k is None:
            k = held_whole(s, at)
        if k is None:
            waits.append(s)
        else:
            got.append(k)
    if first and first != full:  # (its own commit is on main, by its stage's merge or by another's that held it whole)
        return sorted(set(got) | {where_[first]}), []
    return sorted(set(got)), waits


def held_whole(stage, at):
    """Where on main's line another stage's land brought STAGE's branch whole (721 and 753 inside 1179, 2026-12-25: no merge
    of their own names), after AT; None where main does not hold its tip."""
    for ref in (f"refs/heads/stage-{stage}", f"refs/remotes/origin/stage-{stage}"):
        full, first = head_at(ref)
        if first and first != full:
            k = next(k for k, (sha, _, _) in enumerate(main_line()) if sha == first)
            if main_line()[k][1] >= at - 1:
                return k
    return None


def moved_at(k, path):
    """The commit by which the landing at K of main's line moved PATH: its merge, or the records its train made after its
    last merge; None where main's record did not move with it."""
    line = main_line()
    if line[k][0] in movers(path):
        return line[k][0]
    made = False
    for sha, _, stage in line[k + 1:]:
        if stage is not None:
            if made:
                return None  # (the next train's)
            continue
        made = True
        if sha in movers(path):
            return sha
    return None


def there(stage):
    """Whether stage STAGE's branch is still there, here or on GitHub."""
    refs = (_git("for-each-ref", "--format=%(refname)", f"refs/heads/stage-{stage}", f"refs/remotes/origin/stage-{stage}") or "").split()
    return bool(refs)


def placed(entry):
    """(state, key, why): "shown" (on main: KEY one move of one record; or not known whose it is: never hidden), "waits"
    (WHY its stages, not landed), "superseded" (landed, and main's record did not move with it), "withdrawn" (its branches gone)."""
    stages, eid = stages_of(entry), id_of(entry)
    if not main_line():
        return "shown", None, "main cannot be read"
    got, waits = landings(entry)
    if not got:
        if not stages:
            branch, (full, first) = entry.get("branch") or "", head_at(entry.get("head") or "")
            if branch in ("", "main", "(detached)") or first:
                return "shown", None, "whose it is, is not known"
            if _git("for-each-ref", "--format=%(refname)", f"refs/heads/{branch}", f"refs/remotes/origin/{branch}"):
                return "waits", None, branch  # (a trial's: try-693-1135's build never landed)
            return "withdrawn", None, f"no branch {branch} is left, and its build never landed"
        if not any(there(s) for s in waits):
            return "withdrawn", None, f"no branch of Stage {', '.join(waits)} is left, and none landed"
        return "waits", None, ", ".join(waits)
    if not eid or not (entry.get("what") or "").startswith("golden"):
        return "shown", (entry.get("what"), main_line()[got[0]][0]), ""
    for k in got:
        c = moved_at(k, f"bench/verify/{eid}.readings.jsonl")
        if c:
            return "shown", (eid, c), ""
    if waits:
        return "waits", None, ", ".join(waits)
    names = ", ".join(sorted({main_line()[k][2] or main_line()[k][0][:9] for k in got}))
    return "superseded", None, f"main's record of {eid} did not move with Stage {names}"


def aside(path, entry, folder, why):
    """The list at PATH put in FOLDER with WHY: never deleted (one there already by its name is the same list)."""
    d = os.path.join(root(), folder)
    os.makedirs(d, exist_ok=True)
    if os.path.exists(path):  # (another session's look may have put it aside this second)
        _keep(path, {**entry, "aside": why})
        os.replace(path, os.path.join(d, os.path.basename(path)))


KEYED_SINCE = 1797984000  # 2026-12-23


def taken_moves():
    """The moves (placed()'s keys) the user has taken, as done() kept them: another list of one is not asked again. One
    taken before Stage 1474, or put in done/ by hand, is given its key here, once (KEYED_SINCE: older ones' branches wait
    no more)."""
    d, got = os.path.join(root(), "done"), set()
    for name in os.listdir(d) if os.path.isdir(d) else []:
        path = os.path.join(d, name)
        try:
            with open(path) as f:
                e = json.load(f)
            key = e.get("key")
        except (OSError, ValueError, AttributeError):
            continue
        if key is None and e.get("at", 0) >= KEYED_SINCE and main_line():
            state, key, _ = placed(e)
            if state == "shown":  # (its stage on main: else its move is not known yet, and looked for again)
                key = list(key or [])
                _keep(path, {**e, "key": key})
        if key:
            got.add(tuple(key))
    return got


def sorted_out():
    """(shown, waiting, put aside): the lists as the user sees them, changing nothing. SHOWN [(path, entry, key)], one a
    move, oldest first, its KEY placed()'s and the stages that listed it themselves; WAITING [(path, entry, stages)], a branch's latest of each experiment; ASIDE [(path, entry, folder, why)]."""
    shown, waiting, aside_, by, last, taken = [], [], [], {}, {}, taken_moves()
    for _, path, e in reversed(pending()):  # (the latest first)
        state, key, why = placed(e)
        if state in ("superseded", "withdrawn"):
            aside_.append((path, e, state, why))
        elif state == "waits":
            mine = (e.get("who"), id_of(e) or e.get("what"))
            if mine in last:
                aside_.append((path, e, "superseded", f"{e.get('who')} made it again: {os.path.basename(last[mine])}"))
            else:
                last[mine] = path
                waiting.append((path, e, why))
        elif key is None:
            shown.append((path, e, key))
        elif key in taken:
            aside_.append((path, e, "superseded", f"the same move on main ({key[1][:9]}), taken already"))
        else:
            by.setdefault(key, []).append((path, e))
    for key, those in by.items():
        stage = next((n for sha, _, n in main_line() if sha == key[1]), None)
        those.sort(key=lambda pe: (stages_of(pe[1]) == [stage], pe[1].get("at", 0)), reverse=True)
        shown.append((*those[0], (*key, *sorted({n for _, e in those for n in stages_of(e) if len(stages_of(e)) == 1}))))
        aside_ += [(p, e, "superseded", f"the same move on main ({key[1][:9]}): {os.path.basename(those[0][0])}") for p, e in those[1:]]
    return sorted(shown, key=lambda s: s[1].get("at", 0)), waiting, aside_


def moved_by(key, eid):
    """The attribution of a move on main: KEY (what, commit, the stages that listed it themselves). Of a train's several
    stages, the one that listed this very move is its mover."""
    what, commit, *listers = key
    if what != eid:  # (sessions: no readings record of their own)
        stage = next((n for sha, _, n in main_line() if sha == commit), None)
        return {"state": "landed", "mover": f"Stage {stage} (landed {commit[:9]})" if stage else f"{commit[:9]} on main",
                "stages": [[commit, stage]] if stage else [], "old": f"{commit}^1", "new": commit, "records": commit, "path": ""}
    a = landed_by(commit, f"bench/verify/{eid}.readings.jsonl")
    own = [s for s in a["stages"] if s[1] in listers]
    if len(a["stages"]) > 1 and len(own) == 1:
        a = {**a, "stages": own, "mover": f"Stage {own[0][1]} (it listed this move, made in its train's records: {commit[:9]})"}
    return {**a, "stages": [list(s) for s in a["stages"]]}


def view(tidy=True):
    """The lists the user sees, numbered from 1: [(n, path, entry)], and those that wait for their land. TIDY: what is
    superseded or withdrawn is put aside."""
    shown, waiting, aside_ = sorted_out()
    for path, e, folder, why in aside_ if tidy else ():
        aside(path, e, folder, why)
    out = []
    for n, (path, e, key) in enumerate(shown):
        if key and not (e.get("attributed") or {}).get("bisected"):
            a = moved_by(key, id_of(e))
            if e.get("attributed") != a:
                e["attributed"] = a
                if tidy:
                    _keep(path, e)
        out.append((n + 1, path, e))
    return out, waiting


def drop(stage, why):
    """A stage given up: its lists put in withdrawn/, by name, with WHY."""
    stage = stage.replace("stage-", "")
    n = 0
    for _, path, e in pending():
        if stages_of(e) == [stage] and placed(e)[0] == "waits":
            aside(path, e, "withdrawn", why or f"Stage {stage} was given up")
            n += 1
    print(f"approvals: {n} lists of Stage {stage} put in withdrawn/")
    return 0


# ---------------------------------------------------------------- (Stage 631) a train's lists bisected on the runners

# each item (an experiment) verified against the record before, on the runners' build of one merge (no record written)
VERIFY = "native/build-core/chem_tool verify {item} --check bench/verify > $OUT/verify.txt 2>&1; echo $? > $OUT/code; true"
BEYOND = "A READING MOVED BEYOND ITS RESOLUTION"
SAID = {}  # commit -> the last lines its run on the runners said


def verdict(said, code):
    """A verify's output and exit code: True where a reading moved beyond its resolution of the record before, False
    where it held (the same, or within), None where it says neither (the build or the run failed)."""
    if BEYOND in said:
        return True
    if code in (0, 3) and re.search(r"^(golden|MOVED)\s", said, re.M):
        return False
    return None


def on_runners(commit, ids, old):
    """IDS verified on GitHub's runners at COMMIT, each against its record at OLD: {id: verdict()}. A worktree of
    COMMIT is made (its own tools/remote.py pushes it, the records before as edits), waited for, and removed."""
    work = tempfile.mkdtemp(prefix="bisect-", dir=os.path.join(root(), os.pardir))
    os.rmdir(work)
    if _git("worktree", "add", "-q", "--detach", work, commit) is None:
        return {i: None for i in ids}
    try:
        for i in ids:
            files = [f for f in (_git("ls-tree", "--name-only", old, "bench/verify/") or "").split()
                     if re.fullmatch(rf"bench/verify/{re.escape(i)}(\.readings|\.points)?\.jsonl", f)]
            if files:
                _git("checkout", old, "--", *files, cwd=work)
        done = subprocess.run([sys.executable, "-I", "tools/remote.py", "cmd", "--build", "chem_tool", "--items",
                               " ".join(ids), "--", VERIFY], cwd=work, capture_output=True, text=True)
        said = done.stdout + done.stderr
        SAID[commit] = said.strip().splitlines()[-3:]  # (a step with no verdict says why: its run, GitHub's answer)
        m = re.search(r"files in (\S+);", said)
        got = {}
        for i in ids:
            text, code = "", None
            for dirpath, _, names in os.walk(m.group(1)) if m else []:
                if os.path.basename(dirpath) == i and "verify.txt" in names:
                    with open(os.path.join(dirpath, "verify.txt")) as f:
                        text = f.read()
                    try:
                        with open(os.path.join(dirpath, "code")) as f:
                            code = int(f.read().strip() or "-1")
                    except (OSError, ValueError):
                        code = None
            got[i] = verdict(text, code)
        return got
    finally:
        subprocess.run(["git", "-C", repo(), "worktree", "remove", "--force", work], capture_output=True)


def bisect(which, run=on_runners, out=sys.stdout):
    """(Stage 631) The lists WHICH ("all", or numbers as list shows them) whose records a train made again after
    several merges: the merge that moved each found by a binary search over those merges, each step one run on the
    runners (RUN(commit, ids, old) -> {id: verdict}; the lists sharing a step's commit in one run). The last merge is
    known to move it (the records commit's code is its), the one before the first known to hold (main's record held)."""
    lists = view()[0]
    want = {n for n, _, _ in lists} if which.strip() == "all" else {int(x) for x in re.findall(r"\d+", which)}
    searches = []
    for n, path, e in lists:
        if n not in want:
            continue
        a, _ = judged(path, e)
        if a.get("state") == "landed" and len(a.get("stages", [])) > 1 and not a.get("bisected"):
            searches.append({"n": n, "path": path, "entry": e, "id": id_of(e), "stages": a["stages"], "old": a["old"],
                             "lo": -1, "hi": len(a["stages"]) - 1})
    if not searches:
        print("approvals: no list to bisect (each is one stage's, or bisected already)", file=out)
        return 0
    while True:
        open_ = [s for s in searches if s["hi"] - s["lo"] > 1 and not s.get("failed")]
        if not open_:
            break
        steps = {}
        for s in open_:
            mid = (s["lo"] + s["hi"]) // 2
            steps.setdefault((s["stages"][mid][0], s["old"]), []).append((s, mid))
        for (commit, old), those in steps.items():
            print(f"approvals: {', '.join(s['id'] for s, _ in those)} at {commit[:9]} on the runners", file=out, flush=True)
            got = run(commit, sorted({s["id"] for s, _ in those}), old)
            for s, mid in those:
                v = got.get(s["id"])
                if v is None:
                    s["failed"] = commit
                elif v:
                    s["hi"] = mid
                else:
                    s["lo"] = mid
    for s in searches:
        e, stage = s["entry"], s["stages"][s["hi"]][1]
        if s.get("failed"):
            print(f"[{s['n']}] {s['id']}: not found (its run at {s['failed'][:9]} said neither: "
                  f"{' / '.join(SAID.get(s['failed'], []))[-300:]}; `tools/remote.py wait RUN` fetches it later)", file=out)
            continue
        held = s["stages"][s["lo"]][1] if s["lo"] >= 0 else None
        e["attributed"] = {**e["attributed"], "bisected": True, "stages": [s["stages"][s["hi"]]],
                           "mover": f"Stage {stage} (bisected on the runners: its merge moved the record beyond its "
                                    "resolution" + (f", Stage {held}'s before it held" if held else "") + ")"}
        _keep(s["path"], e)
        print(f"[{s['n']}] {s['id']}: moved by Stage {stage}", file=out)
    return 0


def brief(path, entry):
    """(Stage 631) one list attributed and ranked, as lines (the inbox's evidence of a sign-off: tools/inbox.py)."""
    try:
        a, r = judged(path, entry)
    except (OSError, ValueError, KeyError):
        return entry.get("lines", [])[:20]
    return [f"moved by {a.get('mover')}"] + ([l.strip() for l in summary(r)] if r else entry.get("lines", [])[:20])


def show(out=sys.stdout, full=False, every=False):
    """(Stage 631) the lists, the one whose answer moved first, each attributed and its moves ranked. (Stage 1474) Those
    on main, one a move; EVERY: those of branches not landed too, unnumbered (nobody is asked about them yet)."""
    lists, waiting = view()
    if waiting:
        by = {}
        for _, e, stages in waiting:
            by.setdefault(f"Stage {stages}" if stages[:1].isdigit() else stages, []).append(id_of(e) or e.get("what"))
        print(f"approvals: {len(waiting)} more wait for their stage to land, not asked yet (ALL=1: which): "
              + "; ".join(f"{k} {len(v)}" for k, v in sorted(by.items(), key=lambda kv: -len(kv[1]))[:8])
              + (f"; {len(by) - 8} more" if len(by) > 8 else ""), file=out)
        for k, v in sorted(by.items()) if every else ():
            print(f"    {k}: {', '.join(sorted(v))}", file=out)
    if not lists:
        print("approvals: nothing waits for the user", file=out)
        return 0
    print(f"approvals: {len(lists)} lists of readings recorded beyond their instrument's resolution, the stages gone on "
          "(make approvals DONE=1,2 or DONE=all once looked at; one not taken: a fix-forward stage). Marks: * the "
          f"experiment's answer moved beyond its resolution (= within it), ! a notice newly fired, # past {BIG:g} of "
          "its resolution", file=out)
    judged_lists = []
    for n, path, e in lists:
        try:
            a, r = judged(path, e)
        except (OSError, ValueError, KeyError) as err:
            a, r = {"mover": f"not known ({err})"}, None
        judged_lists.append((n, e, a, r))
    for n, e, a, r in sorted(judged_lists, key=lambda t: rank_key(t[3]), reverse=True):
        when = time.strftime("%m-%d %H:%M", time.localtime(e.get("at", 0)))
        print(f"\n[{n}] {when} {id_of(e) or e.get('what')}: moved by {a.get('mover')}; listed by {e.get('who')} "
              f"({e.get('what')})", file=out)
        if r:
            for line in summary(r, full):
                print(line, file=out)
        else:
            for line in e.get("lines", []):
                print(f"    {line}", file=out)
    return 0


def done(which):
    """The lists WHICH ("all", or numbers as list shows them) moved to done/: taken by the user. (Stage 1474) Never one
    of a stage not landed: nobody was shown it."""
    lists = view()[0]
    want = {n for n, _, _ in lists} if which.strip() == "all" else {int(x) for x in re.findall(r"\d+", which)}
    os.makedirs(os.path.join(root(), "done"), exist_ok=True)
    moved = 0
    for n, path, e in lists:
        if n in want:
            key = placed(e)[1]
            if key:
                _keep(path, {**e, "key": list(key)})
            os.replace(path, os.path.join(root(), "done", os.path.basename(path)))
            moved += 1
    print(f"approvals: {moved} taken, {len(lists) - moved} wait")
    return 0


def view_key():
    d = os.path.join(root(), "pending")
    names = sorted(n for n in os.listdir(d) if n.endswith(".json")) if os.path.isdir(d) else []
    return hashlib.sha1("\n".join([(_git("rev-parse", main_ref()) or "").strip(), *names]).encode()).hexdigest() if names else ""


def count():
    """How many entries the user would see, worked out and kept for the banner."""
    key = view_key()
    n = len(sorted_out()[0]) if key else 0
    os.makedirs(root(), exist_ok=True)
    _keep(os.path.join(root(), "view.json"), {"key": key, "shown": n})
    return n


def banner(start=subprocess.Popen):
    """At every make, so it works nothing out itself: the number last kept, and where main or the lists have changed since,
    another process counts for the next make."""
    try:
        with open(os.path.join(root(), "view.json")) as f:
            was = json.load(f)
    except (OSError, ValueError):
        was = {}
    key, n = view_key(), was.get("shown", 0)
    if not key:
        return 0
    if key not in (was.get("key"), was.get("counting")):
        _keep(os.path.join(root(), "view.json"), {**was, "counting": key})  # (once for each change, not at each make)
        start([sys.executable, "-I", os.path.abspath(__file__), "count"], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
              stderr=subprocess.DEVNULL, start_new_session=True)
    if n:
        print(f"!! approvals: {n} list{'s' if n > 1 else ''} of readings recorded beyond their resolution wait for "
              "the user (make approvals)", file=sys.stderr)
    return 0


def self_test():
    global LATER
    with tempfile.TemporaryDirectory() as d:
        os.environ["CHEM_APPROVALS"], os.environ["CHEM_APPROVALS_REPO"] = d, d  # (no repository: each list's lines)
        verify_out = ("golden     ksp: digest for digest\n"
                      "MOVED      alum: yield 61.2 g (kept 60.1 g, resolution 0.1 g)\n"
                      "           its water 0.3 mL\n"
                      "           (kept: --approved, only after the user approved the change)\n"
                      "golden     rate: digest for digest\n")
        assert moved_of(verify_out) == ["MOVED      alum: yield 61.2 g (kept 60.1 g, resolution 0.1 g)",
                                        "           its water 0.3 mL"], moved_of(verify_out)
        assert listed("golden records", []) is None and pending() == []
        a = listed("golden records", moved_of(verify_out), who="stage-9")
        b = listed("golden records", moved_of(verify_out), who="stage-9")  # (the same, again: one list)
        assert a == b and [e["who"] for _, _, e in pending()] == ["stage-9"]
        time.sleep(0.01)
        listed("sessions", ["demo: 2 readings BEYOND"], who="the train of stage-9, stage-10")
        got = pending()
        assert [e["what"] for _, _, e in got] == ["golden records", "sessions"], got
        import io
        s = io.StringIO()
        show(s)
        assert "[1]" in s.getvalue() and "alum: yield" in s.getvalue() and "[2]" in s.getvalue(), s.getvalue()
        done("1")
        assert [e["what"] for _, _, e in pending()] == ["sessions"]
        listed("golden records", moved_of(verify_out), who="stage-9")  # (taken once: not listed again)
        assert [e["what"] for _, _, e in pending()] == ["sessions"]
        done("all")
        assert pending() == []
        del os.environ["CHEM_APPROVALS"], os.environ["CHEM_APPROVALS_REPO"]
    print("approvals: self-test ok")
    return 0


def self_test_631():
    """(Stage 631) a list ranked (the answer, a notice newly fired, a big move, the rest), attributed from a scratch
    repository's main (a land alone; a train's records after two merges, bisected; a branch not landed)."""
    import io
    def rec(*steps):
        return "".join(json.dumps({"do": f"step {k + 1}", "i": k, "readings": r}) + "\n" for k, r in enumerate(steps))
    old = rec({"water celsius": [20.0, 0.1], "bath ice s g": [40.0, 0.01], "flask pH": [7.0, 0.01]},
              {"water celsius": [10.0, 0.1], "bath ice s g": [30.0, 0.01], "warning 1 s": [50.0, 1.0],
               "report: the yield answer": [60.0, 0.1]})
    new = rec({"water celsius": [20.05, 0.1], "bath ice s g": [38.0, 0.01], "flask pH": [7.03, 0.01]},
              {"water celsius": [9.0, 0.1], "bath ice s g": [29.0, 0.01], "warning 1 s": [52.0, 1.0],
               "warning 2 s": [80.0, 1.0], "report: the yield answer": [61.5, 0.1]})
    tutorial = {"results": [{"label": "the water", "quantity": {"item": "water", "what": "celsius"}}]}
    r = ranked(old, new, measured_of(tutorial))
    assert [g["name"] for g in r["measured"]] == ["report: the yield answer", "water celsius"], r["measured"]
    assert r["measured"][1]["steps"] == 2 and abs(r["measured"][1]["x"] - 10.0) < 1e-6, r["measured"][1]
    assert [(f["level"], f["was"], f["now"], f["step"]) for f in r["fired"]] == [("warning", 1, 2, 1)], r["fired"]
    assert [g["name"] for g in r["big"]] == ["bath ice s g"] and r["big"][0]["x"] == 200.0, r["big"]
    assert [g["name"] for g in r["beyond_only"]] == ["flask pH"] and r["shifted"] == 2.0, r
    assert ranked(old, rec({}), measured_of(tutorial)) is None  # (commands differ in number: not to be compared)
    assert rank_key(r) == (1, 1, 1, 200.0) and rank_key(ranked(old, old)) == (0, 0, 0, 0.0)
    text = "\n".join(summary(r))
    assert "* report: the yield answer" in text and "! warnings 1 -> 2" in text and "# bath ice s g" in text \
        and "- flask pH" in text, text
    with tempfile.TemporaryDirectory() as d:
        repo_, lists = os.path.join(d, "repo"), os.path.join(d, "lists")
        os.environ["CHEM_APPROVALS"], os.environ["CHEM_APPROVALS_REPO"] = lists, repo_

        def g(*a):
            return subprocess.run(["git", "-C", repo_, *a], check=True, capture_output=True, text=True).stdout.strip()

        def put(text, msg):
            os.makedirs(os.path.join(repo_, "bench", "verify"), exist_ok=True)
            with open(os.path.join(repo_, "bench", "verify", "x.readings.jsonl"), "w") as f:
                f.write(text)
            g("add", "-A")
            g("commit", "-q", "-m", msg)

        def merge(branch, msg, record=None):
            g("checkout", "-q", "-b", branch)
            with open(os.path.join(repo_, branch), "w") as f:
                f.write(branch)
            g("add", "-A")
            g("commit", "-q", "-m", f"{branch}: its change")
            if record:
                put(record, f"{branch}: x's record made again")
            head = g("rev-parse", "HEAD")
            g("checkout", "-q", "main")
            g("merge", "-q", "--no-ff", "-m", msg, branch)
            return head
        os.makedirs(repo_)
        g("init", "-q", "-b", "main")
        g("config", "user.email", "t@t")
        g("config", "user.name", "t")
        put(old, "the record")
        one = merge("stage-1", "Merge Stage 1: x moves", record=new)
        merge("stage-2", "Merge Stage 2: y")
        train_head = merge("stage-3", "Merge Stage 3: z")
        put(rec({"water celsius": [20.0, 0.1], "bath ice s g": [41.0, 0.01], "flask pH": [7.0, 0.01]},
                {"water celsius": [9.0, 0.1], "bath ice s g": [29.0, 0.01], "warning 1 s": [52.0, 1.0],
                 "warning 2 s": [80.0, 1.0], "report: the yield answer": [61.5, 0.1]}), "The train: x's records")
        g("checkout", "-q", "-b", "stage-4")
        put(old, "stage-4: x's record made again")
        g("checkout", "-q", "main")
        a = attributed({"what": "golden records (x) made again", "head": one[:9], "branch": "stage-1"})
        assert a["state"] == "landed" and [s for _, s in a["stages"]] == ["1"] and "Stage 1 (its land" in a["mover"], a
        b = attributed({"what": "golden records (x) made again on the merged build", "head": train_head[:9],
                        "branch": "(detached)"})
        assert b["state"] == "landed" and [s for _, s in b["stages"]] == ["2", "3"] and "one of Stages 2, 3" in b["mover"], b
        c = attributed({"what": "golden records (x) made again", "head": g("rev-parse", "stage-4~1")[:9],
                        "branch": "stage-4"})
        assert c["state"] == "branch" and "stage-4's own build" in c["mover"], c
        assert attributed({"id": "x", "head": "0" * 9, "branch": "gone"})["state"] == "unknown"
        listed("golden records (x) made again on the merged build", ["MOVED x: ..."], who="the train of stage-2, stage-3",
               cwd=repo_)
        path = pending()[0][1]
        with open(path) as f:
            e = json.load(f)
        e["head"] = train_head[:9]
        _keep(path, e)
        asked = []

        def run(commit, ids, old_rev):
            asked.append((commit, ids, old_rev))
            return {i: commit == g("rev-parse", "main~1") for i in ids}  # (stage 3's merge moves it, stage 2's held)
        s = io.StringIO()
        bisect("all", run=run, out=s)
        assert [c for c, _, _ in asked] == [g("rev-parse", "main~2")] and asked[0][1] == ["x"], asked
        with open(path) as f:
            e = json.load(f)
        assert e["attributed"]["bisected"] and "Stage 3 (bisected" in e["attributed"]["mover"] \
            and "Stage 2's before it held" in e["attributed"]["mover"], e["attributed"]
        s = io.StringIO()
        show(s)
        assert "moved by Stage 3 (bisected" in s.getvalue() and "# bath ice s g" in s.getvalue(), s.getvalue()
        bisect("all", run=lambda *a: 1 / 0, out=io.StringIO())  # (bisected once: not again)
        del os.environ["CHEM_APPROVALS"], os.environ["CHEM_APPROVALS_REPO"]
    assert verdict("MOVED      x: A READING MOVED BEYOND ITS RESOLUTION (2 ...)", 1) is True
    assert verdict("golden     x: the same, digest for digest\n", 0) is False
    assert verdict("MOVED      x: a digest moved, every reading within\n", 3) is False
    assert verdict("chem_tool: not built", 127) is None and verdict("", None) is None
    print("approvals: self-test 631 ok")


def self_test_1474():
    """(Stage 1474) what the user sees: one entry a move of main's record, under the stage whose land moved it; a branch's
    lists wait for its land; an older record a merge brought back is no move; nothing is deleted."""
    import contextlib
    import io

    def rec(*values):
        return "".join(json.dumps({"do": f"s{k}", "i": k, "readings": {"water celsius": [v, 0.1]}}) + "\n" for k, v in enumerate(values))
    a, b, c = rec(20.0, 30.0), rec(20.0, 35.0), rec(20.0, 41.0)
    with tempfile.TemporaryDirectory() as d:
        repo_, lists = os.path.join(d, "repo"), os.path.join(d, "lists")
        os.environ["CHEM_APPROVALS"], os.environ["CHEM_APPROVALS_REPO"] = lists, repo_
        clock = [int(time.time()) - 5000]

        def g(*args):
            clock[0] += 10
            at = {"GIT_AUTHOR_DATE": f"{clock[0]} +0000", "GIT_COMMITTER_DATE": f"{clock[0]} +0000"}
            return subprocess.run(["git", "-C", repo_, *args], check=True, capture_output=True, text=True,
                                  env={**os.environ, **at}).stdout.strip()

        def put(msg, **records):
            os.makedirs(os.path.join(repo_, "bench", "verify"), exist_ok=True)
            for name, text in records.items():
                with open(os.path.join(repo_, "bench", "verify", f"{name}.readings.jsonl"), "w") as f:
                    f.write(text)
            g("add", "-A")
            g("commit", "-q", "--allow-empty", "-m", msg)

        def list_(who, eid, note):
            clock[0] += 10
            with contextlib.redirect_stderr(io.StringIO()):
                path = listed(f"golden records ({eid}) made again", [f"MOVED      {eid}: {note}"], who=who, cwd=repo_)
            with open(path) as f:
                e = json.load(f)
            e["at"] = clock[0]
            _keep(path, e)
            return os.path.basename(path)

        def fresh():
            for kept in (_LINE, _HEADS, _MOVES, _REF):
                kept.clear()

        def seen():
            fresh()
            out = io.StringIO()
            show(out, every=True)
            shown, waiting = view()
            return out.getvalue(), [os.path.basename(p) for _, p, _ in shown], [os.path.basename(p) for p, _, _ in waiting]

        def held(folder):
            at = os.path.join(lists, folder)
            return set(os.listdir(at)) if os.path.isdir(at) else set()
        os.makedirs(repo_)
        g("init", "-q", "-b", "main")
        g("config", "user.email", "t@t")
        g("config", "user.name", "t")
        put("the records", x=a, y=a, z=a)
        # stage 1 makes x again twice, stage 2 records the same move, stage 7 is given up
        g("checkout", "-q", "-b", "stage-1")
        put("stage 1: its code")
        early = list_("stage-1", "x", "44.6 -> 54.9, a build that never landed")
        late = list_("stage-1", "x", "30 -> 35")
        still = list_("stage-1", "z", "30 -> 30.4, which its last build took back")
        put("stage 1: x", x=b)
        g("checkout", "-q", "-b", "stage-2", "main")
        put("stage 2: its code")
        twin = list_("stage-2", "x", "30 -> 35, main's own")
        g("checkout", "-q", "-b", "stage-7", "main")
        put("stage 7: its code")
        gone = list_("stage-7", "y", "30 -> 99")
        g("checkout", "-q", "main")
        text, shown, waiting = seen()
        assert shown == [] and set(waiting) == {late, still, twin, gone} and held("superseded") == {early}, (text, shown, waiting)
        assert "nothing waits for the user" in text and "4 more wait for their stage" in text and "Stage 1: x, z" in text, text
        with contextlib.redirect_stdout(io.StringIO()):
            done("all")
        assert held("done") == set() and len(pending()) == 4  # (nobody was shown them: not taken)
        # both land; then a merge brings the old x back, and its train makes the newer again: no move
        g("merge", "-q", "--no-ff", "-m", "Merge Stage 1: x", "stage-1")
        g("merge", "-q", "--no-ff", "-m", "Merge Stage 2: its own", "stage-2")
        g("checkout", "-q", "-b", "stage-3", "main~2")
        put("stage 3: its code")
        old = list_("stage-3", "x", "35 -> 30")
        g("checkout", "-q", "main")
        g("merge", "-q", "--no-ff", "--no-commit", "stage-3")
        put("Merge Stage 3: an older x with it", x=rec(20.0, 30.01))
        put("The train: x's records", x=rec(20.01, 35.0))
        text, shown, waiting = seen()
        assert shown == [late] and waiting == [gone], (text, shown, waiting)
        assert "moved by Stage 1 (its land" in text and "30 -> 35" in " ".join(text.split()), text
        assert held("superseded") == {early, still, twin, old}, held("superseded")
        with open(os.path.join(lists, "superseded", still)) as f:
            assert "main's record of z did not move with Stage 1" in json.load(f)["aside"]
        # taken once: another list of the same move is not asked again; the next move is
        with contextlib.redirect_stdout(io.StringIO()):
            done("1")
        again = list_("stage-2, on the train", "x", "30 -> 35, once more")
        with open(os.path.join(lists, "pending", again)) as f:
            e = json.load(f)
        _keep(os.path.join(lists, "pending", again), {**e, "head": g("rev-parse", "stage-2"), "branch": "(detached)"})
        g("checkout", "-q", "-b", "stage-4", "main")
        put("stage 4: its code")
        fourth = list_("stage-4", "x", "35 -> 41")
        put("stage 4: x", x=c)
        g("checkout", "-q", "main")
        g("merge", "-q", "--no-ff", "-m", "Merge Stage 4: x", "stage-4")
        text, shown, _ = seen()
        assert shown == [fourth] and again in held("superseded") and "35 -> 41" in " ".join(text.split()), (text, shown)
        # a stage given up by name; a branch gone; one whose stage nobody can name is shown
        five = [list_("stage-5", "y", "1"), list_("stage-6", "y", "2")]
        for n in (5, 6):
            g("branch", f"stage-{n}")
        for name, n in zip(five, (5, 6)):
            p = os.path.join(lists, "pending", name)
            with open(p) as f:
                e = json.load(f)
            _keep(p, {**e, "branch": f"stage-{n}"})
        fresh()
        with contextlib.redirect_stdout(io.StringIO()):
            drop("stage-5", "given up")
        g("branch", "-D", "stage-6")
        nobody = list_("a trial", "y", "3")
        text, shown, waiting = seen()
        assert held("withdrawn") == set(five) and set(shown) == {fourth, nobody} and waiting == [gone], (text, shown, waiting)
        everything = held("pending") | held("superseded") | held("withdrawn") | held("done")
        assert everything >= {early, late, still, twin, old, again, fourth, gone, nobody, *five}  # (nothing deleted)
        # a stage another's land brought whole: its list is the user's, not left waiting; one put in done/ by hand is taken
        g("checkout", "-q", "-b", "stage-8", "main")
        put("stage 8: its code", w=a)
        g("checkout", "-q", "main")
        g("merge", "-q", "--no-ff", "-m", "Merge Stage 11: w", "stage-8")
        g("checkout", "-q", "stage-8")
        put("stage 8: w", w=b)
        g("checkout", "-q", "-b", "stage-9")
        put("stage 9: on stage 8")
        g("checkout", "-q", "stage-8")
        inside = list_("stage-8", "w", "30 -> 35")
        with open(os.path.join(lists, "pending", inside)) as f:
            e = json.load(f)
        _keep(os.path.join(lists, "pending", inside), {**e, "head": "0" * 9})  # (its branch made again since)
        g("checkout", "-q", "main")
        assert inside in seen()[2]
        g("merge", "-q", "--no-ff", "-m", "Merge Stage 9: with stage 8", "stage-9")
        text, shown, waiting = seen()
        assert inside in shown and "moved by Stage 9 (its land" in text, (text, shown, waiting)
        os.replace(os.path.join(lists, "pending", inside), os.path.join(lists, "done", inside))
        nine = list_("stage-9, on the train", "w", "30 -> 35, its train's")
        with open(os.path.join(lists, "pending", nine)) as f:
            e = json.load(f)
        _keep(os.path.join(lists, "pending", nine), {**e, "head": g("rev-parse", "stage-9"), "branch": "(detached)"})
        assert nine not in seen()[1] and nine in held("superseded")
        # a trial's branch, never landed: not the user's; withdrawn once it is gone
        g("checkout", "-q", "-b", "try-1-2")
        put("a trial: its code")
        trial = list_("try-1-2", "y", "4")
        g("checkout", "-q", "main")
        text, shown, waiting = seen()
        assert trial in waiting and trial not in shown and "    try-1-2: y" in text, (text, shown, waiting)
        g("branch", "-D", "try-1-2")
        assert trial not in seen()[1] and trial in held("withdrawn")
        # the banner works nothing out: the last number, and one count started for each change
        started = []
        said = io.StringIO()
        with contextlib.redirect_stderr(said):
            banner(start=lambda *a, **k: started.append(a[0][-1]))
            banner(start=lambda *a, **k: started.append(a[0][-1]))
        assert started == ["count"] and said.getvalue() == "", (started, said.getvalue())
        assert count() == 2
        with contextlib.redirect_stderr(said):
            banner(start=lambda *a, **k: started.append(a[0][-1]))
        assert started == ["count"] and "2 lists" in said.getvalue(), (started, said.getvalue())
        del os.environ["CHEM_APPROVALS"], os.environ["CHEM_APPROVALS_REPO"]
        fresh()
    print("approvals: self-test 1474 ok")


def main(argv):
    if argv[:1] == ["--self-test"]:
        self_test()
        self_test_631()
        self_test_1474()
        return 0
    if argv[:1] == ["list"] or not argv:
        return show(full="--full" in argv, every="--all" in argv)
    if argv[:1] == ["drop"] and len(argv) > 1:
        return drop(argv[1], " ".join(argv[2:]))
    if argv[:1] == ["bisect"] and len(argv) > 1:
        return bisect(",".join(argv[1:]))
    if argv[:1] == ["done"] and len(argv) > 1:
        return done(",".join(argv[1:]))
    if argv[:1] == ["count"]:
        print(f"approvals: {count()} for the user")
        return 0
    if argv[:1] == ["banner"]:
        try:
            return banner()
        except OSError:
            return 0
    if argv[:1] == ["add"] and len(argv) > 1:
        listed(argv[1], sys.stdin.read().splitlines(), who=argv[2] if len(argv) > 2 else None)
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
