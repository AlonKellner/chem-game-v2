#!/usr/bin/env python3
"""The worktrees (Stage 118, docs/WORKFLOW.md, "Landing"): which are merged into main, how big, how old; the merged
ones removed on a yes.

  worktrees.py [list]          # each worktree: merged or open, its branch, its size, its last commit's age
  worktrees.py prune [--yes]   # the merged ones removed (their build trees with them), after a yes for the lot

A worktree is merged when its HEAD is in main's history and it holds no change not committed (tracked or not, the
build trees aside). An open one, one with uncommitted work, or one a process works in (lsof: a live session's, a
running gate's) is never touched. The main checkout, and the verifier's and a pre-land's own trees in use, are never touched either.
"""
import os
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def git(*args, cwd=ROOT):
    return subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)


def trees():
    out, cur = [], {}
    for line in git("worktree", "list", "--porcelain").stdout.splitlines() + [""]:
        if not line:
            if cur:
                out.append(cur)
            cur = {}
        elif line.startswith("worktree "):
            cur["path"] = line[9:]
        elif line.startswith("HEAD "):
            cur["head"] = line[5:]
        elif line.startswith("branch "):
            cur["branch"] = line[7:].replace("refs/heads/", "")
        elif line == "detached":
            cur["branch"] = "(detached)"
    return out


def size_of(path):
    r = subprocess.run(["du", "-sk", path], capture_output=True, text=True)
    try:
        return int(r.stdout.split()[0]) * 1024
    except (IndexError, ValueError):
        return 0


def human(n):
    for unit in ("B", "K", "M", "G"):
        if n < 1024:
            return f"{n:.0f}{unit}"
        n /= 1024
    return f"{n:.1f}T"


def in_use():
    """The worktrees some process works in (its current directory inside one): a live session's, a running gate's."""
    r = subprocess.run(["lsof", "-a", "-d", "cwd", "-Fn"], capture_output=True, text=True)
    return {line[1:] for line in r.stdout.splitlines() if line.startswith("n")}


def describe(t, primary, used=()):
    path = t["path"]
    if path == primary:
        return "main checkout"
    if path.endswith("/verify-main"):
        return "verifier"
    if not os.path.isdir(path):
        return "missing"
    if any(u == path or u.startswith(path.rstrip("/") + "/") for u in used):
        return "in use"
    merged = git("merge-base", "--is-ancestor", t["head"], "main").returncode == 0
    dirty = git("status", "--porcelain", "--ignore-submodules", cwd=path).stdout.strip()
    if dirty:
        return "uncommitted work"
    return "merged" if merged else "open"


def listing(sizes=True):
    ts = trees()
    primary = ts[0]["path"] if ts else ROOT
    used = in_use()
    rows = []
    for t in ts:
        state = describe(t, primary, used)
        age = git("log", "-1", "--format=%ct", t["head"]).stdout.strip()
        rows.append((t, state, size_of(t["path"]) if sizes and os.path.isdir(t["path"]) else 0,
                     (time.time() - int(age)) / 86400 if age else 0))
    return rows


def main(argv):
    cmd = argv[0] if argv else "list"
    rows = listing()
    if cmd == "list":
        for t, state, size, days in rows:
            print(f"{state:17} {human(size):>6} {days:5.1f} d  {t.get('branch', ''):22} {t['path']}")
        merged = [r for r in rows if r[1] == "merged"]
        print(f"\n{len(merged)} merged, {human(sum(r[2] for r in merged))}: tools/worktrees.py prune removes them")
        return 0
    if cmd == "prune":
        merged = [r for r in rows if r[1] == "merged"]
        if not merged:
            print("no merged worktree")
            return 0
        for t, _, size, days in merged:
            print(f"   {human(size):>6}  {t.get('branch', ''):22} {t['path']}")
        if "--yes" not in argv:
            answer = input(f"remove these {len(merged)} worktrees ({human(sum(r[2] for r in merged))})? [y/N] ")
            if answer.strip().lower() not in ("y", "yes"):
                print("nothing removed")
                return 0
        for t, _, _, _ in merged:
            # (--force: only for the untracked build trees, as describe() found nothing else uncommitted)
            r = git("worktree", "remove", "--force", t["path"])
            print(("removed " if r.returncode == 0 else f"not removed ({r.stderr.strip()}) ") + t["path"])
        git("worktree", "prune")
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
