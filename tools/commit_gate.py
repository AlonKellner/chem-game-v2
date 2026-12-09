#!/usr/bin/env python3
"""(Stage 364) Whether a branch's push runs its commit gate, and on how many shards (stage.yml's `decide` job;
docs/TDD_364_GATES_YIELD.md).

    commit_gate.py decide SHA BEFORE      # prints go=true|false and shards=N for $GITHUB_OUTPUT, why on stderr
    commit_gate.py --self-test

- **Nothing to gate** where main holds the commit already (make land's push of a landed branch).
- **A tree already gated:** where every commit since an earlier one changed documents alone (docs/, CHANGELOG.md;
  none at all: a sign-off), and that one's gate passed or is still running, there is nothing new to gate. A gate
  cancelled (or never run: a push skipped here) judged nothing: the one before it is looked at, back to LOOK_BACK
  commits. A gate that failed below gates this one. Before (Stage 275), only the push's own `before` was looked at
  and only a gate that had passed counted, and an empty commit (no files) ran a whole gate: 2026-12-07 to 09, 57
  such runs, 20 runner-hours (tools/dev_kpi.py's measure, Stage 361).
- **A train first:** while a train's gate (preland.yml on land/train*) runs or waits, a commit gate runs on
  YIELD_SHARDS shards at most, not SHARDS: the same work, longer, so the train meets free runners. GitHub's free Linux
  runners are about twenty at once; while the trains waited for runners on 2026-12-09, branch gates held 46 % of the
  busy ones (one gate: up to 12 shards, a build and the Godot job).
"""
import json
import subprocess
import sys

VERDICT = "gate (commit) / verdict"
DOCS = ("docs/",)
DOC_FILES = ("CHANGELOG.md",)
LOOK_BACK = 8
SHARDS = 12
YIELD_SHARDS = 4


def gh_api(repo):
    def api(path):
        r = subprocess.run(["gh", "api", f"repos/{repo}/{path}"], capture_output=True, text=True)
        if r.returncode != 0:
            raise RuntimeError(r.stderr.strip()[:200])
        return json.loads(r.stdout)
    return api


def documents(files):
    return all(f.startswith(DOCS) or f in DOC_FILES for f in files)


def verdict_of(api, sha):
    """The commit gate's verdict on SHA: 'passed', 'running', 'failed' or None (none, or cancelled: it judged nothing)."""
    runs = api(f"commits/{sha}/check-runs?per_page=100").get("check_runs", [])
    mine = [r for r in runs if (r.get("name") or "").endswith(VERDICT)]
    if not mine:
        return None
    r = max(mine, key=lambda r: r.get("started_at") or "")
    if r.get("status") != "completed":
        return "running"
    return {"success": "passed", "failure": "failed", "timed_out": "failed"}.get(r.get("conclusion"))


def gated_tree(api, sha, before):
    """(an earlier commit whose gate covers SHA's tree but its documents, or None; why)."""
    candidate = before if before and set(before) != {"0"} else None
    if candidate is None:
        parents = api(f"commits/{sha}").get("parents", [])
        candidate = parents[0]["sha"] if parents else None
    for _ in range(LOOK_BACK):
        if candidate is None:
            return None, "no earlier commit to look at"
        files = [f["filename"] for f in api(f"compare/{candidate}...{sha}").get("files", [])]
        if not documents(files):
            return None, f"code or data changed since {candidate[:9]}"
        v = verdict_of(api, candidate)
        if v in ("passed", "running"):
            return candidate, f"documents alone ({len(files)} files) since {candidate[:9]}, whose gate {v}"
        if v == "failed":
            return None, f"the gate failed on {candidate[:9]}: this one gates again"
        parents = api(f"commits/{candidate}").get("parents", [])
        candidate = parents[0]["sha"] if parents else None
    return None, f"no gate in the last {LOOK_BACK} commits"


def train_running(api):
    """Whether a train's gate runs or waits now (preland.yml on land/train*)."""
    for status in ("in_progress", "queued"):
        runs = api(f"actions/workflows/preland.yml/runs?status={status}&per_page=20").get("workflow_runs", [])
        if any((r.get("head_branch") or "").startswith("land/train") for r in runs):
            return True
    return False


def decide(api, sha, before):
    """(go, shards, why)."""
    try:
        status = api(f"compare/main...{sha}").get("status")
    except RuntimeError:
        status = "unknown"
    if status in ("behind", "identical"):
        return False, 0, f"main holds {sha[:9]} already: nothing to gate"
    try:
        covered, why = gated_tree(api, sha, before)
    except RuntimeError as e:  # (GitHub's API: gate, as before)
        covered, why = None, f"not known ({e}): gated"
    if covered:
        return False, 0, why
    try:
        train = train_running(api)
    except RuntimeError:
        train = False
    if train:
        return True, YIELD_SHARDS, f"{why}; a train's gate runs: {YIELD_SHARDS} shards at most, the train first"
    return True, SHARDS, why


def self_test():
    bad = []

    def fake(commits, files, verdicts, trains=()):
        def api(path):
            if path.startswith("compare/main..."):
                return {"status": "ahead"}
            if path.startswith("compare/"):
                base = path[len("compare/"):].split("...")[0]
                return {"files": [{"filename": f} for f in files[base]]}
            if path.startswith("commits/") and path.endswith("check-runs?per_page=100"):
                v = verdicts.get(path.split("/")[1])
                return {"check_runs": [] if v is None else [
                    {"name": "gate (commit) / verdict", "started_at": "t", **v}]}
            if path.startswith("commits/"):
                p = commits.get(path.split("/")[1])
                return {"parents": [{"sha": p}] if p else []}
            if path.startswith("actions/workflows/preland.yml/runs"):
                st = path.split("status=")[1].split("&")[0]
                return {"workflow_runs": [{"head_branch": b} for b, s in trains if s == st]}
            raise AssertionError(path)
        return api
    commits = {"d": "c", "c": "b", "b": "a", "a": None}
    passed, failed = {"status": "completed", "conclusion": "success"}, {"status": "completed", "conclusion": "failure"}
    cancelled, running = {"status": "completed", "conclusion": "cancelled"}, {"status": "in_progress"}
    cases = [
        # (name, files from each base to d, verdicts, trains, expect go, expect shards)
        ("a sign-off over a passed gate", {"c": []}, {"c": passed}, (), False, 0),
        ("documents over a running gate", {"c": ["docs/TDD_1.md", "CHANGELOG.md"]}, {"c": running}, (), False, 0),
        ("documents over a cancelled gate, a passed one before", {"c": ["docs/x.md"], "b": ["docs/x.md"]},
         {"c": cancelled, "b": passed}, (), False, 0),
        ("documents over a failed gate", {"c": ["docs/x.md"]}, {"c": failed}, (), True, 12),
        ("code", {"c": ["native/x.cpp"]}, {"c": passed}, (), True, 12),
        ("documents, then code before them", {"c": ["docs/x.md"], "b": ["docs/x.md", "data/a.json"]},
         {"b": passed}, (), True, 12),
        ("code while a train waits", {"c": ["tools/x.py"]}, {}, [("land/train", "queued")], True, 4),
        ("code while a branch's pre-land runs (no train)", {"c": ["tools/x.py"]}, {}, [("land/stage-9", "in_progress")],
         True, 12),
    ]
    for name, files, verdicts, trains, go, shards in cases:
        got = decide(fake(commits, files, verdicts, trains), "d", "c")
        if got[:2] != (go, shards):
            bad.append(f"{name}: {got}")
    got = decide(fake(commits, {"c": []}, {"c": passed}), "d", "0" * 40)  # (a new branch: its parent looked at)
    if got[0]:
        bad.append(f"a new branch's sign-off: {got}")
    behind = lambda path: {"status": "behind"} if path.startswith("compare/main...") else {}
    if decide(behind, "d", "c")[0]:
        bad.append("a commit main holds: gated")

    def down(path):
        raise RuntimeError("503")
    if decide(down, "d", "c")[:2] != (True, 12):
        bad.append("GitHub's API down: not gated as before")
    print("commit_gate --self-test:", "ok" if not bad else "; ".join(bad))
    return 1 if bad else 0


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--self-test"]:
        sys.exit(self_test())
    if len(a) == 3 and a[0] == "decide":
        import os
        go, shards, why = decide(gh_api(os.environ["GITHUB_REPOSITORY"]), a[1], a[2])
        print(why, file=sys.stderr)
        print(f"go={'true' if go else 'false'}")
        print(f"shards={shards or SHARDS}")
        sys.exit(0)
    print(__doc__)
    sys.exit(2)
