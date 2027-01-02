#!/usr/bin/env python3
"""Landing a stage (Stage 118, docs/WORKFLOW.md, "Landing"): from the user's sign-off to main in minutes.

  land.py check              # what merging main in would leave: conflicts, goldens to re-record (nothing changed)
  land.py pre                # main merged into a scratch copy of the branch and its fast tier run (in the background,
                             #   while the user tests): .claude/worktrees/<worktree>.land
  land.py land [--no-push]   # at the sign-off: the pre-land's merge if main has not moved since (else made again),
                             #   the stage's version, then main; the full verification follows (tools/verify_main.py)
  land.py status             # the pre-land's state
  land.py refresh            # (Stage 119; make land starts it) every other branch's pre-land made again on main's new
                             #   tip, one at a time, so a sign-off after another stage landed still lands in seconds
  land.py results < RUN      # a session's measured results from its printed run (bench/sessions/NAME.results.txt)

The fast tier is what a land passes (the user's rule, 2026-11-29): the commit gate on the merged tree (`LEVEL=commit
./gates.sh`, its result cache rerunning only what the merge changed). The long tier and the sanitizers' full run are
the verification's, on main, after (tools/verify_main.py: a failure is made plain, not reverted).

The stage's entry in CHANGELOG.md is headed `## Unreleased (DATE, Stage N; ...)` on its branch; landing gives it its
version (0.N.0 when N is past main's, else main's next patch: a stage numbered below one already landed) and writes
GAME_SPEC.md's Version line. An entry headed `## Stage N (...; GAME_SPEC stays ...)` changes no version.
A stage lands only with its sign-off: a commit `Stage N: signed off by the user` on the branch, or (Stage 600) `Stage N:
signed off by the inbox, on the user's behalf (DATE; inbox request R)` where the inbox signed request R for that stage
and branch (tools/inbox.py, Stage 599).

(Stage 119) A pre-land is kept current: one that finds main moved while it ran merges the new main and runs again
(PRE_ROUNDS times at most), and each land starts `refresh` in the background, which makes every other branch's pre-land
again on the new main (a branch with a pre-land is waiting for its sign-off): the pre-land a land reuses is always on
main's tip, and a land stays at seconds when another stage landed meanwhile (2026-11-30: a pre-land on a main that had
just moved took 509 s, the merged tree compiled and 796 entries run again under a load of 38).

(Stage 192) CI in shadow (LAND_CI=shadow, the default; docs/WORKFLOW.md "CI"): each pre-land also pushes its merge to
land/<branch>, where GitHub's runners run the full release gate on it (.github/workflows/preland.yml); the local fast
tier still decides the land, and each verdict goes in a log (ci_shadow.jsonl, beside the pre-lands' states) that
`tools/ci.py compare` holds beside CI's. A refresh pushes only while CI's queue is short (LAND_CI_QUEUE_MOST, 3 runs).
LAND_CI=0: nothing pushed.

(Stage 193) A land waits for CI (LAND_CI=1, the default): a pre-land runs the local fast tier on its merge, pushes it to
land/<branch> and waits for CI's full gate there (LAND_CI_WAIT_S, 90 minutes at most); `make land` lands only a merge
CI passed, or one whose tree differs from a merge CI passed only by the stage's CHANGELOG entry and TDD doc (a
sign-off: no second run). A refresh (no one waits on it) pushes and does not wait; the land waits for that run then.
The wait is before the landing lock: other lands go on meanwhile, and a land whose main moved is made again.
LAND_CI=shadow: Stage 192's (CI beside the local tier, the local one decides); LAND_CI=0: the local fast tier alone,
nothing pushed (GitHub unreachable; the user's call).
"""
import argparse
import contextlib
import fcntl
import glob
import hashlib
import io
import json
import os
import re
import signal
import subprocess
import sys
import tempfile
import threading
import time
from concurrent.futures import ThreadPoolExecutor

if os.path.dirname(os.path.abspath(__file__)) not in sys.path:  # (Stage 597: approvals; -I leaves the tools out)
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def cache_dir():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    # (Stage 276) LAND_STATE_DIR: the states and queue of a dry run (a train on a main of its own), apart from the real
    d = os.environ.get("LAND_STATE_DIR") or os.path.join(base, "chem-game-v2", "land")
    os.makedirs(d, exist_ok=True)
    return d


MARKS = ("CHEM_GOLDEN_MARK", "CHEM_BUDGET_MARK", "CHEM_RECORDS_MARK")


def git(*args, cwd=ROOT, check=True, env=None):
    if env is None and "merge-tree" in args:
        # (Stage 1479) a merge tried and never made leaves no mark in the git directory, whoever asks: the drivers' marks
        # go to a file thrown away (the train's merges_nothing had left the main checkout 270 lines to "make again")
        with tempfile.TemporaryDirectory() as d:
            return git(*args, cwd=cwd, check=check, env=dict(os.environ, **{m: os.path.join(d, m) for m in MARKS}))
    r = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True, env=env)
    if check and r.returncode != 0:
        raise SystemExit(f"land: git {' '.join(args)}: {r.stderr.strip() or r.stdout.strip()}")
    return r


def out(*args, cwd=ROOT):
    return git(*args, cwd=cwd).stdout.strip()


def branch():
    b = out("rev-parse", "--abbrev-ref", "HEAD")
    if b in ("HEAD", "main"):
        raise SystemExit("land: run from a stage's branch (not main, not a detached head)")
    return b


def stage_of(b):
    m = re.search(r"(\d+)", b)
    return int(m.group(1)) if m else None


def worktrees():
    """{branch: path} of every worktree with a branch checked out; and the main checkout's path."""
    text = out("worktree", "list", "--porcelain")
    trees, path, primary = {}, None, None
    for line in text.splitlines():
        if line.startswith("worktree "):
            path = line[9:]
            primary = primary or path
        elif line.startswith("branch refs/heads/"):
            trees[line[18:]] = path
    return trees, primary


def in_use(path):
    """A process works in PATH (its current directory inside it): a live session's, a running gate's (lsof)."""
    try:
        r = subprocess.run(["lsof", "-a", "-d", "cwd", "-Fn"], capture_output=True, text=True)
    except OSError:  # (no lsof: a runner's; nothing there is a session's)
        return False
    path = path.rstrip("/")
    return any(l[1:] == path or l[1:].startswith(path + "/") for l in r.stdout.splitlines() if l.startswith("n"))


def advance(b, new, old, trees=None, cwd=ROOT):
    """(Stage 292) Branch B moved from OLD to NEW by a land (main merged into it and its version, on the train), and
    its worktree with it: the files brought along by a fast-forward, not the ref alone. A ref moved alone left the
    landed tree's files at the sign-off, so it showed main's changes as its own (`commit -a` there undid main's
    version lines, or worse). Where the move would overwrite the tree's own changes, git refuses and the branch stays
    at OLD (the remote has NEW). Returns 'tree', 'ref' (no worktree has B), 'moved on' (B is no longer at OLD) or
    'kept: ...' (why it stayed)."""
    r = git("rev-parse", "-q", "--verify", f"refs/heads/{b}", cwd=cwd, check=False)
    if r.stdout.strip() != old:
        return "moved on"
    path = (worktrees()[0] if trees is None else trees).get(b)
    if not path:
        git("update-ref", f"refs/heads/{b}", new, old, cwd=cwd, check=False)
        return "ref"
    r = git("merge", "--ff-only", "-q", new, cwd=path, check=False)
    if r.returncode == 0:
        return "tree"
    return "kept: " + (r.stderr.strip() or r.stdout.strip()).splitlines()[-1][-200:]


def drop_scratch(b, s=None, cwd=ROOT):
    """(Stage 292) A landed branch's pre-land tree (<worktree>.land, Stage 119) removed: it is never used again, and a
    hundred of them were left (2026-12-07: 431 GB of worktrees). Not one a process works in. Returns its path, or None."""
    s = load_state(b) if s is None else s
    scratch = s.get("scratch") or ""
    if not scratch.endswith(".land") or not os.path.isdir(scratch) or in_use(scratch):
        return None
    if git("worktree", "remove", "--force", scratch, cwd=cwd, check=False).returncode != 0:
        return None
    return scratch


def state_path(b):
    return os.path.join(cache_dir(), re.sub(r"[^\w.-]", "_", b) + ".json")


def load_state(b):
    try:
        return json.load(open(state_path(b)))
    except (OSError, ValueError):
        return {}


def save_state(b, s):
    tmp = state_path(b) + f".{os.getpid()}"
    with open(tmp, "w") as f:
        json.dump(s, f, indent=1, sort_keys=True)
    os.replace(tmp, state_path(b))


def attrs(cwd=ROOT, rev="main"):
    """Where a merge reads its attributes: (Stage 359) main's .gitattributes (REV's: main, or a train's tip), whatever
    the branch's own: main's rules are the newest and its drivers the ones registered, so a branch from before a new
    driver merges by it too (Stage 118: a branch from before the drivers); [] when it has none."""
    if git("cat-file", "-e", f"{rev}:.gitattributes", cwd=cwd, check=False).returncode == 0:
        return [f"--attr-source={rev}"]
    return []


def check(args):
    """What merging main in would leave, by git's merge-tree with the repository's drivers and main's attributes."""
    mark = os.path.join(cache_dir(), f"check_marks.{os.getpid()}")
    # (Stage 417) every merge driver's mark in a scratch file: the records' (Stage 359) and the budgets' (Stage 358)
    # wrote theirs into the worktree's git directory, and its next gate failed "goldens" on a merge never made (316,
    # 2026-12-12 11:22)
    marks = {k: f"{mark}.{k}" for k in ("golden", "budget", "records")}
    env = dict(os.environ, CHEM_GOLDEN_MARK=marks["golden"], CHEM_BUDGET_MARK=marks["budget"],
               CHEM_RECORDS_MARK=marks["records"])
    behind = out("rev-list", "--count", "HEAD..main")
    r = git(*attrs(), "merge-tree", "--write-tree", "--name-only", "--no-messages", "main", "HEAD",
            check=False, env=env)
    lines = r.stdout.split("\n")
    conflicted = [l for l in lines[1:] if l.strip()] if r.returncode == 1 else []
    said = {}
    for k, f in marks.items():
        said[k] = open(f).read().splitlines() if os.path.exists(f) else []
        if os.path.exists(f):
            os.unlink(f)
    goldens = sorted({w for l in said["golden"] for w in l.split()})
    remakes = sorted({l.split()[-1] for l in said["records"] if l.strip()})  # (a line a file and experiment)
    # (the scene file's size assert: two stages that each grew the scene both edit its number, and git keeps one side's
    # silently; the merged build fails to compile, which is right, and here it is named first)
    both = set(out("diff", "--name-only", f"{out('merge-base', 'HEAD', 'main')}..main").split()) & set(
        out("diff", "--name-only", f"{out('merge-base', 'HEAD', 'main')}..HEAD").split())
    hints = []
    if any(f.endswith("optics_scene.hpp") for f in both):
        hints.append("both sides changed lab/optics_scene.hpp: tests/support/scene_file.hpp's static_assert on the "
                     "scene's size holds one side's number; set it to the merged size")
    print(f"land check: {behind} commits on main to merge; "
          + (f"{len(conflicted)} files would conflict: {', '.join(conflicted)}" if conflicted else "no conflict")
          + (f"; goldens to re-record on the merged build: {', '.join(goldens)}" if goldens else "")
          + (f"; records to make again on the merged build (make remake): {len(remakes)} experiments" if remakes else ""))
    for h in hints:
        print(f"   {h}")
    # (Stage 357) and with the branches queued (each as the train would merge it: onto main and those before it)
    found = []
    try:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import train
        b = out("rev-parse", "--abbrev-ref", "HEAD")
        with train.Queue() as q:
            ahead = [it for it in q.items if it["branch"] != b]
        if ahead:
            _, found = queue_conflicts(out("rev-parse", "HEAD"), out("rev-parse", MAIN), ahead)
            print(f"land check: with the {len(ahead)} branches queued: "
                  + ("; ".join(f"{o} in {', '.join(f[:6])}" for o, f in found) if found else "no conflict"))
    except (ImportError, OSError, SystemExit) as e:
        print(f"land check: the queue not read ({e})")
    return 1 if conflicted or found else 0


PRE_ROUNDS = int(os.environ.get("LAND_PRE_ROUNDS", "3"))
# (Stage 120) what a pre-land merges: main (LAND_MAIN another ref only to measure a land on a main that moved)
MAIN = os.environ.get("LAND_MAIN", "main")


def pre(args, rounds=None):
    """Main merged into a scratch copy of the branch, and the fast tier on it; again if main moved meanwhile (Stage
    285: not under the train, which gates what lands on the main it lands on: a merge with the new main checked)."""
    rounds = (PRE_ROUNDS if LAND_TRAIN != "1" else 1) if rounds is None else rounds
    rc = pre_once(args)
    while rc == 0 and rounds > 1 and load_state(branch()).get("main_tip") != out("rev-parse", MAIN):
        rounds -= 1
        print("land pre: main moved while it ran: again on main's new tip")
        rc = pre_once(argparse.Namespace(**{**vars(args), "force": False}))
    if rc == 0 and LAND_TRAIN == "1":
        moved_on(branch())
    return rc


def merge_conflicts(tip, onto, cwd=ROOT):
    """(Stage 285) The files a merge of TIP and ONTO would leave in conflict ([] for a clean merge), without a
    worktree: git merge-tree."""
    mark = os.path.join(cache_dir(), f"conflict_marks.{os.getpid()}")
    # (Stage 417) a probe's marks in a scratch file, as land-check's: never the checkout's git directory
    env = dict(os.environ, CHEM_GOLDEN_MARK=mark, CHEM_BUDGET_MARK=mark, CHEM_RECORDS_MARK=mark)
    r = git("merge-tree", "--write-tree", "--name-only", "--no-messages", tip, onto, cwd=cwd, check=False, env=env)
    if os.path.exists(mark):
        os.unlink(mark)
    if r.returncode == 0:
        return []
    lines = r.stdout.split("\n")[1:]
    return [l for l in lines if l.strip()] or ["(the merge failed)"]


def merged_probe(base, other, cwd=ROOT, env=None):
    """(Stage 357) BASE and OTHER merged without a worktree, by the repository's drivers: (the merge's commit, []) where
    it is clean (a commit no ref names: a probe), else (None, the files in conflict)."""
    r = git(*attrs(cwd, base), "merge-tree", "--write-tree", "--name-only", "--no-messages", base, other, cwd=cwd,
            check=False, env=env)
    if r.returncode != 0:
        lines = r.stdout.split("\n")[1:]
        return None, [l for l in lines if l.strip()] or ["(the merge failed)"]
    tree = r.stdout.split("\n")[0].strip()
    c = git("commit-tree", tree, "-p", base, "-p", other, "-m", "a probe of the train's merge (Stage 357)", cwd=cwd,
            check=False)
    return (c.stdout.strip() or None), []


def queue_conflicts(tip, main_tip, ahead, cwd=ROOT):
    """(Stage 357) What the train would meet when it merges TIP: the files in conflict with main, and with each branch
    queued AHEAD of it ([{branch, tip}] in the queue's order), merged as the train merges them (each onto main and
    the ones before it; one that conflicts with those is left out, as the train leaves it out). Returns (main's files,
    [(branch, its files)]): the files new to the merge with that branch. A merge's goldens are marked in a scratch
    file, never the worktree's (CHEM_GOLDEN_MARK, CHEM_BUDGET_MARK, CHEM_RECORDS_MARK)."""
    mark = os.path.join(cache_dir(), f"queue_marks.{os.getpid()}")
    env = dict(os.environ, CHEM_GOLDEN_MARK=mark, CHEM_BUDGET_MARK=mark,  # (Stage 358's budget driver marks too)
               CHEM_RECORDS_MARK=mark)  # (and Stage 359's records driver)
    try:
        _, with_main = merged_probe(main_tip, tip, cwd, env)
        base, before, found = main_tip, set(with_main), []
        for e in ahead:
            c, _ = merged_probe(base, e["tip"], cwd, env)
            if not c:
                continue  # (the train leaves it out: it is not what this branch merges onto)
            _, files = merged_probe(c, tip, cwd, env)
            new = [f for f in files if f not in before]
            if new:
                found.append((e["branch"], new))
            base, before = c, before | set(files)
        return with_main, found
    finally:
        if os.path.exists(mark):
            os.unlink(mark)


def conflicts_said(b, with_main, found):
    """(Stage 357) The lines make land prints for a branch that would conflict: what, with whom, what to do."""
    lines = []
    if with_main:
        lines.append(f"land: {b} conflicts with main in {', '.join(with_main[:8])}: merge main, then make land again")
    for other, files in found:
        lines.append(f"land: {b} conflicts with {other}, queued ahead of it, in {', '.join(files[:8])}: the train would "
                     f"leave {b} out once {other} lands. Wait for it to land, merge main, then make land again "
                     "(the sign-off stands)")
    return lines


def tip_of(b):
    """A branch's (or commit's) tip: this machine's branch, else origin's; None where there is none."""
    for ref in (f"refs/heads/{b}", f"refs/remotes/origin/{b}", b):
        r = git("rev-parse", "--verify", "-q", ref + "^{commit}", check=False)
        if r.returncode == 0:
            return r.stdout.strip()
    return None


def merges_said(b, tip, main_tip, others, cwd=ROOT):
    """(Stage 1479) What a merge of B at TIP would leave in conflict: (whether any, the lines to print)."""
    with_main, found = queue_conflicts(tip, main_tip, others, cwd)
    lines = [f"conflicts: {b} ({tip[:9]}) with main ({main_tip[:9]}): " + (", ".join(with_main) or "none")]
    clashes = dict(found)
    for o in others:
        _, own = merged_probe(main_tip, o["tip"], cwd)
        lines.append(f"  and with {o['branch']} ({o['tip'][:9]}), merged into main before it: "
                     + (f"not tried, it conflicts with main itself in {', '.join(own)}" if own
                        else ", ".join(clashes.get(o["branch"], [])) or "none more"))
    return bool(with_main or found or any("not tried" in l for l in lines)), lines


# (Stage 1516) the drivers that write a file of their own making (goldens, budgets, records, tables, the changelog):
# their merge is held by its own checks, not by the lines each side added
MERGES_DEEPEN = int(os.environ.get("MERGES_DEEPEN", "500") or 500)  # (Stage 1516) commits a shallow checkout fetches
WRITES_ITS_OWN = ("tables", "golden", "keep", "budget", "records", "pending", "changelog")


def net_lines(a, b, path, cwd=ROOT):
    """{line: lines added less lines taken} from A to B in PATH."""
    out = {}
    for l in git("diff", "-U0", "--no-color", a, b, "--", path, cwd=cwd, check=False).stdout.split("\n"):
        if l.startswith("+") and not l.startswith("+++"):
            out[l[1:]] = out.get(l[1:], 0) + 1
        elif l.startswith("-") and not l.startswith("---"):
            out[l[1:]] = out.get(l[1:], 0) - 1
    return out


def added_blocks(a, b, path, cwd=ROOT):
    """The runs of lines added from A to B in PATH, each a list, and {line: lines taken}."""
    blocks, taken, run = [], {}, []
    for l in git("diff", "-U0", "--no-color", a, b, "--", path, cwd=cwd, check=False).stdout.split("\n") + [""]:
        if l.startswith("+") and not l.startswith("+++"):
            run.append(l[1:])
            continue
        if run:
            blocks.append(run)
            run = []
        if l.startswith("-") and not l.startswith("---"):
            taken[l[1:]] = taken.get(l[1:], 0) + 1
    return blocks, taken


def owed_lines(blocks, taken, other):
    """{line: count} a merge owes of one side's BLOCKS (less the lines that side TAKEN): every block's lines, but for a
    block the other side's file (OTHER, its lines) holds whole already (both took it: a criss-cross of merges, the
    same stage merged into each), which the merge holds once."""
    import merge_added  # (the driver's own rule, merge_added.holds: a lone closing line or blank is never held)
    owed = {}
    for b in blocks:
        if any(not merge_added.says_nothing(l) for l in b) and merge_added.runs_in(b, other):
            continue
        for l in b:
            owed[l] = owed.get(l, 0) + 1
    return {l: n - taken.get(l, 0) for l, n in owed.items() if n - taken.get(l, 0) > 0}


def merge_losses(m, cwd=ROOT):
    """(Stage 1516, ledger Q-21) The lines a merge commit M lost without a conflict: for each file both its parents
    changed that merges again with no conflict and no driver of its own making, and that M holds as that merge writes
    it (a file written by hand is its author's choice: a stacked branch's older copy of a stage dropped), each side's
    added lines (less those the
    other side added whole too) must be in M's diff against the other side. [(path, side, line)]: 1475's merge with main kept
    one `endforeach()` of two (tools/merge_added.py dropped theirs, being in ours' block) and CMake failed.
    None where it cannot be read: its parents have no common base in the history at hand (a shallow one)."""
    parents = git("rev-list", "--parents", "-n", "1", m, cwd=cwd).stdout.split()[1:]
    if len(parents) != 2:
        return []
    p, q = parents
    # the base git's merge used: a criss-cross of merges has more than one, merged into one first (git's virtual base);
    # one whose merge conflicts cannot be judged
    bases = git("merge-base", "--all", p, q, cwd=cwd, check=False).stdout.split()
    if not bases:
        return None
    base = bases[0]
    for other_base in bases[1:]:
        base, _ = merged_probe(base, other_base, cwd)
        if not base:
            return []
    changed = lambda a, b: set(git("diff", "--name-only", a, b, cwd=cwd).stdout.split())
    both = sorted(changed(base, p) & changed(base, q))
    # (the drivers' own files left out first, in one call: the probe, a whole merge, only where a file is left to judge)
    if both:
        said = git("check-attr", "merge", "--", *both, cwd=cwd, check=False).stdout.split("\n")
        own = {l.split(": ")[0] for l in said if l.rsplit(": ", 1)[-1] in WRITES_ITS_OWN}
        both = [x for x in both if x not in own]
    if not both:
        return []
    probe, conflicted = merged_probe(p, q, cwd)
    blob = lambda rev, path: git("rev-parse", "-q", "--verify", f"{rev}:{path}", cwd=cwd, check=False).stdout.strip()
    lost = []
    for path in both:
        # a file in conflict, or one the merge's author wrote other than the drivers' merge does: the author's choice
        if path in conflicted or (probe and blob(probe, path) != blob(m, path)):
            continue
        sides = {s: added_blocks(base, s, path, cwd) for s in (p, q)}
        for side, other, name in ((p, q, "the branch"), (q, p, "main")):
            got = net_lines(other, m, path, cwd)
            text = git("show", f"{other}:{path}", cwd=cwd, check=False).stdout.split("\n")
            for line, n in owed_lines(*sides[side], text).items():
                if got.get(line, 0) < n:
                    lost.append((path, name, line))
    return lost


def conflicts(b, onto=""):
    """(Stage 1479) `make conflicts B=stage-N [ONTO='stage-M ...']`: a merge tried, in no worktree, with no mark left."""
    tips = {x: tip_of(x) for x in [b, *onto.split()]}
    if not b or None in tips.values():
        print("conflicts: no branch " + ", ".join(x for x, t in tips.items() if not t) if b
              else "conflicts: B=stage-N [ONTO='stage-M ...']")
        return 2
    others = [{"branch": x, "tip": t} for x, t in tips.items() if x != b]
    clash, lines = merges_said(b, tips[b], tip_of(MAIN), others)
    # (Stage 1516) and what the trial merge with main would lose with no conflict (the repository's drivers' merge)
    probe, _ = merged_probe(tip_of(MAIN), tips[b])
    lost = merge_losses(probe) if probe else []
    lines += losses_said(lost, f"{b}'s merge with main")
    print("\n".join(lines))
    return 1 if clash or lost else 0


def losses_said(lost, what):
    """(Stage 1516) The lines naming what a merge lost: each file once, its lines beside it."""
    by = {}
    for path, side, line in lost:
        by.setdefault((path, side), []).append(line.strip() or "(a blank line)")
    return [f"merge: !! {what} lost {len(ls)} line(s) {side} added to {path} with no conflict: "
            + "; ".join(repr(l[:60]) for l in ls[:4]) + (" ..." if len(ls) > 4 else "")
            + " (put them back by hand; a driver that dropped them: tools/merge_added.py, docs/TDD_1516_A_MERGE_LOSES_NO_LINE.md)"
            for (path, side), ls in by.items()]


# (Stage 1576, docs/TDD_1576_A_MERGE_MEANT.md) 773's merge with 1167 wrote its own rule anew as 1167's, in the merge
# itself; its message said so, and the check, two days younger, could be answered only by putting the old rule back
MEANT = re.compile(r"^Merge-Meant: ([0-9a-f]{9,40}) (\S.{9,})$", re.M)


def merges_meant(text):
    """(Stage 1576) The merges a branch's messages (TEXT) say left lines out on purpose: {the hash given: why}. A line of
    a commit after the merge, `Merge-Meant: HASH why` (nine digits of the hash and ten letters of a reason at least)."""
    return {m.group(1): m.group(2).strip() for m in MEANT.finditer(text)}


def merges_lost(root=ROOT):
    """(Stage 1516) ctest `merges_keep_lines`: the merge commits on HEAD since main, each held to merge_losses (a line
    the tip holds more of than the merge left: put back, mended). 0 none lost, 1 some, or one that cannot be read.
    A shallow checkout (a train's shards check out one commit) fetches main and deepens HEAD by MERGES_DEEPEN commits
    first; never a pass for a history it cannot read (the full gate counted a skip as failed, and a pass there would
    have been silent just where merges are made)."""
    shallow = git("rev-parse", "--is-shallow-repository", cwd=root, check=False).stdout.strip() == "true"
    if shallow:
        head = git("rev-parse", "HEAD", cwd=root).stdout.strip()
        for args in (("--depth", str(MERGES_DEEPEN), "origin", "+refs/heads/main:refs/remotes/origin/main"),
                     ("--deepen", str(MERGES_DEEPEN), "origin", head)):
            r = git("fetch", "-q", "--no-tags", *args, cwd=root, check=False)
            if r.returncode != 0:
                print(f"merges_keep_lines: !! a shallow checkout, and `git fetch {' '.join(args)}` failed: "
                      f"{(r.stderr or r.stdout).strip()[:200]}")
                return 1
    base = next((r for r in ("origin/main", "main") if git("rev-parse", "--verify", "-q", r, cwd=root,
                                                           check=False).returncode == 0), None)
    if base is None:
        print("merges_keep_lines: !! no main here to read the merges since (origin/main or main)")
        return 1
    merges = git("rev-list", "--merges", f"{base}..HEAD", cwd=root).stdout.split()
    said, meant = [], []
    given = merges_meant(git("log", "--no-merges", "--format=%B", f"{base}..HEAD", cwd=root).stdout)
    count = lambda rev, path, line: git("show", f"{rev}:{path}", cwd=root, check=False).stdout.split("\n").count(line)
    for m in merges:
        got = merge_losses(m, root)
        if got is None:
            said.append(f"merge: !! the merge {m[:9]} cannot be read: its parents have no common base within the history "
                        f"here{f' ({MERGES_DEEPEN} commits deepened)' if shallow else ''}; MERGES_DEEPEN=N reads further")
            continue
        # a line put back since (the tip holds more of it than the merge left) is mended
        lost = [x for x in got if count("HEAD", x[0], x[2]) <= count(m, x[0], x[2])]
        why = next((w for h, w in given.items() if m.startswith(h)), None)
        if lost and why:  # (Stage 1576) said by the branch: shown each time, and no failure
            meant += [f"merges_keep_lines: the merge {m[:9]} left out on purpose ({why}): {path}, {side}'s: {line.strip()[:100]!r}"
                      for path, side, line in lost]
            continue
        said += losses_said(lost, f"the merge {m[:9]}")
    if meant:
        print("\n".join(meant))
    print("\n".join(said) or f"merges_keep_lines: ok ({len(merges)} merge(s) since {base}"
          + (f"; a shallow checkout deepened by {MERGES_DEEPEN}" if shallow else "") + ")")
    return 1 if said else 0


def self_test_1516_lone():
    """A lone closing line, brace or blank one side added, which the other side's block holds too, dropped by a driver
    with no conflict: named (Watch's hole: "a block that holds the other whole" took a block of one line)."""
    for lone in ("endforeach()", "}", ""):
        with tempfile.TemporaryDirectory() as d:
            env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t",
                       GIT_COMMITTER_EMAIL="t@t", T_OUT=os.path.join(d, "out"))
            def g(*a):
                return subprocess.run(["git", *a], cwd=d, env=env, capture_output=True, text=True).stdout.strip()
            def put(name, text):
                open(os.path.join(d, name), "w").write(text)
            g("init", "-q", "-b", "main")
            g("config", "merge.t.driver", 'cat "$T_OUT" > %A')
            put(".gitattributes", "f merge=t\n")
            put("f", "a\nb\nc\nd\n")
            open(os.path.join(d, ".git", "info", "exclude"), "a").write("out\n")
            g("add", "."), g("commit", "-qm", "base")
            g("checkout", "-q", "-b", "one", "main")
            put("f", f"a\nfor(x)\n{lone}\nb\nc\nd\n")
            g("commit", "-qam", "one")
            g("checkout", "-q", "-b", "two", "main")
            put("f", f"a\nb\nc\n{lone}\nd\n")
            g("commit", "-qam", "two")
            put("out", f"a\nfor(x)\n{lone}\nb\nc\nd\n")  # the old driver: two's lone line dropped, being in one's block
            g("checkout", "-q", "one")
            g("merge", "-q", "--no-edit", "--no-ff", "two")
            m = g("rev-parse", "HEAD")
            saved = {k: os.environ.get(k) for k in env if k.startswith(("GIT_", "T_OUT"))}
            os.environ.update({k: env[k] for k in saved})
            try:
                assert len(g("rev-list", "--parents", "-n1", m).split()) == 3
                assert ("f", "main", lone) in merge_losses(m, d), (lone, merge_losses(m, d))
            finally:
                for k, v in saved.items():
                    os.environ.pop(k, None) if v is None else os.environ.__setitem__(k, v)


def self_test_1516():
    """A merge whose driver kept one of two blocks' shared last line is named; one that kept both, one of two equal
    blocks, or a file its author wrote by hand, is not: in a scratch repository whose driver writes what the test says."""
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@t")
        def g(*a):
            return subprocess.run(["git", *a], cwd=d, env=dict(env, T_OUT=os.environ.get("T_OUT", "")),
                                  capture_output=True, text=True).stdout.strip()
        def put(text, name="f"):
            open(os.path.join(d, name), "w").write(text)
        texts = {"lossy": "a\nfor(x)\n  x\nb\nc\nd\ne\nfor(y)\n  y\nend\nf\n",
                 "whole": "a\nfor(x)\n  x\nend\nb\nc\nd\ne\nfor(y)\n  y\nend\nf\n"}
        for k, t in texts.items():
            put(t, k + ".out")
        def merged(one, two, out):
            os.environ["T_OUT"] = os.path.join(d, out + ".out")
            g("checkout", "-q", "-B", "m" + out, one)
            g("merge", "-q", "--no-edit", "--no-ff", two)
            return g("rev-parse", "HEAD")
        g("init", "-q", "-b", "main")
        g("config", "merge.t.driver", 'cat "$T_OUT" > %A')
        put("f merge=t\n", ".gitattributes")
        put("a\nb\nc\nd\ne\nf\n")
        for k in texts:
            put(open(os.path.join(d, k + ".out")).read(), k + ".out")
        open(os.path.join(d, ".git", "info", "exclude"), "a").write("*.out\n")
        g("add", "f", ".gitattributes"), g("commit", "-qm", "base")
        def side(name, text):
            g("checkout", "-q", "-b", name, "main")
            put(text)
            g("add", "f"), g("commit", "-qm", name)
            return g("rev-parse", "HEAD")
        one = side("one", "a\nfor(x)\n  x\nend\nb\nc\nd\ne\nf\n")
        two = side("two", "a\nb\nc\nd\ne\nfor(y)\n  y\nend\nf\n")
        saved = {k: os.environ.get(k) for k in [*env, "T_OUT"] if k.startswith(("GIT_", "T_OUT"))}
        os.environ.update({k: env[k] for k in saved if k in env})
        try:
            lossy = merged(one, two, "lossy")
            assert len(g("rev-list", "--parents", "-n1", lossy).split()) == 3, "the test's merge is a merge"
            lost = merge_losses(lossy, d)
            assert ("f", "the branch", "end") in lost or ("f", "main", "end") in lost, lost
            assert any("'end'" in l for l in losses_said(lost, "x"))
            whole = merged(one, two, "whole")
            assert merge_losses(whole, d) == [], merge_losses(whole, d)
            # the same lossy file, written by its author after a merge the driver made whole: the author's choice
            os.environ["T_OUT"] = os.path.join(d, "whole.out")
            g("checkout", "-q", "-B", "hand", one)
            g("merge", "-q", "--no-commit", "--no-ff", two)
            put(texts["lossy"])
            g("add", "f"), g("commit", "-qm", "by hand")
            assert merge_losses(g("rev-parse", "HEAD"), d) == []
            # the branch at the lossy merge fails; once the line is put back, it passes
            os.environ["T_OUT"] = os.path.join(d, "lossy.out")
            g("checkout", "-q", "-B", "tip", lossy)
            with contextlib.redirect_stdout(io.StringIO()):
                assert merges_lost(d) == 1
                # (Stage 1576) said on purpose by a commit after it, by its hash and with a reason; any other hash is no word
                top = g("rev-parse", "HEAD")
                lossy = g("rev-list", "--merges", "-n", "1", "HEAD")
                for text, want in ((f"Merge-Meant: {'0' * 40} another merge altogether", 1), (f"Merge-Meant: {lossy}", 1),
                                   (f"Merge-Meant: {lossy[:9]} the old rule written anew", 0)):
                    g("commit", "-q", "--allow-empty", "-m", "said", "-m", text)
                    assert merges_lost(d) == want, text
                    g("reset", "-q", "--hard", top)
                assert merges_lost(d) == 1
                # (Stage 1516, the train's shards) a clone of one commit deepens itself and reads the same; one deepened
                # too little to reach the merge's base fails, plainly, never a pass
                global MERGES_DEEPEN
                kept_deepen = MERGES_DEEPEN
                try:
                    for deepen, want in ((50, 1), (1, 1)):
                        c = os.path.join(d, f"shallow{deepen}")
                        subprocess.run(["git", "clone", "-q", "--depth=1", "--single-branch", "--branch", "tip",
                                        "file://" + d, c], env=env, capture_output=True, check=True)
                        subprocess.run(["git", "config", "merge.t.driver", 'cat "$T_OUT" > %A'], cwd=c, check=True)
                        assert git("rev-parse", "--is-shallow-repository", cwd=c).stdout.strip() == "true"
                        MERGES_DEEPEN = deepen
                        out = io.StringIO()
                        with contextlib.redirect_stdout(out):
                            assert merges_lost(c) == want, (deepen, out.getvalue())
                        assert ("lost 1 line(s)" if deepen == 50 else "cannot be read") in out.getvalue(), out.getvalue()
                finally:
                    MERGES_DEEPEN = kept_deepen
                put(texts["whole"])
                g("commit", "-qam", "mend")
                assert merges_lost(d) == 0
        finally:
            for k, v in saved.items():
                os.environ.pop(k, None) if v is None else os.environ.__setitem__(k, v)


def self_test_1479():
    """A trial merge names the files in conflict and leaves no mark, though the driver marks: in a scratch repository."""
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@t")
        def g(*a, env=env):
            return subprocess.run(["git", *a], cwd=d, env=env, capture_output=True, text=True, check=True).stdout.strip()
        def branch_(name, **files):
            g("checkout", "-q", "-b", name, "main")
            for f, text in files.items():
                with open(os.path.join(d, f), "w") as o:
                    o.write(text)
            g("add", "."), g("commit", "-qm", name)
            tip = g("rev-parse", "HEAD")
            g("checkout", "-q", "main")
            return {"branch": name, "tip": tip}
        g("init", "-q", "-b", "main")
        mark = os.path.join(d, ".git", "records_remake")
        g("config", "merge.marks.driver", f"echo x >> \"${{CHEM_RECORDS_MARK:-{mark}}}\"; true")
        for f, text in {"a": "1\n", "r": "1\n", ".gitattributes": "r merge=marks\n"}.items():
            with open(os.path.join(d, f), "w") as o:
                o.write(text)
        g("add", "."), g("commit", "-qm", "base")
        one, two = branch_("one", a="2\n", r="2\n"), branch_("two", a="3\n", r="3\n")
        three = branch_("three", c="c\n")
        main_tip = g("rev-parse", "main")
        saved = {k: os.environ.get(k) for k in env if k.startswith("GIT_")}
        os.environ.update({k: env[k] for k in saved})
        try:
            clash, lines = merges_said("two", two["tip"], main_tip, [one, three], cwd=d)
            assert clash and lines[0].endswith(": none") and lines[1].endswith(": a") and lines[2].endswith("none more"), lines
            assert not merges_said("two", two["tip"], main_tip, [three], cwd=d)[0]
            git("merge-tree", "--write-tree", one["tip"], two["tip"], cwd=d, check=False)
            assert not os.path.exists(mark), "a trial merge left a mark"
        finally:
            for k, v in saved.items():
                os.environ.pop(k, None) if v is None else os.environ.__setitem__(k, v)
        subprocess.run(["git", "merge-tree", "--write-tree", one["tip"], two["tip"]], cwd=d, capture_output=True,
                       env={k: v for k, v in env.items() if k not in MARKS})
        assert os.path.exists(mark), "the test's driver marks when asked outside land.git, or it proves nothing"


def moved_on(b):
    """(Stage 285) Main moved after the pre-land's merge: under the train its CI verdict stands (the train's own gate
    runs on the main it lands on, from this pre-land's results), so no CI again; only whether it still merges."""
    s = load_state(b)
    main_tip = out("rev-parse", MAIN)
    if not s.get("main_tip") or s["main_tip"] == main_tip:
        return
    files = merge_conflicts(s.get("branch_tip", "HEAD"), main_tip)
    if files:
        print(f"land pre: main moved since (to {main_tip[:9]}) and now conflicts in {', '.join(files[:8])}: merge main "
              "in by hand, then make pre-land again")
    else:
        print(f"land pre: main moved since (to {main_tip[:9]}) and still merges cleanly: the verdict stands; the train "
              "gates the land on the main it lands on (not run again: Stage 285)")


SIGN_OFF_ONLY = re.compile(r"^(CHANGELOG\.md|docs/TDD_\d+_[\w-]+\.md)$")


def gated(tip):
    """(Stage 121) Did the branch's own gate pass at TIP, or at a commit before it that TIP changes only in the stage's
    CHANGELOG entry and TDD doc (a sign-off)? gates.sh writes the commit of each pass on a clean tree to
    <git dir>/gate_passed."""
    try:
        passed = open(os.path.join(out("rev-parse", "--path-format=absolute", "--git-dir"), "gate_passed")).read().split()[0]
    except (OSError, IndexError):
        return False
    if passed == tip:
        return True
    if git("merge-base", "--is-ancestor", passed, tip, check=False).returncode != 0:
        return False
    changed = out("diff", "--name-only", passed, tip).split()
    return bool(changed) and all(SIGN_OFF_ONLY.match(f) for f in changed)


LAND_CI = os.environ.get("LAND_CI", "1")
# (Stage 276) a land joins the queue and its train (tools/train.py); LAND_TRAIN=0: one at a time, as before
LAND_TRAIN = os.environ.get("LAND_TRAIN", "1")
CI_WAIT_S = float(os.environ.get("LAND_CI_WAIT_S", "5400"))
CI_POLL_S = 30
CI_MISSES = int(os.environ.get("LAND_CI_MISSES", "10"))  # (five minutes of questions unanswered)
CI_QUEUE_MOST = int(os.environ.get("LAND_CI_QUEUE_MOST", "3"))


def ci_tool(*args, timeout=90):
    """tools/ci.py's output, or None (offline, refused, too slow)."""
    try:
        r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "ci.py"), *args], cwd=ROOT,
                           capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return None
    return r.stdout.strip() if r.returncode in (0, 1) else None


def alike(changed):
    """(Stage 193) Two merges' trees the same for CI: nothing differs but the stage's CHANGELOG entry and TDD doc."""
    return all(SIGN_OFF_ONLY.match(f) for f in changed)


def ci_state(sha):
    """(state, url) of the pre-land's run on SHA (tools/ci.py preland): ok, failed, cancelled, running, queued, none;
    ("offline", "") when GitHub cannot be asked."""
    line = ci_tool("preland", sha)
    if line is None:
        return "offline", ""
    state, _, url = line.partition(" ")
    return state, url.strip()


def ci_twin(b, sha):
    """(Stage 193) An earlier merge of this branch pushed to CI whose tree is SHA's but for the sign-off's lines, and
    whose run did not fail: (its commit, state, url), else None."""
    for other in reversed(load_state(b).get("ci_shas", [])):
        if other == sha or git("cat-file", "-e", other, check=False).returncode != 0:
            continue
        if not alike(out("diff", "--name-only", other, sha).split()):
            continue
        state, url = ci_state(other)
        if state in ("ok", "running", "queued"):
            return other, state, url
    return None


def ci_verdict(b, sha, wait_s):
    """(Stage 193) CI's full gate on the pre-land's merge SHA (or its twin, ci_twin), waited for up to WAIT_S: (state,
    url, the commit it ran on)."""
    twin = ci_twin(b, sha)
    on = twin[0] if twin else sha
    if not twin and load_state(b).get("ci_sha") != sha:
        ci_push(b, sha)
    end, said, misses = time.time() + wait_s, "", 0
    while True:
        state, url = ci_state(on)
        # (Stage 193) one question GitHub did not answer is not an outage: offline after CI_MISSES running
        misses = misses + 1 if state == "offline" else 0
        if on != sha and state in ("failed", "cancelled"):
            # (Stage 238) a twin's run failed while it was waited for: the sign-off's lines may be the fix (the
            # CHANGELOG is checked: changelog_form), so CI runs on SHA itself; ci_twin no longer takes the failed twin
            print(f"land pre: CI's run on the twin {on[:9]} {state}: CI's full gate on {sha[:9]} itself", flush=True)
            ci_push(b, sha)
            on = sha
            continue
        if state in ("ok", "failed", "cancelled") or misses >= CI_MISSES or time.time() >= end:
            return state, url, on
        if state == "offline":
            time.sleep(CI_POLL_S)
            continue
        line = f"land: CI's full gate on {on[:9]}" + (f" (the same tree as {sha[:9]} but the sign-off)" if on != sha else "") \
            + f": {state} {url}"
        if line != said:
            print(f"{time.strftime('%H:%M:%S')} {line}", flush=True)
            said = line
        time.sleep(CI_POLL_S)


def ci_push(b, sha):
    """(Stage 192) The pre-land's merge to land/<branch>, for CI's full gate (Stage 193: which the land waits for)."""
    if LAND_CI == "0" or not git("remote", check=False).stdout.strip():
        return
    if ci_twin(b, sha):  # (Stage 193) a sign-off's merge: CI's run on its twin stands
        return
    if os.environ.get("LAND_REFRESHING") == "1" and LAND_TRAIN == "1":
        # (Stage 276) a refresh pushes nothing: the train's one gate is what a land waits for (2026-12-05 to 07: the
        # refreshes' runs were most of 102 runner-hours of pre-lands superseded; tools/ci.py usage)
        return
    if os.environ.get("LAND_REFRESHING") == "1":
        depth = ci_tool("queue")
        if depth is None or not depth.isdigit() or int(depth) >= CI_QUEUE_MOST:
            print(f"land pre: CI's queue is {depth or 'unknown'}: land/{b} not pushed by a refresh")
            return
    r = git("push", "-q", "--force", "origin", f"{sha}:refs/heads/land/{b}", check=False)
    if r.returncode != 0:
        print(f"land pre: pushing land/{b} failed: {r.stderr.strip()[-300:]}")
        return
    shas = [x for x in load_state(b).get("ci_shas", []) if x != sha][-9:] + [sha]
    save_state(b, {**load_state(b), "ci_sha": sha, "ci_shas": shas, "ci_pushed": int(time.time())})
    print(f"land pre: {sha[:9]} pushed to land/{b}: CI's full gate runs on it (tools/ci.py result {sha[:9]})")


def note_shadow(b, sha, result, seconds):
    """(Stage 192) The local verdict on a pre-land's merge, for tools/ci.py compare."""
    if LAND_CI == "0":
        return
    with open(os.path.join(cache_dir(), "ci_shadow.jsonl"), "a") as f:
        f.write(json.dumps({"kind": "preland", "sha": sha, "branch": b, "local": result, "local_s": seconds,
                            "at": int(time.time())}, sort_keys=True) + "\n")


def pid_alive(pid):
    try:
        os.kill(int(pid), 0)
        return True
    except (OSError, TypeError, ValueError):
        return False


def pre_once(args):
    b = branch()
    # (Stage 119) one pre-land of a branch at a time (a refresh's and the agent's, or a land's, share the scratch copy):
    # a later one waits for the running one's lock, then finds its result current, or runs
    lock = open(state_path(b) + ".lock", "w")
    if not try_lock(lock):
        print(f"land pre: waiting for the pre-land running for {b} (pid {load_state(b).get('pid')})", flush=True)
    fcntl.flock(lock, fcntl.LOCK_EX)
    tip, main_tip = out("rev-parse", "HEAD"), out("rev-parse", MAIN)
    s = load_state(b)
    if s.get("branch_tip") == tip and s.get("main_tip") == main_tip and s.get("result") == "ok" and not args.force:
        print(f"land pre: done already for {tip[:9]} on main's {main_tip[:9]}: {s.get('merge_commit', '')[:9]}")
        return 0 if s.get("ci") == "ok" else ci_after(b, s["merge_commit"])
    if s.get("branch_tip") == tip and s.get("main_tip") == main_tip and str(s.get("result")).startswith("ci-") \
            and not args.force:  # (Stage 193) the local tier passed; CI's verdict asked again (a rerun may have passed)
        save_state(b, {**s, "result": "ok"})
        return ci_after(b, s["merge_commit"])
    trees, primary = worktrees()
    here = trees.get(b, ROOT)
    scratch = here.rstrip("/") + ".land"
    # (Stage 193) the merges pushed to CI carried over: a sign-off's pre-land finds its twin among them; (Stage 285)
    # and the train's outcome (tools/train.py: the banner, make land-status), which a pre-land does not change
    save_state(b, {"branch_tip": tip, "main_tip": main_tip, "result": "running", "started": int(time.time()),
                   "scratch": scratch, "pid": os.getpid(),
                   **{k: v for k, v in s.items() if k in ("ci_sha", "ci_shas") or k.startswith("train")}})
    if not os.path.isdir(scratch):
        git("worktree", "add", "--detach", scratch, tip)
    else:
        git("reset", "--hard", "-q", cwd=scratch)
        git("clean", "-fdq", "-e", "native/build*", "-e", "engines/godot/bin", "-e", "engines/godot/.godot", cwd=scratch)
        git("checkout", "--detach", "-q", tip, cwd=scratch)
    # (Stage 121) nothing to merge, and the branch's own gate passed at its tip (or at a commit the tip changes only by
    # the sign-off's CHANGELOG and TDD lines): that gate is the pre-land's, not run again
    if out("rev-list", "--count", f"HEAD..{MAIN}") == "0" and gated(tip):
        if not version_ok(b, scratch, tip):
            return 1
        save_state(b, {**load_state(b), "merge_commit": tip, "result": "ok", "gate_s": 0, "log": "the branch's own gate",
                       "ended": int(time.time())})
        ci_push(b, tip)
        note_shadow(b, tip, "ok", 0)
        print(f"land pre: ok on {tip[:9]}: main has not moved, and the branch's own gate passed there")
        return ci_after(b, tip)
    subprocess.run(["tools/setup_git.sh"], cwd=scratch, check=True)
    merge_commit = tip
    if out("rev-list", "--count", f"HEAD..{MAIN}") != "0":
        n = stage_of(b)
        landed = [m for m in re.findall(r"Merge Stage (\d+)", out("log", "--format=%s", "--merges", "--first-parent",
                                                                   f"{out('merge-base', 'HEAD', MAIN)}..{MAIN}"))]
        msg = f"Stage {n}: main merged" + (f" (Stages {', '.join(landed)})" if landed else "")
        r = git(*attrs(scratch, MAIN), "merge", "--no-ff", "--no-edit", "-m", msg, MAIN, cwd=scratch, check=False)
        if r.returncode != 0:
            files = out("diff", "--name-only", "--diff-filter=U", cwd=scratch).split()
            git("merge", "--abort", cwd=scratch, check=False)
            save_state(b, {**load_state(b), "result": "conflict", "conflicts": files, "ended": int(time.time())})
            print(f"land pre: merging main conflicts in {', '.join(files)}: merge main in by hand (the drivers do the "
                  "bookkeeping), then make pre-land again")
            return 1
        mark = os.path.join(out("rev-parse", "--path-format=absolute", "--git-dir", cwd=scratch), "golden_rerecord")
        if os.path.exists(mark) and os.path.getsize(mark) > 0:
            goldens = open(mark).read().split()
            moved = rerecord(scratch, tip, approved=args.approved, who=b)
            if build_failed(moved):  # (Stage 337) the merged build's failure, not a reading's: no approval asked
                save_state(b, {**load_state(b), "result": "build", "moved": moved[:5], "ended": int(time.time())})
                print(f"land pre: {moved[0][:600]}\n   fix the build on the branch, main merged, then make pre-land again")
                return 1
            if moved:
                save_state(b, {**load_state(b), "result": "goldens", "goldens": goldens, "moved": moved[:40],
                               "ended": int(time.time())})
                print(f"land pre: the merged build's results differ from both sides' ({len(moved)} lines), so its "
                      "records are not taken on their own; what moved:")
                for line in moved[:20]:
                    print(f"   {line}")
                print("   with the user's approval of what moved: make pre-land APPROVED=1")
                return 1
            open(mark, "w").close()
            git("add", "bench/sessions", cwd=scratch)
            git("commit", "-q", "-m", f"Stage {stage_of(b)}: the sessions re-recorded on the merged build (every "
                "measured result main's or the branch's)", cwd=scratch)
        # (Stage 359) the experiments both sides made records of, as the train does
        records = records_mark(out("rev-parse", "--path-format=absolute", "--git-dir", cwd=scratch))
        if os.path.exists(records) and os.path.getsize(records) > 0:
            ids = marked_records(open(records).read())
            if one_side(scratch, ids, MAIN, tip):  # (Stage 503)
                committed(scratch, ("bench/verify", "data/pace.json", "data/times.json"),
                          f"Stage {stage_of(b)}: {', '.join(ids)}'s records one side's whole (main's or the branch's)")
            code, said = records_run(["make", "-s", "core"], scratch)
            held = records_held(scratch, ids, MAIN, [tip]) if code == 0 else []
            remade, moved = records_remade(scratch, b, [i for i in ids if i not in held], sides=(MAIN, tip))
            open(records, "w").close()
            if moved:
                save_state(b, {**load_state(b), "result": "build" if build_failed(moved) else "goldens", "goldens": remade,
                               "moved": moved[:40], "ended": int(time.time())})
                print("land pre: " + "; ".join(moved[:5]) + ("" if build_failed(moved) else
                      ": with the user's approval, make verify-record APPROVED=1 on the branch, main merged"))
                return 1
        # (Stage 310) the parted experiments' points, as the train does
        remade, moved = points_remade(scratch, b, [MAIN, tip])
        if build_failed(moved):  # (Stage 337) as above
            save_state(b, {**load_state(b), "result": "build", "moved": moved[:5], "ended": int(time.time())})
            print(f"land pre: {moved[0][:600]}\n   fix the build on the branch, main merged, then make pre-land again")
            return 1
        if moved:
            save_state(b, {**load_state(b), "result": "goldens", "goldens": remade, "moved": moved[:40],
                           "ended": int(time.time())})
            print("land pre: " + "; ".join(moved[:5]) + ": with the user's approval, make verify-record APPROVED=1 and "
                  "make pace-parts on the branch, main merged")
            return 1
        if remade:
            print(f"land pre: {', '.join(remade)}'s points did not hold on the merged build: made again")
        merge_commit = out("rev-parse", "HEAD", cwd=scratch)
    if not version_ok(b, scratch, merge_commit):
        return 1
    ci_push(b, merge_commit)
    # the fast tier on the merged tree: the commit gate (its result cache reruns what the merge changed); a land does
    # not wait in the queue behind other worktrees' gates, and runs at their priority or above (GATE_NICE)
    # (Stage 119: a refresh, which nobody waits on yet, runs a little below a land: LAND_NICE)
    # (Stage 120) and within a budget: the cheapest of what the merge changed, as fit GATE_TEST_BUDGET_S (30) seconds of the
    # machine; the rest main's verification runs after the land (the user's goal: a land well under five minutes
    # end to end, under one where it can be, though both sides changed what most entries reach)
    env = dict(os.environ, LEVEL="commit", GATE_QUEUE="0", GATE_NICE=os.environ.get("LAND_NICE", "0"),
               GATE_FAST_S=os.environ.get("GATE_FAST_S", "10"), GATE_TEST_BUDGET_S=os.environ.get("GATE_TEST_BUDGET_S", "30"))
    env.pop("GATE_QUEUE_HELD", None)
    t0 = time.time()
    log = os.path.join(cache_dir(), re.sub(r"[^\w.-]", "_", b) + ".gate.log")
    with open(log, "w") as f:
        # (Stage 193) the machine's slots for the local tier alone (tools/slots.py): CI's wait after it holds none
        slots = [] if os.environ.get("SLOTS_HELD") else [
            sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "run", "--slots",
            os.environ.get("JOBS", str(max(1, (os.cpu_count() or 2) // 2))), "--kind", "gate", "--name",
            "land" if os.environ.get("LAND_LANDING") == "1" else "pre-land", "--"]
        rc = subprocess.run(slots + ["./gates.sh"], cwd=scratch, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
    left = rc == 75 and LAND_CI == "1"
    if left:
        # (Stage 193) the machine's slots not had within LOCAL_MOST_S (tools/slots.py, exit 75): CI's full gate runs
        # every entry the local tier would, so the land waits for it alone rather than for this machine
        print("land pre: the machine is busy (no slots within LOCAL_MOST_S): the local tier left to CI's full gate")
        rc = 0
    result = "ok" if rc == 0 else "fail"
    save_state(b, {**load_state(b), "merge_commit": merge_commit, "result": result, "gate_s": int(time.time() - t0),
                   "log": log, "ended": int(time.time()), "local": "left to CI" if left else result})
    note_shadow(b, merge_commit, result, int(time.time() - t0))
    print(f"land pre: {result} in {int(time.time() - t0)} s on {merge_commit[:9]} (log {log})")
    if rc != 0:
        return 1
    return ci_after(b, merge_commit)


def ci_after(b, merge_commit):
    """(Stage 193) After the local fast tier: CI's full gate on the merge, waited for (a refresh only pushes)."""
    if LAND_CI != "1" or os.environ.get("LAND_REFRESHING") == "1":
        return 0
    t0 = time.time()
    state, url, on = ci_verdict(b, merge_commit, CI_WAIT_S)
    save_state(b, {**load_state(b), "ci": state, "ci_url": url, "ci_on": on})
    print(f"land pre: CI's full gate {state} on {on[:9]} after {(time.time() - t0) / 60:.1f} min {url}")
    if state != "ok":
        save_state(b, {**load_state(b), "result": "ci-" + state})
        print(ci_hint(state, url))
        return 1
    return 0


def ci_hint(state, url):
    run = re.search(r"/runs/(\d+)", url or "")
    if state == "offline":
        return "   GitHub cannot be asked: try again, or (with the user's word) LAND_CI=0 for the local fast tier alone"
    if state in ("failed", "cancelled") and run:
        return (f"   its log: gh run view {run.group(1)} --log-failed; a runner's failure (not the code's): "
                f"gh run rerun {run.group(1)} --failed, then make pre-land again")
    return f"   not done in {CI_WAIT_S / 60:.0f} min: make pre-land again waits on"


ZERO_ROW = re.compile(r"^\s+\w+\s+0 ->\s+0 quanta of atoms$")


def results_of(text):
    """A session's measured results as `chem_tool run` and `bench` print them: from 'measured after' on, without the
    rows of elements nought before and after (they grow with the table, not with what happened) or the timing."""
    lines = text.splitlines()
    at = next((i for i, l in enumerate(lines) if l.startswith("measured after")), None)
    if at is None:
        return None
    return [l.rstrip() for l in lines[at:] if l.strip() and not ZERO_ROW.match(l) and not l.startswith("recorded ")
            and not re.search(r"(us|ms|instructions) a step|wall|seconds of the clock", l)]


def readings_of(text):
    """A record's readings (bench/sessions/NAME.readings.jsonl, Stage 147; lab/record.hpp): a command a line, its
    `do` and each reading by name as (value, resolution, relative)."""
    out = []
    for line in text.splitlines():
        if line.strip():
            j = json.loads(line)
            out.append((j.get("do", ""), {k: (float(v[0]), float(v[1]), len(v) > 2 and v[2] is True)
                                          for k, v in j["readings"].items()}))
    return out


def reading_within(value, other, resolution, relative):
    """As lab::record_compare: a relative resolution is a share of the larger of the two values."""
    res = max(max(abs(value), abs(other)) * resolution, 1e-9) if relative else resolution
    return abs(value - other) <= res


def readings_moved(name, merged, sides):
    """The merged build's readings held to main's and the branch's (Stage 147): every reading within its
    instrument's resolution of one side's (one a side lacks is nought there). What is not: a line each."""
    if any(len(side) != len(merged) for side in sides):
        return [f"{name}: the sides' records are of other lengths than the merged build's"]
    moved = []
    for k, (what, readings) in enumerate(merged):
        every = sorted(set(readings).union(*(side[k][1] for side in sides)))
        for r in every:
            scale = readings.get(r) or next(side[k][1][r] for side in sides if r in side[k][1])
            value = readings[r][0] if r in readings else 0.0
            others = [side[k][1][r][0] if r in side[k][1] else 0.0 for side in sides]
            if not any(reading_within(value, o, scale[1], scale[2]) for o in others):
                moved.append(f"{name}: command {k} ({what}) {r} {value:.9g}   (main: {others[0]:.9g}; branch: {others[1]:.9g})")
    return moved


# (Stage 337) the records' merged build: what a record is made on is this Mac's (records are the Mac's), so it waits
# for the slots as long as it must (LOCAL=only), never refused for a busy machine: a refusal (exit 75) was said as
# readings moved, and the branch left the train with an approval it did not need (2026-12-08: 321's and 333's)
BUILD_FAILED = "the merged build failed"


def records_env():
    return dict(os.environ, LOCAL="only", REASON="records: the merged build the sessions and points are made on",
                SLOTS_TRAIN="1")  # (Stage 981) its slots asked ahead of other waiting runs


def under_a_slot(argv, name):
    """(Stage 1586) ARGV, a run of the simulator for a land's records, under one of this Mac's slots (tools/slots.py): these ran
    beside them, a dozen at once and unseen (2026-12-26, while the user played). LAND_UNDER_SLOTS=0: as before (the tests)."""
    if os.environ.get("LAND_UNDER_SLOTS") == "0" or sys.platform != "darwin":
        return argv
    return [sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "run", "--slots", "1", "--kind", "test", "--name", name, "--", *argv]


def build_failed(moved):
    """(Stage 337) What a records step gave back is its merged build's failure, not a reading's move."""
    return bool(moved) and moved[0].startswith(BUILD_FAILED)


NO_SIDES = "no results of both sides to hold it to (or of other lengths)"


def rerecord(scratch, branch_tip, approved=False, main_rev=None, who=None):
    """The sessions played on the merged build (unchecked: its state is the same, D1; the gates' demo_record checks
    every step), their records re-made, and each measured result held to main's and the branch's (their
    bench/sessions/<name>.results.txt; (Stage 277) MAIN_REV: a train's tip for main): [] when every line is one side's (or the user approved), else what moved.
    (Stage 147) Where both sides keep their readings (bench/sessions/<name>.readings.jsonl), those are what it is held
    to instead: each within its instrument's resolution of one side's."""
    build = subprocess.run(["make", "-s", "core"], cwd=scratch, capture_output=True, text=True, env=records_env())
    if build.returncode != 0:
        return [f"{BUILD_FAILED}: {build.stderr.strip()[-400:]}"]
    moved = []
    sessions = sorted(glob.glob(os.path.join(scratch, "data", "sessions", "*.json")))

    def play(session):
        name = os.path.splitext(os.path.basename(session))[0]
        record = os.path.join(scratch, "bench", "sessions", f"{name}.jsonl")
        return subprocess.run([os.path.join(scratch, "native", "build-core", "chem_tool"), "bench", session, "--record",
                               record], cwd=scratch, capture_output=True, text=True)
    # (Stage 120) the sessions side by side: each is one core's
    with ThreadPoolExecutor(max_workers=max(1, len(sessions))) as pool:
        played = list(pool.map(play, sessions))
    for session, r in zip(sessions, played):
        name = os.path.splitext(os.path.basename(session))[0]
        if r.returncode != 0:
            return [f"{name}: the session failed on the merged build: {(r.stderr or r.stdout).strip()[-400:]}"]
        merged = results_of(r.stdout) or []
        open(os.path.join(scratch, "bench", "sessions", f"{name}.results.txt"), "w").write("\n".join(merged) + "\n")
        # (Stage 147) by the readings, where both sides have them
        ours = os.path.join(scratch, "bench", "sessions", f"{name}.readings.jsonl")
        theirs = [git("show", f"{rev}:bench/sessions/{name}.readings.jsonl", cwd=scratch, check=False) for rev in (main_rev or MAIN, branch_tip)]
        if os.path.exists(ours) and all(t.returncode == 0 for t in theirs):
            moved += readings_moved(name, readings_of(open(ours).read()), [readings_of(t.stdout) for t in theirs])
            continue
        sides = []
        for rev in (main_rev or MAIN, branch_tip):
            text = git("show", f"{rev}:bench/sessions/{name}.results.txt", cwd=scratch, check=False)
            sides.append(text.stdout.splitlines() if text.returncode == 0 else None)
        if None in sides or any(len(side) != len(merged) for side in sides):
            moved.append(f"{name}: {NO_SIDES}")
            continue
        for i, line in enumerate(merged):
            if line != sides[0][i] and line != sides[1][i]:
                moved.append(f"{name}: {line.strip()}   (main: {sides[0][i].strip()}; branch: {sides[1][i].strip()})")
    return [] if approved else sessions_later(moved, who, scratch)


def sessions_later(moved, who=None, cwd=None):
    """(Stage 597) The sessions' readings that moved (MOVED, rerecord's: recorded already) listed for the user, and []:
    the stage goes on. As they are where a session has nothing to hold it to (still the branch's to answer), or with
    APPROVE_LATER=0."""
    import approvals
    if approvals.LATER and moved and not any(NO_SIDES in m for m in moved):
        approvals.listed("sessions made again on the merged build", moved, who=who, cwd=cwd)
        return []
    return moved


# (Stage 310) an experiment played in parts (bench/verify/parts.json) starts each part from a point, a lab saved on
# its golden record's run: exact, so any change of the lab it plays leaves them behind (2026-12-08: the train of
# Stages 300, 299 and 297 failed on CI, 299's alum points made before 297's tables). What the lab plays: a change
# of these, between a merge and the side whose points it kept, puts the points in doubt.
LAB_PATHS = ["native/core", "native/game", "native/datagen", "native/cmake", "native/CMakeLists.txt", "data",
             ":(exclude)data/pace.json", ":(exclude)data/times.json", ":(exclude)data/shares.json", ":(exclude)data/sources.json",
             ":(exclude)data/simplifications.json"]


def parted(rev, cwd):
    """bench/verify/parts.json at REV: {id: parts}, those of two or more."""
    r = git("show", f"{rev}:bench/verify/parts.json", cwd=cwd, check=False)
    try:
        return {i: n for i, n in json.loads(r.stdout).items() if n > 1} if r.returncode == 0 else {}
    except ValueError:
        return {}


def parts_in_doubt(scratch, sides, merged="HEAD", lab_differs=None):
    """(Stage 310) The parted experiments whose points the merged tree may have left behind: no side of SIDES (revs:
    main or the train, the branch; each held by its own gates) has both the merged tree's points and its lab.
    LAB_DIFFERS(a, b): whether the lab differs between two revs (tests give their own)."""
    def blob(rev, path):
        r = git("rev-parse", "-q", "--verify", f"{rev}:{path}", cwd=scratch, check=False)
        return r.stdout.strip() if r.returncode == 0 else None
    lab_differs = lab_differs or (lambda a, b: git("diff", "--quiet", a, b, "--", *LAB_PATHS, cwd=scratch,
                                                   check=False).returncode != 0)
    doubt = []
    for i in sorted(parted(merged, scratch)):
        path = f"bench/verify/{i}.points.jsonl"
        ours = blob(merged, path)
        if not any(ours is not None and blob(s, path) == ours and not lab_differs(s, merged) for s in sides):
            doubt.append(i)
    return doubt


def parts_hold(scratch, i, n, tool):
    """(Stage 310) Whether experiment I's points hold on SCRATCH's build: its N parts checked side by side (`chem_tool
    verify I --check bench/verify --part K`, each reaching the next point, the last the record): ([] or what failed)."""
    runs = [(k, subprocess.Popen(under_a_slot([tool, "verify", i, "--check", "bench/verify", "--part", str(k)], f"points {i}"), cwd=scratch,
                                 env=records_env(), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)) for k in range(n)]
    failed = []
    for k, p in runs:
        said, _ = p.communicate()
        if p.returncode not in (0, 3):  # (3: a digest moved with every reading within its resolution)
            failed.append(f"{i} part {k}: " + " / ".join(l for l in said.splitlines() if not l.startswith("ok "))[:200])
    return failed


# (Stage 1214, docs/TDD_1214_STOPPED_AT_ONCE.md; Watch, 2026-12-24 15:42) a train's records step ends as its records are
# stopped (STOPS), with all it started, and none begins after: until now a stop kept only the fanned runs not yet begun from
# starting, and f214623e4, void at 15:18, began its pace survey at 15:34. LAND_STOP_ENDS=0: a run goes on to its end, as before
STOP_ENDS = os.environ.get("LAND_STOP_ENDS", "1")
STOPPED = "stopped: the train's records are not wanted any more"


def ended_when_stopped(p, scratch, look_s=0.25, grace_s=5.0):
    """(Stage 1214) P's process group ended (asked, then after GRACE_S killed) once SCRATCH's records are stopped."""
    while p.poll() is None:
        if stopped(scratch):
            for s, wait_s in ((signal.SIGTERM, grace_s), (signal.SIGKILL, 0)):
                try:
                    os.killpg(p.pid, s)  # (its own group, records_run's Popen: what it started goes with it)
                except (ProcessLookupError, PermissionError):
                    return
                t0 = time.time()
                while time.time() - t0 < wait_s and p.poll() is None:
                    time.sleep(0.05)
            return
        time.sleep(look_s)


def records_run(argv, cwd):
    """A records step's run on the merged build: (code, its output), waiting for the slots as long as it must. (Stage 1214)
    (1, STOPPED) where CWD's records are stopped: not begun, or ended with all it started."""
    ends = STOP_ENDS != "0" and cwd in STOPS
    if ends and stopped(cwd):
        return 1, STOPPED
    # (Stage 981) a wait for slots said in the train's log as it comes, so that a quiet conductor is a dead one
    if os.path.basename(str(argv[0])) != "make":  # (Stage 1586: make's own take theirs)
        argv = under_a_slot(argv, "records " + " ".join(os.path.basename(str(a)) for a in argv if not str(a).startswith("-"))[:60])
    p = subprocess.Popen(argv, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, env=records_env(),
                         start_new_session=ends)
    if ends:
        threading.Thread(target=ended_when_stopped, args=(p, cwd), daemon=True).start()
    err = []

    def read():
        for line in p.stderr:
            err.append(line)
            if line.startswith("slots: ") and ("waiting for" in line or "starts on" in line):
                print(f"{time.strftime('%m-%d %H:%M:%S')} train: {os.path.basename(cwd)}: {line.strip()[:300]}", flush=True)
    t = threading.Thread(target=read, daemon=True)
    t.start()
    out = p.stdout.read()
    p.wait()
    t.join()
    if ends and stopped(cwd) and p.returncode != 0:
        return 1, STOPPED
    return p.returncode, (out + "".join(err)).strip()


def self_test_1586():
    """A land's run of the simulator takes a slot of its own; the tests' and CI's run as they are."""
    was = os.environ.pop("LAND_UNDER_SLOTS", None)
    try:
        got = under_a_slot(["/x/chem_tool", "verify", "alum"], "points alum")
        if sys.platform == "darwin":
            assert got[-4:] == ["--", "/x/chem_tool", "verify", "alum"] and "slots.py" in got[2] and got[got.index("--slots") + 1] == "1", got
        os.environ["LAND_UNDER_SLOTS"] = "0"
        assert under_a_slot(["x"], "n") == ["x"]
    finally:
        os.environ.pop("LAND_UNDER_SLOTS", None)
        if was is not None:
            os.environ["LAND_UNDER_SLOTS"] = was


def self_test_1214():
    """(Stage 1214) A stop ends the run going, and what it started, within seconds; none is begun after; a train not
    stopped, a folder with no train, and a run that ended first give what they said."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        kept = os.path.join(d, "child")
        script = ("import subprocess, sys, time; c = subprocess.Popen(['sleep', '60']); "
                  f"open({kept!r}, 'w').write(str(c.pid)); print('begun', flush=True); time.sleep(60)")
        assert records_run([sys.executable, "-c", "print(5)"], d) == (0, "5"), "no train here"
        e = STOPS[d] = threading.Event()
        try:
            assert records_run([sys.executable, "-c", "print(6)"], d) == (0, "6"), "not stopped"

            def stop():
                while not (os.path.exists(kept) and open(kept).read()):
                    time.sleep(0.02)
                e.set()
            threading.Thread(target=stop, daemon=True).start()
            t0 = time.time()
            assert records_run([sys.executable, "-c", script], d) == (1, STOPPED)
            assert time.time() - t0 < 30, "ended, not waited out"
            child = int(open(kept).read())
            for _ in range(200):  # (its parent gone, it is reaped by the system)
                try:
                    os.kill(child, 0)
                except ProcessLookupError:
                    break
                time.sleep(0.02)
            else:
                raise AssertionError("what the run started went on without it")
            assert records_run([sys.executable, "-c", f"open({kept!r} + '2', 'w')"], d) == (1, STOPPED)
            assert not os.path.exists(kept + "2"), "begun after the stop"
        finally:
            STOPS.pop(d, None)


# (Stage 873, docs/TDD_873_PACE_BEYOND_MAIN.md; the inbox's A on q495) main's tip's pace parts for a scratch
# (check_pace.py --parts-figures' JSON, a path): its parts made beside them, a part over its record's where main's is
# as dear is main's own (`main's own:` lines, kept here for the train to tell), a part worse than main's the merge's
PARTS_BESIDE = {}  # scratch -> path
PARTS_MAIN_OWN = {}  # scratch -> [lines]


# (Stage 974, Watch, 2026-12-23: 800 left out of its train for battery's and vapour's floors, as dear on main) a train's
# way to main's tip's survey of the experiments whose floors the merge's are over (tools/train.py main_floors):
# scratch -> callable(ids) -> the survey's path, or None (not known: refused as before)
PACE_MAIN = {}
FLOOR_OVER = re.compile(r"!! (\S+): dearer than its record: (.*?)\. Make it cheaper")


def floor_failed(paced, said):
    """(Stage 974) A refused pace floor said with each experiment's figures first (the run's tail lost them: 800's
    "en make pace-work ONLY=battery"), the experiments refused named at its head; else as before."""
    over = FLOOR_OVER.findall(said or "")
    if not over:
        return f"{', '.join(paced)}: the pace floor not made: {(said or '')[-300:]}"
    return (f"{', '.join(i for i, _ in over)}: the pace floor not made: " + "; ".join(f"{i}: {f}" for i, f in over)
            + " (over the record's and, where measured, main's tip's by more than the margin)")


def parts_argv(scratch, tool, ids, beside=True):
    beside = PARTS_BESIDE.get(scratch) if beside else None
    return [sys.executable, "-I", "tools/check_pace.py", "--make-parts", tool, *ids] + (["--beside", beside] if beside else [])


TRACEBACK = "Traceback (most recent call last)"


def parts_run(run, scratch, tool, ids):
    """(Stage 984; Watch, 2026-12-23 15:05: check_pace --beside's FileNotFoundError read as "pace's parts not made", and
    eight stages searched for whose, none at fault) The parts made (run(parts_argv)); a crash of the tool (a traceback)
    is the tool's own, not a stage's: run once more, then without main's figures beside (judged as before Stage 873)."""
    code, said = run(parts_argv(scratch, tool, ids), scratch)
    for again, beside in (("once more", True), ("without main's figures beside", False)):
        if code == 0 or TRACEBACK not in (said or "") or (not beside and not PARTS_BESIDE.get(scratch)):
            break
        tail = [l for l in said.splitlines() if l.strip()][-1:]
        print(f"{time.strftime('%m-%d %H:%M:%S')} train: {os.path.basename(scratch)}: check_pace crashed on "
              f"{', '.join(ids)}'s parts (the tool's, not a stage's: {' '.join(tail)[:160]}): {again}", flush=True)
        code, said = run(parts_argv(scratch, tool, ids, beside), scratch)
    return code, said


def parts_said(scratch, said):
    own = [l.split("main's own: ", 1)[1] for l in (said or "").splitlines() if "main's own: " in l]
    if own:
        PARTS_MAIN_OWN.setdefault(scratch, []).extend(own)


def points_checked(scratch, doubt, run=None, hold=None, build=True, who=None):
    """(Stage 310; Stage 367 its own, for the train's tip) The parted experiments DOUBT checked by their parts on
    SCRATCH's build (made first: BUILD); where one does not hold, its golden record and points made again (held to the
    record within its readings' resolutions, never approved here) and its pace parts (tools/check_pace.py
    --make-parts), nothing committed. (remade ids, [] or what moved). RUN(argv, cwd): a run's (code, output);
    HOLD(scratch, id, n, tool): parts_hold's (tests give their own)."""
    run, hold = run or records_run, hold or parts_hold
    if not doubt:
        return [], []
    if build:
        code, said = run(["make", "-s", "core"], scratch)
        if code != 0:
            return [], [f"{BUILD_FAILED}: {said[-400:]}"]
    tool = os.path.join(scratch, "native", "build-core", "chem_tool")
    counts = parted("HEAD", scratch)
    stale = [i for i in doubt if i in counts and hold(scratch, i, counts[i], tool)]
    if not stale:
        return [], []
    moved = points_recorded(scratch, stale, run, tool, who)
    if moved:
        return stale, moved
    code, said = parts_run(run, scratch, tool, stale)  # (Stage 873, 984)
    if code != 0:
        return stale, [f"{', '.join(stale)}: pace's parts not made: {said[-300:]}"]
    parts_said(scratch, said)
    return stale, []


def points_recorded(scratch, ids, run, tool, who=None):
    """(Stage 1447, docs/TDD_1447_POINTS_SIDE_BY_SIDE.md) IDS' records and points made again: [] or what moved, each named.
    Each its own run, side by side, as recorded_fanned's (alum and solubility were made one after the other); one run of
    them all where RECORDS_JOBS is 1 or one is asked. Each goes to its end whatever the other's says."""
    def record(these, approved=False):
        return run([tool, "verify", *these, "--record", "bench/verify"] + (["--approved"] if approved else []), scratch)
    lock = threading.Lock()

    def made(these):
        code, said = record(these)
        if code == 0:
            return None
        with lock:  # (the list for the user is one file)
            if later(scratch, ", ".join(these), said, lambda: record(these, approved=True), who):
                return None
        return (f"{', '.join(these)}: the golden record moved beyond its readings' resolution on the merged "
                f"build: {said[-300:]}")
    if RECORDS_JOBS <= 1 or len(ids) < 2:
        said = made(ids)
        return [said] if said else []
    done = fanned(ids, lambda i: made([i]), scratch=scratch)
    return [done[i] for i in ids if done[i]]


def committed(scratch, paths, subject):
    """SCRATCH's PATHS (those there) committed as SUBJECT: whether anything was (made again the same: nothing)."""
    git("add", *[f for f in paths if os.path.exists(os.path.join(scratch, f))], cwd=scratch)
    if git("diff", "--cached", "--quiet", cwd=scratch, check=False).returncode == 0:
        return False
    git("commit", "-q", "-m", subject, cwd=scratch)
    return True


def points_remade(scratch, branch, sides, run=None, hold=None):
    """(Stage 310) A merge's points put right on its build (SCRATCH's HEAD): each parted experiment in doubt
    (parts_in_doubt; SIDES the merge's two: main or the train, the branch) checked by its parts and made again where
    it does not hold (points_checked), committed as the branch's. (remade ids, [] or what moved); RUN, HOLD as
    points_checked's."""
    doubt = parts_in_doubt(scratch, sides)
    stale, moved = points_checked(scratch, doubt, run, hold)
    if stale and not moved:  # (made again the same: the parts failed for another reason, CI's gate says which)
        committed(scratch, ("bench/verify", "data/pace.json"), f"Stage {stage_of(branch)}: {', '.join(stale)}'s points "
                  "and pace parts made again on the merged build (its record within its readings' resolutions)")
    return stale, moved


# (Stage 359) an experiment both sides of a merge made records of (tools/merge_records.py marks it: its golden
# record, readings or points, its pace floor, its time or its shares): one side's kept, none the merged build's
RECORDS_MARK = "records_remake"


def records_mark(git_dir):
    return os.environ.get("CHEM_RECORDS_MARK") or os.path.join(git_dir, RECORDS_MARK)


def marked_records(text):
    """The experiments a records mark names, once each (tools/merge_records.py's `marked`)."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python3 -I leaves the script's own directory out
    import merge_records
    return merge_records.marked(text)


def json_in(cwd, path):
    """A file of CWD's working tree as JSON ({} where it is missing or not JSON): a merge's, committed or not."""
    try:
        return json.load(open(os.path.join(cwd, path)))
    except (OSError, ValueError):
        return {}


def record_files(i):
    """An experiment's own records: its golden record, its readings, its points."""
    return [f"bench/verify/{i}{f}.jsonl" for f in ("", ".readings", ".points")]


def record_movers(scratch, i, main_rev, branches):
    """(Stage 503) What MAIN_REV and each of BRANCHES (revs) made of experiment I since they parted, as {what: a rev
    that has it}: its golden record (the steps' digests), the steps its pace floor counts (the whole's, not its CPU,
    which differs by the run, nor its parts', which go with the points) and its person run's time. One at most, and the
    merged build is most likely that side's; two or more, none's."""
    def shown(rev, path):
        r = git("show", f"{rev}:{path}", cwd=scratch, check=False)
        return r.stdout if r.returncode == 0 else None

    def entry(rev, path):
        try:
            return json.loads(shown(rev, path) or "{}").get("experiments", {}).get(i) or {}
        except (ValueError, AttributeError):
            return {}

    def steps(e):
        return [e.get(k) for k in ("all_steps", "most_steps", "samples")]

    def blob(rev):
        pace = entry(rev, "data/pace.json")
        return json.dumps([shown(rev, record_files(i)[0]), steps(pace), steps(pace.get("x100") or {}),
                           entry(rev, "data/times.json")], sort_keys=True)
    movers = {}
    for b in branches:
        r = git("merge-base", main_rev, b, cwd=scratch, check=False)
        was = blob(r.stdout.strip()) if r.returncode == 0 and r.stdout.strip() else None
        for rev in (main_rev, b):
            if blob(rev) != was:
                movers.setdefault(blob(rev), rev)
    return movers


def one_side(scratch, ids, main_rev, branch_rev):
    """(Stage 503, docs/TDD_503_RECORDS_CHECKED_FIRST.md) After a merge that marked IDS' records: each one's record,
    readings, points, pace floor and time taken from one side, the one whose record moved (main's where neither's or
    both's did). The drivers merge file by file, and left a record of main's beside points of the branch's and a pace
    floor of main's: no build's. Left in SCRATCH's files, not committed: the ids whose files it changed.
    (Stage 1095) But a pace entry's accepted work ceilings, no build's either, are the side's that alone changed them."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import merge_records
    changed = []
    r = git("merge-base", main_rev, branch_rev, cwd=scratch, check=False)
    base_rev = r.stdout.strip() if r.returncode == 0 else ""

    def paced(rev, i):
        text = git("show", f"{rev}:data/pace.json", cwd=scratch, check=False) if rev else None
        try:
            return json.loads(text.stdout).get("experiments", {}).get(i) if text and text.returncode == 0 else None
        except ValueError:
            return None
    for i in ids:
        movers = record_movers(scratch, i, main_rev, [branch_rev])
        side = branch_rev if list(movers.values()) == [branch_rev] else main_rev
        before = git("status", "--porcelain", cwd=scratch).stdout
        for f in record_files(i):
            text = git("show", f"{side}:{f}", cwd=scratch, check=False)
            at = os.path.join(scratch, f)
            if text.returncode == 0:
                if not os.path.exists(at) or open(at, encoding="utf-8").read() != text.stdout:
                    open(at, "w", encoding="utf-8").write(text.stdout)
            elif os.path.exists(at):
                os.unlink(at)
        for f in ("data/pace.json", "data/times.json"):
            text = git("show", f"{side}:{f}", cwd=scratch, check=False)
            ours = json_in(scratch, f)
            try:
                theirs = json.loads(text.stdout).get("experiments", {}) if text.returncode == 0 else {}
            except ValueError:
                theirs = {}
            if f == "data/pace.json" and i in theirs:
                theirs[i] = merge_records.work_kept(theirs[i], paced(base_rev, i), paced(branch_rev, i), paced(main_rev, i))
            if i in theirs and i in ours.get("experiments", {}) and ours["experiments"][i] != theirs[i]:
                ours["experiments"][i] = theirs[i]
                with open(os.path.join(scratch, f), "w", encoding="utf-8") as out_f:
                    out_f.write(json.dumps(ours, indent="\t", ensure_ascii=False) + "\n")
        if git("status", "--porcelain", cwd=scratch).stdout != before:
            changed.append(i)
    return changed


def records_held(scratch, ids, main_rev, branches, check=None):
    """(Stage 503) Those of IDS (marked by a merge, their files one side's: one_side) whose records are the merged
    build's already (SCRATCH's, built): one side at most moved the record since they parted, and the strict run gives
    every digest of it, from its kept points where it has parts. They are not made again. CHECK(scratch, id, parts,
    tool): the run's exit codes (tests give their own); 0 alone holds (3: within the readings' resolutions)."""
    tool = os.path.join(scratch, "native", "build-core", "chem_tool")
    ids = [i for i in ids if os.path.exists(os.path.join(scratch, record_files(i)[0]))
           and len(record_movers(scratch, i, main_rev, branches)) <= 1]
    if not ids:
        return []
    counts = parted("HEAD", scratch)

    def codes(scratch, i, n, tool):
        runs = [subprocess.Popen(under_a_slot([tool, "verify", i, "--check", "bench/verify", *part], f"points {i}"), cwd=scratch,
                                 env=records_env(), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                for part in ([["--part", str(k)] for k in range(n)] if n > 1 else [[]])]
        return [p.wait() for p in runs]
    with ThreadPoolExecutor(3) as pool:
        got = list(pool.map(lambda i: (check or codes)(scratch, i, counts.get(i, 1), tool), ids))
    return [i for i, c in zip(ids, got) if c and not any(c)]


def records_remade(scratch, branch, ids, run=None, commit=True, sides=(), build=True):
    """(Stage 359) The marked experiments IDS' records made again on SCRATCH's build: the golden record (held to the
    kept one within its readings' resolutions, else to each of SIDES' (revs: the merge's two; (Stage 367) a train's
    tip: main's and every branch's, each record once) in turn, as a session is held to one side's; never approved
    here: `verify --record`), its time (`--times`, its person run), its pace floor (tools/pace_survey.py on those alone, `check_pace.py --update`) and a parted one's
    parts; committed (COMMIT) as the branch's. (Stage 461) The record, the person run and the pace survey read none
    of each other's files: the three run side by side, the parts after (they take the record's points). A share is not measured here (hours on the runners): main's is kept,
    held to the merged record by ctest shares_drift. (made, [] or what failed); RUN as points_checked's; (Stage 367)
    BUILD false: SCRATCH built already."""
    run = run or records_run
    known = {e.get("id") for e in json_in(scratch, "data/experiments.json").get("experiments", [])}
    ids = [i for i in ids if i in known]  # (one the merge removed has nothing to make)
    if not ids:
        return [], []
    if build:
        code, said = run(["make", "-s", "core"], scratch)
        if code != 0:
            return [], [f"{BUILD_FAILED}: {said[-400:]}"]
    tool = os.path.join(scratch, "native", "build-core", "chem_tool")
    paced = [i for i in ids if i in json_in(scratch, "data/pace.json").get("experiments", {})]
    survey = os.path.join(scratch, "native", "build-core", "pace_remade.json")
    with ThreadPoolExecutor(2) as beside:  # (Stage 461) the person run and the pace survey beside the record
        timed = beside.submit(timed_fanned, scratch, ids, run, tool)  # (Stage 1082)
        surveyed = beside.submit(run, [sys.executable, "-I", "tools/pace_survey.py", "--out", survey, *paced],
                                 scratch) if paced else None
        moved = recorded_held(scratch, ids, run, tool, sides, who=branch)
        timed, surveyed = timed.result(), surveyed.result() if surveyed else (0, "")
    if moved:
        return ids, moved
    if timed[0] != 0:
        return ids, [f"{', '.join(ids)}: the person run (its time) failed: {timed[1][-300:]}"]
    if paced:
        code, said = surveyed
        if code == 0:
            code, said = run([sys.executable, "-I", "tools/check_pace.py", "--update", survey], scratch)
            dear = [i for i, _ in FLOOR_OVER.findall(said or "")] if code != 0 else []
            beside = PACE_MAIN[scratch](dear) if dear and scratch in PACE_MAIN else None
            if beside:  # (Stage 974) once more, beside main's tip's survey of those over: main's own let through
                code, said = run([sys.executable, "-I", "tools/check_pace.py", "--update", survey, "--beside", beside], scratch)
                parts_said(scratch, said)
        if code != 0:
            return ids, [floor_failed(paced, said)]
        split = [i for i in paced if json_in(scratch, "bench/verify/parts.json").get(i, 1) > 1]
        if split:
            code, said = parts_run(run, scratch, tool, split)  # (Stage 873, 984)
            if code != 0:
                return ids, [f"{', '.join(split)}: pace's parts not made: {said[-300:]}"]
            parts_said(scratch, said)
    shares_pending(scratch, ids, f"its record made again on the merged build ({branch})")
    if commit:
        git("add", *[f for f in ("bench/verify", "data/pace.json", "data/times.json")
                     if os.path.exists(os.path.join(scratch, f))], cwd=scratch)
        if git("diff", "--cached", "--quiet", cwd=scratch, check=False).returncode != 0:
            git("commit", "-q", "-m", f"Stage {stage_of(branch)}: {', '.join(ids)}'s records made again on the merged "
                "build (both sides had made them; the golden record within its readings' resolutions)", cwd=scratch)
    return ids, []


def later(scratch, what_of, said, record_approved, who=None):
    """(Stage 597) A record refused for readings beyond their resolution (SAID: chem_tool verify --record's output)
    made with --approved (RECORD_APPROVED() -> (code, output)) and its moved readings listed for the user: whether it
    was. Not where APPROVE_LATER=0, nor a run that failed for another reason (no record kept for a move)."""
    import approvals
    lines = approvals.moved_of(said)
    if not approvals.LATER or not lines:
        return False
    code, again = record_approved()
    if code not in (0, 3):
        return False
    approvals.listed(f"golden records ({what_of}) made again on the merged build", lines, who=who, cwd=scratch, id=what_of)
    return True


# (Stage 1082; Watch, 2026-12-23 22:25) a train's records on its tip made side by side, longest first, as records_fan
# makes a branch's (Stage 297): each experiment's run writes its own files alone (bench/verify/ID.*; its time to a copy
# of data/times.json, merged after). Until now one chem_tool ran them one after another, and each alone again where one
# moved: the game train of 20:43 spent 1,153 s so, d6d9361d9 from 21:59 past 22:22, every game stage behind it waiting.
# LAND_RECORDS_JOBS=1: one after another, as before
RECORDS_JOBS = int(os.environ.get("LAND_RECORDS_JOBS", "3"))


# (Stage 1089) a train's scratch whose records are to stop (its early run failed an entry no record explains):
# {scratch: threading.Event}; the fanned runs not yet started are not started, the train goes to its verdict
STOPS = {}


def stopped(scratch):
    e = STOPS.get(scratch)
    return bool(e and e.is_set())


def fanned(ids, one, jobs=None, scratch=None):
    """(Stage 1082) ONE(id) for each of IDS, JOBS at a time, the longest (records_fan's costs) first: {id: result}.
    (Stage 1089) None for those not started once SCRATCH's records are stopped."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import records_fan
    run = (lambda i: None if stopped(scratch) else one(i)) if scratch else one
    return records_fan.fan(records_fan.order(list(ids), records_fan.costs()), run, jobs or RECORDS_JOBS)


def timed_fanned(scratch, ids, run, tool):
    """(Stage 1082) IDS' person runs (their times) into SCRATCH's data/times.json: one run of them all where
    RECORDS_JOBS is 1 or one is asked, else each its own run into its own copy, merged: (code, output)."""
    times = os.path.join(scratch, "data", "times.json")
    if RECORDS_JOBS <= 1 or len(ids) < 2 or not os.path.exists(times):
        return run([tool, "verify", *ids, "--times", "data/times.json"], scratch)
    import tempfile
    import shutil
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import records_fan
    with tempfile.TemporaryDirectory(prefix="times_fan.") as d:
        def one(i):
            copy = os.path.join(d, f"{i}.times.json")
            shutil.copyfile(times, copy)
            return run([tool, "verify", i, "--times", copy], scratch)
        ran = {i: got for i, got in fanned(ids, one, scratch=scratch).items() if got is not None}
        done = {i: ran.get(i, (0, "")) for i in ids}  # (Stage 1089: stopped, not run; Stage 1194: it has no copy to read)
        runs = {i: open(os.path.join(d, f"{i}.times.json")).read() for i in ran if done[i][0] == 0}
        kept = open(times).read()
        text = records_fan.merged_times(kept, runs)
        if text != kept:
            open(times + ".tmp", "w").write(text)
            os.replace(times + ".tmp", times)
    bad = [done[i][0] for i in ids if done[i][0] != 0]
    return (bad[0] if bad else 0), "".join(done[i][1] for i in ids)


def recorded_held(scratch, ids, run, tool, sides, who=None):
    """(Stage 359; Stage 461 its own) IDS' golden records made again on SCRATCH's build, each held to the kept one
    within its readings' resolutions, else to each of SIDES' in turn: [] or what moved beyond. (Stage 597) One that
    moved beyond them all is recorded and listed for the user (tools/approvals.py, by WHO), not waited for. (Stage
    1082) Side by side, each its own run, where RECORDS_JOBS is over 1 and more than one is asked."""
    def record(these, approved=False):
        return run([tool, "verify", *these, "--record", "bench/verify"] + (["--approved"] if approved else []), scratch)
    if RECORDS_JOBS > 1 and len(ids) > 1:
        return recorded_fanned(scratch, ids, record, sides, who)
    code, said = record(ids)
    if code != 0:  # each alone, held to the kept record, then to each side's (2026-12-09's replay of 340's merge:
        moved = []  # copper_cycle's answers main's, its kept record the branch's)
        for i in ids:
            tried = set()  # (Stage 367) a train's sides are many: each record held to once, not to each side that has it
            for rev in (None, *sides):
                files = [f for f in git("ls-tree", "--name-only", rev or "HEAD", "bench/verify/", cwd=scratch).stdout.split()
                         if re.fullmatch(rf"bench/verify/{re.escape(i)}(\.readings|\.points)?\.jsonl", f)]
                kept = tuple(zip(files, git("rev-parse", *[f"{rev or 'HEAD'}:{f}" for f in files], cwd=scratch,
                                            check=False).stdout.split()))
                if rev and (not files or kept in tried):
                    continue
                tried.add(kept)
                if rev:
                    git("checkout", rev, "--", *files, cwd=scratch)
                code, said = record([i])
                if code == 0:
                    break
            else:
                if not later(scratch, i, said, lambda: record([i], approved=True), who):
                    moved.append(f"{i}: the golden record moved beyond its readings' resolution of both sides' on the "
                                 f"merged build (or a run failed): {said[-300:]}")
        return moved
    return []


def recorded_fanned(scratch, ids, record, sides, who=None):
    """(Stage 1082) recorded_held's, each experiment its own run, side by side: held to the kept record, then to each
    side's (written from its tree, not checked out: the runs share one index), each set of files once."""
    lock = threading.Lock()

    def files_of(rev, i):
        return [f for f in git("ls-tree", "--name-only", rev, "bench/verify/", cwd=scratch).stdout.split()
                if re.fullmatch(rf"bench/verify/{re.escape(i)}(\.readings|\.points)?\.jsonl", f)]

    def kept_of(rev, files):
        return tuple(zip(files, git("rev-parse", *[f"{rev}:{f}" for f in files], cwd=scratch, check=False).stdout.split()))

    def held(i):
        if stopped(scratch):  # (Stage 1089)
            return None
        code, said = record([i])
        if code == 0:
            return None
        tried = {kept_of("HEAD", files_of("HEAD", i))}
        for rev in sides:
            files = files_of(rev, i)
            kept = kept_of(rev, files)
            if not files or kept in tried:
                continue
            tried.add(kept)
            for f in files:
                text = git("show", f"{rev}:{f}", cwd=scratch).stdout
                with open(os.path.join(scratch, f), "w") as out:
                    out.write(text)
            code, said = record([i])
            if code == 0:
                return None
        with lock:
            if later(scratch, i, said, lambda: record([i], approved=True), who):
                return None
        return (f"{i}: the golden record moved beyond its readings' resolution of both sides' on the merged build (or "
                f"a run failed): {said[-300:]}")
    done = fanned(ids, held, scratch=scratch)
    return [done[i] for i in ids if done[i]]


def shares_pending(scratch, ids, why):
    """(Stage 416) Those of IDS whose shares the golden record made again left behind named in SCRATCH's
    bench/verify/shares_pending.txt (tools/shares.py pending): measured on main after the land. The ids named."""
    tool = os.path.join(scratch, "native", "build-core", "chem_tool")
    if not ids or not os.path.exists(tool):
        return []
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python3 -I leaves the script's own directory out
    import shares
    added, _ = shares.pending(ids, scratch, why)  # (one failing for another reason: ctest shares_drift says)
    if added:
        print(f"land: {', '.join(added)}'s shares wait for main (bench/verify/shares_pending.txt)")
    return added


def remake(args):
    """(Stage 359, make remake) The experiments a merge marked (tools/merge_records.py), their records made again on
    this worktree's build, the mark emptied; left for a commit (make gate first)."""
    mark = records_mark(out("rev-parse", "--path-format=absolute", "--git-dir"))
    ids = marked_records(open(mark).read()) if os.path.exists(mark) else []
    if not ids:
        print("land remake: nothing marked")
        return 0
    sides = [r for r in ("HEAD^1", "HEAD^2") if git("rev-parse", "-q", "--verify", r, check=False).returncode == 0]
    # (Stage 503) one side's whole, and checked first: made again only where the build differs. Not over records made
    # since the merge (make verify-record APPROVED=1, then make remake again)
    made_since = git("status", "--porcelain", "--", "bench/verify", "data/pace.json", "data/times.json").stdout.strip()
    if len(sides) == 2 and not made_since:
        one_side(ROOT, ids, "HEAD^2", "HEAD^1")
        code, said = records_run(["make", "-s", "core"], ROOT)
        held = records_held(ROOT, ids, "HEAD^2", ["HEAD^1"]) if code == 0 else []
        if held:
            print(f"land remake: {', '.join(held)}: one side's records are this build's, digest for digest: kept whole")
        ids = [i for i in ids if i not in held]
        if not ids:
            open(mark, "w").close()
            print("land remake: nothing to make again: git add bench/verify data, then commit")
            return 0
    print(f"land remake: {', '.join(ids)}: their records made again on this build (some minutes each)")
    made, failed = records_remade(ROOT, branch(), ids, commit=False, sides=sides if len(sides) == 2 else ())
    if failed:
        for line in failed:
            print(f"!! {line}")
        print("   a reading beyond its resolution is a behaviour change: with the user's approval, make verify-record "
              "APPROVED=1, then make remake again")
        return 1
    open(mark, "w").close()
    print(f"land remake: {', '.join(made) or 'nothing'} made again: git add bench/verify data, then commit")
    return 0


def next_version(spec_text, n):
    m = re.search(r"^Version (\d+)\.(\d+)\.(\d+)", spec_text, re.M)
    major, minor, patch = (int(x) for x in m.groups())
    return f"{major}.{n}.0" if n > minor else f"{major}.{minor}.{patch + 1}"


def entries_of(changelog):
    """CHANGELOG.md as (head, [entry]): each entry its '## ' heading line and the lines to the next."""
    parts = re.split(r"(?m)^(?=## )", changelog)
    return parts[0], parts[1:]


def settled_changelog(changelog, n):
    """(Stage 306) CHANGELOG.md as the train lands Stage N, settled where a merge left it so: (text, [what was done]).
    (Stage 358) The rule is the merge driver's (tools/merge_changelog.py's `settle`): an Unreleased entry of a stage
    released too goes where nothing of it is new (a copy a branch carried, 2026-12-08's 297 with 299's; a heading the
    union left alone, 2026-12-09's 348 and 352); the Unreleased entries first, Stage N's first of all; a blank line
    between entries. What is still wrong, the lint says."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python3 -I leaves the script's own directory out
    import merge_changelog
    changelog, done = merge_changelog.settle(changelog, own=n)
    changelog, dropped = released_copies_dropped(changelog, n)
    return changelog, done + dropped


ENTRY_HEAD = re.compile(r"^## (Unreleased|\d+\.\d+\.\d+) \((.*)\)\s*$")


def released_copies_dropped(changelog, n):
    """(Stage 798, docs/TDD_798_RELEASED_COPIES.md) CHANGELOG.md with every Unreleased entry of a stage this changelog has
    released already dropped (not Stage N's, not a part of a stage landed in parts): an older copy a branch carried of a
    stage it was made on (693 carried 12 of 675's commits; in their train 675 was versioned, then 693's merge brought
    675's older entry back: the lint refused it, and 7 branches left the train at 19:14 on 12-22). (text, [said])."""
    lines = changelog.split("\n")
    starts = [i for i, line in enumerate(lines) if line.startswith("## ")]
    stage_of_head = lambda h: (re.search(r"Stage (\d+)", h) or [None, None])[1]
    released = set()
    for i in starts:
        m = ENTRY_HEAD.match(lines[i])
        if m and m.group(1) != "Unreleased" and stage_of_head(m.group(2)):
            released.add(stage_of_head(m.group(2)))
    drop, said = [], []
    for k, i in enumerate(starts):
        m = ENTRY_HEAD.match(lines[i])
        if not m or m.group(1) != "Unreleased" or re.search(r"\bpart\b", m.group(2)):
            continue
        st = stage_of_head(m.group(2))
        if st and st != str(n) and st in released:
            end = starts[k + 1] if k + 1 < len(starts) else len(lines)
            drop.append((i, end))
            said.append(f"an Unreleased copy of Stage {st}, released above, dropped (a branch carried it)")
    for i, end in reversed(drop):
        del lines[i:end]
    return "\n".join(lines), said


def below_unreleased(changelog, version):
    """(Stage 805, docs/TDD_805_VERSIONED_BELOW_UNRELEASED.md) CHANGELOG.md with VERSION's entry put below every
    Unreleased entry (the newest version, above every other): another stage's Unreleased entry left in it (a stage
    that rode a train unnamed, 12-22 19:13: 675 and 693) stays first, as the lint wants. Before, every stage versioned
    after it was refused ("an Unreleased entry below a released one"): 717 at 20:00, 761 at 20:11."""
    lines = changelog.split("\n")
    starts = [i for i, line in enumerate(lines) if line.startswith("## ")]
    mine = next((k for k, i in enumerate(starts) if lines[i].startswith(f"## {version} (")), None)
    if mine is None:
        return changelog
    after = [k for k in range(mine + 1, len(starts)) if lines[starts[k]].startswith("## Unreleased ")]
    if not after:
        return changelog
    last = after[-1]
    a, b = starts[mine], starts[mine + 1]
    block = lines[a:b]
    end = starts[last + 1] if last + 1 < len(starts) else len(lines)
    rest = lines[:a] + lines[b:end]
    tail = lines[end:]
    if rest and rest[-1] != "":
        rest.append("")
    if block and block[-1] != "" and tail:
        block.append("")
    return "\n".join(rest + block + tail)


def versioned_texts(changelog, spec, n):
    """(Stage 318) CHANGELOG.md's and GAME_SPEC.md's texts with Stage N's version given, as the train gives it:
    (changelog, spec, version); version None where the stage has no Unreleased entry. (Stage 306) The changelog
    settled first (settled_changelog)."""
    changelog, _ = settled_changelog(changelog, n)
    heading = re.search(rf"^## Unreleased \((.*Stage {n}\b.*)\)$", changelog, re.M)
    if not heading:
        return changelog, spec, None
    version = next_version(spec, n)
    changelog = changelog[:heading.start()] + f"## {version} ({heading.group(1)})" + changelog[heading.end():]
    changelog = below_unreleased(changelog, version)
    spec = re.sub(r"^Version \d+\.\d+\.\d+", f"Version {version}", spec, count=1, flags=re.M)
    return changelog, spec, version


def version_ok(b, scratch, commit):
    """(Stage 318) The train's versioning asked of the pre-land's tree (SCRATCH at COMMIT): a CHANGELOG it would refuse
    fails the pre-land, said, rather than the train (2026-12-08: the conductor stopped on Stage 299's, for every stage)."""
    errors = versioning_errors(open(os.path.join(scratch, "CHANGELOG.md"), encoding="utf-8").read(),
                               open(os.path.join(scratch, "GAME_SPEC.md"), encoding="utf-8").read(), stage_of(b))
    if not errors:
        return True
    save_state(b, {**load_state(b), "result": "version", "version_errors": errors, "merge_commit": commit,
                   "ended": int(time.time())})
    print(f"land pre: CHANGELOG.md with Stage {stage_of(b)}'s version given does not lint: {'; '.join(errors)[:400]}: "
          "fix the entry on the branch, then make pre-land again")
    return False


def versioning_errors(changelog, spec, n):
    """(Stage 318) What the changelog's lint says once Stage N's version is given ([] where it is well formed): the
    pre-land asks it of its merge, so the train never meets it."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import lint_changelog
    changelog, spec, version = versioned_texts(changelog, spec, n)
    if version is None:
        return []
    return lint_changelog.lint(changelog, lint_changelog.spec_version_of(spec))


def signed_off(n, b, subjects):
    """Why the branch B's commits (SUBJECTS, a line each) hold no sign-off of Stage N (None: they do): the user's, or
    (Stage 600) the inbox's on the user's behalf, its request signed for that stage and branch (tools/inbox.py)."""
    ids = re.findall(rf"^Stage {n}: signed off by the inbox, on the user's behalf \(.*?inbox request (\d+)\)", subjects, re.M)
    # (Stage 864) the user's names its request too: their verdict is recorded on it, and is looked up as the inbox's is
    ids += re.findall(rf"^Stage {n}: signed off by the user\b.*?inbox request (\d+)", subjects, re.M)
    if not ids and re.search(rf"^Stage {n}: signed off by the user", subjects, re.M):
        return ("the user's sign-off names no inbox request: the inbox records the user's verdict on the stage's request (make "
                "inbox-user ID=R VERDICT=signed), then make ask-wait ID=R COMMIT=1 makes the commit that names it")
    if not ids:
        return (f"no sign-off on the branch (a commit 'Stage {n}: signed off by the user ...', or the inbox's: make ask, "
                "make ask-wait): no stage is complete without its sign-off")
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import inbox
    whys = [inbox.not_signed(int(r), n, b) for r in ids]
    if None in whys:  # (Stage 1591) the train looks again
        import review_gate
        return review_gate.lock(inbox.load(int(ids[whys.index(None)])), "HEAD") or None
    return f"the sign-off is not in the inbox's records: {'; '.join(whys)}"


PACE_MOVERS = ("native/core/", "native/game/", "native/tables/", "native/datagen/", "native/hosts/headless/",
               "native/cmake/", "native/CMakeLists.txt", "native/third_party/", "data/")
# (Stage 1055; Dev: Stage 1040's citation registry is provenance alone, read by no build or run)
PACE_STILL = ("data/pace.json", "data/times.json", "data/shares.json", "data/sources.json", "data/schema/",
              "data/references.json", "data/references_todo.json")


def pace_moved(files, lines_of=None):
    """(Stage 676) The FILES that can move what an experiment costs: the kernel's, the lab's, chem_tool's and the data's.
    (Stage 1065) native/CMakeLists.txt not, where the branch adds test lines there alone (LINES_OF(f): its added and
    removed lines, main...HEAD's)."""
    got = [f for f in files if f.startswith(PACE_MOVERS) and not f.startswith(PACE_STILL) and not f.endswith(".md")]
    if PACE_TESTS_STILL == "1" and PACE_CMAKE in got:
        added, removed = (lines_of or branch_lines)(PACE_CMAKE)
        if not removed and added and all(PACE_TEST_LINE.match(l) for l in added):
            got.remove(PACE_CMAKE)
    return got


# (Stage 1065; Gate, 2026-12-23: in the 48 h to 20:40, 22 of 103 stages whose files held a pace held it for
# native/CMakeLists.txt alone, and in 8 of them every changed line was an add_test, a comment or a blank) a branch that
# adds test lines alone there holds no pace: a test's registration builds nothing chem_tool runs. Anything else held
# as before. LAND_PACE_TESTS_STILL=0: held, as before
PACE_TESTS_STILL = os.environ.get("LAND_PACE_TESTS_STILL", "1")
PACE_CMAKE = "native/CMakeLists.txt"
PACE_TEST_LINE = re.compile(r"^\s*(add_test\(|set_tests_properties\(|set_property\(TEST|#|$)")


def branch_lines(f):
    """(Stage 1065) F's lines main...HEAD adds and removes: (added, removed)."""
    got = git("diff", "-U0", "main...HEAD", "--", f, check=False).stdout or ""
    return ([l[1:] for l in got.splitlines() if l.startswith("+") and not l.startswith("+++")],
            [l[1:] for l in got.splitlines() if l.startswith("-") and not l.startswith("---")])


# (Stage 708; the inbox, question 186) what can move a carried body's picture on the GPU: the pass, its host, the screen's
# composing and the carry's own files (the files Stages 557, 578, 583, 612 and 649 changed)
CARRY_MOVERS = ("native/game/shader/", "native/hosts/godot/", "engines/godot/", "native/capi/src/", "native/game/src/optics",
                "native/game/src/ui_compose", "native/game/src/ui_impl.hpp", "native/game/src/tear", "data/plays/carried",
                "bench/carry/", "tools/carry_record.py")


def carry_moved(files):
    """(Stage 708) The FILES that can move how a carried body is shown on the GPU."""
    return [f for f in files if f.startswith(CARRY_MOVERS) and not f.endswith(".md")]


def carry_held(files, run=None, mac=None, mark=None, key=None):
    """(Stage 708; the inbox, question 186) Whether main's GPU carry record (bench/carry/*_gpu.json) holds on this tree
    (make carry-gpu: the play in the game, its frames read back from the GPU, some 3 min under the GPU's slot with no
    window shown), where FILES, the branch's own, can move it. No gate runs the GPU: a change to how a carried body is
    shown landed unseen. A tree that held is not run again (MARK keeps its key: the movers' files and the records).
    LAND_CARRY=0: not held, said."""
    if not (sys.platform == "darwin" if mac is None else mac) or not carry_moved(files):
        return True
    if os.environ.get("LAND_CARRY", "0") == "0":  # (Stage 776: on main after the land, tools/main_holds.py; 1: here too)
        print("land: main's GPU carry record held on main after the land (tools/main_holds.py; LAND_CARRY=1: here too)")
        return True
    run = run or (lambda argv: subprocess.run(argv, cwd=ROOT).returncode)
    mark = mark or os.path.join(out("rev-parse", "--absolute-git-dir"), "carry-held")
    key = key or (lambda: hashlib.sha256(out("ls-tree", "-r", "HEAD", "--", *[m.rstrip("/") for m in CARRY_MOVERS]).encode()).hexdigest())
    if os.path.exists(mark) and open(mark).read() == key():
        return True
    print("land: main's GPU carry record held on this tree (make carry-gpu, some 3 min on the GPU, no window shown)", flush=True)
    if run(["make", "-s", "carry-gpu", "LOCAL=only", "REASON=the hold of a land: the carry on this Mac's GPU"]) != 0:
        print("land: the GPU carry record did not hold (its lines are above): nothing queued. Where the carry is torn more "
              "than its record: mend it; where the change is meant, the record made again is the user's to approve (ask the "
              "inbox, then make carry-gpu-record, committed) and make land again (LAND_CARRY=0: queued all the same)")
        return False
    open(mark, "w").write(key())
    return True


def smooth_held(branch, files, base=None):
    """(Stage 696; the inbox, question 173) Whether each smooth record the branch changes (FILES) was walked on a commit
    at or past BASE (the main it last merged: their merge base): one walked before may hide rows main made since (Stage
    588). LAND_SMOOTH_STALE=1: queued all the same, said."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import smooth_record
    if not any(f.startswith("bench/smooth/") for f in files):
        return True
    base = base or out("merge-base", "HEAD", MAIN)

    def at(rev):
        def read(path):
            got = git("show", f"{rev}:{path}", check=False)
            try:
                return json.loads(got.stdout) if got.returncode == 0 else None
            except ValueError:
                return None
        return read
    stale = smooth_record.records_stale(files, base, at(MAIN), at("HEAD"),
                                        lambda a, b: git("merge-base", "--is-ancestor", a, b, check=False).returncode == 0)
    if not stale:
        return True
    for line in smooth_record.stale_said(branch, stale):
        print(line)
    if os.environ.get("LAND_SMOOTH_STALE", "1") == "1":  # (Stage 776: walks are main's; LAND_SMOOTH_STALE=0 refuses)
        print("land: queued all the same: main's walk holds it (Stage 776; LAND_SMOOTH_STALE=0: refused)")
        return True
    return False


# (Stage 1023, docs/TDD_1023_PACE_HELD_BEFORE_BOARDING.md; the inbox's q852, with Gate's q853) a game branch's pace held
# here again before it boards: the trains of 12-23 failed on kc's, vapour's and beer's instructions on the Mac (1.26-1.65
# times, the limit 1.25), which no branch gate counts (Linux has none), and each failure sent its train-mates round
# again. (Stage 1272) Since 2026-12-25 the branch gate's ARM pace job holds it (Stage 1118, the variable CI_PACE_ARM): a branch
# that job passed is held already, any other is held here. LAND_PACE_BRANCH=1: every one here, as before.
LAND_PACE_BRANCH = os.environ.get("LAND_PACE_BRANCH", "0")


def main_pace(moved=None, state=None, entry=None, base=None):
    """(Stage 1074; 914 refused on 2026-12-23 for syringes, which Stage 992 had made dearer on main) Main's own instructions
    for a branch's hold to stand beside, as a train's floors do (Stage 974): {"sha", "said", "figures"} of one of main's
    holds (tools/main_holds.py), or None. Only of the very main this branch has merged: a tip nothing that moves an
    instruction tells from it. LAND_PACE_BESIDE=0: None, held to the record alone."""
    if os.environ.get("LAND_PACE_BESIDE", "1") == "0":
        return None
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import main_holds
    paces = (state if state is not None else main_holds.read("holds.json", {})).get("paces") or []
    if state is None:
        paces = paces + main_holds.read("beside.json", [])  # (Stage 1127) those a land played (main_played)
    if not paces:  # (none kept, as on a runner, which has no main either: git is not asked)
        return None
    base = base or out("merge-base", "HEAD", "main")

    def differs(a, b):  # (a tip this clone lacks tells nothing: taken as another)
        got = subprocess.run(["git", "diff", "--name-only", a, b], cwd=ROOT, capture_output=True, text=True)
        return ["?"] if got.returncode != 0 else pace_moved(got.stdout.splitlines())
    for got in paces:
        if got.get("figures") and got.get("sha") and not (moved or differs)(got["sha"], base):
            e = main_holds.ledger_entry() if entry is None else entry
            return {**got, "said": f"{e.get('owner') or 'no owner yet'}: {e.get('note') or 'the error ledger has no note'}"[:300]}
    return None


def main_played(ids, base=None, tree=None, run=None):
    """(Stage 1127) Main's own instructions for IDS, played now on the main this branch has merged, in a tree of their own
    under this Mac's slots, and kept for the other branches on it: as main_pace gives them, or None where they were not
    counted. Stage 1080 was taken off a train of ten on 2026-12-24 for main's syringes: main's own hold, whose figures
    say so, still waited for the slots. One land's at a time; another's figures are looked at again first."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import main_holds
    covers = lambda got: got and all(i in got["figures"] for i in ids)
    base = base or out("merge-base", "HEAD", "main")
    tree = tree or os.path.join(cache_dir(), "pace-main")
    with open(tree + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        got = main_pace(base=base)
        if covers(got):
            return got
        if run is None:
            if not os.path.isdir(tree):
                subprocess.run(["git", "worktree", "add", "-q", "--detach", tree, base], cwd=ROOT)
            if subprocess.run(["git", "checkout", "-q", "--detach", "--force", base], cwd=tree).returncode != 0:
                return None

            def run(argv):
                # (ahead of other waiting runs, as main's own holds: Stage 1129; the train it may ride goes on meanwhile)
                env = {k: v for k, v in main_holds.held_env().items() if k not in ("PACE_BESIDE", "PACE_DEARER")}
                return subprocess.run(argv, cwd=tree, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True).stdout
        print(f"land: {', '.join(ids)} played on main's {base[:9]}, which this branch has merged: main's own, or the branch's?",
              flush=True)
        figures = main_holds.figures_of(run(["make", "-s", "pace-hold", "LOCAL=only", f"ONLY={' '.join(ids)}",
                                             "REASON=main's own figures beside a land's hold (Stage 1127)"]))
        if not all(i in figures for i in ids):
            print("land: main's own were not counted: held to the record alone")
            return None
        kept = [p for p in main_holds.read("beside.json", []) if p["sha"] != base]
        was = next((p["figures"] for p in main_holds.read("beside.json", []) if p["sha"] == base), {})
        main_holds.write("beside.json", [{"sha": base, "figures": {**was, **figures}}, *kept][:main_holds.PACES])
    return {"sha": base, "figures": figures, "said": "played on it by this land"}


# (Stage 1118, docs/TDD_1118_PACE_IN_THE_GATE.md) the job of a branch's own gate that holds its pace on GitHub's ARM runner
PACE_JOB = "gate (commit) / pace"


def arm_job(tip=None, gate=None, api=None):
    """(Stage 1118; its states, Stage 1323) Whether the gate that judges TIP (train.own_gate's: that very run, not the branch's newest, so that a gate
    asked again vouches for no other tip) passed its pace job: {"state": passed, failed, running (the gate goes on and its
    pace job has given no end) or none (no gate judges TIP), "said", "sha" the commit judged, "run", "job" their numbers}."""
    got = {"state": "none", "sha": None, "run": None, "job": None}
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import ci
    import commit_gate
    if gate is None:
        import train
        gate = train.own_gate
    verdict, sha, url, note = gate(tip or out("rev-parse", "HEAD"))
    if not sha or not url:
        return {**got, "said": "no gate judges this tip"} if not note else {**got, "state": "failed", "said": f"its gate could not be asked ({note[:80]})"}
    run_id = commit_gate.run_number({"details_url": url})
    try:
        checks = (api or commit_gate.gh_api(os.environ.get("GITHUB_REPOSITORY") or ci.repo()))(f"commits/{sha}/check-runs?per_page=100")
    except (RuntimeError, OSError, ValueError) as e:
        return {**got, "state": "failed", "said": f"its gate's jobs could not be asked ({str(e)[:80]})"}
    mine = [c for c in checks.get("check_runs", []) if c.get("name") == PACE_JOB and commit_gate.run_number(c) == run_id]
    ends = [c.get("conclusion") for c in mine]
    got.update(sha=sha, run=run_id, job=mine[0].get("id") if mine else None)
    if "success" in ends:
        return {**got, "state": "passed", "said": f"its gate held its pace on ARM ({url})"}
    going = verdict == "running" and not any(ends)
    return {**got, "state": "running" if going else "failed", "said":
            f"its gate's pace job {'ended ' + str(ends[0]) if ends and ends[0] else 'has not ended' if ends else 'did not run' if not going else 'has not begun'}"}


def arm_paced(tip=None, gate=None, api=None):
    """(Stage 1118) Whether the gate that judges TIP passed its pace job: (True or False, what is said)."""
    got = arm_job(tip, gate, api)
    return got["state"] == "passed", got["said"]


def arm_counts(job, log=None):
    """(Stage 1323) What the pace job JOB judged, from its log's lines (tools/check_pace.py hold): {"counted", "near", "mains"},
    ids each; None where the log is not had or has no such line (a gate from before)."""
    import ci
    if not job:
        return None
    try:
        text = log(job) if log else ci.gh("api", "--allow-escape-sequences", f"repos/{os.environ.get('GITHUB_REPOSITORY') or ci.repo()}/actions/jobs/{job}/logs")
    except (ci.Offline, OSError, ValueError):
        return None
    lines = [json.loads(m) for m in re.findall(r"check_pace: arm (\{.*\})", text or "")]
    return {k: sorted({i for l in lines for i in l.get(k, [])}) for k in ("counted", "near", "mains")} if lines else None


def arm_near():
    """(Stage 1323) Of this tip's passed pace job, the experiments too close to their ceiling for ARM to judge."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    return (arm_counts(arm_job()["job"]) or {}).get("near", [])


def gate_will_count(job=None, others=None, on=None):
    """(Stage 1323) Why this tip's count is left to its own gate, or "": the gate runs and its pace job has not ended, or no
    gate judges the tip yet and other stages are queued: the conductor then asks its gate and boards it only once that passed
    (train.own_gate; the pace job is part of the verdict). Alone in the queue it may board with none (train.gateless_tier)."""
    job = job or arm_job()
    if job["state"] == "running":
        return "its gate runs and counts it on ARM, and it boards once that gate passes"
    if job["state"] != "none":
        return ""
    if others is None:
        import train
        with train.Queue() as q:
            others = [it for it in q.items if it["branch"] != branch()]
    if not others:
        return ""
    if on is None:
        import ci
        try:
            on = json.loads(ci.gh("api", f"repos/{ci.repo()}/actions/variables/CI_PACE_ARM")).get("value") == "1"
        except (ci.Offline, OSError, ValueError):
            on = False
    return "other stages are queued: the conductor asks its gate, which counts it on ARM, before it boards" if on else ""

def mac_uncounted(state=None, show=None):
    """(Stage 1118) The experiments of main that this Mac's own newest hold of it (tools/main_holds.py) counted nothing of:
    they do not play to their end there, so holding them here would hold nothing. None known: none."""
    import main_holds
    paces = (state if state is not None else main_holds.read("holds.json", {})).get("paces") or []
    if not paces or not paces[0].get("figures"):
        return set()
    text = (show or (lambda sha: git("show", f"{sha}:data/pace.json", check=False).stdout))(paces[0]["sha"])
    return set(json.loads(text)["experiments"]) - set(paces[0]["figures"]) if text else set()


def pace_unrated(pace=None, arm=None, uncounted=mac_uncounted):
    """(Stage 1118) The short experiments GitHub's ARM runner holds to nothing and this Mac would hold: no ratio to the Mac's
    in tools/ci/pace_arm.json, and not among those the Mac counts nothing of either."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import check_pace
    read = lambda p: json.load(open(os.path.join(ROOT, p)))
    ratios, none = (arm or read(check_pace.ARM))["ratios"], uncounted()
    return sorted(i for i in check_pace.shorts((pace or read("data/pace.json"))["experiments"]) if not ratios.get(i) and i not in none)


# (Stage 1153, docs/TDD_1153_PACE_OWNED.md; the inbox's answer to q1071, the edge agreed with Gate, 2026-12-24) a branch
# whose pace-moving files are its experiments' own (data/benches/X.json, data/tutorials/X.json, an id's entry in
# data/experiments.json) holds only the experiments that own them: `chem_tool pace ID` (pace.cpp) reads that id's entry,
# its bench and its tutorial, beside the shared data. In the 24 h to 10:00 on 12-24 the lands' holds took 48 slot-hours;
# 1080 (its bench drop_plumes and experiments.json) held all 88 short experiments for 57 minutes on 5 slots. A bench
# or a session no experiment owns holds nothing, said. Anything else (native/, the shared data, data/plays) holds every
# one, as before; main's own hold after a land still counts every one. LAND_PACE_OWNED=0: every one, as before
PACE_OWNED = os.environ.get("LAND_PACE_OWNED", "1")
OWNED_FILE = re.compile(r"^data/(benches|tutorials|sessions)/[^/]+\.json$")
EXPERIMENTS = "data/experiments.json"


def pace_owned(files, at_tip, at_base):
    """(Stage 1153) The experiments FILES (the branch's pace-moving ones) are the own files of: (ids, files no experiment
    owns), or None where any is not an experiment's own (every one held). AT_TIP(path), AT_BASE(path): that file parsed
    at the branch's tip and at its merge base with main (None where absent or not parsed). No worktree is read: the
    gate's ARM job may call it too."""
    if PACE_OWNED == "0" or not files or not all(OWNED_FILE.match(f) or f == EXPERIMENTS for f in files):
        return None
    tip = at_tip(EXPERIMENTS)
    if not isinstance(tip, dict) or not isinstance(tip.get("experiments"), list):
        return None
    owners = {}
    for e in tip["experiments"]:
        for k in ("bench", "tutorial"):
            if e.get(k):
                owners.setdefault(os.path.normpath(os.path.join("data", e[k])), set()).add(e["id"])
        if e.get("tutorial"):
            t = at_tip(os.path.normpath(os.path.join("data", e["tutorial"])))
            if isinstance(t, dict) and t.get("bench"):
                path = os.path.normpath(os.path.join("data", os.path.dirname(e["tutorial"]), t["bench"]))
                owners.setdefault(path, set()).add(e["id"])
    ids, unowned = set(), []
    for f in files:
        if f == EXPERIMENTS:
            base = at_base(EXPERIMENTS)
            if not isinstance(base, dict) or not isinstance(base.get("experiments"), list):
                return None
            if {k: v for k, v in base.items() if k != "experiments"} != {k: v for k, v in tip.items() if k != "experiments"}:
                return None
            was = {e.get("id"): e for e in base["experiments"]}
            now = {e.get("id"): e for e in tip["experiments"]}
            ids |= {i for i in set(was) | set(now) if was.get(i) != now.get(i)}
        elif f in owners:
            ids |= owners[f]
        else:
            unowned.append(f)
    return ids, unowned


def git_json(rev):
    """(Stage 1153) A reader of REV's files, parsed: None where absent or not JSON."""
    def read(path):
        got = git("show", f"{rev}:{path}", check=False)
        try:
            return json.loads(got.stdout) if got.returncode == 0 else None
        except ValueError:
            return None
    return read


def self_test_1153():
    """(Stage 1153) Owned files hold their owners alone; every owner of a shared bench; an experiments.json entry its id;
    anything else, or experiments.json changed outside its entries, None; an unowned bench nothing, named."""
    assert land_env().get("SLOTS_LAND") == "1"  # (Stage 1238)
    os.environ["LAND_SLOTS_FIRST"] = "0"
    try:
        assert land_env().get("SLOTS_LAND") == os.environ.get("SLOTS_LAND")
    finally:
        del os.environ["LAND_SLOTS_FIRST"]
    exps = {"format": 1, "experiments": [{"id": "demo", "bench": "benches/lab.json", "tutorial": "tutorials/demo.json"},
                                         {"id": "free_lab", "bench": "benches/lab.json", "tutorial": "tutorials/free.json"},
                                         {"id": "alum", "bench": "benches/alum.json", "tutorial": "tutorials/alum.json"}]}
    files = {EXPERIMENTS: exps, "data/tutorials/alum.json": {"bench": "../benches/alum_t.json"}}
    tip, base = files.get, {EXPERIMENTS: exps}.get
    assert pace_owned(["data/tutorials/alum.json"], tip, base) == ({"alum"}, [])
    assert pace_owned(["data/benches/alum_t.json"], tip, base) == ({"alum"}, []), "the tutorial's own bench"
    assert pace_owned(["data/benches/lab.json"], tip, base) == ({"demo", "free_lab"}, []), "every owner"
    assert pace_owned(["data/benches/osmosis.json", "data/sessions/pressure.json"], tip, base) == (
        set(), ["data/benches/osmosis.json", "data/sessions/pressure.json"])
    assert pace_owned(["data/species.json"], tip, base) is None
    assert pace_owned(["data/tutorials/alum.json", "native/game/src/kc.cpp"], tip, base) is None
    assert pace_owned(["data/plays/zoom_back.json"], tip, base) is None
    added = dict(exps, experiments=exps["experiments"] + [{"id": "new", "bench": "benches/new.json"}])
    assert pace_owned([EXPERIMENTS], {EXPERIMENTS: added}.get, base) == ({"new"}, [])
    assert pace_owned([EXPERIMENTS], {EXPERIMENTS: dict(exps, format=2)}.get, base) is None, "outside its entries"
    assert pace_owned([EXPERIMENTS], tip, lambda p: None) is None, "the base not read"
    global PACE_OWNED
    saved, PACE_OWNED = PACE_OWNED, "0"
    try:
        assert pace_owned(["data/tutorials/alum.json"], tip, base) is None
    finally:
        PACE_OWNED = saved


def land_env():
    """(Stage 1238) The environment of a land's own hold: its slots asked after the train's and ahead of other sessions'
    builds. LAND_SLOTS_FIRST=0: by when it asked, as before."""
    return dict(os.environ, **({"SLOTS_LAND": "1"} if os.environ.get("LAND_SLOTS_FIRST", "1") != "0" else {}))


def pace_held(files, run=None, mac=None, tool=None, mark=None, beside=main_pace, arm=arm_paced, unrated=pace_unrated,
              played=main_played, owned_of=None, shorts_of=None, near=arm_near, later=gate_will_count):
    """(Stage 676) Whether the short experiments' instructions hold on this tree's build (make pace-hold, about a minute),
    where FILES, the branch's own, can move them. GitHub's runners count no instructions, and the commit gate's budget
    leaves the dearest experiments' records out: Stage 591 landed with hydrate at 2.9 times its cost and no gate said so.
    A build that held is not run again (MARK keeps its digest). LAND_PACE=0: not held, said. (Stage 1118) Where the lands'
    hold is off (LAND_PACE_BRANCH=0) and nobody asks it (LAND_PACE=1): the branch's gate held it on ARM, but for the
    experiments with no ratio there, held here alone; a branch whose gate did not (ARM) is held here whole."""
    if not (sys.platform == "darwin" if mac is None else mac) or not pace_moved(files):
        return True
    if os.environ.get("LAND_PACE") == "0":  # (Stage 776: on main)
        print("land: the experiments' instructions held on main after the land (tools/main_holds.py; LAND_PACE=1: here too)")
        return True
    only = []
    # (Stage 1153) its experiments' own files alone: those experiments alone (never an empty ONLY=: the whole catalogue)
    got = (owned_of or (lambda fs: pace_owned(fs, git_json("HEAD"), lambda f: git_json(out("merge-base", "HEAD", "main"))(f))))(
        pace_moved(files))
    owned = None
    if got is not None:
        ids, unowned = got
        if unowned:
            print(f"land: the pace: {', '.join(unowned)}: no experiment's own (data/experiments.json): none held for it")
        if shorts_of is None:
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            import check_pace
            shorts_of = lambda: check_pace.shorts(json.load(open(os.path.join(ROOT, "data", "pace.json")))["experiments"])
        owned = [i for i in shorts_of() if i in ids]
        if not owned:
            print("land: the pace: its files are no short experiment's own: nothing to hold (Stage 1153)")
            return True
        print(f"land: the pace: its files are {', '.join(owned)}'s own alone: those held (Stage 1153)", flush=True)
        only = owned
    if os.environ.get("LAND_PACE") is None and LAND_PACE_BRANCH == "0":  # (Stage 1118)
        passed, said = arm()
        why = "" if passed else later()  # (Stage 1323)
        if why:
            print(f"land: the pace: {said}: not held on this Mac: {why}", flush=True)
            return True
        close = [i for i in near() if owned is None or i in owned] if passed else []
        only = (list(dict.fromkeys([i for i in unrated() if owned is None or i in owned] + close)) if passed else (owned or []))
        print(f"land: the pace: {said}" + ("" if passed else ": held on this Mac")
              + (f"; with no ratio there, or within 2 % of a ceiling, held on this Mac: {', '.join(only)}" if only else ""), flush=True)
        if passed and not only:
            return True
    run = run or (lambda argv: subprocess.run(argv, cwd=ROOT, env=land_env()).returncode)  # (Stage 1238)
    tool = tool or os.path.join(ROOT, "native", "build-core", "chem_tool")
    mark = mark or os.path.join(out("rev-parse", "--absolute-git-dir"), "pace-held")

    def key():
        h = hashlib.sha256()
        for f in (tool, os.path.join(ROOT, "data", "pace.json"), os.path.join(ROOT, "tools", "check_pace.py")):
            h.update(open(f, "rb").read() if os.path.exists(f) else b"-")
        return h.hexdigest() + "".join(f" {i}" for i in only)
    # (Stage 1055; Dev, 2026-12-23: stage-1052's land said "chem_tool does not build" where a busy Mac's slots refused it)
    # LOCAL=only, as the hold's own run (Stage 682): a land waits in the background for this Mac's slots
    if run(["make", "-s", "chem-tool", "LOCAL=only", "REASON=the hold of a land: its build, on this Mac"]) != 0:
        print("land: chem_tool does not build: nothing queued")
        return False
    if os.path.exists(mark) and open(mark).read() == key():
        return True
    print("land: the short experiments' instructions held to data/pace.json (make pace-hold, about a minute)", flush=True)
    # (Stage 682) LOCAL=only: a land waits in the background as it is, so its hold waits for this Mac's slots however long;
    # a busy Mac's refusal (slots.py's 75) was said as an experiment's slowdown
    dearer = os.path.abspath(mark + ".dearer")

    def hold(mains, ids):
        saved = {k: os.environ.pop(k, None) for k in ("PACE_BESIDE", "PACE_DEARER")}  # (Stage 1074) (a caller's own is not a land's)
        try:
            if mains:
                with open(mark + ".beside", "w") as f:
                    json.dump(mains, f)
                os.environ["PACE_BESIDE"] = os.path.abspath(mark + ".beside")
            if os.path.exists(dearer):
                os.remove(dearer)
            os.environ["PACE_DEARER"] = dearer
            return run(["make", "-s", "pace-hold", "LOCAL=only", *([f"ONLY={' '.join(ids)}"] if ids else []),
                        "REASON=the hold of a land: this Mac alone counts instructions"])
        finally:
            for k, v in saved.items():
                os.environ.pop(k, None)
                if v is not None:
                    os.environ[k] = v
    mains = beside()
    rc = hold(mains, only)
    if rc != 0 and os.path.exists(dearer) and os.environ.get("LAND_PACE_BESIDE", "1") != "0":
        # (Stage 1127) dearer than the record, and main's own figures not known for it: played, and those alone held again
        # beside them, by the same rule (Stage 1074). What the first hold let by was held then
        ids = json.load(open(dearer))
        if any(i not in ((mains or {}).get("figures") or {}) for i in ids):
            mains = played(ids)
            if mains:
                rc = hold(mains, ids)
    if rc != 0:
        print("land: the hold did not pass (its own lines are above): nothing queued. Where it names an experiment that costs "
              "over a quarter more than its record: make it cheaper; a slower pace is the user's alone to accept (ask the "
              "inbox): then make pace-work ONLY=... WHY='Stage N: ... (the user, DATE)', committed, and make land again")
        return False
    open(mark, "w").write(key())
    return True


def takes_its_place(mine, tip, request, holds=None):
    """(Stage 1970) Whether TIP, signed by REQUEST, takes the place of MINE, its branch's queued entry: not where that holds TIP
    (its sign-off commit, the session's own later land), nor where a later request queued it."""
    holds = holds or (lambda top, base: git("merge-base", "--is-ancestor", base, top, check=False).returncode == 0)
    return not holds(mine["tip"], tip) and int((mine.get("signoff") or {}).get("request") or 0) <= int(request)


def queue_signed(b, tip, request):
    """(Stage 1018; the inbox's answer to q734 and its rejection of 736) B's TIP, signed by the inbox's REQUEST, queued
    by the sign-off itself with no worktree touched: the checks of a land that need none (the records' scope, the
    conflicts the train would meet, its own gate), then the queue entry, carrying the sign-off. pace, carry and smooth
    hold on main after the land (Stage 776). 0 where queued (or queued already, or landed), 1 where a check refused it:
    the session's own land then."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import inbox
    import records_scope
    import train
    n = stage_of(b)
    why = inbox.not_signed(int(request), n, b)
    if not why:
        import review_gate
        why = review_gate.lock(inbox.load(int(request)), tip)  # (Stage 1591)
    if why:
        print(f"land: queue-signed: {why}")
        return 1
    if git("merge-base", "--is-ancestor", tip, MAIN, check=False).returncode == 0:
        print(f"land: queue-signed: {b} at {tip[:9]} is in main already")
        return 0
    with train.Queue() as q:
        at = next((i for i, it in enumerate(q.items) if it["branch"] == b), len(q.items))
        mine, ahead = q.items[at:at + 1], q.items[:at]
    if mine and not takes_its_place(mine[0], tip, request):
        print(f"land: queue-signed: {b} is queued already (at {mine[0]['tip'][:9]}): left as it is")
        return 0
    # (Stage 1970, docs/TDD_1970_THE_NEWER_SIGNED_TIP.md) an older tip gives its place to the one signed now; where that one is
    # refused below, the older stays, signed as it is
    was = f" in the place of its older tip {mine[0]['tip'][:9]}" if mine else ""
    refused = records_scope.check(tip=tip)
    if refused:
        print(f"land: queue-signed: {refused}")
        return 1
    with_main, found = queue_conflicts(tip, out("rev-parse", MAIN), ahead)
    if with_main:
        for line in conflicts_said(b, with_main, found):
            print(line)
        return 1
    got = train.own_gate(tip)
    if got[0] == "failed":
        print(f"land: queue-signed: {train.own_gate_said(b, got)}: not queued (the session fixes it and lands)")
        return 1
    if git("remote", check=False).stdout.strip():  # (no force: where the session pushed past it, its own push stands)
        git("push", "-q", "origin", f"{tip}:refs/heads/{b}", check=False)
    trees, _ = worktrees()
    place = train.enqueue(b, tip, trees.get(b, ROOT), None, None, behind=[x for x, _ in found],
                          signoff={"request": int(request), "by": "inbox"})
    print(f"land: queue-signed: {b} at {tip[:9]} queued by its sign-off (inbox request {request}){was}, {place} in the "
          "queue; the conductor " + ("starts" if train.start_conductor() else "runs already"))
    return 0


# (Stage 1059; Flow, 2026-12-23 19:58: 1055 and 1056 were queued at their signed tips by the inbox's sign-off (Stage
# 1018) and boarded; their sessions' `make ask-wait COMMIT=1 && make land` then committed the sign-off, pushed it and
# queued the branch again at that commit: its own gate asked afresh ("held for it, at most 90 min"), the queue's tip moved
# under the train carrying it, and a second train for a sign-off commit alone) a land whose branch is queued by its
# sign-off at an ancestor, the commits since being sign-off commits alone, waits for that entry. LAND_SIGNED_RIDES=0: as before
SIGNED_RIDES = os.environ.get("LAND_SIGNED_RIDES", "1")
SIGNOFF_SUBJECT = re.compile(r"^Stage \d+[a-z]?: signed off by ")


def queued_by_signoff(b, tip, items=None, log_of=None):
    """(Stage 1059) The tip B is queued at by its sign-off (an entry with "signoff"), where TIP adds sign-off commits
    alone to it; else None."""
    if SIGNED_RIDES == "0":
        return None
    if items is None:
        import train
        with train.Queue() as q:
            items = list(q.items)
    mine = [e for e in items if e.get("branch") == b and e.get("signoff") and e.get("tip")]
    if not mine or mine[0]["tip"] == tip:
        return None
    rode = mine[0]["tip"]
    log_of = log_of or (lambda a, z: git("log", "--format=%s", f"{a}..{z}", check=False).stdout
                        if git("merge-base", "--is-ancestor", a, z, check=False).returncode == 0 else None)
    subjects = log_of(rode, tip)
    if subjects is None:
        return None
    lines = [s for s in subjects.splitlines() if s.strip()]
    return rode if lines and all(SIGNOFF_SUBJECT.match(s) for s in lines) else None


# (Stage 1203, docs/TDD_1203_LAND_WRITES_THEM.md; Watch, 2026-12-24) the files a script writes from the data, held to it by
# a check each: where a merge of main left one behind (the merge driver keeps ours and marks it, and only a train's merge
# acts on the mark), the land writes and commits it before its tip is queued. 1152 and 1177 each lost a gate, and 1177 its
# place on a train, to credits_drift alone. LAND_WRITES=0: as before
WRITTEN_FROM_DATA = (("tools/credits.py", "data/CREDITS.md"), ("tools/simplifications.py", "GAME_SPEC.md"),
                     ("tools/puzzle_places.py", "docs/roadmap/PUZZLE_PLACES.md"))  # (Stage 1919)


def written_from_data(n, cwd=None, run=None):
    """(Stage 1203) The files of WRITTEN_FROM_DATA not as the data writes them, written and committed: their names. One
    whose writer fails, or that is behind still, is left as it was: its gate says it."""
    if os.environ.get("LAND_WRITES", "1") == "0":
        return []
    cwd = cwd or ROOT
    run = run or (lambda tool, *a: subprocess.run([sys.executable, "-I", tool, *a], cwd=cwd, capture_output=True, text=True).returncode)
    done = []
    for tool, f in WRITTEN_FROM_DATA:
        if not os.path.exists(os.path.join(cwd, tool)) or run(tool) == 0:
            continue
        if run(tool, "--write") == 0 and run(tool) == 0:
            done.append(f)
        else:
            git("checkout", "-q", "--", f, cwd=cwd, check=False)
    if done:
        git("commit", "-q", "-m", f"Stage {n}: {' and '.join(done)} written again on the merged data\n\n"
            "By tools/land.py (Stage 1203): what their scripts write from data/, nothing else.", "--", *done, cwd=cwd)
        print(f"land: {', '.join(done)} written again on the merged data and committed (a merge had left it behind; Stage 1203)")
    return done


def self_test_1203():
    """(Stage 1203) A file behind its data is written and committed alone; one as it should be, one its writer cannot mend,
    and all of them where it is off, are left."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        g = lambda *a: subprocess.run(["git", "-c", "commit.gpgsign=false", *a], cwd=d, capture_output=True, text=True, check=True).stdout
        g("init", "-q")
        g("config", "user.name", "t")
        g("config", "user.email", "t@t")
        g("config", "commit.gpgsign", "false")
        os.makedirs(os.path.join(d, "tools"))
        os.makedirs(os.path.join(d, "data"))
        text = {"data/CREDITS.md": "old", "GAME_SPEC.md": "spec"}
        for f in ("tools/credits.py", "tools/simplifications.py"):
            open(os.path.join(d, f), "w").close()
        for f, t in text.items():
            with open(os.path.join(d, f), "w") as o:
                o.write(t)
        g("add", "-A")
        g("commit", "-q", "-m", "a merge")
        wants, stuck = {"data/CREDITS.md": "new", "GAME_SPEC.md": "spec"}, set()

        def run(tool, *a):
            f = dict(WRITTEN_FROM_DATA)[tool]
            if a and f not in stuck:
                with open(os.path.join(d, f), "w") as o:
                    o.write(wants[f])
            elif a:
                with open(os.path.join(d, f), "w") as o:
                    o.write("half")
            return int(open(os.path.join(d, f)).read() != wants[f])
        head = lambda: g("log", "-1", "--format=%s", "--name-only").split("\n")
        assert written_from_data(7, d, run) == ["data/CREDITS.md"]
        assert head()[0].startswith("Stage 7: data/CREDITS.md written again") and [x for x in head()[1:] if x] == ["data/CREDITS.md"], head()
        assert written_from_data(7, d, run) == [], "as the data writes it: nothing"
        wants["GAME_SPEC.md"] = "other"
        stuck.add("GAME_SPEC.md")
        assert written_from_data(7, d, run) == [] and g("status", "--porcelain") == "", "its writer cannot mend it: as it was"
        stuck.clear()
        os.environ["LAND_WRITES"] = "0"
        try:
            assert written_from_data(7, d, run) == []
        finally:
            del os.environ["LAND_WRITES"]


# (Stage 1567, docs/TDD_1567_WHAT_A_LAND_NAMES.md) What a land names is read in one place, for the entry it makes and for the
# one its sign-off made before it (Stage 1018), which took none of it: 1345 was held from 11:53 on 2026-12-26 for a stage its
# land named
def land_names(b, lanes, env=None):
    """What this land of B names, those given alone: {"priority": n} (Stage 371, the user's say), {"lane": one of LANES}
    (Stage 375), {"with": "stage-M"} (Stage 1038: boards only beside it), {"carries": ["N", ...]} (Stage 1142: signed stages
    below, carried by name whatever they left by; CARRIES=stage-N,stage-M or N,M)."""
    env = os.environ if env is None else env
    pr, lane, top = (env.get(k, "").strip() for k in ("LAND_PRIORITY", "LAND_LANE_OF", "LAND_WITH"))
    carries = sorted(set(re.findall(r"\b(?:stage-)?(\d+)\b", env.get("LAND_CARRIES", ""))) - {str(stage_of(b))})
    return {**({"priority": int(pr)} if re.fullmatch(r"-?\d+", pr) else {}), **({"lane": lane} if lane in lanes else {}),
            **({"with": top} if re.fullmatch(r"stage-\d+", top) and top != b else {}), **({"carries": carries} if carries else {})}


def land(args):
    os.environ["LAND_LANDING"] = "1"
    b = branch()
    n = stage_of(b)
    if n is None:  # (Stage 1236) no train can version it, and its merge would name no stage
        raise SystemExit(f"land: {b} has no stage number in its name: git branch -m stage-N, push it, ask its sign-off and land")
    trees, primary = worktrees()
    if git("status", "--porcelain", "--untracked-files=no").stdout.strip():
        raise SystemExit("land: the branch's tree has changes not committed")
    why = signed_off(n, b, out("log", "--format=%s", "main..HEAD"))
    if why:
        raise SystemExit(f"land: {why}")
    if LAND_TRAIN == "1" and not args.no_push:
        # (Stage 276) the land queue: the branch as signed off, landed by the conductor with the others ready beside it
        # after one full gate for them all (tools/train.py); this waits for its outcome (LAND_WAIT=0: returns at once)
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python3 -I leaves the script's own directory out
        import train
        written_from_data(n)  # (Stage 1203)
        tip = out("rev-parse", "HEAD")
        rode = queued_by_signoff(b, tip)
        if rode:  # (Stage 1059) queued by its sign-off already: that entry waited for, never a second train
            print(f"land: {b} queued at {rode[:9]} by its sign-off (Stage 1018); {tip[:9]} adds its sign-off commit "
                  "alone: that entry waited for, not queued again")
            names = land_names(b, train.LANES)
            if names and train.take_names(b, rode, names):  # (Stage 1567)
                print(f"land: {b}'s entry takes what this land names: {', '.join(f'{k} {v}' for k, v in sorted(names.items()))}")
            if os.environ.get("LAND_WAIT", "1") == "0":
                return 0
            return train.wait_for(b, int(time.time()), rode)
        # (Stage 357) a conflict the train would meet, said now, not a train later: with main, or with a branch queued
        # ahead (LAND_CONFLICTS=0: queued all the same)
        behind = []
        if os.environ.get("LAND_CONFLICTS", "1") != "0":
            with train.Queue() as q:
                ahead = [it for it in q.items if it["branch"] != b]
            with_main, found = queue_conflicts(tip, out("rev-parse", MAIN), ahead)
            if with_main or found:
                for line in conflicts_said(b, with_main, found):
                    print(line)
            if with_main:  # (Stage 859: said in its state too, for land-status and make errors)
                save_state(b, {**load_state(b), "train": "conflict", "train_at": int(time.time()),
                               "train_files": sorted(with_main), "train_hint": "refused at make land: conflicts with "
                               "main; merge main in by hand, then make land again"})
                return 1
            behind = [x for x, _ in found]  # (Stage 859) queued held behind them, not refused
            if behind:
                print(f"land: {b} queued held behind {', '.join(behind)}: it boards once they have left the queue, "
                      "merged with main then (the drivers may settle it; if not, it leaves with 'conflict')")
        if git("remote", check=False).stdout.strip():
            git("push", "-q", "origin", b, check=False)
            import flame_fields  # (Stage 505) its train's builds take the flame fields' rungs from the store
            flame_fields.share_here(say=lambda line: print(f"land: {line}"))
        # (Stage 447) the branch's own gate (CI's commit gate on its tip, or below it through documents alone): failed,
        # it boards no train (LAND_RED=1: queued all the same, e.g. a failure the branch knows is not its own)
        red = os.environ.get("LAND_RED", "") == "1"
        if not red:
            got = train.own_gate(tip)
            if got[0] == "failed":
                print(f"land: {train.own_gate_said(b, got)}")
                print("land: a branch whose own gate failed boards no train: fix it, push and make land again (Stage 477: "
                      "it asks the fixed tip's gate, and the conductor holds the branch until it passes; LAND_RED=1: "
                      "queued all the same)")
                return 1
            if got[0] == "running":
                print(f"land: its own gate runs on {(got[1] or '')[:9]}: the conductor holds it until it passes "
                      f"(at most {train.OWN_GATE_WAIT_S / 60:.0f} min)")
            elif got[0] == "main":
                print(f"land: its own gate failed on main's known failures alone ({got[3]}): boarded")
            elif got[0] is None and not got[3]:
                # (Stage 477, 489) a push runs no gate, and none judges the tip: the conductor boards it at once where
                # it rides alone (its train's gate its own), else asks its gate and holds it until it passes
                print(f"land: no gate judges {tip[:9]}: it boards at once where it rides alone; beside others, the "
                      f"conductor asks its gate and holds it until it passes (at most {train.OWN_GATE_WAIT_S / 60:.0f} min)")
        if not smooth_held(b, out("diff", "--name-only", "main...HEAD").splitlines()):
            return 1
        if not pace_held(out("diff", "--name-only", "main...HEAD").splitlines()):
            # (Stage 1023) queued already by its sign-off (Stage 1018, no worktree, no hold): out until it holds
            said = train.taken_out(b, "its land", "its pace did not hold on this Mac (make pace-hold)")
            if said:
                print(f"land: {said}")
            return 1
        if not carry_held(out("diff", "--name-only", "main...HEAD").splitlines()):
            return 1
        since = int(time.time())
        names = land_names(b, train.LANES)
        place = train.enqueue(b, tip, trees.get(b, ROOT), names.get("priority"), names.get("lane"), red=red, behind=behind,
                              with_top=names.get("with", ""),  # (Stage 1239: "": tied to none)
                              carries=names.get("carries", []))
        print(f"land: {b} at {tip[:9]} queued, {place} in the queue (tools/train.py queue); the conductor "
              + ("starts" if train.start_conductor() else "runs already") + f" (its log: {cache_dir()}/train.log)")
        if os.environ.get("LAND_WAIT", "1") == "0":
            return 0
        return train.wait_for(b, since, tip)
    t0 = time.time()
    lock = open(os.path.join(cache_dir(), "landing.lock"), "w")
    for _ in range(PRE_ROUNDS + 1):
        # (Stage 193) the pre-land and CI's verdict on it before the landing lock: another land is not held up while
        # this one waits for CI, and one that moved main meanwhile makes this pre-land again
        tip, main_tip = out("rev-parse", "HEAD"), out("rev-parse", "main")
        s = load_state(b)
        if not (s.get("branch_tip") == tip and s.get("main_tip") == main_tip and s.get("result") == "ok"
                and (LAND_CI != "1" or s.get("ci") == "ok")):
            print(f"land: the pre-land is for {str(s.get('branch_tip'))[:9]} on main's {str(s.get('main_tip'))[:9]} "
                  f"({s.get('result', 'none')}" + (f", CI {s.get('ci', 'not asked')}" if LAND_CI == "1" else "")
                  + "); made now")
            if pre(argparse.Namespace(force=False, approved=args.approved)) != 0:
                return 1
            s = load_state(b)
            main_tip = s["main_tip"]  # (Stage 119: made again if main moved meanwhile)
        print("land: waiting for any other land to finish") if not try_lock(lock) else None
        fcntl.flock(lock, fcntl.LOCK_EX)
        if out("rev-parse", "main") == main_tip:
            break
        fcntl.flock(lock, fcntl.LOCK_UN)
        print("land: another stage landed meanwhile: the pre-land again on main's new tip")
    else:
        raise SystemExit("land: main kept moving; make land again")
    if LAND_CI == "1":
        print(f"land: CI's full gate passed on {str(s.get('ci_on'))[:9]} {s.get('ci_url', '')}")
    if s["merge_commit"] != tip:
        git("merge", "--ff-only", "-q", s["merge_commit"])
    # the stage's version
    changelog = open(os.path.join(ROOT, "CHANGELOG.md"), encoding="utf-8").read()
    spec_path = os.path.join(ROOT, "GAME_SPEC.md")
    spec = open(spec_path, encoding="utf-8").read()
    changelog, settled = settled_changelog(changelog, n)  # (Stage 306)
    for note in settled:
        print(f"land: CHANGELOG.md settled: {note}")
    heading = re.search(rf"^## Unreleased \((.*Stage {n}\b.*)\)$", changelog, re.M)
    version = None
    if heading:
        version = next_version(open(os.path.join(primary, "GAME_SPEC.md"), encoding="utf-8").read(), n)
        changelog = changelog[:heading.start()] + f"## {version} ({heading.group(1)})" + changelog[heading.end():]
        spec = re.sub(r"^Version \d+\.\d+\.\d+", f"Version {version}", spec, count=1, flags=re.M)
        open(os.path.join(ROOT, "CHANGELOG.md"), "w", encoding="utf-8").write(changelog)
        open(spec_path, "w", encoding="utf-8").write(spec)
        lint = subprocess.run([sys.executable, "-I", "tools/lint_changelog.py"], cwd=ROOT)
        if lint.returncode != 0:
            raise SystemExit("land: CHANGELOG.md after the version: see above")
        git("commit", "-q", "-am", f"Stage {n}: GAME_SPEC {version}")
    # main: merged in its own checkout (a session's uncommitted work there is kept, or git refuses and says why)
    if out("rev-parse", "--abbrev-ref", "HEAD", cwd=primary) != "main":
        raise SystemExit(f"land: {primary} is not on main")
    if out("rev-parse", "HEAD", cwd=primary) != main_tip:
        raise SystemExit("land: main moved while landing; make land again")
    summary = summary_of(changelog, n)
    msg = f"Merge Stage {n}: {summary}" + (f" (GAME_SPEC {version})" if version else "")
    r = git("merge", "--no-ff", "-q", "-m", msg, b, cwd=primary, check=False)
    if r.returncode != 0:
        raise SystemExit(f"land: merging into main: {r.stderr.strip() or r.stdout.strip()}")
    landed = out("rev-parse", "HEAD", cwd=primary)
    print(f"land: Stage {n} on main at {landed[:9]} in {int(time.time() - t0)} s" + (f" (GAME_SPEC {version})" if version else ""))
    # the verification of main follows, when merges have stopped for a while (tools/verify_main.py)
    # (from the main checkout, which stays: a stage's worktree goes once it has landed)
    subprocess.run([sys.executable, "-I", os.path.join(primary, "tools", "verify_main.py"), "merged", landed],
                   cwd=primary, check=False)
    # (Stage 119) every other branch's pre-land made again on the new main, in the background
    if not args.no_refresh:
        start_refresh(primary, exclude=b)
    if not args.no_push and git("remote", check=False).stdout.strip():
        # (Stage 126) a push the remote refuses once is tried again (2026-11-30: "remote rejected main -> main
        # (failed)", then a plain retry went through)
        for attempt in range(3):
            r = git("push", "-q", "origin", "main", b, cwd=primary, check=False)
            if r.returncode == 0:
                break
            time.sleep(2 * (attempt + 1))
        print("land: pushed main and " + b if r.returncode == 0 else f"land: push failed: {r.stderr.strip()}")
        # (Stage 192) land/<branch> goes (a run on it goes on); CI's verdicts beside the local ones so far
        if s.get("ci_sha"):
            git("push", "-q", "origin", f":refs/heads/land/{b}", cwd=primary, check=False)
        line = ci_tool("compare")
        if line:
            print("land: " + line.splitlines()[-1])
    dropped = drop_scratch(b, s)
    print(f"land: the worktree can go: git worktree remove {trees.get(b, ROOT)}"
          + (f" (its pre-land's {dropped} removed)" if dropped else "") + "; tools/worktrees.py prune removes every landed one")
    return 0


def start_refresh(primary, exclude=None):
    log = open(os.path.join(cache_dir(), "refresh.log"), "a")
    subprocess.Popen([sys.executable, "-I", os.path.join(primary, "tools", "land.py"), "refresh"]
                     + (["--exclude", exclude] if exclude else []), cwd=primary, stdout=log, stderr=subprocess.STDOUT,
                     stdin=subprocess.DEVNULL, start_new_session=True)
    print("land: the land records of branches gone forgotten" + (", the other branches' pre-lands made again on the new main"
          if os.environ.get("LAND_REFRESH_PRE", "0") == "1" else "") + f", in the background ({os.path.join(cache_dir(), 'refresh.log')})")


# (Stage 451) the land directory's files that are no branch's record: the queue (a list), the shares' follow-up
# (tools/shares.py), the train's results and estimates; a refresh that read them as records of branches gone deleted
# them, and failed on the queue, from 2026-12-08 on
NOT_STATES = ("queue.json", "shares_follow.json", "main_known.json", "alarms.json", "smooth_blame.json", "timeouts.json")
# (Stage 982; Watch and the inbox, 2026-12-23 15:05) the train's files, never a branch's record: a land's refresh unlinked
# main-parts.<tip>...json while the game train was about to read it (check_pace --beside: FileNotFoundError), and the
# eight stages were searched for whose with none at fault. main-floors (974) the same; and the cache's own main_known,
# alarms, smooth_blame and timeouts (NOT_STATES) were forgotten at each land as branches' records
TRAIN_FILES = ("train.", "main-parts.", "main-floors.")


def a_state(f, s):
    """Whether F (its JSON S) is a branch's land record."""
    name = os.path.basename(f)
    return isinstance(s, dict) and name not in NOT_STATES and not name.startswith(TRAIN_FILES)


def forget_state(f):
    for g in (f, f[:-5] + ".gate.log", f + ".lock"):
        try:
            os.unlink(g)
        except OSError:
            pass


OUTCOME_KEEP_S = 86400  # (Stage 296) a train's outcome kept a day: its make land waits on it, land-status shows it


def recent_outcome(s, now=None):
    """(Stage 296) S holds a train's outcome from the last day: kept though its branch merged, for the make land
    waiting on it (tools/train.py wait_for), the banner and land-status; forgetting it at once left the waiter blind."""
    return bool(s.get("train")) and s.get("train_at", 0) > (time.time() if now is None else now) - OUTCOME_KEEP_S


def refresh_plan(states, main_tip, exists, merged, alive):
    """(Stage 119) Which pre-lands to make again on main's tip, and which records to forget: STATES {branch: its
    record}; EXISTS(branch) its worktree is there; MERGED(branch) its tip is in main; ALIVE(pid). A record whose
    branch is gone or merged is forgotten, but for a train's outcome of the last day (Stage 296); one running is
    left to itself (it runs again if main moved: PRE_ROUNDS); one on main's tip already is current; a conflict is
    made again too (main may have resolved it)."""
    again, forget = [], []
    for b, s in sorted(states.items()):
        if not exists(b) or merged(b):
            if not recent_outcome(s):
                forget.append(b)
        elif s.get("result") == "running" and alive(s.get("pid")):
            continue
        elif s.get("main_tip") != main_tip:
            again.append(b)
    return again, forget


def refresh(args):
    """Every other branch's pre-land made again on main's tip, one at a time (a land's after it, in the background).
    One refresh at a time on the machine: a later one waits, then finds main's newest tip. (Stage 451) The records
    of branches merged or gone forgotten; the pre-lands made again only with LAND_REFRESH_PRE=1."""
    # (Stage 1125) git's own upkeep, one at a time and in the slots, where git's automatic one started 110 at once
    subprocess.Popen([sys.executable, "-I", os.path.join(os.path.dirname(os.path.abspath(__file__)), "git_upkeep.py"), "run"],
                     stdin=subprocess.DEVNULL, start_new_session=True)
    lock = open(os.path.join(cache_dir(), "refresh.lock"), "w")
    fcntl.flock(lock, fcntl.LOCK_EX)
    trees, _ = worktrees()

    def merged(b):
        return git("merge-base", "--is-ancestor", b, "main", check=False).returncode == 0

    states = {}
    for f in glob.glob(os.path.join(cache_dir(), "*.json")):
        try:
            s = json.load(open(f))
        except (OSError, ValueError):
            continue
        if not a_state(f, s):  # (Stage 451) the queue, the shares' follow-up, the train's files: never a branch's
            if os.path.basename(f).startswith(TRAIN_FILES) and time.time() - os.path.getmtime(f) > 7 * 24 * 3600:
                forget_state(f)
            continue
        b = next((t for t in trees if state_path(t) == f), None)
        if b is None:  # (no worktree: forgotten once its branch is merged or gone, or after a week)
            name = os.path.basename(f)[:-5]
            known = git("rev-parse", "-q", "--verify", f"refs/heads/{name}", check=False).returncode == 0
            if (not known or merged(name) or time.time() - os.path.getmtime(f) > 7 * 24 * 3600) and not recent_outcome(s):
                forget_state(f)
            continue
        if b != args.exclude:
            states[b] = s

    main_tip = out("rev-parse", "main")
    again, forget = refresh_plan(states, main_tip, lambda b: os.path.isdir(trees.get(b, "")), merged, pid_alive)
    for b in forget:
        forget_state(state_path(b))
    if os.environ.get("LAND_REFRESH_PRE", "0") != "1":
        # (Stage 451) the other branches' pre-lands are not made again: the train's gate is a land's (Stage 306), and
        # from 2026-12-08 to 13 every refresh failed before it made one (the queue's list read as a branch's record)
        # with nothing missed; LAND_REFRESH_PRE=1 makes them again
        if again:
            print(f"{time.strftime('%m-%d %H:%M:%S')} refresh: {len(forget)} records forgotten; pre-lands not made "
                  f"again ({', '.join(again)}; LAND_REFRESH_PRE=1 makes them)", flush=True)
        return 0
    for b in again:
        tree = trees[b]
        script = os.path.join(tree, "tools", "land.py")
        if not os.path.exists(script):
            continue
        print(f"{time.strftime('%m-%d %H:%M:%S')} refresh: {b} on main's {main_tip[:9]}", flush=True)
        env = dict(os.environ, LAND_NICE=os.environ.get("LAND_NICE", "5"), LAND_REFRESHING="1")
        r = subprocess.run([sys.executable, "-I", script, "pre"], cwd=tree, env=env, capture_output=True, text=True)
        print((r.stdout + r.stderr).strip(), flush=True)
    return 0


def self_test_503():
    """(Stage 503) A merge's marked records: taken one side's whole (the side that moved the record), and held where
    the build gives them digest for digest; both sides moved it: not checked, made again."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@t")

        def g(*a):
            return subprocess.run(["git", *a], cwd=d, env=env, capture_output=True, text=True, check=True).stdout.strip()

        def put(record=None, points=None, steps=None, parts=None):
            os.makedirs(os.path.join(d, "bench", "verify"), exist_ok=True)
            os.makedirs(os.path.join(d, "data"), exist_ok=True)
            for f, text in (("alum.jsonl", record), ("alum.readings.jsonl", record), ("alum.points.jsonl", points)):
                if text is not None:
                    open(os.path.join(d, "bench", "verify", f), "w").write(text + "\n")
            pace = json_in(d, "data/pace.json") or {"experiments": {"alum": {}, "ksp": {"all_steps": 1}}}
            if steps is not None:
                pace["experiments"]["alum"]["all_steps"] = steps
            if parts is not None:
                pace["experiments"]["alum"]["parts"] = [{"points": parts}]
                pace["experiments"]["alum"]["worst"] = len(parts) + (steps or 0)  # (the CPU's: never alike twice)
            open(os.path.join(d, "data", "pace.json"), "w").write(json.dumps(pace, indent="\t") + "\n")
            open(os.path.join(d, "bench", "verify", "parts.json"), "w").write('{"alum": 4}')
            g("add", "-A")

        def commit(name, start, **kw):
            g("checkout", "-q", "--detach", start)
            put(**kw)
            g("commit", "-qm", name)
            return g("rev-parse", "HEAD")
        g("init", "-q", "-b", "m")
        put("r0", "p0", 10, "p0")
        g("commit", "-qm", "base")
        base = g("rev-parse", "HEAD")
        main = commit("main's lab", base, record="r1", points="p1", steps=12, parts="p1")
        chosen = commit("points chosen again", base, points="p9", parts="p9+")   # Stage 474's
        lab = commit("the branch's lab", base, record="r2", points="p2", steps=13, parts="p2")
        faster = commit("the branch's pace", base, points="p3", steps=8, parts="p3")
        still = commit("main's points", base, points="p4", parts="p4")
        shown = lambda: (open(os.path.join(d, "bench/verify/alum.jsonl")).read().strip(),
                         open(os.path.join(d, "bench/verify/alum.points.jsonl")).read().strip(),
                         json_in(d, "data/pace.json")["experiments"]["alum"]["parts"][0]["points"],
                         json_in(d, "data/pace.json")["experiments"]["alum"]["all_steps"])
        for name, main_rev, branch, want, checked in (
                ("main's lab moved, the branch's points alone", main, chosen, ("r1", "p1", "p1", 12), True),
                ("the branch's lab moved, main's points alone", still, lab, ("r2", "p2", "p2", 13), True),
                ("both moved the record", main, lab, ("r1", "p1", "p1", 12), False),
                ("the branch's pace alone", still, faster, ("r0", "p3", "p3", 8), True),
                ("points alone, on both sides", still, chosen, ("r0", "p4", "p4", 10), True)):
            g("checkout", "-q", "-f", "--detach", branch)  # (the files as the drivers may leave them: the branch's points)
            put(record="r1", points="p9", parts="p1")
            one_side(d, ["alum"], main_rev, branch)
            assert shown() == want, (name, shown())
            assert json_in(d, "data/pace.json")["experiments"]["ksp"] == {"all_steps": 1}
            asked = []
            got = records_held(d, ["alum", "none"], main_rev, [branch],
                               check=lambda s, i, n, tool: asked.append((i, n)) or [0] * n)
            assert (got == ["alum"]) == checked and asked == ([("alum", 4)] if checked else []), (name, got, asked)
            # a part within its readings' resolutions (3) or failed (1): not held, made again
            for codes in ([0, 3, 0, 0], [0, 0, 1, 0], []):
                assert records_held(d, ["alum"], main_rev, [branch], check=lambda *a: codes) == [], (name, codes)
        # (Stage 1095) both moved the record, so main's is taken; the ceiling the branch alone had accepted stays its own
        g("checkout", "-q", "-f", "--detach", lab)
        pace = json_in(d, "data/pace.json")
        pace["experiments"]["alum"].update(work_all=16, work_why="accepted")
        open(os.path.join(d, "data", "pace.json"), "w").write(json.dumps(pace, indent="\t") + "\n")
        g("commit", "-qam", "the branch's lab, its cost accepted")
        accepted = g("rev-parse", "HEAD")
        one_side(d, ["alum"], main, accepted)
        e = json_in(d, "data/pace.json")["experiments"]["alum"]
        assert (e["all_steps"], e.get("work_all"), e.get("work_why")) == (12, 16, "accepted"), e
        g("checkout", "-q", "-f", "--detach", branch)
        # a train of several: main's and one branch's, both moved: made again
        assert records_held(d, ["alum"], main, [chosen, lab], check=lambda *a: [0]) == []
        assert records_held(d, ["alum"], main, [chosen, still], check=lambda *a: [0]) == ["alum"]


def self_test_597(d, head, g):
    """(Stage 597) A record that moved beyond its readings' resolution on every side is made (--approved) and listed
    for the user, the stage going on; a run that failed is not; APPROVE_LATER=0 as before. The sessions' likewise."""
    import approvals
    import tempfile
    kept = ("MOVED      ksp: its Ksp 1.9e-10 (kept 1.7e-10, resolution 0.1e-10)\n"
            "           (kept: --approved, only after the user approved the change)\n")
    calls = []

    def moves(argv, cwd):
        if argv[1:2] != ["verify"] or "--record" not in argv:
            return 0, ""
        calls.append("--approved" in argv)
        return (0, "") if "--approved" in argv else (1, kept)

    with tempfile.TemporaryDirectory() as lists:
        os.environ["CHEM_APPROVALS"] = lists
        try:
            g("reset", "-q", "--hard", head)
            got = records_remade(d, "stage-7", ["ksp"], moves)
            assert got == (["ksp"], []) and calls[-1] is True, (got, calls)
            listed = approvals.pending()
            assert [(e["who"], e["lines"][0][:14]) for _, _, e in listed] == [("stage-7", "MOVED      ksp")], listed
            g("reset", "-q", "--hard", head)
            got = records_remade(d, "stage-7", ["ksp"], lambda argv, cwd: (1, "a run failed") if argv[1:2] == ["verify"]
                                 else (0, ""))
            assert "beyond its readings' resolution" in got[1][0], got  # (no record kept for a move: the branch's)
            approvals.LATER = False
            g("reset", "-q", "--hard", head)
            got = records_remade(d, "stage-7", ["ksp"], moves)
            assert "beyond its readings' resolution" in got[1][0], got
            assert sessions_later(["demo: its mass 1.2 g (main: 1.0 g; branch: 1.0 g)"], "stage-7", d) != []
            approvals.LATER = True
            assert sessions_later(["demo: its mass 1.2 g (main: 1.0 g; branch: 1.0 g)"], "stage-7", d) == []
            assert sessions_later([f"demo: {NO_SIDES}"], "stage-7", d) != []  # (nothing to hold it to)
            assert len(approvals.pending()) == 2
        finally:
            approvals.LATER = True
            os.environ["CHEM_APPROVALS"] = tempfile.mkdtemp(prefix="approvals.")
            g("reset", "-q", "--hard", head)


def self_test_600():
    """(Stage 600) the inbox's sign-off taken where the inbox signed that stage's request on that branch."""
    import tempfile
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import inbox
    kept = os.environ.get("CHEM_INBOX")
    with tempfile.TemporaryDirectory() as d:
        os.environ["CHEM_INBOX"] = d
        try:
            for rid, stage, branch, status in ((1, 593, "stage-593", "signed"), (2, 594, "stage-594", "rejected")):
                inbox.save({"id": rid, "stage": stage, "branch": branch, "status": status, "history": []})
            by_inbox = "Stage 593: signed off by the inbox, on the user's behalf (2026-12-19; inbox request 1)"
            assert signed_off(593, "stage-593", "Stage 593: x\n" + by_inbox + "\n") is None
            # (Stage 864) the user's: its request named, and signed
            assert "names no inbox request" in signed_off(593, "stage-593", "Stage 593: signed off by the user (2026-12-19)\n")
            for by_user in ("by the user (2026-12-22; inbox request 1)", "by the user, through the inbox (d; inbox request 1: 'yes')",
                            "by the user (d; inbox request 1, with a follow-up); its rows taken"):
                assert signed_off(593, "stage-593", f"Stage 593: signed off {by_user}\n") is None, by_user
            assert "rejected" in signed_off(594, "stage-594", "Stage 594: signed off by the user (d; inbox request 2, with a follow-up)")
            assert "no sign-off" in signed_off(593, "stage-593", "Stage 593: x\n")
            assert "not Stage 595's" in signed_off(595, "stage-595", by_inbox.replace("593", "595"))  # another's request
            assert "rejected" in signed_off(594, "stage-594", by_inbox.replace("593", "594").replace("request 1", "request 2"))
            assert "not in" in signed_off(593, "stage-593", by_inbox.replace("request 1", "request 9"))
        finally:
            if kept is None:
                os.environ.pop("CHEM_INBOX", None)
            else:
                os.environ["CHEM_INBOX"] = kept


def self_test_805():
    """(Stage 805) The stage versioned goes below another's Unreleased entry left in the changelog."""
    text = ("# h\n\n## Unreleased (d, Stage 761; x)\n\n- x\n\n## Unreleased (d, Stage 693; y)\n\n- y\n\n"
            "## 0.9.0 (d, Stage 9; z)\n\n- z\n")
    spec = "# s\n\nVersion 0.9.0\n"
    assert versioning_errors(text, spec, 761) == [], versioning_errors(text, spec, 761)
    got, _, version = versioned_texts(text, spec, 761)
    assert got.index("Stage 693") < got.index(f"## {version} (d, Stage 761") < got.index("## 0.9.0"), got
    assert "\n\n\n" not in got and got.endswith("- z\n"), repr(got)


def self_test_798():
    """(Stage 798) An Unreleased copy of a stage released above is dropped; the stage's own, and a part, stay."""
    text = ("# h\n\n## Unreleased (d, Stage 693; x)\n\n- a\n\n## 0.9.1 (d, Stage 675; y)\n\n- new\n\n"
            "## Unreleased (d, Stage 675; y)\n\n- old\n\n## Unreleased (d, Stage 675; y, part 2)\n\n- p\n\n## 0.9.0 (d, Stage 9; z)\n")
    got, said = released_copies_dropped(text, 693)
    assert "- old" not in got and "- new" in got and "- p" in got and "- a" in got and len(said) == 1, (got, said)
    assert released_copies_dropped(text, 675)[0] == text, "Stage N's own entry is never dropped"


def self_test_1447():
    """(Stage 1447) Two experiments' points made again at once, a run each, the pace parts after both and alone; one that
    fails is named, the other made to its end; RECORDS_JOBS 1: one run of both."""
    import tempfile
    names = ("parted", "RECORDS_JOBS")
    saved = {k: globals()[k] for k in names}
    try:
        globals()["parted"] = lambda rev, scratch: {"a": 2, "b": 2, "c": 1}
        for jobs, bad in ((3, None), (3, "a"), (3, "b"), (1, None), (1, "a")):
            globals()["RECORDS_JOBS"] = jobs
            asked, live, most, lock, both = [], [], [], threading.Lock(), threading.Barrier(2)

            def run(argv, cwd):
                verify = argv[1] == "verify"
                ids = tuple(argv[2:argv.index("--record")]) if verify else ("parts",)
                with lock:
                    live.append(ids)
                    asked.append(ids)
                    most.append(tuple(live))
                if verify and jobs > 1:
                    both.wait(20)  # (each waits for the other: one after the other never passes here)
                with lock:
                    live.remove(ids)
                return (1, f"{bad} failed") if verify and bad in ids else (0, "")
            with tempfile.TemporaryDirectory() as d:
                got = points_checked(d, ["a", "b"], run, hold=lambda *a: ["does not hold"], build=False)
            records = asked if bad else asked[:-1]
            assert sorted(records) == ([("a",), ("b",)] if jobs > 1 else [("a", "b")]), (jobs, bad, asked)
            assert bad or (asked[-1] == ("parts",) and most[-1] == (("parts",),)), ("the parts after both, alone", most)
            assert got[0] == ["a", "b"] and len(got[1]) == bool(bad), got
            assert not bad or got[1][0].startswith(f"{bad}: " if jobs > 1 else "a, b: "), got
    finally:
        globals().update(saved)


def self_test_1082():
    """(Stage 1082) A train's records side by side: each its own run; one moved held to a side's record written from
    its tree; the person runs each into its own copy of data/times.json, merged; one moved beyond every side listed."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        g = lambda *a: subprocess.run(["git", "-c", "user.email=t@t", "-c", "user.name=t", *a], cwd=d, capture_output=True,
                                      text=True, check=True).stdout.strip()
        g("init", "-q", "-b", "main")
        os.makedirs(os.path.join(d, "bench", "verify"))
        os.makedirs(os.path.join(d, "data"))
        for f, t in (("bench/verify/a.jsonl", "a0\n"), ("bench/verify/b.jsonl", "b0\n"), ("bench/verify/c.jsonl", "c0\n"),
                     ("data/times.json", json.dumps({"experiments": {"a": {"m": 1}, "b": {"m": 1}, "c": {"m": 1}}}))):
            open(os.path.join(d, f), "w").write(t)
        g("add", "-A")
        g("commit", "-qm", "base")
        open(os.path.join(d, "bench/verify/b.jsonl"), "w").write("b-side\n")
        g("commit", "-qam", "side")
        side = g("rev-parse", "HEAD")
        open(os.path.join(d, "bench/verify/b.jsonl"), "w").write("b0\n")
        g("commit", "-qam", "back")
        ran, lock = [], threading.Lock()

        def run(argv, cwd):
            with lock:
                ran.append(" ".join(argv[1:]))
            i = argv[2]
            if "--times" in argv:
                doc = json.load(open(argv[-1]))
                doc["experiments"][i] = {"m": 2}
                open(argv[-1], "w").write(json.dumps(doc))
                return 0, f"time {i}\n"
            now = open(os.path.join(cwd, f"bench/verify/{i}.jsonl")).read()
            if i == "b" and now != "b-side\n":  # b holds to the side's record alone
                return 1, "MOVED b\n"
            if i == "c":
                return 2, "c failed\n"
            return 0, ""
        moved = recorded_held(d, ["a", "b", "c"], run, "chem_tool", [side])
        assert len(moved) == 1 and moved[0].startswith("c: "), moved
        assert open(os.path.join(d, "bench/verify/b.jsonl")).read() == "b-side\n", "b's side record written"
        assert sorted(r for r in ran if "--record" in r) == sorted(["verify a --record bench/verify", "verify b --record bench/verify",
                                                                   "verify b --record bench/verify", "verify c --record bench/verify"]), ran
        code, said = timed_fanned(d, ["a", "b", "c"], run, "chem_tool")
        doc = json.load(open(os.path.join(d, "data/times.json")))
        assert code == 0 and doc["experiments"] == {"a": {"m": 2}, "b": {"m": 2}, "c": {"m": 2}}, (code, doc)
        assert said == "time a\ntime b\ntime c\n", said
        real, globals()["stopped"] = stopped, lambda scratch: True  # (Stage 1194) stopped before one began: nothing read
        try:
            assert timed_fanned(d, ["a", "b", "c"], run, "chem_tool") == (0, "")
        finally:
            globals()["stopped"] = real


def self_test_1059():
    """(Stage 1059) A land after the inbox queued the signed tip waits for that entry."""
    items = [{"branch": "stage-7", "tip": "T", "signoff": 900}, {"branch": "stage-8", "tip": "U"}]
    signed = lambda a, z: "Stage 7: signed off by the inbox, on the user's behalf (2026-12-23; inbox request 900)\n"
    assert queued_by_signoff("stage-7", "S", items, signed) == "T"
    assert queued_by_signoff("stage-7", "T", items, signed) is None, "the same tip: nothing to wait apart"
    assert queued_by_signoff("stage-8", "S", items, signed) is None, "queued by its own land, not a sign-off"
    assert queued_by_signoff("stage-7", "S", items, lambda a, z: "Stage 7: a fix\n") is None, "a change: queued again"
    assert queued_by_signoff("stage-7", "S", items, lambda a, z: None) is None, "not an ancestor"
    assert queued_by_signoff("stage-9", "S", items, signed) is None
    # (Stage 1567) what a land names, those given alone
    lanes, env = ("tools", "game"), {"LAND_PRIORITY": "1", "LAND_LANE_OF": "game", "LAND_WITH": "stage-9", "LAND_CARRIES": "stage-8,6 stage-7"}
    assert land_names("stage-7", lanes, env) == {"priority": 1, "lane": "game", "with": "stage-9", "carries": ["6", "8"]}
    assert land_names("stage-7", lanes, {k: "" for k in env}) == {} == land_names("stage-7", lanes, {})
    assert land_names("stage-9", lanes, {**env, "LAND_PRIORITY": "x", "LAND_LANE_OF": "sky", "LAND_CARRIES": "9"}) == {}


def self_test_1970():
    """(Stage 1970) A tip signed while an older one of its branch is queued takes its place, and the place only: 1889's second
    sign-off of 2027-01-02 was left aside. One that the queued tip holds, one signed before it, and one refused change nothing."""
    import contextlib
    import io
    import types
    import inbox
    import records_scope
    import review_gate
    import train

    class Held:
        items = []

        def __enter__(self):
            return Held

        def __exit__(self, *a):
            return False
    holds = {("new+", "new"), ("new", "new"), ("old", "old")}  # (new+: the sign-off commit on new; new was made on a merge, not on old)
    asked, gate = [], ["passed"]
    answer = lambda rc: types.SimpleNamespace(returncode=rc, stdout="")
    here = globals()
    saved = {k: here[k] for k in ("git", "out", "worktrees", "queue_conflicts")}
    fakes = [(inbox, "load", lambda n: {}), (inbox, "not_signed", lambda *a: ""), (review_gate, "lock", lambda *a: ""), (records_scope, "check", lambda **k: ""),
             (train, "own_gate", lambda tip: (gate[0],)), (train, "own_gate_said", lambda b, got: "its gate failed"), (train, "Queue", Held),
             (train, "outcome", lambda *a, **k: None), (train, "start_conductor", lambda: False)]
    were = [(m, k, getattr(m, k)) for m, k, _ in fakes]

    def signed(tip, request, *items):
        Held.items = [dict(i) for i in items]
        said = io.StringIO()
        with contextlib.redirect_stdout(said):
            rc = queue_signed("stage-7", tip, request)
        return rc, Held.items, said.getvalue()
    try:
        here.update(git=lambda *a, **k: answer(0 if a[0] == "merge-base" and (a[3], a[2]) in holds else 1), out=lambda *a: "M",
                    worktrees=lambda: ({}, ""), queue_conflicts=lambda tip, m, ahead: asked.append([e["branch"] for e in ahead]) or ([], []))
        for m, k, f in fakes:
            setattr(m, k, f)
        first, last = {"branch": "stage-5", "tip": "x"}, {"branch": "stage-9", "tip": "y"}
        mine = {"branch": "stage-7", "tip": "old", "at": 5, "priority": 1, "signoff": {"request": 10, "by": "inbox"}}
        rc, got, said = signed("new", 11, first, mine, last)
        assert rc == 0 and [e["branch"] for e in got] == ["stage-5", "stage-7", "stage-9"], got
        assert (got[1]["tip"], got[1]["at"], got[1]["priority"], got[1]["signoff"]["request"]) == ("new", 5, 1, 11), got[1]
        assert asked == [["stage-5"]] and "in the place of its older tip old" in said, (asked, said)
        for tip, request, queued in (("new", 11, {**mine, "tip": "new+"}), ("old", 10, mine), ("old", 9, {**mine, "tip": "later"})):
            rc, got, said = signed(tip, request, first, queued, last)
            assert rc == 0 and got == [first, queued, last] and "left as it is" in said, (tip, got, said)
        gate[0] = "failed"
        rc, got, said = signed("new", 11, first, mine, last)
        assert rc == 1 and got == [first, mine, last], "the new tip's gate failed: the older one, signed, keeps its place"
        gate[0] = "passed"
        rc, got, said = signed("new", 11, first)
        assert rc == 0 and got[1]["tip"] == "new" and "older" not in said, (got, said)
    finally:
        here.update(saved)
        for m, k, f in were:
            setattr(m, k, f)


def self_test_1023():
    """(Stage 1023) A game branch's pace held at its land where LAND_PACE_BRANCH is 1; 0 (the default since Stage 1272): only
    where its gate's ARM job did not."""
    import tempfile
    global LAND_PACE_BRANCH
    saved, saved_b = os.environ.pop("LAND_PACE", None), LAND_PACE_BRANCH
    try:
        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
            tool, ran = os.path.join(d, "tool"), []
            open(tool, "w").write("a")
            run = lambda argv: ran.append(argv[2]) or 0
            assert "LAND_PACE_BRANCH" in os.environ or LAND_PACE_BRANCH == "0"
            LAND_PACE_BRANCH = "1"
            assert pace_held(["native/game/src/kc.cpp"], run, True, tool, os.path.join(d, "m1"), lambda: None) and "pace-hold" in ran
            ran.clear()
            LAND_PACE_BRANCH = "0"
            assert pace_held(["native/game/src/kc.cpp"], run, True, tool, os.path.join(d, "m2"), lambda: None,
                             lambda: (True, "x"), lambda: [], near=lambda: []) and not ran
            # (Stage 1323) its gate counts it, or will: not here; a close count: here, alone
            assert pace_held(["native/game/src/kc.cpp"], run, True, tool, os.path.join(d, "m3"), lambda: None,
                             lambda: (False, "x"), lambda: [], later=lambda: "its gate runs") and not ran
            assert pace_held(["native/game/src/kc.cpp"], lambda argv: ran.append(argv) or 0, True, tool, os.path.join(d, "m4"), lambda: None,
                             lambda: (True, "x"), lambda: [], near=lambda: ["b"]) and any("ONLY=b" in a for a in ran), ran
            ran.clear()
            # (Stage 1118) no pace job passed: the whole hold here; an experiment with no ratio on ARM: that one alone, and
            # a hold that failed is not kept; LAND_PACE=1 asks the whole of it, whatever ARM said
            full = lambda argv: ran.append(argv[2:]) or 0
            held = lambda m, arm, left, r=full: pace_held(["native/game/src/kc.cpp"], r, True, tool, os.path.join(d, m), lambda: None, arm, lambda: left,
                                                             near=lambda: [], later=lambda: "")
            whole = lambda: any(a[0] == "pace-hold" and not any(x.startswith("ONLY=") for x in a) for a in ran)
            for k, said in enumerate(("no gate judges this tip", "its gate's pace job did not run", "its gate's pace job ended failure")):
                ran.clear()
                assert held(f"n{k}", lambda: (False, said), ["new"]) and whole(), (said, ran)
            ran.clear()
            assert held("u", lambda: (True, "x"), ["new", "b"]) and ["ONLY=new b"] == [x for a in ran for x in a if x.startswith("ONLY=")], ran
            assert not held("v", lambda: (True, "x"), ["new"], lambda argv: int(argv[2] == "pace-hold"))
            ran.clear()
            os.environ["LAND_PACE"] = "1"
            assert held("w", lambda: (True, "x"), []) and whole(), ran
            os.environ.pop("LAND_PACE")
        # whose job it is: the judged run's, not another run's on the same commit
        page = lambda r: f"https://github.com/o/r/actions/runs/{r}/job/1"
        job = lambda r, end: {"name": PACE_JOB, "conclusion": end, "details_url": page(r)}
        for checks, want in (([job(7, "success")], True), ([job(7, "failure"), job(8, "success")], False), ([job(8, "success")], False),
                             ([job(7, None)], False), ([], False)):
            got = arm_paced("t", lambda t: ("passed", "s", page(7), ""), lambda path: {"check_runs": checks})
            assert got[0] is want, (checks, got)
        assert not arm_paced("t", lambda t: (None, None, None, ""), lambda path: {})[0]
        # (Stage 1323) left to the gate only while it runs with no end of its pace job, or where one will be asked
        state = lambda v, checks: arm_job("t", lambda t: (v, "s", page(7), ""), lambda path: {"check_runs": checks})
        for v, checks, want in (("running", [], "running"), ("running", [job(7, None)], "running"), ("running", [job(7, "skipped")], "failed"),
                                ("running", [job(7, "failure")], "failed"), ("running", [job(7, "success")], "passed"),
                                ("passed", [], "failed"), ("failed", [job(7, "cancelled")], "failed")):
            got = state(v, checks)
            assert got["state"] == want and bool(gate_will_count(got, [], True)) == (want == "running"), (v, checks, got)
        none = arm_job("t", lambda t: (None, None, None, ""), lambda path: {})
        deaf = arm_job("t", lambda t: (None, None, None, "GitHub not answering"), lambda path: {})
        assert gate_will_count(none, ["b"], True) and not gate_will_count(none, [], True) and not gate_will_count(none, ["b"], False)
        assert deaf["state"] == "failed" and not gate_will_count(deaf, ["b"], True)
        log = 'T check_pace: arm {"counted": ["a", "b"], "near": ["a"], "mains": []}\nT check_pace: arm {"counted": ["b"], "near": [], "mains": ["b"]}\n'
        assert arm_counts(5, lambda j: log) == {"counted": ["a", "b"], "near": ["a"], "mains": ["b"]}
        assert arm_counts(5, lambda j: "check_pace: 2 of 2 held: ok") is None and arm_counts(None) is None
        # with no ratio: a branch's new one is held here; one this Mac counted nothing of on main is not
        rows = {"experiments": {"a": {"work_all": 2}, "new": {"work_all": 1}, "endless": {"work_all": 1}}}
        kept = {"paces": [{"sha": "m", "figures": {"a": {}}}]}
        main_rows = lambda sha: json.dumps({"experiments": {"a": {}, "endless": {}}})
        assert pace_unrated(rows, {"ratios": {"a": {"work_all": 0.9}}}, lambda: mac_uncounted(kept, main_rows)) == ["new"]
        assert mac_uncounted({}, main_rows) == set()
    finally:
        os.environ.pop("LAND_PACE", None)
        LAND_PACE_BRANCH = saved_b
        if saved is not None:
            os.environ["LAND_PACE"] = saved


def self_test_676():
    """(Stage 676) The land holds the experiments' instructions where the branch can move them, once a build."""
    import tempfile
    assert pace_moved(["docs/x.md", "tools/x.py", "data/pace.json", "native/tests/t.cpp", "bench/verify/a.jsonl"]) == []
    assert pace_moved(["native/core/src/sim.cpp", "data/tables.json"]) == ["native/core/src/sim.cpp", "data/tables.json"]
    assert pace_moved(["data/references.json", "data/references_todo.json"]) == [], "(Stage 1055) provenance alone"
    tests = lambda f: (["    add_test(NAME x COMMAND y)", "# (Stage 1) x", ""], [])
    build = lambda f: (["    add_test(NAME x COMMAND y)", "target_link_libraries(a b)"], [])
    assert pace_moved(["native/CMakeLists.txt"], tests) == [], "(Stage 1065) test lines alone"
    assert pace_moved(["native/CMakeLists.txt"], build) == ["native/CMakeLists.txt"], "(Stage 1065) a build line"
    assert pace_moved(["native/CMakeLists.txt"], lambda f: ([], ["add_test(NAME x COMMAND y)"])) == ["native/CMakeLists.txt"]
    with tempfile.TemporaryDirectory() as d:
        tool, mark, ran, codes = os.path.join(d, "tool"), os.path.join(d, "mark"), [], {}
        open(tool, "w").write("a")

        def held(files, mac=True):
            ran.clear()
            return pace_held(files, lambda argv: ran.append(argv[2]) or codes.get(argv[2], 0), mac, tool, mark, lambda: None)
        kernel = ["native/core/src/sim.cpp"]
        with contextlib.redirect_stdout(io.StringIO()) as said:
            assert held(["tools/x.py"]) and held(kernel, mac=False) and not ran
            codes["pace-hold"] = 1
            assert not held(kernel) and ran == ["chem-tool", "pace-hold"] and not held(kernel) and "nothing queued" in said.getvalue()
            codes.clear()
            assert held(kernel) and ran == ["chem-tool", "pace-hold"]
            assert held(kernel) and ran == ["chem-tool"], "a build that held is not run again"
            open(tool, "w").write("b")
            assert held(kernel) and ran == ["chem-tool", "pace-hold"], "another build is"


def self_test_1074():
    """(Stage 1074) A branch's hold stands beside main's own figures only of the very main it has merged; an off switch."""
    import tempfile
    one = lambda sha: {"sha": sha, "figures": {"syringes": {"work_all": 5}}}
    state = {"paces": [one("s2"), one("s1")]}
    ask = lambda like=("s1",), st=state: main_pace(lambda a, b: [] if a in like else ["native/core/src/sim.cpp"], st,
                                                   {"owner": "Chem", "note": "Stage 992"}, "b1")
    saved = os.environ.pop("LAND_PACE_BESIDE", None)
    try:
        got = ask()
        assert got["sha"] == "s1" and got["said"] == "Chem: Stage 992" and got["figures"], got
        assert ask(like=()) is None, "another main merged than those measured"
        assert ask(like=("s1", "s2"))["sha"] == "s2", "the newest alike"
        assert ask(st={}) is None, "main never measured"
        assert main_pace(state={}) is None, "and git not asked: a runner has no main"
        os.environ["LAND_PACE_BESIDE"] = "0"
        assert ask() is None, "off"
    finally:
        os.environ.pop("LAND_PACE_BESIDE", None)
        if saved is not None:
            os.environ["LAND_PACE_BESIDE"] = saved
    with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
        tool, seen = os.path.join(d, "tool"), []
        open(tool, "w").write("a")

        def run(argv):
            p = os.environ.get("PACE_BESIDE")
            seen.append((argv[2], json.load(open(p))["sha"] if p else None))
            return 0
        kernel = ["native/core/src/sim.cpp"]
        assert pace_held(kernel, run, True, tool, os.path.join(d, "m1"), lambda: one("s1"))
        assert pace_held(kernel, run, True, tool, os.path.join(d, "m2"), lambda: None)
        assert seen == [("chem-tool", None), ("pace-hold", "s1"), ("chem-tool", None), ("pace-hold", None)], seen
        assert "PACE_BESIDE" not in os.environ


def self_test_1127():
    """(Stage 1127) A hold dearer than the record, main's own figures unknown: those experiments alone played on main and
    held again beside them; not where they are known, nor where the hold failed otherwise."""
    import tempfile
    kernel, main_at = ["native/core/src/sim.cpp"], {"sha": "s1", "figures": {"syringes": {"work_all": 5}}, "said": ""}

    def go(d, codes, dearer, mains=None, got=main_at):
        tool, seen, asked = os.path.join(d, "tool"), [], []
        open(tool, "w").write("a")
        mark = os.path.join(d, f"m{len(os.listdir(d))}")

        def run(argv):
            if argv[2] == "chem-tool":
                return 0
            seen.append(([a for a in argv if a.startswith("ONLY=")], bool(os.environ.get("PACE_BESIDE"))))
            if dearer:
                json.dump(dearer, open(os.environ["PACE_DEARER"], "w"))
            return codes[len(seen) - 1]
        ok = pace_held(kernel, run, True, tool, mark, lambda: mains, played=lambda ids: asked.append(ids) or got)
        return ok, seen, asked
    with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
        again = [([], False), (["ONLY=syringes"], True)]
        assert go(d, [1, 0], ["syringes"]) == (True, again, [["syringes"]]), "main's own: let by"
        assert go(d, [1, 1], ["syringes"]) == (False, again, [["syringes"]]), "the branch's: refused as before"
        assert go(d, [1], ["syringes"], main_at) == (False, [([], True)], []), "main's known already: not played again"
        assert go(d, [1], ["syringes"], None, None) == (False, [([], False)], [["syringes"]]), "main's not counted"
        assert go(d, [1], []) == (False, [([], False)], []), "failed otherwise (not compared): main not asked"
        assert "PACE_DEARER" not in os.environ and "PACE_BESIDE" not in os.environ
        saved = {k: os.environ.get(k) for k in ("LAND_STATE_DIR", "MAIN_HOLDS_DIR")}
        os.environ.update({k: d for k in saved})
        try:
            ran = []
            run = lambda argv: ran.append(argv) or 'x\ncheck_pace: figures {"syringes": {"work_all": 7}}\n'
            tip = out("rev-parse", "HEAD")
            assert main_played(["syringes"], tip, os.path.join(d, "t"), run)["figures"] == {"syringes": {"work_all": 7}}
            assert main_played(["syringes"], tip, os.path.join(d, "t"), run)["sha"] == tip and len(ran) == 1, "kept"
            assert main_played(["alum"], tip, os.path.join(d, "t"), run) is None and len(ran) == 2, "not counted"
        finally:
            for k, v in saved.items():
                os.environ.pop(k)
                if v is not None:
                    os.environ[k] = v


def self_test_708():
    """(Stage 708) The land holds main's GPU carry record where the branch can move it, once a tree."""
    import tempfile
    assert carry_moved(["docs/x.md", "native/core/src/sim.cpp", "native/game/src/lab.cpp", "tools/x.py"]) == []
    assert carry_moved(["native/game/shader/optics_pixel.glsl", "native/game/src/optics_scene.cpp"]) == [
        "native/game/shader/optics_pixel.glsl", "native/game/src/optics_scene.cpp"]
    with tempfile.TemporaryDirectory() as d:
        mark, ran, codes, tree = os.path.join(d, "mark"), [], {}, ["a"]

        def held(files, mac=True):
            ran.clear()
            return carry_held(files, lambda argv: ran.append(argv[2]) or codes.get(argv[2], 0), mac, mark, lambda: tree[0])
        shader = ["native/game/shader/optics_pixel.glsl"]
        with contextlib.redirect_stdout(io.StringIO()) as said:
            assert held(["native/core/src/sim.cpp"]) and held(shader, mac=False) and not ran
            codes["carry-gpu"] = 1
            assert not held(shader) and ran == ["carry-gpu"] and "nothing queued" in said.getvalue()
            codes.clear()
            assert held(shader) and ran == ["carry-gpu"]
            assert held(shader) and ran == [], "a tree that held is not run again"
            tree[0] = "b"
            assert held(shader) and ran == ["carry-gpu"], "another tree is"


def self_test(args):
    os.environ["LAND_UNDER_SLOTS"] = "0"  # (Stage 1586: the machine's slots are not the tests')
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import review_gate
    review_gate.off_for_tests()  # (Stage 1591)
    self_test_1586()
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import ci
    ci.no_github()  # (Stage 626) a self-test asks GitHub nothing, nor the machine's shared reader
    import tempfile  # (Stage 597) never the user's own list of approvals
    os.environ["CHEM_APPROVALS"] = tempfile.mkdtemp(prefix="approvals.")
    self_test_798()
    self_test_805()
    self_test_1074()
    self_test_1127()
    self_test_1023()
    self_test_1059()
    self_test_1970()
    self_test_1447()
    self_test_1479()
    self_test_1516()
    self_test_1516_lone()
    self_test_1082()
    self_test_1203()
    self_test_1214()
    self_test_1153()
    os.environ["LAND_PACE"] = os.environ["LAND_CARRY"] = "1"  # (Stage 776: main's by default; held here when asked)
    self_test_708()
    self_test_503()
    self_test_676()
    """refresh_plan's choices."""
    # (Stage 417) land-check's probe sends every merge driver's mark to a scratch file, never the worktree's
    body = open(os.path.abspath(__file__)).read().split("\ndef check(")[1].split("\ndef ")[0]
    probe = open(os.path.abspath(__file__)).read().split("\ndef merge_conflicts(")[1].split("\ndef ")[0]
    for name in ("CHEM_GOLDEN_MARK", "CHEM_BUDGET_MARK", "CHEM_RECORDS_MARK"):
        assert f"{name}=" in body, f"land-check's probe: {name} not given"
        assert f"{name}=" in probe, f"merge_conflicts' probe: {name} not given"
    states = {"a": {"main_tip": "m1", "result": "ok"}, "b": {"main_tip": "m2", "result": "ok"},
              "c": {"main_tip": "m1", "result": "running", "pid": 1}, "d": {"main_tip": "m1", "result": "running", "pid": 2},
              "e": {"main_tip": "m1", "result": "conflict"}, "f": {"main_tip": "m1"}, "g": {"main_tip": "m1"}}
    again, forget = refresh_plan(states, "m2", lambda b: b != "f", lambda b: b == "g", lambda pid: pid == 1)
    assert again == ["a", "d", "e"], again  # stale ones, a dead run's, a conflict's; not b (current), not c (running)
    assert forget == ["f", "g"], forget     # f's worktree gone, g merged
    assert refresh_plan({}, "m", lambda b: True, lambda b: False, lambda p: False) == ([], [])
    # (Stage 451) the queue, the shares' follow-up and the train's files are no branch's record: never forgotten as one
    d = os.path.join("x", "land")
    assert a_state(os.path.join(d, "stage-1.json"), {"main_tip": "m"}) and a_state(os.path.join(d, "a_b.json"), {})
    assert not a_state(os.path.join(d, "queue.json"), []) and not a_state(os.path.join(d, "queue.json"), {})
    assert not a_state(os.path.join(d, "shares_follow.json"), {"main": "m", "shares": {}})
    assert not a_state(os.path.join(d, "train.results.abc.json"), {"ran": []}) and not a_state(os.path.join(d, "x.json"), [])
    # (Stage 296) a train's outcome of the last day is kept though its branch merged or its tree went; an older one not
    now = time.time()
    kept = {"h": {"main_tip": "m1", "train": "landed", "train_at": now - 60}, "i": {"train": "landed", "train_at": now - 60},
            "j": {"train": "landed", "train_at": now - 2 * OUTCOME_KEEP_S}}
    again, forget = refresh_plan(kept, "m2", lambda b: b != "i", lambda b: True, lambda pid: False)
    assert again == [] and forget == ["j"], (again, forget)
    assert recent_outcome({"train": "failed", "train_at": now}) and not recent_outcome({"train_at": now})
    # (Stage 318) the train's versioning: an Unreleased entry first takes the next version and lints; one below a
    # released entry is refused (Stage 299's, 2026-12-08), as is a stage with no entry of its own (nothing to give)
    spec = "# s\n\nVersion 0.303.0\n"
    first = "# h\n\n## Unreleased (2026-12-08, Stage 318; t)\n\n- a\n\n## 0.303.0 (2026-12-08, Stage 303; g)\n\n- b\n"
    c, sp, v = versioned_texts(first, spec, 318)
    assert v == "0.318.0" and "## 0.318.0 (2026-12-08, Stage 318; t)" in c and "Version 0.318.0" in sp, (v, c, sp)
    assert versioning_errors(first, spec, 318) == []
    below = "# h\n\n## 0.303.0 (2026-12-08, Stage 303; g)\n\n- b\n\n## Unreleased (2026-12-08, Stage 299; t)\n\n- a\n"
    assert versioning_errors(below.replace("Stage 299", "Stage 298"), spec, 299) == []  # not its own: no version
    assert versioned_texts(first, spec, 297)[2] is None and versioning_errors(first, spec, 297) == []
    # (Stage 306) the changelog settled: a merged copy of a landed stage's entry dropped, the stage's own moved first;
    # a stage's second entry that is not a copy left to the lint
    dup = ("# h\n\n## Unreleased (2026-12-08, Stage 297; k)\n\n- k\n\n## 0.303.2 (2026-12-08, Stage 299; t)\n\n- a\n\n"
           "## Unreleased (2026-12-08, Stage 299; t)\n\n- a\n\n## 0.303.0 (2026-12-08, Stage 303; g)\n\n- b\n")
    text, done = settled_changelog(dup, 297)
    assert text == dup.replace("## Unreleased (2026-12-08, Stage 299; t)\n\n- a\n\n", ""), text
    assert done == ["Stage 299's Unreleased entry dropped: a copy of its versioned one"], done
    assert versioning_errors(dup, "Version 0.303.2\n", 297) == []
    text, done = settled_changelog(below, 299)
    assert text.index("Stage 299") < text.index("Stage 303") and done == ["Stage 299's entry moved first"], text
    assert text.endswith("- b\n") and "\n\n\n" not in text, repr(text)
    assert versioning_errors(below, spec, 299) == [], "a misplaced entry of its own not moved"
    assert settled_changelog(first, 318) == (first, [])
    joined = first.replace("- a\n\n## 0.303.0", "- a\n## 0.303.0")
    assert settled_changelog(joined, 318) == (first, ["a blank line put between entries"])
    edited = dup.replace("## Unreleased (2026-12-08, Stage 299; t)\n\n- a\n", "## Unreleased (2026-12-08, Stage 299; t)\n\n- a, edited\n")
    # (Stage 798) an edited copy too: the released entry is the stage's, a carried older one is dropped (a train never
    # fails on its own changelog; before, the lint refused it and the branch left the train)
    assert settled_changelog(edited, 297)[1] == ["an Unreleased copy of Stage 299, released above, dropped (a branch carried it)"]
    assert versioning_errors(edited, "Version 0.303.2\n", 297) == []
    # (Stage 121) what a sign-off may change and still find its gate's pass
    assert SIGN_OFF_ONLY.match("CHANGELOG.md") and SIGN_OFF_ONLY.match("docs/TDD_121_UI_SPLIT.md")
    assert not SIGN_OFF_ONLY.match("docs/DATA_SOURCES.md") and not SIGN_OFF_ONLY.match("native/game/src/ui.cpp")
    # (Stage 193) a merge CI passed stands for one that differs by the sign-off's lines alone (or nothing)
    assert alike([]) and alike(["CHANGELOG.md", "docs/TDD_193_LANDS_WAIT_FOR_CI.md"])
    assert not alike(["CHANGELOG.md", "data/palette.json"]) and not alike(["GAME_SPEC.md"])
    assert "rerun 42 --failed" in ci_hint("failed", "https://github.com/o/r/actions/runs/42") and "LAND_CI=0" in ci_hint("offline", "")
    # (Stage 193) the wait: GitHub unanswered a few times is waited through; unanswered CI_MISSES times running, offline
    global ci_state, ci_twin, CI_POLL_S
    saved = (ci_state, ci_twin, CI_POLL_S, load_state)
    answers = iter(["offline", "offline", "offline", "running", "ok"])
    ci_state, ci_twin, CI_POLL_S = (lambda sha: (next(answers), "u")), (lambda b, sha: None), 0
    globals()["load_state"] = lambda b: {"ci_sha": "s"}
    import contextlib
    import io
    with contextlib.redirect_stdout(io.StringIO()):
        assert ci_verdict("b", "s", 60)[0] == "ok"
        ci_state = lambda sha: ("offline", "")
        assert ci_verdict("b", "s", 60)[0] == "offline"
        # (Stage 238) a twin's run that fails while waited for: CI runs on the merge itself, and its verdict stands
        pushed = []
        saved_push = ci_push
        globals()["ci_push"] = lambda b, sha: pushed.append(sha)
        ci_twin = lambda b, sha: ("t", "running", "u")
        ci_state = lambda sha: ("failed", "u") if sha == "t" else ("ok", "u")
        assert ci_verdict("b", "s", 60) == ("ok", "u", "s") and pushed == ["s"], pushed
        globals()["ci_push"] = saved_push
    ci_state, ci_twin, CI_POLL_S, load = saved
    globals()["load_state"] = load
    # (Stage 147) a merged build's readings held to its two sides': within a resolution of either, reading by reading
    def rec(celsius, grams, us=None):
        r = {"flask celsius": [celsius, 0.1], "flask water l g": [grams, 0.01]}
        if us is not None:
            r["flask uS/cm"] = [us, 0.005, True]
        return json.dumps({"i": 0, "do": "wait", "readings": r})
    main_side, branch_side = readings_of(rec(20.0, 50.0, 100.0)), readings_of(rec(25.0, 50.0, 100.0))
    assert readings_moved("s", readings_of(rec(25.04, 50.004, 100.4)), [main_side, branch_side]) == []  # the branch's, in its last digits
    assert readings_moved("s", readings_of(rec(20.0, 50.0, 100.0)), [main_side, branch_side]) == []     # main's
    got = readings_moved("s", readings_of(rec(22.0, 50.0, 100.0)), [main_side, branch_side])
    assert len(got) == 1 and "flask celsius 22" in got[0], got                                          # neither's
    assert len(readings_moved("s", readings_of(rec(20.0, 50.0, 101.0)), [main_side, branch_side])) == 1  # 1 % of a 0.5 % reading
    assert len(readings_moved("s", readings_of(rec(20.0, 50.0)), [main_side, branch_side])) == 1         # a reading gone
    assert readings_moved("s", readings_of(rec(20.0, 50.0) + "\n" + rec(20.0, 50.0)), [main_side, branch_side])[0].endswith("merged build's")
    # (Stage 284) the pre-land's last line: OK only for a pass; a failure names what failed
    log_ = "The following tests FAILED:\n\t 12 - lab_tests.experiments_e.1 (Failed)\n\t 40 - pace_ksp (Timeout)\n"
    assert failed_entries(log_) == ["lab_tests.experiments_e.1", "pace_ksp"]
    assert verdict_line("stage-1", {"result": "ok", "merge_commit": "abcdef1234", "local": "ok", "ci": "ok",
                                    "ci_url": "u"}, 0).startswith("PRE-LAND OK: stage-1 at abcdef123")
    assert verdict_line("stage-1", {"result": "ci-failed", "ci_url": "u"}, 1) == "PRE-LAND FAILED: stage-1 (ci-failed) (u)"
    assert verdict_line("stage-1", {"result": "ok"}, 1).startswith("PRE-LAND FAILED")  # (an rc's failure wins)
    assert "conflict" in verdict_line("stage-1", {"result": "conflict", "conflicts": ["a.md"]}, 1)
    # (Stage 285) whether a branch still merges with a main that moved: git merge-tree, no worktree
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@t")
        def g(*a):
            return subprocess.run(["git", *a], cwd=d, env=env, capture_output=True, text=True, check=True).stdout.strip()
        g("init", "-q", "-b", "m")
        open(os.path.join(d, "a"), "w").write("1\n")
        g("add", "a"); g("commit", "-qm", "base")
        g("checkout", "-qb", "x"); open(os.path.join(d, "a"), "w").write("2\n"); g("commit", "-qam", "x")
        g("checkout", "-q", "m"); open(os.path.join(d, "b"), "w").write("b\n"); g("add", "b"); g("commit", "-qm", "clean")
        assert merge_conflicts("x", "m", cwd=d) == []
        open(os.path.join(d, "a"), "w").write("3\n"); g("commit", "-qam", "clash")
        assert merge_conflicts("x", "m", cwd=d) == ["a"], merge_conflicts("x", "m", cwd=d)
        # (Stage 357) at make land: the conflicts the train would meet, with main and with the branches queued ahead
        saved_env = {k: os.environ.get(k) for k in ("GIT_AUTHOR_NAME", "GIT_AUTHOR_EMAIL", "GIT_COMMITTER_NAME", "GIT_COMMITTER_EMAIL")}
        os.environ.update({k: env[k] for k in saved_env})
        try:
            base = g("rev-parse", "m")
            def branch_from(name, f, text):
                g("checkout", "-qb", name, base)
                open(os.path.join(d, f), "w").write(text)
                g("add", f); g("commit", "-qm", name)
                return g("rev-parse", "HEAD")
            q1 = branch_from("q1", "c", "q1\n")      # queued first: clean
            q2 = branch_from("q2", "c", "q2\n")      # queued second: conflicts with q1 (the train leaves it out)
            q3 = branch_from("q3", "e", "q3\n")      # queued third: clean
            mine = branch_from("mine", "e", "mine\n")  # conflicts with q3 alone, not with q2 (left out) or main
            ahead = [{"branch": "q1", "tip": q1}, {"branch": "q2", "tip": q2}, {"branch": "q3", "tip": q3}]
            assert queue_conflicts(mine, base, ahead, cwd=d) == ([], [("q3", ["e"])]), queue_conflicts(mine, base, ahead, cwd=d)
            assert queue_conflicts(mine, base, [], cwd=d) == ([], [])
            other = branch_from("other", "c", "other\n")  # conflicts with q1, the first queued; q2 is left out, so not with it
            assert queue_conflicts(other, base, ahead, cwd=d) == ([], [("q1", ["c"])]), queue_conflicts(other, base, ahead, cwd=d)
            # with main: said as main's, not again as a queued branch's
            g("checkout", "-q", "m")
            open(os.path.join(d, "e"), "w").write("main\n"); g("add", "e"); g("commit", "-qm", "main e")
            assert queue_conflicts(mine, g("rev-parse", "m"), ahead, cwd=d) == (["e"], []), queue_conflicts(mine, g("rev-parse", "m"), ahead, cwd=d)
            lines = conflicts_said("mine", ["e"], [("q3", ["e"])])
            assert "merge main" in lines[0] and "q3" in lines[1] and "sign-off stands" in lines[1], lines
            g("reset", "-q", "--hard", base)
        finally:
            for k, v in saved_env.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v
        # (Stage 292) a landed branch's worktree brought along with it; one whose changes are in the way kept, and
        # the branch with it; a branch no worktree has moved by its ref; a pre-land's tree removed once landed
        def landed_on(b, f):  # a commit past B's tip, as the train makes it (main merged, the version)
            scr = os.path.join(d, b + ".land")
            g("worktree", "add", "-q", "--detach", scr, b)
            open(os.path.join(scr, f), "w").write("landed\n")
            subprocess.run(["git", "add", f], cwd=scr, env=env, check=True)
            subprocess.run(["git", "commit", "-qm", "landed"], cwd=scr, env=env, check=True)
            return subprocess.run(["git", "rev-parse", "HEAD"], cwd=scr, capture_output=True, text=True).stdout.strip(), scr
        trees = {}
        for b in ("s", "k", "r"):
            g("branch", b, "x")
            if b != "r":
                trees[b] = os.path.join(d, "wt-" + b)
                g("worktree", "add", "-q", trees[b], b)
        tip = g("rev-parse", "x")
        new, scr = landed_on("s", "v")
        assert advance("s", new, tip, trees, cwd=d) == "tree"
        assert g("rev-parse", "s") == new and open(os.path.join(trees["s"], "v")).read() == "landed\n"
        assert subprocess.run(["git", "status", "--porcelain"], cwd=trees["s"], capture_output=True, text=True).stdout == ""
        assert advance("s", new, tip, trees, cwd=d) == "moved on"
        new_k, _ = landed_on("k", "a")
        open(os.path.join(trees["k"], "a"), "w").write("the session's own\n")
        said = advance("k", new_k, tip, trees, cwd=d)
        assert said.startswith("kept") and g("rev-parse", "k") == tip and open(os.path.join(trees["k"], "a")).read() == "the session's own\n", said
        new_r, _ = landed_on("r", "v")
        assert advance("r", new_r, tip, trees, cwd=d) == "ref" and g("rev-parse", "r") == new_r
        assert drop_scratch("s", {"scratch": scr}, cwd=d) == scr and not os.path.exists(scr)
        assert drop_scratch("s", {"scratch": trees["s"]}, cwd=d) is None and os.path.isdir(trees["s"])
    # (Stage 310) a merge's points in doubt where no side has both its points and its lab: 299's alum points (made on
    # the old tables) merged with 297's tables; not where the other side changed what the lab does not play
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@t")
        def g(*a):
            return subprocess.run(["git", *a], cwd=d, env=env, capture_output=True, text=True, check=True).stdout.strip()
        def put(path, text):
            os.makedirs(os.path.dirname(os.path.join(d, path)), exist_ok=True)
            open(os.path.join(d, path), "w").write(text)
            g("add", path)
        g("init", "-q", "-b", "m")
        g("config", "user.name", "t"); g("config", "user.email", "t@t")
        put("bench/verify/parts.json", '{"alum": 4, "one": 1}'); put("data/tables.json", "1"); g("commit", "-qm", "base")
        g("checkout", "-qb", "p"); put("bench/verify/alum.points.jsonl", "p\n"); g("commit", "-qm", "points")
        g("checkout", "-qb", "q", "p"); put("docs/x.md", "x"); put("data/pace.json", "{}"); g("commit", "-qm", "docs")
        g("checkout", "-q", "m"); put("data/tables.json", "2"); g("commit", "-qm", "tables")
        g("checkout", "-q", "m~1"); g("merge", "-q", "--no-ff", "--no-edit", "q")
        assert parts_in_doubt(d, ["m~1", "q"]) == [], parts_in_doubt(d, ["m~1", "q"])  # (q's points, q's lab)
        g("checkout", "-q", "p")
        g("merge", "-q", "--no-edit", "m")
        assert parts_in_doubt(d, ["m", "q"]) == ["alum"], parts_in_doubt(d, ["m", "q"])
        ran = []
        def run(argv, cwd):
            ran.append(argv[1] if argv[0] != sys.executable else "pace")
            if argv[1:2] == ["verify"]:
                open(os.path.join(cwd, "bench", "verify", "alum.points.jsonl"), "w").write("p2\n")
            return 0, ""
        head = g("rev-parse", "HEAD")
        assert points_remade(d, "stage-7", ["m", "q"], run, hold=lambda *a: []) == ([], []) and g("rev-parse", "HEAD") == head
        assert points_remade(d, "stage-7", ["m", "q"], run, hold=lambda *a: ["alum part 0: did not reach its point"]) == (["alum"], [])
        assert ran == ["-s", "-s", "verify", "pace"], ran
        assert g("log", "-1", "--format=%s").startswith("Stage 7: alum's points") and g("rev-parse", "HEAD^") == head
        g("reset", "-q", "--hard", head)
        got = points_remade(d, "stage-7", ["m", "q"], lambda argv, cwd: (1 if argv[1:2] == ["verify"] else 0, "MOVED"),
                            hold=lambda *a: ["alum part 1"])
        assert got[0] == ["alum"] and "beyond its readings' resolution" in got[1][0] and g("rev-parse", "HEAD") == head, got
        # (Stage 359) the experiments a merge marked: made again (the golden record and time in one run, the pace
        # survey of those alone, a parted one's parts), committed; one not in the catalogue left; a move beyond the
        # resolution, nothing committed
        put("data/experiments.json", '{"experiments": [{"id": "alum"}, {"id": "ksp"}, {"id": "dry"}]}')
        put("data/pace.json", '{"experiments": {"alum": {}, "ksp": {}}}'); g("commit", "-qm", "catalogue")
        head, ran = g("rev-parse", "HEAD"), []
        def run2(argv, cwd):
            ran.append(" ".join(a if not a.startswith(cwd) else os.path.basename(a) for a in argv[1:]))
            if argv[1:2] == ["verify"] and "--record" in argv:
                open(os.path.join(cwd, "bench", "verify", "ksp.jsonl"), "w").write("k2\n")
            return 0, ""
        assert records_remade(d, "stage-7", ["ksp", "gone", "alum", "dry"], run2) == (["ksp", "alum", "dry"], [])
        # (Stage 461) the record, the person run and the survey side by side (in any order), the floor and parts after
        # (Stage 1082) each record its own run, side by side (no data/times.json here: the person run as one)
        assert ran[0] == "-s core" and sorted(ran[1:6]) == sorted([
            "verify ksp --record bench/verify", "verify alum --record bench/verify", "verify dry --record bench/verify",
            "verify ksp alum dry --times data/times.json",
            "-I tools/pace_survey.py --out pace_remade.json ksp alum"]) and ran[6:] == [
            "-I tools/check_pace.py --update pace_remade.json", "-I tools/check_pace.py --make-parts chem_tool alum"], ran
        assert g("log", "-1", "--format=%s").startswith("Stage 7: ksp, alum, dry's records made again") and g("rev-parse", "HEAD^") == head
        g("reset", "-q", "--hard", head)
        got = records_remade(d, "stage-7", ["ksp"], lambda argv, cwd: (1 if "--times" in argv else 0, "no time"))
        assert got[0] == ["ksp"] and "the person run" in got[1][0] and g("rev-parse", "HEAD") == head, got  # (Stage 461)
        got = records_remade(d, "stage-7", ["ksp"], lambda argv, cwd: (1 if argv[1:2] == ["verify"] else 0, "MOVED"))
        assert got[0] == ["ksp"] and "beyond its readings' resolution" in got[1][0] and g("rev-parse", "HEAD") == head, got
        assert records_remade(d, "stage-7", ["gone"], run2) == ([], [])
        # (Stage 974) a refused floor: figures first; beside main's tip's survey of those over, once more, main's own said
        refusal = ("check_pace: !! ksp: dearer than its record: at 100x: work_most 1.64 of the record's. Make it cheaper; a "
                   "slower pace is the user's alone to accept (ask the inbox): then make pace-work ONLY=ksp WHY='...'")
        def run4(argv, cwd):
            if "--update" in argv:
                ran.append(argv[-2:])
                return (0, "check_pace: main's own: ksp: at 100x: work_most 1.64 of the record's (x)") if "--beside" in argv else (1, refusal)
            return 0, ""
        ran, asked = [], []
        got = records_remade(d, "stage-7", ["ksp"], run4, commit=False)
        assert got[1] == ["ksp: the pace floor not made: ksp: at 100x: work_most 1.64 of the record's (over the record's "
                          "and, where measured, main's tip's by more than the margin)"], got
        PACE_MAIN[d] = lambda ids: asked.append(ids) or "m.json"
        ran = []
        got = records_remade(d, "stage-7", ["ksp"], run4, commit=False)
        assert got == (["ksp"], []) and asked == [["ksp"]] and ran[-1] == ["--beside", "m.json"], (got, asked, ran)
        assert PARTS_MAIN_OWN.pop(d) == ["ksp: at 100x: work_most 1.64 of the record's (x)"]
        PACE_MAIN[d] = lambda ids: None  # (main's not known: refused as before)
        assert records_remade(d, "stage-7", ["ksp"], run4, commit=False)[1][0].startswith("ksp: the pace floor not made")
        PACE_MAIN.pop(d)
        g("reset", "-q", "--hard", head)
        # held to the kept record, then to a side's: ksp moved from ours, within main's (m)
        put("bench/verify/ksp.jsonl", "mine\n"); g("commit", "-qm", "ours"); head = g("rev-parse", "HEAD")
        tries = []
        def run3(argv, cwd):
            if argv[1:2] != ["verify"]:
                return 0, ""
            kept = open(os.path.join(cwd, "bench", "verify", "ksp.jsonl")).read() if os.path.exists(os.path.join(cwd, "bench", "verify", "ksp.jsonl")) else ""
            if "--record" not in argv:
                return 0, ""
            tries.append(" ".join(argv[2:-2]) + ":" + kept.strip())
            return (0, "") if kept != "mine\n" else (1, "MOVED")
        g("checkout", "-q", "m")
        put("bench/verify/ksp.jsonl", "main's\n"); g("commit", "-qm", "main's ksp"); mside = g("rev-parse", "HEAD")
        g("checkout", "-q", head)
        got = records_remade(d, "stage-7", ["ksp"], run3, sides=(mside, head))
        assert got == (["ksp"], []) and tries == ["ksp:mine", "ksp:mine", "ksp:main's"], (got, tries)
        # (Stage 367) a side whose record is one tried already is not tried again (a train's sides are many)
        g("reset", "-q", "--hard", head); tries.clear()
        got = records_remade(d, "stage-7", ["ksp"], run3, sides=(head, head, mside, mside))
        assert got == (["ksp"], []) and tries == ["ksp:mine", "ksp:mine", "ksp:main's"], (got, tries)
        assert marked_records("data/pace.json ksp\nbench/verify/ksp.jsonl ksp\ndata/times.json alum\n") == ["ksp", "alum"]
        self_test_597(d, head, g)
        self_test_600()
    # (Stage 982) a land's refresh keeps the train's files and the cache's own; a branch's record is one
    assert not a_state("/c/main-parts.dfa292f8b12c.alum-solubility.ab12.json", {"id": "alum", "parts": 4})
    assert not a_state("/c/main-floors.dfa292f8b12c.alum.json", {"alum": 1})
    assert not a_state("/c/train.protected.json", {"game": {}})
    for f, j in (("main_known.json", {"at": 1, "known": [], "tip": "x"}), ("alarms.json", {"_checked": 1}),
                 ("smooth_blame.json", {"at": 1, "blame": {}}), ("timeouts.json", {"x": 1})):
        assert not a_state("/c/" + f, j), f
    assert a_state("/c/stage-827.json", {"train": "queued", "train_at": 1}) and a_state("/c/stage-1.json", {"result": "ok"})
    # (Stage 984) a crash run once more, then without main's figures beside; a stage's refusal run once
    calls = []
    def crash(n):
        def run(argv, cwd):
            calls.append("--beside" in argv)
            return (1, "Traceback (most recent call last):\nFileNotFoundError: x") if len(calls) <= n else (0, "{}")
        return run
    PARTS_BESIDE["/s"] = "/c/main-parts.x.json"
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            assert parts_run(crash(1), "/s", "t", ["alum"]) == (0, "{}") and calls == [True, True]
            calls.clear()
            assert parts_run(crash(2), "/s", "t", ["alum"]) == (0, "{}") and calls == [True, True, False]
            calls.clear()
            refused = lambda argv, cwd: calls.append(1) or (1, "part 1: at 100x: work_all 1.26")
            assert parts_run(refused, "/s", "t", ["alum"])[0] == 1 and calls == [1]
    finally:
        PARTS_BESIDE.pop("/s", None)
    print("land: self-test ok")
    return 0


def try_lock(f):
    try:
        fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        fcntl.flock(f, fcntl.LOCK_UN)
        return True
    except OSError:
        return False


def summary_of(changelog, n):
    """The stage's first bullet, as plain text, cut at a word near 400 characters (the merge commit's subject)."""
    m = re.search(rf"^## [^\n]*Stage {n}\b[^\n]*\n+- (.*?)(?=\n- |\n## |\Z)", changelog, re.M | re.S)
    text = re.sub(r"[*`]", "", re.sub(r"\s+", " ", m.group(1))).strip() if m else f"Stage {n}"
    text = re.sub(r"^§[\d.]+ \([^)]*\)[:;,]? ", "", text)
    return text if len(text) <= 400 else text[:400].rsplit(" ", 1)[0] + " ..."


def status(args):
    b = branch()
    s = load_state(b)
    print(json.dumps(s, indent=1, sort_keys=True) if s else f"land: no pre-land for {b}")
    return 0


def main(argv):
    if argv[:1] == ["queue-signed"] and len(argv) == 4:  # (Stage 1018) BRANCH TIP REQUEST: by the inbox's sign-off
        return queue_signed(*argv[1:])
    if argv[:1] == ["merges-lost"]:  # (Stage 1516) ctest merges_keep_lines [ROOT: the repository's, else this one's]
        return merges_lost(argv[1] if len(argv) > 1 else ROOT)
    if argv[:1] == ["conflicts"]:  # (Stage 1479) BRANCH ['OTHER ...']
        return conflicts(*argv[1:3])
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("command", choices=["check", "pre", "land", "status", "results", "refresh", "remake", "self-test"])
    p.add_argument("--no-push", action="store_true")
    p.add_argument("--no-refresh", action="store_true", help="land: leave the other branches' pre-lands as they are")
    p.add_argument("--exclude", help="refresh: a branch to leave (the one just landed)")
    p.add_argument("--force", action="store_true", help="pre: again, even if done for this branch and main")
    p.add_argument("--approved", action="store_true", default=os.environ.get("APPROVED") == "1",
                   help="pre: the merged build's records taken though its results moved (the user approved)")
    args = p.parse_args(argv)
    if args.command == "results":  # (make sessions: a session's printed run on stdin, its results on stdout)
        lines = results_of(sys.stdin.read())
        if lines is None:
            print("land results: no 'measured after' in the session's output", file=sys.stderr)
            return 1
        print("\n".join(lines))
        return 0
    rc = {"check": check, "pre": pre, "land": land, "status": status, "refresh": refresh, "remake": remake,
          "self-test": self_test}[args.command](args)
    if args.command == "pre" and os.environ.get("LAND_REFRESHING") != "1":
        print(verdict_line(branch(), load_state(branch()), rc))
    return rc


FAILED_ENTRY = re.compile(r"^\s*\d+ - (\S+) \((?:Failed|Timeout|SEGFAULT|Subprocess aborted|Exception|Not Run)")


def failed_entries(log_text):
    """The ctest entries a gate's log names as failed (ctest's summary: '  12 - name (Failed)')."""
    return [m.group(1) for m in map(FAILED_ENTRY.match, log_text.splitlines()) if m]


def verdict_line(b, s, rc):
    """(Stage 284) A pre-land's last line, which cannot be read as another's (2026-12-07: a background `make pre-land >
    log; echo $?` read as passed, its CI failed; 37 minutes lost): PRE-LAND OK or PRE-LAND FAILED, with what failed."""
    merge = (s.get("merge_commit") or "")[:9]
    if rc == 0 and s.get("result") == "ok":
        ci = s.get("ci")
        return (f"PRE-LAND OK: {b} at {merge}: the local fast tier {s.get('local', 'ok')}"
                + (f", CI's full gate {ci} ({s.get('ci_url', '')})" if ci else ""))
    what = s.get("result") or "failed"
    detail = ""
    if what == "fail":
        try:
            names = failed_entries(open(s.get("log", "")).read())
        except OSError:
            names = []
        detail = (f": {', '.join(names[:8])}" + (f" and {len(names) - 8} more" if len(names) > 8 else "")
                  if names else "") + f" (log {s.get('log', '')})"
    elif what.startswith("ci-"):
        detail = f" ({s.get('ci_url', '')})"
    elif what == "conflict":
        detail = f": {', '.join(s.get('conflicts') or [])}"
    elif what == "version":  # (Stage 318)
        detail = f": CHANGELOG.md with its version given: {'; '.join(s.get('version_errors') or [])[:200]}"
    elif what == "goldens":
        detail = f": {len(s.get('moved') or [])} readings moved (make pre-land APPROVED=1 after the user's approval)"
    return f"PRE-LAND FAILED: {b} ({what}){detail}"


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
