#!/usr/bin/env python3
"""The remote's branches cleaned up (Stage 726, docs/TDD_726_BRANCH_CLEANUP.md; the user, 2026-12-22: "add to the stage
development cycle a remote cleanup phase which deletes unused branches from remote"; the remote held 786).

  branch_cleanup.py landed BRANCH MAIN_SHA   # after a land (the train calls it): BRANCH and land/BRANCH deleted on
                                             # origin where their tips are in MAIN_SHA's history (a newer push kept)
  branch_cleanup.py sweep [--delete] [--json]
      every branch on origin: one whose tip main holds and that nothing uses is deleted (--delete; else only said);
      one main does not hold is listed and never deleted (the user decides those: rewriting history is theirs).
      In use: a worktree here on it, the train's queue (the branch and its land/ branch), an inbox request still open
      for it. Left to their own tools: the train's land/train*, remote runs' run/ and gates' gate/ (tools/remote.py
      prune), smoke/, package/, smooth-blame/.
  branch_cleanup.py --self-test

Deletions go with a lease: a branch pushed again since it was read is kept.
"""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOL_REFS = ("run/", "gate/", "smoke/", "package/", "smooth-blame/", "land/train")
KEEP = ("main",)
BATCH = 100  # refs a push deletes


def git(*a, check=False):
    done = subprocess.run(["git", "-C", ROOT, *a], capture_output=True, text=True)
    if check and done.returncode != 0:
        raise RuntimeError(f"git {' '.join(a[:3])}: {done.stderr.strip()[:200]}")
    return done


def remote_heads():
    """{branch: sha} on origin."""
    out = git("ls-remote", "--heads", "origin", check=True).stdout
    return {ref[len("refs/heads/"):]: sha for sha, ref in (l.split() for l in out.splitlines() if l.strip())}


def merged_in(sha, main):
    """Whether MAIN's history holds SHA (None: SHA not known here even after a fetch of it)."""
    if git("cat-file", "-e", f"{sha}^{{commit}}").returncode != 0:
        git("fetch", "-q", "origin", sha)
        if git("cat-file", "-e", f"{sha}^{{commit}}").returncode != 0:
            return None
    return git("merge-base", "--is-ancestor", sha, main).returncode == 0


def delete(tips, push=None):
    """TIPS {branch: sha} deleted on origin, each with its lease; the branches deleted."""
    push = push or (lambda args: git("push", "-q", "origin", *args).returncode == 0)
    gone, names = [], sorted(tips)
    for i in range(0, len(names), BATCH):
        part = names[i:i + BATCH]
        args = [f"--force-with-lease=refs/heads/{b}:{tips[b]}" for b in part] + [f":refs/heads/{b}" for b in part]
        if push(args):
            gone += part
        else:  # one refused (pushed again since): each alone
            gone += [b for b in part if push([f"--force-with-lease=refs/heads/{b}:{tips[b]}", f":refs/heads/{b}"])]
    return gone


def landed(branch, main_sha, heads=None, merged=None, push=None):
    """(Stage 726) After BRANCH landed in MAIN_SHA: BRANCH and land/BRANCH deleted on origin where MAIN_SHA holds their
    tips (a push since, not in main, keeps it). The branches deleted."""
    heads = remote_heads() if heads is None else heads
    merged = merged or merged_in
    tips = {b: heads[b] for b in (branch, f"land/{branch}") if b in heads and merged(heads[b], main_sha)}
    return delete(tips, push) if tips else []


def in_use(trees=None, queue=None, requests=None):
    """The branches something uses: worktrees here, the train's queue (and their land/ branches), open inbox requests."""
    if trees is None:
        out = git("worktree", "list", "--porcelain").stdout
        trees = [l[len("branch refs/heads/"):] for l in out.splitlines() if l.startswith("branch refs/heads/")]
    if queue is None:
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import train
        try:
            queue = [it["branch"] for it in json.load(open(train.queue_path()))]
        except (OSError, ValueError):
            queue = []
    if requests is None:
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import inbox
        requests = [e.get("branch") for e in inbox.requests() if e.get("status") in ("open", "escalated")]
    used = set(trees) | set(queue) | {r for r in requests if r}
    return used | {f"land/{b}" for b in used}


def sweep(heads, used, merged, main="origin/main"):
    """(deleted-to-be {branch: sha}, unmerged [branch], unknown [branch], kept in use [branch])."""
    gone, unmerged, unknown, kept = {}, [], [], []
    for b, sha in sorted(heads.items()):
        if b in KEEP or b.startswith(TOOL_REFS):
            continue
        m = merged(sha, main)
        if m is None:
            unknown.append(b)
        elif not m:
            unmerged.append(b)
        elif b in used:
            kept.append(b)
        else:
            gone[b] = sha
    return gone, unmerged, unknown, kept


def self_test():
    heads = {"main": "m", "stage-1": "a", "stage-2": "b", "stage-3": "c", "land/stage-1": "a2", "land/stage-3": "c2",
             "run/stage-1/x": "r", "gate/stage-1/x": "g", "land/train": "t", "stage-4": "d", "odd": "z"}
    main_holds = {"a", "b", "c", "a2", "c2", "r", "g", "t", "m"}
    merged = lambda sha, main=None: None if sha == "z" else sha in main_holds
    used = in_use(trees=["stage-3", "main"], queue=[], requests=["stage-9", None])
    gone, unmerged, unknown, kept = sweep(heads, used, merged)
    # a merged branch deleted (its land/ too); one in use kept; one main does not hold listed, never deleted
    assert gone == {"stage-1": "a", "stage-2": "b", "land/stage-1": "a2"}, gone
    assert unmerged == ["stage-4"] and unknown == ["odd"] and kept == ["land/stage-3", "stage-3"], (unmerged, kept)
    # the queue's and an open request's branches are in use
    assert {"stage-5", "land/stage-5", "stage-9"} <= in_use(trees=[], queue=["stage-5"], requests=["stage-9"])
    # after a land: the branch and its land/ branch, where main holds their tips; one pushed since kept
    pushes = []
    push = lambda args: pushes.append(args) or True
    assert landed("stage-1", "M", heads=heads, merged=merged, push=push) == ["land/stage-1", "stage-1"]
    assert pushes[-1] == ["--force-with-lease=refs/heads/land/stage-1:a2", "--force-with-lease=refs/heads/stage-1:a",
                          ":refs/heads/land/stage-1", ":refs/heads/stage-1"], pushes
    assert landed("stage-4", "M", heads=heads, merged=merged, push=push) == [] and len(pushes) == 1
    # a batch refused (one pushed again since): each alone, the one refused kept
    refused = lambda args: not any(a.endswith(":b") for a in args)
    assert delete({"stage-1": "a", "stage-2": "b"}, refused) == ["stage-1"]
    print("branch_cleanup: self-test ok")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if len(argv) == 3 and argv[0] == "landed":
        gone = landed(argv[1], argv[2])
        print(f"branch_cleanup: deleted on origin: {', '.join(gone) or 'none'}")
        return 0
    if argv and argv[0] == "sweep" and set(argv[1:]) <= {"--delete", "--json"}:
        git("fetch", "-q", "origin", "main")
        heads = remote_heads()
        gone, unmerged, unknown, kept = sweep(heads, in_use(), merged_in)
        done = delete(gone) if "--delete" in argv else []
        if "--json" in argv:
            print(json.dumps({"branches": len(heads), "merged_unused": sorted(gone), "deleted": done,
                              "unmerged": unmerged, "unknown": unknown, "in_use": kept}, indent=1))
            return 0
        print(f"branch_cleanup: {len(heads)} branches on origin; main holds {len(gone)} that nothing uses"
              + (f": {len(done)} deleted" if "--delete" in argv else " (--delete: deleted)")
              + f"; {len(kept)} kept in use; the tools' own refs left to them")
        print(f"branch_cleanup: {len(unmerged)} main does not hold (never deleted here: the user's): "
              + ", ".join(unmerged))
        if unknown:
            print(f"branch_cleanup: {len(unknown)} whose tips could not be read: {', '.join(unknown)}")
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
