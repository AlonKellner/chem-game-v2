#!/usr/bin/env python3
"""The gates on GitHub's runners, from here (Stage 191, docs/WORKFLOW.md "CI").

  ci.py shards PLAN
      (the gate's build job) the plan's shards that hold an entry, as the job's outputs: shards=[0, 2, ...] and
      empty=true when none does (every entry unchanged since it passed)
  ci.py result SHA [CHECK]
      the check's state on a commit (CHECK: "gate (full) / verdict", the pre-land's, by default): ok, failed, running, queued or none,
      and its run's address
  ci.py wait SHA [CHECK] [--most S]
      result, until the check is done or S seconds (default 5,400) have passed; exits 0 on ok
  ci.py preland SHA
      (Stage 193; tools/land.py) the pre-land's workflow run on a commit: ok, failed, cancelled, running, queued or none,
      and its address
  ci.py queue
      how many of the repo's runs are queued or running
  ci.py dispatch WORKFLOW [REF] [key=value ...]
      a workflow run on REF (the current branch by default), its inputs given
  ci.py landed SHA
      (Stage 192; main.yml) the run of `gate (full)` on the pre-land merge a merge to main landed, when main differs
      from it only by the stage's version (CHANGELOG.md, GAME_SPEC.md; a run still going waited for, CI_LANDED_WAIT_S,
      40 minutes at most): run=<id>, or run= when there is none; main's
      gate starts from that run's gate state, so it runs only what the version changed
  ci.py train-states SHA TREE DIR
      (Stage 285; gate.yml on land/train) the train's stages (its merges since main: "Merge Stage N"), each one's last
      passed pre-land run on land/stage-N, its gate state (the artifact gate-state-TREE-full) into DIR/<run>/, then
      joined to this run's (tools/gate_cache.py union): the train runs only what its pre-lands did not pass
  ci.py branch-states REF TREE LEVEL DIR
      (Stage 305; gate.yml on a stage's branch or its pre-land) the branch's newest runs' gate states (the artifact
      gate-state-TREE-LEVEL; a pre-land's land/stage-N also its stage-N's commit gate's) joined to this run's: the
      cache keeps a branch's small state an hour at most (GitHub's 10 GB, ccache's saves), an artifact a week
  ci.py compare
      (Stage 192, shadow) every pre-land's local verdict beside CI's on the same merge (tools/land.py pushes it to
      land/<branch>), and main's verification beside CI's: the log ~/Library/Caches/chem-game-v2/land/ci_shadow.jsonl
      brought up to date, its table printed; a disagreement is what Stage 193's switch waits on

  ci.py usage [--since DATE] [--json FILE]
      (Stage 275) what CI spent since DATE (default: two days ago): each workflow's runs and runner-minutes (its jobs'
      own minutes, a macOS job's apart), and the minutes spent on what nothing used: a run cancelled, a pre-land
      superseded (a newer one on its branch before it landed, or its branch never landed); per land. Finished runs'
      jobs kept in ~/Library/Caches/chem-game-v2/ci_usage/ (read once)

  ci.py failures RUN
      (Stage 337) what a gate's run failed on, as JSON: each tree's failed entries (its shards' results), and whether
      every failure is an entry's (only_tests) or what else failed (why); a finished run's kept in ci_failures/
  ci.py known [SHA]
      (Stage 337) main's known failures, as JSON: the entries the newest finished run of main's gate and of its
      sanitizers (main.yml, verify-main.yml) up to SHA (origin/main) failed, each with the run it first failed in, the
      commit that last passed it and the stages landed between (the train lands past them: tools/train.py)

Everything through `gh` (GitHub's command line, logged in): offline, each says so and exits 3.
"""
import json
import os
import re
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
    """A check run's (or a workflow run's) state in one word: ok, failed, cancelled, running, queued."""
    if run.get("status") != "completed":
        return "running" if run.get("status") == "in_progress" else "queued"
    if run.get("conclusion") == "cancelled":
        return "cancelled"  # (Stage 209: a newer push replaced it; no verdict)
    return "ok" if run.get("conclusion") in ("success", "neutral", "skipped") else "failed"


# (Stage 192) the checks the workflows make: a called workflow's job is "<caller's name> / <job>"
PRELAND = "gate (full) / verdict"     # preland.yml, on land/<branch>
STAGE = "gate (commit) / verdict"     # stage.yml, on a branch's push
MAIN = "main (full) / verdict"        # main.yml
MAIN_ASAN = "main (asan) / verdict"   # main.yml, the sanitizers' short tier
VERIFY = "asan (full) / verdict"      # verify-main.yml
VERSION_ONLY = ("CHANGELOG.md", "GAME_SPEC.md")


def named(runs, check):
    """The newest check run named CHECK (or ending in ' / CHECK') in RUNS, or None."""
    hits = [r for r in runs if r["name"] == check or r["name"].endswith(" / " + check)]
    return max(hits, key=lambda r: r.get("started_at") or "") if hits else None


def check_run(sha, check=PRELAND):
    return named(json.loads(gh("api", f"repos/{repo()}/commits/{sha}/check-runs?per_page=100"))["check_runs"], check)


def result(sha, check=PRELAND):
    """(state, url) of the newest check run named CHECK (or ending in ' / CHECK': a called workflow's job) on SHA."""
    run = check_run(sha, check)
    return (state_of(run), run.get("html_url", "")) if run else ("none", "")


def run_id_of(url):
    """A check run's workflow run, from its address (.../actions/runs/<id>/job/<job>)."""
    m = re.search(r"/actions/runs/(\d+)", url or "")
    return m.group(1) if m else ""


def git_out(*args):
    return subprocess.run(["git", "-C", ROOT, *args], capture_output=True, text=True).stdout.strip()


def landed_candidates(sha):
    """The commits a merge to main may have been gated at: its branch's tip (HEAD^2) and the few commits before it
    on the branch's first parent (the pre-land's merge, under the version's commit)."""
    tip = git_out("rev-parse", "-q", "--verify", f"{sha}^2")
    # (Stage 276) a train's tip is gated itself (land/train): main's commit is the first candidate
    return [sha] + (git_out("rev-list", "--first-parent", "--max-count=4", tip).split() if tip else [])


def version_only(changed):
    return all(f in VERSION_ONLY for f in changed)


def preland_run(sha):
    """(Stage 209) The newest preland.yml run on a commit, or None: a workflow run is there from its push on (a check
    run only once its job starts: main's run, started before the pre-land's verdict, found none and did not wait)."""
    runs = json.loads(gh("api", f"repos/{repo()}/actions/runs?head_sha={sha}&per_page=30"))["workflow_runs"]
    mine = [r for r in runs if r.get("name") == "preland"]
    return max(mine, key=lambda r: r.get("created_at") or "") if mine else None


def landed(sha, candidates=None, lookup=None, diff=None, wait_s=float(os.environ.get("CI_LANDED_WAIT_S", "2400"))):
    """The pre-land's workflow run that passed on what SHA (a merge to main) landed, its tree the same but for the
    version: its id, or '' when there is none. CANDIDATES the commits to try (landed_candidates); LOOKUP(commit) -> a
    workflow run or None (preland_run); DIFF(a, b) -> the files that differ."""
    candidates = landed_candidates(sha) if candidates is None else candidates
    lookup = lookup or preland_run
    diff = diff or (lambda a, b: git_out("diff", "--name-only", a, b).split())
    for c in candidates:
        if not version_only(diff(c, sha)):
            continue
        run = lookup(c)
        end = time.time() + wait_s
        while run and state_of(run) in ("running", "queued") and time.time() < end:
            time.sleep(30)  # (a sign-off can come before CI's verdict: main's run waits for it)
            run = lookup(c)
        if run and state_of(run) == "ok":
            return str(run["id"])
    return ""


def minutes_between(start, end):
    a, b = (time.mktime(time.strptime(t, "%Y-%m-%dT%H:%M:%SZ")) for t in (start, end))
    return round((b - a) / 60, 1)


def minutes_of(run_id):
    """A workflow run's minutes from its creation to its last update (its end, once it is done)."""
    r = json.loads(gh("api", f"repos/{repo()}/actions/runs/{run_id}"))
    return minutes_between(r["created_at"], r["updated_at"])


FINAL = ("ok", "failed")


# ------------------------------------------------------------------------------------------------ (Stage 275) usage

def usage_dir():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    return os.path.join(base, "chem-game-v2", "ci_usage")


def runs_since(since):
    """Every workflow run created since SINCE (YYYY-MM-DD), newest first."""
    out, page = [], 1
    while True:
        got = json.loads(gh("api", f"repos/{repo()}/actions/runs?per_page=100&page={page}&created=>={since}"))
        runs = got.get("workflow_runs", [])
        out += runs
        if len(runs) < 100 or page >= 50:
            return out
        page += 1


def jobs_of(run):
    """A run's jobs as (name, minutes, mac): a finished run's read once and kept."""
    path = os.path.join(usage_dir(), f"{run['id']}.json")
    try:
        return [tuple(j) for j in json.load(open(path))]
    except (OSError, ValueError):
        pass
    jobs, page = [], 1
    while True:
        got = json.loads(gh("api", f"repos/{repo()}/actions/runs/{run['id']}/jobs?per_page=100&page={page}&filter=all"))
        for j in got.get("jobs", []):
            if j.get("started_at") and j.get("completed_at"):
                m = max(0.0, minutes_between(j["started_at"], j["completed_at"]))
                jobs.append((j["name"], m, any("macos" in l for l in j.get("labels", []))))
        if len(got.get("jobs", [])) < 100:
            break
        page += 1
    if run.get("status") == "completed":
        os.makedirs(usage_dir(), exist_ok=True)
        json.dump(jobs, open(path, "w"))
    return jobs


def lands_since(since):
    """{branch: the time it landed} from main's first-parent merges since SINCE ("Merge Stage N": stage-N)."""
    out = {}
    log = git_out("log", "--first-parent", f"--since={since}", "--format=%ct %s", "origin/main")
    for line in log.splitlines():
        t, _, subject = line.partition(" ")
        m = re.match(r"Merge Stage (\d+)", subject)
        if m:
            out.setdefault(f"stage-{m.group(1)}", int(t))
    return out


def classify(runs, lands, on_main=lambda sha: False):
    """Each run's use: 'used', 'cancelled', 'superseded' (a pre-land passed on a merge that never landed: a newer
    pre-land on its branch before the land, a refresh after it, or a branch not landed that ran a newer one), or 'open'
    (Stage 298: an unlanded branch's newest passed pre-land, which its land may still take). RUNS: dicts with name,
    head_branch, head_sha, conclusion, created_at (ISO), id. LANDS: {branch: epoch}. ON_MAIN(sha): the commit is on
    main. (Stage 298) A train's run (land/train) is its land's gate: used when it failed (it said why) or its commit
    landed, superseded when it passed and did not (halved away, or main moved past it)."""
    def t(r):
        return time.mktime(time.strptime(r["created_at"], "%Y-%m-%dT%H:%M:%SZ")) - time.timezone
    out = {}
    last_ok = {}
    for r in sorted(runs, key=t):
        if r.get("conclusion") == "cancelled":
            out[r["id"]] = "cancelled"
            continue
        out[r["id"]] = "used"
        if r.get("name") == "preland" and r.get("conclusion") == "success":
            branch = (r.get("head_branch") or "").removeprefix("land/")
            if branch == "train":
                if not on_main(r.get("head_sha", "")):
                    out[r["id"]] = "superseded"
                continue
            landed_at = lands.get(branch)
            if landed_at is not None and t(r) > landed_at:
                out[r["id"]] = "superseded"  # (a refresh after the land)
                continue
            if branch in last_ok:
                out[last_ok[branch]] = "superseded"
            last_ok[branch] = r["id"]
            if landed_at is None:
                out[r["id"]] = "open"
    return out


def on_main_of(ref="origin/main"):
    """(Stage 298) ON_MAIN for classify: a commit main's history holds (the train's runs' commits land as main)."""
    def on_main(sha):
        return bool(sha) and subprocess.run(["git", "merge-base", "--is-ancestor", sha, ref], cwd=ROOT,
                                            capture_output=True).returncode == 0
    return on_main


def usage(since, json_out=None):
    runs = [r for r in runs_since(since) if r.get("status") == "completed"]
    lands = lands_since(since)
    use = classify(runs, lands, on_main_of())
    table = {}
    for i, r in enumerate(runs):
        jobs = jobs_of(r)
        row = table.setdefault(r["name"], {"runs": 0, "minutes": 0.0, "mac": 0.0, "cancelled": 0.0, "superseded": 0.0,
                                           "open": 0.0})
        m = sum(j[1] for j in jobs)
        row["runs"] += 1
        row["minutes"] += m
        row["mac"] += sum(j[1] for j in jobs if j[2])
        if use[r["id"]] != "used":
            row[use[r["id"]]] += m
        if i % 50 == 49:
            print(f"ci: usage: {i + 1} of {len(runs)} runs read", file=sys.stderr, flush=True)
    total = {k: sum(row[k] for row in table.values()) for k in ("runs", "minutes", "mac", "cancelled", "superseded", "open")}
    n = max(1, len(lands))
    print(f"CI since {since}: {len(lands)} lands, {total['runs']} runs, {total['minutes'] / 60:.0f} runner-hours "
          f"({total['mac'] / 60:.1f} on macOS)")
    print(f"{'workflow':16} {'runs':>5} {'runner-h':>9} {'per land':>9} {'cancelled-h':>12} {'superseded-h':>13}")
    for name, row in sorted(table.items(), key=lambda kv: -kv[1]["minutes"]):
        print(f"{name:16} {row['runs']:5d} {row['minutes'] / 60:9.1f} {row['minutes'] / n:8.0f}m "
              f"{row['cancelled'] / 60:12.1f} {row['superseded'] / 60:13.1f}")
    waste = total["cancelled"] + total["superseded"]
    print(f"spent on nothing used: {waste / 60:.1f} runner-hours ({100 * waste / max(1, total['minutes']):.0f} %), "
          f"{waste / n:.0f} runner-minutes a land; open branches' newest pre-lands (not yet landed): "
          f"{total['open'] / 60:.1f} runner-hours")
    if json_out:
        json.dump({"since": since, "lands": len(lands), "workflows": table, "total": total}, open(json_out, "w"), indent=1)
    return 0


def agree(entry):
    """yes / NO once both verdicts are in, else '' (one still to come)."""
    local, ci = entry.get("local"), entry.get("ci")
    if local not in ("ok", "fail") or ci not in FINAL:
        return ""
    return "yes" if (local == "ok") == (ci == "ok") else "NO"


def shadow_path():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    d = os.path.join(base, "chem-game-v2", "land")
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, "ci_shadow.jsonl")


def read_shadow():
    try:
        return [json.loads(l) for l in open(shadow_path()) if l.strip()]
    except OSError:
        return []


def note_shadow(entry):
    """(tools/land.py) a pre-land's local verdict, or a land, appended to the shadow log."""
    with open(shadow_path(), "a") as f:
        f.write(json.dumps(entry, sort_keys=True) + "\n")


def merged_shadow(entries):
    """The log's lines folded by (kind, sha): a later line's fields over an earlier's."""
    out = {}
    for e in entries:
        k = (e.get("kind", "preland"), e.get("sha"))
        out[k] = {**out.get(k, {}), **e}
    return list(out.values())


def compare():
    entries = merged_shadow(read_shadow())
    # main's verification (tools/verify_main.py's last) beside CI's on the same commit
    vdir = os.path.join(os.path.dirname(os.path.dirname(shadow_path())), "verify")
    try:
        v = json.load(open(os.path.join(vdir, "status.json")))
        if v.get("sha") and v.get("result") in ("ok", "fail") and not any(
                e.get("kind") == "main" and e.get("sha") == v["sha"] for e in entries):
            entries.append({"kind": "main", "sha": v["sha"], "local": v["result"], "at": int(time.time())})
    except (OSError, ValueError):
        pass
    for e in entries:
        # (a pre-land's failure looked at again: before Stage 209 a run a newer push cancelled showed as one)
        if e.get("ci") in ("ok", "cancelled") or (e.get("ci") == "failed" and e.get("kind") == "main"):
            continue
        if e.get("kind") == "main":
            run = check_run(e["sha"], MAIN)
            if run:
                e["ci"], e["ci_url"] = state_of(run), run.get("html_url", "")
                if e["ci"] in FINAL:
                    e["ci_min"] = minutes_of(run_id_of(e["ci_url"]))
        elif (run := preland_run(e["sha"])) is not None:  # (Stage 209: the workflow run, which says cancelled)
            e["ci"], e["ci_url"] = state_of(run), run.get("html_url", "")
            if e["ci"] in FINAL:
                e["ci_min"] = minutes_between(run["created_at"], run["updated_at"])
    with open(shadow_path() + ".tmp", "w") as f:
        for e in entries:
            f.write(json.dumps(e, sort_keys=True) + "\n")
    os.replace(shadow_path() + ".tmp", shadow_path())
    print(f"{'kind':8} {'commit':9} {'branch':12} {'local':6} {'ci':8} {'ci min':>6}  agree")
    for e in entries:
        print(f"{e.get('kind', 'preland'):8} {e['sha'][:9]:9} {str(e.get('branch', ''))[:12]:12} {str(e.get('local', '')):6} "
              f"{str(e.get('ci', 'none')):8} {str(e.get('ci_min', '')):>6}  {agree(e)}")
    off = [e for e in entries if agree(e) == "NO"]
    done = [e for e in entries if agree(e)]
    print(f"ci compare: {len(done)} with both verdicts, {len(off)} disagree" + (f" ({', '.join(e['sha'][:9] for e in off)})" if off else ""))
    return 1 if off else 0


def self_test():
    """The pure parts: a check's name, a run's id, a land's gated run, the shadow's folding and agreement."""
    runs = [{"name": "gate (full) / verdict", "started_at": "2026-12-05T10:00:00Z", "status": "completed",
             "conclusion": "failure", "html_url": "https://x/actions/runs/11/job/1"},
            {"name": "gate (full) / verdict", "started_at": "2026-12-05T11:00:00Z", "status": "completed",
             "conclusion": "success", "html_url": "https://x/actions/runs/12/job/2"},
            {"name": "gate (full) / shard (0)", "started_at": "2026-12-05T12:00:00Z", "status": "in_progress"}]
    assert named(runs, PRELAND)["html_url"].endswith("/12/job/2")        # the newest of that name
    assert named(runs, "verdict")["html_url"].endswith("/12/job/2")      # a called workflow's job by its own name
    assert named(runs, "gate (commit) / verdict") is None
    assert state_of(runs[2]) == "running" and state_of(runs[0]) == "failed" and state_of(runs[1]) == "ok"
    assert run_id_of("https://github.com/o/r/actions/runs/123/job/9") == "123" and run_id_of("") == ""
    # a land: main's merge differs from the pre-land's merge (p) only by the version; the branch's tip (v) is that
    checks = {"p": {"status": "completed", "conclusion": "success", "id": 7},
              "q": {"status": "completed", "conclusion": "failure", "id": 8}}
    diffs = {"v": [], "p": ["CHANGELOG.md", "GAME_SPEC.md"], "q": ["native/core/src/sim.cpp"]}
    assert landed("m", ["v", "p", "q"], checks.get, lambda a, b: diffs[a]) == "7"   # v unchecked, p passed
    assert landed("m", ["q"], checks.get, lambda a, b: diffs[a]) == ""              # q changes code
    assert landed("m", ["v"], checks.get, lambda a, b: diffs[a]) == ""              # nothing checked
    going = {"p": {"status": "in_progress", "id": 9}}
    assert landed("m", ["p"], going.get, lambda a, b: [], wait_s=0) == ""     # still running past the wait: none
    # (Stage 209) a run that is going is waited for: it passes on the second look
    looks = iter([{"status": "queued", "id": 5}, {"status": "completed", "conclusion": "success", "id": 5}])
    real_sleep, time.sleep = time.sleep, lambda s: None
    try:
        assert landed("m", ["p"], lambda c: next(looks), lambda a, b: [], wait_s=60) == "5"
    finally:
        time.sleep = real_sleep
    # a run a newer push cancelled: no verdict, and not a disagreement
    assert state_of({"status": "completed", "conclusion": "cancelled"}) == "cancelled"
    assert agree({"local": "ok", "ci": "cancelled"}) == ""
    assert version_only([]) and not version_only(["CHANGELOG.md", "tools/ci.py"])
    folded = merged_shadow([{"sha": "a", "local": "ok"}, {"sha": "b", "local": "fail"}, {"sha": "a", "ci": "failed"},
                            {"kind": "main", "sha": "a", "local": "ok"}])
    assert len(folded) == 3 and folded[0] == {"sha": "a", "local": "ok", "ci": "failed"}
    assert agree(folded[0]) == "NO" and agree(folded[1]) == "" and agree({"local": "ok", "ci": "ok"}) == "yes"
    assert agree({"local": "fail", "ci": "failed"}) == "yes" and agree({"local": "ok", "ci": "running"}) == ""
    # (Stage 275) a run's use: the last pre-land that passed before its branch landed used, the earlier superseded,
    # one after the land or on a branch never landed superseded, a cancelled run cancelled
    def run(i, name, branch, conclusion, at):
        return {"id": i, "name": name, "head_branch": branch, "conclusion": conclusion, "created_at": at}
    land = time.mktime(time.strptime("2026-12-06T12:00:00Z", "%Y-%m-%dT%H:%M:%SZ")) - time.timezone
    use = classify([run(1, "preland", "land/stage-9", "success", "2026-12-06T10:00:00Z"),
                    run(2, "preland", "land/stage-9", "success", "2026-12-06T11:00:00Z"),
                    run(3, "preland", "land/stage-9", "failure", "2026-12-06T09:00:00Z"),
                    run(4, "preland", "land/stage-9", "success", "2026-12-06T13:00:00Z"),
                    run(5, "preland", "land/stage-8", "success", "2026-12-06T10:00:00Z"),
                    run(6, "stage", "stage-9", "cancelled", "2026-12-06T10:00:00Z"),
                    run(7, "main", "main", "success", "2026-12-06T12:01:00Z")], {"stage-9": land})
    assert use == {1: "superseded", 2: "used", 3: "used", 4: "superseded", 5: "open", 6: "cancelled", 7: "used"}, use
    # (Stage 298) a train's runs: landed used, passed and not landed superseded, failed used; an open branch's older
    # pre-land superseded, its newest open
    def srun(i, branch, conclusion, at, sha):
        return dict(run(i, "preland", branch, conclusion, at), head_sha=sha)
    use = classify([srun(1, "land/train", "success", "2026-12-06T10:00:00Z", "landed"),
                    srun(2, "land/train", "success", "2026-12-06T10:30:00Z", "halved"),
                    srun(3, "land/train", "failure", "2026-12-06T11:00:00Z", "red"),
                    srun(4, "land/stage-8", "success", "2026-12-06T10:00:00Z", "m1"),
                    srun(5, "land/stage-8", "success", "2026-12-06T11:00:00Z", "m2")], {}, lambda sha: sha == "landed")
    assert use == {1: "used", 2: "superseded", 3: "used", 4: "superseded", 5: "open"}, use
    # (Stage 285) a train's stages from its merges since main, and each one's pre-land state joined
    assert train_stages(["Merge Stage 282: x (GAME_SPEC 0.1.0)", "Stage 282: GAME_SPEC 0.1.0", "Stage 289: main merged",
                         "Merge Stage 289: y", "Merge Stage 282: again"]) == [282, 289]
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        api = {"compare": {"commits": [{"commit": {"message": "Merge Stage 7: a"}}, {"commit": {"message": "Merge Stage 8: b"}}]},
               "land/stage-7": {"workflow_runs": [{"id": 70}]}, "land/stage-8": {"workflow_runs": []},
               "branch=land/train&": {"workflow_runs": [{"id": 90, "created_at": "2026-12-08T10:00:00Z"},
                                                        {"id": 91, "created_at": "2026-12-08T08:00:00Z"}]},
               # (Stage 309) a stacked train's run, between the two
               "branch=land/train2&": {"workflow_runs": [{"id": 95, "created_at": "2026-12-08T09:00:00Z"}]},
               # (Stage 346) each stage's own commit gate: a cancelled one passed over, the newest finished taken
               "branch=stage-7&": {"workflow_runs": [{"id": 78, "conclusion": "cancelled"}, {"id": 77, "conclusion": "failure"}]},
               "branch=stage-8&": {"workflow_runs": []}}

        def lookup(path):
            return next(v for k, v in api.items() if k in path)

        def fetch(run, name, out):
            assert name == ("gate-state-release-commit" if run == 77 else "gate-state-release-full"), (run, name)
            os.makedirs(out)
            open(os.path.join(out, "gate_cache.json"), "w").write("{}")
        joined, timed = [], []
        with contextlib.redirect_stdout(io.StringIO()):
            got = train_states("t", "release", d, lookup, fetch, joined.append, timed=timed.append)
        assert got == ([7, 8], [(7, 70), ("train", 90), ("train", 95)]), got
        assert joined == [[os.path.join(d, str(n), "gate_cache.json") for n in (70, 90, 95)]], joined
        assert timed == [[os.path.join(d, "times-77", "gate_cache.json")]], timed
    with tempfile.TemporaryDirectory() as d:  # (Stage 298) a pre-land: no stages of its own, the newest trains' states
        api = {"compare": {"commits": [{"commit": {"message": "Stage 9: main merged"}}]},
               "branch=land/train&": {"workflow_runs": [{"id": 92}]}, "branch=land/train2&": {}}
        joined = []
        with contextlib.redirect_stdout(io.StringIO()):
            got = train_states("p", "release", d, lambda path: next(v for k, v in api.items() if k in path), fetch,
                               joined.append, timed=lambda files: None)
        assert got == ([], [("train", 92)]) and joined == [[os.path.join(d, "92", "gate_cache.json")]], (got, joined)
    with tempfile.TemporaryDirectory() as d:  # (Stage 305) a branch's newest state from its runs' artifacts
        api = {"branch=land/stage-9&": {"workflow_runs": [{"id": 50}, {"id": 41}, {"id": 40}]},
               "branch=stage-9&": {"workflow_runs": [{"id": 30}]},
               "runs/41/artifacts": {"artifacts": [{"name": "kit-core-full"}]},
               "runs/40/artifacts": {"artifacts": [{"name": "gate-state-core-full"}]},
               "runs/30/artifacts": {"artifacts": [{"name": "gate-state-core-commit"}]}}
        fetched = []

        def bfetch(run, name, out):
            fetched.append((run, name))
            os.makedirs(out)
            open(os.path.join(out, "gate_cache.json"), "w").write("{}")
        joined = []
        with contextlib.redirect_stdout(io.StringIO()):
            got = branch_states("land/stage-9", "core", "full", d, lambda path: next(v for k, v in api.items() if k in path),
                                bfetch, joined.append, own=50)
        assert got == [("land/stage-9", 40), ("stage-9", 30)], got       # its own run and one without a state passed
        assert fetched == [(40, "gate-state-core-full"), (30, "gate-state-core-commit")], fetched
        assert joined == [[os.path.join(d, n, "gate_cache.json") for n in ("40", "30")]], joined
    self_test_337()
    print("ci: self-test ok")
    return 0


def self_test_337():
    """(Stage 337) A run's failures: entries alone or more; main's known failures traced back to where they began."""
    import tempfile
    assert job_kind("gate (full) / shard-linux (3)") == "shard-linux" and job_kind("main (asan) / verdict") == "verdict"
    got, ran = results_failed([{"kind": "build-core", "ran": ["a", "b"], "ok": ["a"]},
                               {"kind": "build-asan", "ran": ["c"], "ok": ["c"]}])
    assert got == {"core": ["b"]} and ran == {"core": ["a", "b"], "asan": ["c"]}, (got, ran)

    def fetcher(files):
        def fetch(run, pattern, d):
            for i, r in enumerate(files):
                os.makedirs(os.path.join(d, f"results-{i}"))
                json.dump(r, open(os.path.join(d, f"results-{i}", "r.json"), "w"))
        return fetch

    def job(name, conclusion, failed_steps=()):
        return {"name": name, "conclusion": conclusion,
                "steps": [{"name": n, "conclusion": "failure"} for n in failed_steps] + [{"name": "x", "conclusion": "success"}]}
    shard_results = [{"kind": "build-core", "ran": ["a", "b"], "ok": ["a"]}, {"kind": "build-core", "ran": ["c"], "ok": ["c"]}]
    for jobs, results, only in (
            ([job("g / build-linux", "success"), job("g / shard-linux (0)", "failure", ["run"]),
              job("g / shard-linux (1)", "success"), job("g / verdict", "failure", ["merge", "verdict"])], shard_results, True),
            ([job("g / build-linux", "success"), job("g / shard-linux (0)", "failure", ["run", "goldens unchanged"]),
              job("g / shard-linux (1)", "success"), job("g / verdict", "failure", ["verdict"])], shard_results, False),
            ([job("g / godot", "failure", ["suite"]), job("g / shard-linux (0)", "failure", ["run"]),
              job("g / shard-linux (1)", "success")], shard_results, False),
            ([job("g / shard-linux (0)", "failure", ["run"]), job("g / shard-linux (1)", "failure", ["run"])],
             shard_results[:1], False)):  # (a shard left no results)
        api = {"runs/9/jobs": {"jobs": jobs}, "runs/9": {"head_sha": "h", "status": "completed"}}
        with tempfile.TemporaryDirectory():
            got = run_failures(9, lambda p: next(v for k_, v in api.items() if p.split("?")[0].endswith(k_)),
                               fetcher(results), cache=False)
        assert got["only_tests"] == only and got["entries"] == {"core": ["b"]}, (jobs, got)
    # main's known failures: from the newest finished run of each verification, back to the run that last passed it
    runs = {"main.yml": [{"id": 5, "head_sha": "m5", "conclusion": "failure", "created_at": "2026-12-08T20:00:00Z"},
                         {"id": 4, "head_sha": "m4", "conclusion": "cancelled", "created_at": "2026-12-08T19:00:00Z"},
                         {"id": 3, "head_sha": "m3", "conclusion": "failure", "created_at": "2026-12-08T18:00:00Z"},
                         {"id": 2, "head_sha": "m2", "conclusion": "failure", "created_at": "2026-12-08T17:00:00Z"},
                         {"id": 1, "head_sha": "m1", "conclusion": "success", "created_at": "2026-12-08T16:00:00Z"}],
            "verify-main.yml": [{"id": 8, "head_sha": "m3", "conclusion": "success", "created_at": "2026-12-08T18:30:00Z"}]}
    fails = {5: {"entries": {"asan": ["r.8"]}, "ran": {"asan": ["r.8"], "core": ["o.1"]}},
             3: {"entries": {"core": ["r.8"]}, "ran": {"core": ["r.8"]}},
             2: {"entries": {}, "ran": {"core": []}},             # (not run: its pass cached; read on)
             1: {"entries": {}, "ran": {"core": ["r.8"]}}}
    merges = {("m1", "m3"): "Merge Stage 331: x\nMerge Stage 313: y\nMerge Stage 305: z"}
    got = known_failures("m5", lookup=lambda p: {"workflow_runs": runs["main.yml" if "main.yml" in p.split("/runs")[0] and
                                                                      "verify" not in p else "verify-main.yml"]},
                         failures=lambda run: fails[run], ancestor=lambda a, b: True, log=lambda a, b: merges.get((a, b), ""))
    assert list(got) == ["r.8"] and got["r.8"]["since"] == "m3" and got["r.8"]["passed"] == "m1", got
    assert got["r.8"]["stages"] == ["305", "313", "331"] and got["r.8"]["since_at"] == "2026-12-08T18:00:00Z", got


def train_stages(messages):
    """(Stage 285) The stages a train carries, from its commits' messages since main: "Merge Stage N: ...", in order."""
    out = []
    for m in messages:
        hit = re.match(r"Merge Stage (\d+):", m or "")
        if hit and int(hit.group(1)) not in out:
            out.append(int(hit.group(1)))
    return out


RECENT_TRAINS = 2  # (Stage 298) the newest passed trains whose states a land's gate starts from
TRAIN_REFS = ("land/train", "land/train2")  # (Stage 309) a train, and one stacked on it


def train_states(sha, tree, outdir, lookup=None, fetch=None, join=None, recent=RECENT_TRAINS, timed=None):
    """(Stage 285) The train's pre-lands' gate states joined to this run's: (stages, [(stage, run)]). LOOKUP(path) the
    API's JSON, FETCH(run, name, dir) an artifact downloaded, JOIN(files) the union (tests give their own).
    (Stage 298) Every land's gate (a pre-land's too) also starts from the RECENT newest passed trains' states, found
    as ("train", run): a land's gate right after another land ran again what that land had just passed, main's cache
    not yet saved (the 296 train, tools alone, ran 95 runner-minutes on 294's code)."""
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda path: json.loads(gh("api", path)))
    fetch = fetch or (lambda run, name, d: gh("run", "download", str(run), "-R", r, "-n", name, "-D", d))

    def join_default(files):
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import gate_cache
        return gate_cache.union(files)
    join = join or join_default

    def timed_default(files):
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import gate_cache
        return gate_cache.union_history(files)
    timed = timed or timed_default
    commits = lookup(f"repos/{r}/compare/main...{sha}").get("commits", [])
    stages = train_stages([c.get("commit", {}).get("message", "") for c in commits])
    found, files = [], []
    for n in stages:
        runs = lookup(f"repos/{r}/actions/workflows/preland.yml/runs?branch=land/stage-{n}&status=success&per_page=1")
        run = (runs.get("workflow_runs") or [{}])[0].get("id")
        if not run:
            print(f"ci: train-states: Stage {n}: no passed pre-land run", flush=True)
            continue
        d = os.path.join(outdir, str(run))
        try:
            fetch(run, f"gate-state-{tree}-full", d)
        except Offline as e:
            print(f"ci: train-states: Stage {n}: run {run}'s state not had ({e})", flush=True)
            continue
        path = os.path.join(d, "gate_cache.json")
        if os.path.exists(path):
            found.append((n, run))
            files.append(path)
    # (Stage 346) each stage's own newest commit gate (stage.yml on stage-N): its entries' times alone (a commit pass
    # is not a full gate's), so a new entry is planned by what it took there, not its binary's median
    times = []
    for n in stages:
        try:
            runs = lookup(f"repos/{r}/actions/workflows/stage.yml/runs?branch=stage-{n}&status=completed&per_page=3")
        except Offline as e:
            print(f"ci: train-states: Stage {n}: its commit gates not read ({e})", flush=True)
            continue
        for w in (runs.get("workflow_runs") or [])[:3]:
            if w.get("conclusion") not in ("success", "failure") or not w.get("id"):
                continue
            d = os.path.join(outdir, f"times-{w['id']}")
            try:
                fetch(w["id"], f"gate-state-{tree}-commit", d)
            except Offline:
                continue
            if os.path.exists(os.path.join(d, "gate_cache.json")):
                times.append(os.path.join(d, "gate_cache.json"))
                break
    if times:
        timed(times)
    # (Stage 309) a stacked train's runs (land/train2) as well: the newest RECENT of both
    runs = []
    for ref in TRAIN_REFS:
        got = lookup(f"repos/{r}/actions/workflows/preland.yml/runs?branch={ref}&status=success&per_page={recent}")
        runs += [w for w in (got.get("workflow_runs") or [])[:recent] if w.get("id")]
    runs.sort(key=lambda w: w.get("created_at", ""), reverse=True)
    for run in [w["id"] for w in runs[:recent]]:
        d = os.path.join(outdir, str(run))
        try:
            fetch(run, f"gate-state-{tree}-full", d)
        except Offline as e:
            print(f"ci: train-states: the train run {run}'s state not had ({e})", flush=True)
            continue
        path = os.path.join(d, "gate_cache.json")
        if os.path.exists(path):
            found.append(("train", run))
            files.append(path)
    print(f"ci: train-states: {len(stages)} stages, {len(found)} states: "
          + ", ".join(f"Stage {n} (run {run})" if n != "train" else f"a train (run {run})" for n, run in found), flush=True)
    if files:
        join(files)
    return stages, found


BRANCH_RUNS = 3  # (Stage 305) a branch's newest finished runs looked in for its gate state


def branch_states(ref, tree, level, outdir, lookup=None, fetch=None, join=None, own=None):
    """(Stage 305) REF's newest gate state, and its stage's for a pre-land (land/stage-N: stage-N's, at the commit
    level), joined to this run's: [(branch, run)]. Read from the runs' artifacts: GitHub's cache evicted a branch's
    state within the hour (10 GB, mostly ccache's saves), so a stage's next push ran every entry its first had passed
    (2026-12-08, stage-305: 1,723 entries run again of 1,728). LOOKUP, FETCH, JOIN as train_states'; OWN this run."""
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda path: json.loads(gh("api", path)))
    fetch = fetch or (lambda run, name, d: gh("run", "download", str(run), "-R", r, "-n", name, "-D", d))
    own = str(own if own is not None else os.environ.get("GITHUB_RUN_ID", ""))

    def join_default(files):
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import gate_cache
        return gate_cache.union(files)
    join = join or join_default
    wanted = [(ref, f"gate-state-{tree}-{level}")]
    stage = re.match(r"land/(stage-\d+)$", ref)
    if stage:
        wanted.append((stage.group(1), f"gate-state-{tree}-commit"))
    found, files = [], []
    for branch, name in wanted:
        runs = lookup(f"repos/{r}/actions/runs?branch={branch}&status=completed&per_page={BRANCH_RUNS + 1}")
        for run in [w.get("id") for w in (runs.get("workflow_runs") or []) if w.get("id")]:
            if str(run) == own:
                continue
            names = [a.get("name") for a in lookup(f"repos/{r}/actions/runs/{run}/artifacts").get("artifacts", [])
                     if not a.get("expired")]
            if name not in names:
                continue
            d = os.path.join(outdir, str(run))
            try:
                fetch(run, name, d)
            except Offline as e:
                print(f"ci: branch-states: {branch}: run {run}'s state not had ({e})", flush=True)
                break
            path = os.path.join(d, "gate_cache.json")
            if os.path.exists(path):
                found.append((branch, run))
                files.append(path)
            break
    print(f"ci: branch-states: {len(found)} states: " + ", ".join(f"{b} (run {run})" for b, run in found), flush=True)
    if files:
        join(files)
    return found


# ------------------------------------------------------------------------------------------------ (Stage 337) failures

# a gate run whose only failures are ctest entries' fails in these jobs' steps alone (gate.yml): a shard's ctest run,
# the verdict's merge of the shards' results and the verdict itself; any other (a build, the Godot suite, goldens
# unchanged, a shard's own set-up) is not an entry's
ENTRY_STEPS = {"shard-linux": {"run"}, "verdict": {"merge", "verdict"}}
KNOWN_WORKFLOWS = ("main.yml", "verify-main.yml")  # main's verification: its gate after a land, its sanitizers
KNOWN_RUNS = 15  # how far back main's runs are read to find where an entry first failed


def failures_dir():
    return os.path.join(os.path.dirname(usage_dir()), "ci_failures")


def job_kind(name):
    """A gate job's own name (a called workflow's job is "<caller> / <job>"), its index dropped: shard-linux, verdict."""
    return re.sub(r"\s*\(\d+\)$", "", name.rsplit(" / ", 1)[-1])


def results_failed(results):
    """Shards' results (gate_cache.py --results-out's) as {tree: [failed entries]} and {tree: [entries that ran]}:
    an entry asked for and not passed failed (one a shard never reached among them)."""
    failed, ran = {}, {}
    for r in results:
        tree = r.get("kind", "").replace("build-", "") or "core"
        ok = set(r.get("ok", []))
        ran.setdefault(tree, set()).update(r.get("ran", []))
        failed.setdefault(tree, set()).update(n for n in r.get("ran", []) if n not in ok)
    return ({t: sorted(v) for t, v in failed.items() if v}, {t: sorted(v) for t, v in ran.items()})


def run_failures(run, lookup=None, fetch=None, cache=True):
    """What a gate's workflow run RUN failed on: {"entries": {tree: [failed]}, "ran": {tree: [ran]}, "only_tests":
    every failure an entry's (ENTRY_STEPS; every shard that ran left its results), "why": what else failed, "sha",
    "created_at", "conclusion"}. LOOKUP(path) the API's JSON, FETCH(run, pattern, dir) artifacts downloaded (tests give
    their own). A finished run's kept in ~/Library/Caches/chem-game-v2/ci_failures/."""
    path = os.path.join(failures_dir(), f"{run}.json")
    if cache:
        try:
            return json.load(open(path))
        except (OSError, ValueError):
            pass
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda p: json.loads(gh("api", p)))
    fetch = fetch or (lambda run_, pattern, d: gh("run", "download", str(run_), "-R", r, "-p", pattern, "-D", d))
    info = lookup(f"repos/{r}/actions/runs/{run}")
    jobs = lookup(f"repos/{r}/actions/runs/{run}/jobs?filter=latest&per_page=100").get("jobs", [])
    why, shards = [], 0
    for j in jobs:
        kind = job_kind(j.get("name", ""))
        if kind == "shard-linux" and j.get("conclusion") in ("success", "failure"):
            shards += 1
        if j.get("conclusion") not in ("failure", "timed_out", "cancelled"):
            continue
        steps = {s.get("name") for s in j.get("steps", []) if s.get("conclusion") in ("failure", "timed_out", "cancelled")}
        if j.get("conclusion") != "failure" or kind not in ENTRY_STEPS or not steps <= ENTRY_STEPS[kind]:
            why.append(f"{j.get('name')}: {j.get('conclusion')}" + (f" ({', '.join(sorted(s for s in steps if s))})" if steps else ""))
    import tempfile
    results = []
    with tempfile.TemporaryDirectory() as d:
        try:
            fetch(run, "results-*", d)
        except Offline as e:
            if "no valid artifacts" not in str(e) and "no artifact" not in str(e).lower():
                raise
        for root, _, files in os.walk(d):
            for f in files:
                if f.endswith(".json"):
                    try:
                        results.append(json.load(open(os.path.join(root, f))))
                    except (OSError, ValueError):
                        pass
    if len(results) < shards:
        why.append(f"{shards - len(results)} of {shards} shards left no results")
    entries, ran = results_failed(results)
    flaky = sorted({n for r_ in results for n in r_.get("flaky", [])})  # (Stage 346) passed when run once more
    out = {"entries": entries, "ran": ran, "flaky": flaky, "only_tests": not why, "why": why, "sha": info.get("head_sha", ""),
           "created_at": info.get("created_at", ""), "conclusion": info.get("conclusion")}
    if cache and info.get("status") == "completed":
        os.makedirs(failures_dir(), exist_ok=True)
        json.dump(out, open(path, "w"))
    return out


def landed_stages(since, until, log=None):
    """The stages landed on main after SINCE up to UNTIL (its "Merge Stage N" commits), in order; [] when unknown."""
    log = log or (lambda a, b: git_out("log", "--format=%s", "--merges", "--first-parent", f"{a}..{b}"))
    if not since or not until:
        return []
    return list(reversed(re.findall(r"^Merge Stage (\d+)", log(since, until), re.M)))


def known_failures(main_sha, lookup=None, failures=None, ancestor=None, log=None, depth=KNOWN_RUNS):
    """(Stage 337) Main's known failures: the entries the newest finished run of each of main's verifications
    (KNOWN_WORKFLOWS) on main up to MAIN_SHA failed, {entry: {"workflow", "tree", "run", "since" (the first of its
    runs in a row to fail it, read back until one passed it), "since_at", "passed" (that run's commit, or ""),
    "stages" (landed between the two: among them, the stage that broke it)}}. FAILURES(run) run_failures'."""
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda p: json.loads(gh("api", p)))
    failures = failures or (lambda run: run_failures(run, lookup=None))
    ancestor = ancestor or (lambda a, b: subprocess.run(["git", "-C", ROOT, "merge-base", "--is-ancestor", a, b],
                                                       capture_output=True).returncode == 0)
    known = {}
    for wf in KNOWN_WORKFLOWS:
        got = lookup(f"repos/{r}/actions/workflows/{wf}/runs?branch=main&status=completed&per_page={depth}")
        runs = [w for w in got.get("workflow_runs", []) if w.get("conclusion") in ("success", "failure")
                and w.get("head_sha") and ancestor(w["head_sha"], main_sha)]
        runs.sort(key=lambda w: w.get("created_at", ""), reverse=True)
        if not runs or runs[0].get("conclusion") == "success":
            continue
        newest = failures(runs[0]["id"])
        for tree, names in newest.get("entries", {}).items():
            for n in names:
                since, passed = runs[0], ""
                for w in runs[1:]:  # (in any of its trees: a memory error fails the release tree now and then)
                    f = failures(w["id"])
                    if any(n in v for v in f.get("entries", {}).values()):
                        since = w
                    elif any(n in v for v in f.get("ran", {}).values()):
                        passed = w["head_sha"]
                        break
                    # (a run that did not run it, its pass cached, says nothing: read on)
                info = {"workflow": wf, "tree": tree, "run": runs[0]["id"], "since": since["head_sha"],
                        "since_at": since.get("created_at", ""), "passed": passed,
                        "stages": landed_stages(passed, since["head_sha"], log)}
                if n not in known or info["since_at"] < known[n]["since_at"]:
                    known[n] = info
    return known


def queue_depth():
    out = 0
    for status in ("queued", "in_progress"):
        out += json.loads(gh("api", f"repos/{repo()}/actions/runs?status={status}&per_page=1"))["total_count"]
    return out


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    if argv[0] == "--self-test":
        return self_test()
    try:
        if argv[0] == "landed" and len(argv) == 2:
            print(f"run={landed(argv[1])}")
            return 0
        if argv[0] == "train-states" and len(argv) == 4:
            train_states(*argv[1:])
            return 0
        if argv[0] == "branch-states" and len(argv) == 5:
            branch_states(*argv[1:])
            return 0
        if argv[0] == "compare" and len(argv) == 1:
            return compare()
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
        if argv[0] == "preland" and len(argv) == 2:
            # (Stage 193) the pre-land's workflow run on a commit (there from its push on): its state and address
            run = preland_run(argv[1])
            print(f"{state_of(run)} {run.get('html_url', '')}" if run else "none ")
            return 0
        if argv[0] == "usage":
            args = argv[1:]
            since = time.strftime("%Y-%m-%d", time.gmtime(time.time() - 2 * 86400))
            json_out = None
            while args:
                if args[0] == "--since":
                    since, args = args[1], args[2:]
                elif args[0] == "--json":
                    json_out, args = args[1], args[2:]
                else:
                    print(__doc__)
                    return 2
            return usage(since, json_out)
        if argv[0] == "failures" and len(argv) == 2:
            print(json.dumps(run_failures(argv[1]), indent=1))
            return 0
        if argv[0] == "known" and len(argv) in (1, 2):
            print(json.dumps(known_failures(argv[1] if len(argv) == 2 else git_out("rev-parse", "origin/main")), indent=1))
            return 0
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
