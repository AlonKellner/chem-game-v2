#!/usr/bin/env python3
"""The gates on GitHub's runners, from here (Stage 191, docs/WORKFLOW.md "CI").

  ci.py shards PLAN
      (the gate's build job) the plan's shards that hold an entry, as the job's outputs: shards=[0, 2, ...] and
      empty=true when none does (every entry unchanged since it passed)
  ci.py result SHA [CHECK]
      the check's state on a commit (CHECK: "gate (full)" by default): ok, failed, running, queued or none,
      and its run's address
  ci.py wait SHA [CHECK] [--most S]
      result, until the check is done or S seconds (default 5,400) have passed; exits 0 on ok
  ci.py queue
      how many of the repo's runs are queued or running
  ci.py dispatch WORKFLOW [REF] [key=value ...]
      a workflow run on REF (the current branch by default), its inputs given

Everything through `gh` (GitHub's command line, logged in): offline, each says so and exits 3.
"""
import json
import os
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def shards(plan_path):
    plan = json.load(open(plan_path))
    held = [i for i, s in enumerate(plan["shards"]) if s]
    return f"shards={json.dumps(held)}\nempty={'true' if not held else 'false'}"


class Offline(Exception):
    pass


def gh(*args):
    try:
        done = subprocess.run(["gh", *args], cwd=ROOT, capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise Offline(str(e))
    if done.returncode != 0:
        raise Offline(done.stderr.strip() or f"gh {' '.join(args)}: {done.returncode}")
    return done.stdout


def repo():
    return json.loads(gh("repo", "view", "--json", "nameWithOwner"))["nameWithOwner"]


def state_of(run):
    """A check run's state in one word: ok, failed, running, queued."""
    if run.get("status") != "completed":
        return "running" if run.get("status") == "in_progress" else "queued"
    return "ok" if run.get("conclusion") in ("success", "neutral", "skipped") else "failed"


def result(sha, check="gate (full)"):
    """(state, url) of the newest check run named CHECK (or ending in ' / CHECK': a called workflow's job) on SHA."""
    runs = json.loads(gh("api", f"repos/{repo()}/commits/{sha}/check-runs?per_page=100"))["check_runs"]
    named = [r for r in runs if r["name"] == check or r["name"].endswith(" / " + check)]
    if not named:
        return "none", ""
    newest = max(named, key=lambda r: r.get("started_at") or "")
    return state_of(newest), newest.get("html_url", "")


def queue_depth():
    out = 0
    for status in ("queued", "in_progress"):
        out += json.loads(gh("api", f"repos/{repo()}/actions/runs?status={status}&per_page=1"))["total_count"]
    return out


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    try:
        if argv[0] == "shards" and len(argv) == 2:
            print(shards(argv[1]))
            return 0
        if argv[0] == "result" and len(argv) in (2, 3):
            state, url = result(*argv[1:])
            print(state, url)
            return 0 if state == "ok" else 1
        if argv[0] == "wait" and len(argv) >= 2:
            args, most = argv[1:], 5400.0
            if "--most" in args:
                i = args.index("--most")
                most, args = float(args[i + 1]), args[:i] + args[i + 2:]
            end = time.time() + most
            while True:
                state, url = result(*args)
                if state in ("ok", "failed") or time.time() > end:
                    print(state, url)
                    return 0 if state == "ok" else 1
                time.sleep(30)
        if argv[0] == "queue" and len(argv) == 1:
            print(queue_depth())
            return 0
        if argv[0] == "dispatch" and len(argv) >= 2:
            ref = argv[2] if len(argv) > 2 and "=" not in argv[2] else \
                subprocess.run(["git", "-C", ROOT, "rev-parse", "--abbrev-ref", "HEAD"], capture_output=True, text=True).stdout.strip()
            fields = [a for a in argv[2:] if "=" in a]
            gh("workflow", "run", argv[1], "--ref", ref, *sum((["-f", f] for f in fields), []))
            print(f"ci: {argv[1]} dispatched on {ref}")
            return 0
    except Offline as e:
        print(f"ci: offline or refused ({e})")
        return 3
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
