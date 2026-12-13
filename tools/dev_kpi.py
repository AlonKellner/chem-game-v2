#!/usr/bin/env python3
"""(Stage 361) The dev cycle's waste as one number, the KPI: hours wasted per landed stage (docs/TDD_361_DEV_KPI.md).

    python3 -I tools/dev_kpi.py [--hours 72] [--until EPOCH] [--json FILE] [--record]   (make kpi)
    python3 -I tools/dev_kpi.py --trend                 the KPI's recorded history
    python3 -I tools/dev_kpi.py --self-test

Over a window (the last 72 hours), from what is logged already:

  KPI = (DELAY + CI + LOCAL + RED) / the stages landed in the window      (hours; lower is better)

- DELAY, a landed stage's wait beyond what its tests need: from its branch's first queuing (the land queue's log) to
  its land (the train's log), less its floor, the tests' own minutes on the slowest shard of the train that landed it
  (CI's jobs). What is left is the build, the runners' waits, the shards' setting up, the train's making, trains that
  failed, the branch left out (by why: conflict, records, build, version) and the queue. Each is said apart.
- CI, runner-hours whose result bought nothing: runs cancelled, runs superseded (tools/ci.py's rule: a passed gate on a
  merge that never landed), and trains that failed (their every shard run again on the next train).
- LOCAL, hours this machine's runs waited for its slots (tools/slots.py's history), the train's own aside (in DELAY).
- RED (Stage 368, docs/TDD_368_MAIN_RED.md), hours main was red: from a failed run of its verifications (main.yml,
  verify-main.yml) on main to the next of the same workflow that passed, the two merged as wall time; the hours red
  for the runner's sake alone (a failure in setting up: infrastructure) said apart, counted all the same.

Each part is an hour of something: a stage waiting to land, a runner busy for nothing, a session waiting on this
machine, main red for every session that lands on it. The user, 2026-12-09: "prioritize reducing CI resource usage
waste and not just merge speed, both are important": the parts count alike. What is not in it (a session's own work, main's merges by hand) is said in the TDD.
"""
import argparse
import datetime
import json
import os
import re
import statistics
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)  # (python3 -I leaves the script's own directory out)


def cache_root():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    return os.path.join(base, "chem-game-v2")


LINE = re.compile(r"^(\d\d)-(\d\d) (\d\d):(\d\d):(\d\d) train: (.*)$")
MADE = re.compile(r"the train ([0-9a-f]{9}) on (?:main's [0-9a-f]+|the train [0-9a-f]+ \(stacked\)): (.*)$")
VERDICT = re.compile(r"the train ([0-9a-f]{9}): CI (ok|failed) \S*?/runs/(\d+)")
# (Stage 421) a train failed on the conductor's own tier (no run), and a stacked train dropped as its base failed (its
# branches' time in it a failed train's, not the queue's) or did not land
LOCAL_FAILED = re.compile(r"the train ([0-9a-f]{9}): local tier failed")
UNSTACKED = re.compile(r"the stacked train ([0-9a-f]{9}): the train ([0-9a-f]{9}) (failed|did not land)")
LANDED = re.compile(r"landed ((?:stage-\d+(?:, )?)+): main at ([0-9a-f]{9})")
LEFT = re.compile(r"^(stage-\d+): (conflict|records|build|version) \(")
# (Stage 447) out of the queue for a failure the conductor found (a train that failed with it alone, or its merge the
# failures' culprit; 2026-12-10: Stage 404's 35.7 h fixing one counted "by hand"), and for its own gate's failure
FAILED_OUT = re.compile(r"^(stage-\d+): (?:failed alone|its merge brings the failures): out of the queue")
OWN_RED = re.compile(r"^(stage-\d+): its own gate failed on ")
PUSHED = re.compile(r"([0-9a-f]{9}) pushed to land/train")
REASONS = ("conflict", "records", "build", "version", "failed", "its own gate")


def when(mo, d, h, mi, s, now):
    """A train log's local time (month-day, no year) as epoch: this year's, or last year's if that is in the future."""
    for year in (time.localtime(now).tm_year, time.localtime(now).tm_year - 1):
        t = time.mktime((year, int(mo), int(d), int(h), int(mi), int(s), 0, 0, -1))
        if t <= now + 86400:
            return t
    return t


def parse_train_log(lines, now):
    """The train log's trains ({sha: at, members, result, result_at, run}), lands ([(at, branches, sha)]) and branches
    left out ([(at, branch, why)])."""
    trains, landed, left = {}, [], []
    for line in lines:
        m = LINE.match(line.rstrip("\n"))
        if not m:
            continue
        at, text = when(*m.groups()[:5], now), m.group(6)
        if (x := MADE.match(text)):
            trains[x.group(1)] = {"at": at, "members": x.group(2).split(", "), "result": None, "result_at": None,
                                  "run": None}
        elif (x := VERDICT.match(text)):
            t = trains.setdefault(x.group(1), {"at": at, "members": [], "result": None, "result_at": None, "run": None})
            t.update(result=x.group(2), result_at=at, run=int(x.group(3)))
        elif (x := LOCAL_FAILED.match(text)) and x.group(1) in trains:
            trains[x.group(1)].update(result="failed", result_at=at)
        elif (x := UNSTACKED.match(text)) and x.group(1) in trains:
            trains[x.group(1)].update(result="failed" if x.group(3) == "failed" else "unstacked", result_at=at)
        elif (x := LANDED.match(text)):
            landed.append((at, x.group(1).split(", "), x.group(2)))
        elif (x := LEFT.match(text)):
            left.append((at, x.group(1), x.group(2)))
        elif (x := FAILED_OUT.match(text)):
            left.append((at, x.group(1), "failed"))
        elif (x := OWN_RED.match(text)):
            left.append((at, x.group(1), "its own gate"))
        elif (x := PUSHED.match(text)) and x.group(1) in trains:
            trains[x.group(1)]["pushed"] = at
    return trains, landed, left


def parse_queue_log(lines):
    """The land queue's log: [(at, {branches queued after the change})], in time's order."""
    out = []
    for line in lines:
        try:
            e = json.loads(line)
        except ValueError:
            continue
        out.append((e.get("at", 0), {a.split("@")[0] for a in e.get("after", [])}))
    return sorted(out, key=lambda x: x[0])


def stage_delay(b, landed_at, train_sha, queue, trains, left, floor_s):
    """One landed branch B's wait (seconds), by its parts: total (its first queuing to its land), floor (FLOOR_S), the
    times it was out of the queue by why, the trains it rode that failed, the rest (the queue, the trains' making,
    their CI beyond the floor). None where the queue's log never held it."""
    start = next((at for at, after in queue if b in after and at <= landed_at), None)
    if start is None:
        return None
    out, gone, last_back = {}, None, start
    for at, after in queue:
        if at < start or at > landed_at:
            continue
        if b not in after and gone is None and at < landed_at - 1:
            gone = at
        elif b in after and gone is not None:
            why = max((x for x in left if x[1] == b and last_back - 1 <= x[0] <= gone + 300), default=None)
            key = f"left out: {why[2]}" if why else "left out: by hand"
            out[key] = out.get(key, 0) + (at - gone)
            gone, last_back = None, at
    def rode(result):
        return sum(min(t["result_at"], landed_at) - t["at"] for t in trains.values()
                   if b in t["members"] and t["result"] == result and t["result_at"] and start <= t["at"] <= landed_at)
    failed = rode("failed")
    unstacked = rode("unstacked")  # (Stage 421) stacked on a train that passed and did not land
    total = landed_at - start
    floor = min(floor_s, total)
    # the train that landed it: its making (merges, records, the estimate), its CI beyond the floor (the build, the
    # runners' waits, the shards' setting up, the slowest shard past the floor), its landing (the push)
    own = {}
    t = trains.get(train_sha)
    if t and start <= t["at"] <= landed_at:
        pushed = t.get("pushed") or t["at"]
        verdict = t.get("result_at") or landed_at
        own = {"train: making": max(0.0, pushed - t["at"]), "train: CI beyond the floor": max(0.0, verdict - pushed - floor),
               "train: landing": max(0.0, landed_at - verdict)}
    rest = max(0.0, total - floor - sum(out.values()) - failed - unstacked - sum(own.values()))
    parts = {**out, "failed trains": failed, **own, **({"stacked on a train not landed": unstacked} if unstacked else {}),
             "queue": rest}
    return {"branch": b, "start": start, "landed": landed_at, "train": train_sha, "total": total, "floor": floor,
            "waste": total - floor, "parts": parts}


def delays(queue, trains, landed, left, floor_of, since, until):
    """Every branch landed in [SINCE, UNTIL] with its wait (stage_delay); FLOOR_OF(train sha): its floor in seconds."""
    rows = []
    for at, branches, sha in landed:
        if not since <= at <= until:
            continue
        for b in branches:
            row = stage_delay(b, at, sha, queue, trains, left, floor_of(sha))
            if row:
                rows.append(row)
    return rows


def ci_waste(runs, use, jobs_of):
    """Runner-minutes by class: RUNS (completed, the window's), USE (ci.classify's), JOBS_OF(run): its jobs
    (ci.jobs_of's). A train's run (land/train*) that failed is waste too: its shards all run again on the next train.
    (Stage 388) A cancelled run's waste is its cancelled jobs' minutes (ci.wasted_of); the rest of it was used."""
    import ci
    out = {"total": 0.0, "used": 0.0, "cancelled": 0.0, "superseded": 0.0, "failed train": 0.0, "open": 0.0}
    by_workflow = {}
    for r in runs:
        jobs = jobs_of(r)
        m = sum(j[1] for j in jobs)
        kind = use.get(r["id"], "used")
        if kind == "used" and (r.get("head_branch") or "").startswith("land/train") and r.get("conclusion") == "failure":
            kind = "failed train"
        lost = ci.wasted_of(kind, jobs) if kind in ("cancelled", "superseded", "failed train") else 0.0
        out["total"] += m
        out[kind] = out.get(kind, 0.0) + (lost if kind in ("cancelled", "superseded", "failed train") else m)
        if kind == "cancelled":
            out["used"] += m - lost
        w = by_workflow.setdefault(r.get("name", "?"), {"minutes": 0.0, "waste": 0.0, "runs": 0})
        w["minutes"] += m
        w["runs"] += 1
        w["waste"] += lost
    out["waste"] = out["cancelled"] + out["superseded"] + out["failed train"]
    return out, by_workflow


def local_waits(history, since, until):
    """Seconds this machine's runs waited for a slot in the window, by kind; the train's own aside (it is in DELAY)."""
    by_kind, total, refused = {}, 0.0, 0
    for h in history:
        if not since <= h.get("at", 0) <= until or h.get("worktree") == "train":
            continue
        w = float(h.get("wait_s") or 0)
        k = h.get("kind", "?") + (f" ({h['local']})" if h.get("local") else "")
        by_kind[k] = by_kind.get(k, 0.0) + w
        total += w
        refused += h.get("rc") == 75
    return total, by_kind, refused


# ------------------------------------------------------------------ (Stage 368) main red

FAILED = ("failure", "timed_out", "startup_failure")
# a step of GitHub's own frame or of setting a runner up (checkout, the toolchain's apt, caches and artifacts brought
# in): a job that failed only there failed for the runner's sake, not the code's
SETUP_STEP = re.compile(r"^(Set up |Initialize containers|Run actions/(checkout|cache/restore|download-artifact|setup-)"
                        r"|Run \./\.github/actions/setup-|Post |Complete job|Stop containers)")


def infra_failure(jobs):
    """(Stage 368) Whether a failed run failed for the runner's sake (infrastructure): every job that failed (its
    verdict aside, which fails because the others did) failed in a setup step (SETUP_STEP) or before any step ran.
    JOBS: the API's, steps and all (ci.run_jobs). Returns (infra, why: the failed jobs and steps)."""
    import ci
    failed = [j for j in jobs if j.get("conclusion") in FAILED and ci.job_kind(j.get("name", "")) != "verdict"]
    why, infra = [], bool(failed)
    for j in failed:
        steps = [s.get("name", "") for s in j.get("steps", []) if s.get("conclusion") in FAILED]
        why.append(f"{j.get('name')}: {', '.join(steps) or 'no step ran'}")
        infra = infra and all(SETUP_STEP.match(s) for s in steps)
    return infra, why


def main_runs(api_runs, workflows, judged_of=lambda r: True, infra_of=lambda r: (False, [])):
    """(Stage 368) Main's runs of WORKFLOWS (file names: main.yml, verify-main.yml) among the API's runs, as red_spans
    takes them. A run that ran no job beyond deciding whether to (JUDGED_OF(run) false: verify-main's `decide` when main
    is not quiet or is verified already) judges nothing, nor does a cancelled or skipped one; INFRA_OF(run) a failed
    run's (infra, why)."""
    import ci
    out = []
    for r in api_runs:
        wf = os.path.basename(r.get("path") or "")
        if r.get("head_branch") != "main" or wf not in workflows or r.get("status") != "completed":
            continue
        c = r.get("conclusion")
        if c not in FAILED and c != "success":
            continue
        if c == "success" and not judged_of(r):
            continue
        infra, why = infra_of(r) if c in FAILED else (False, [])
        out.append({"workflow": wf.removesuffix(".yml"), "sha": r.get("head_sha", ""), "run": r["id"],
                    "url": r.get("html_url", ""), "created": ci.iso_s(r["created_at"]),
                    "completed": ci.iso_s(r.get("updated_at") or r["created_at"]),
                    "ok": c == "success", "infra": infra, "why": why})
    return out


def red_spans(runs, since, until):
    """(Stage 368) The spans main was red in [SINCE, UNTIL]. RUNS: main_runs' (workflow, sha, run, url, created,
    completed, ok, infra). A workflow is red from a failed run's completion until a later run of the same workflow
    (created after it, any commit) completes passed: at each moment its verdict is the newest-created of its runs
    completed by then (what `make` and tools/ci.py's known failures read). The workflows' spans are merged: main's red
    is wall time, not their sum. Each span: start, end, open (still red at UNTIL), infra_s (its seconds when every
    workflow red then was red for the runner's sake alone), parts: each workflow's span with what opened it, the
    failures in it and what closed it."""
    per = []
    for wf in sorted({r["workflow"] for r in runs}):
        span, newest = None, None
        for r in sorted((r for r in runs if r["workflow"] == wf), key=lambda r: (r["completed"], r["created"])):
            if r["completed"] > until:
                break
            if newest is not None and r["created"] < newest["created"]:
                continue  # (an older run finishing late: the newer verdict stands)
            newest = r
            if not r["ok"] and span is None:
                span = {"workflow": wf, "start": r["completed"], "opened": r, "failures": [r], "closed": None}
            elif not r["ok"]:
                span["failures"].append(r)
            elif span is not None:
                span.update(end=r["completed"], closed=r)
                per.append(span)
                span = None
        if span is not None:
            span["end"] = until
            per.append(span)
    for s in per:
        s["open"] = s["closed"] is None
        s["infra"] = all(f["infra"] for f in s["failures"])
        s["start"], s["end"] = max(s["start"], since), min(s["end"], until)
    per = sorted((s for s in per if s["end"] > s["start"]), key=lambda s: s["start"])

    def length(spans):  # the union's seconds
        total, at = 0.0, None
        for a, b in sorted(spans):
            if at is None or a > at:
                total, at = total + b - a, b
            elif b > at:
                total, at = total + b - at, b
        return total
    merged = []
    for s in per:
        if merged and s["start"] <= merged[-1]["end"]:
            m = merged[-1]
            m["end"] = max(m["end"], s["end"])
            m["parts"].append(s)
        else:
            merged.append({"start": s["start"], "end": s["end"], "parts": [s]})
    for m in merged:
        m["open"] = any(p["open"] for p in m["parts"])
        m["red_s"] = m["end"] - m["start"]
        m["infra_s"] = m["red_s"] - length([(p["start"], p["end"]) for p in m["parts"] if not p["infra"]])
    return merged


def run_said(r):
    return {k: r[k] for k in ("workflow", "sha", "run", "url", "completed", "infra", "why") if k in r}


def red_json(spans):
    """red_spans' spans as JSON: each part's runs said by what identifies them."""
    return [{**{k: m[k] for k in ("start", "end", "open", "red_s", "infra_s")},
             "parts": [{"workflow": p["workflow"], "start": p["start"], "end": p["end"], "open": p["open"],
                        "infra": p["infra"], "opened": run_said(p["opened"]),
                        "failures": [f["run"] for f in p["failures"]],
                        "closed": run_said(p["closed"]) if p["closed"] else None} for p in m["parts"]]}
            for m in spans]


def kpi(rows, ci_min, local_s, red_s=None):
    """The KPI and its parts, in hours: (DELAY + CI + LOCAL + RED) per landed stage. RED_S (Stage 368): the seconds main
    was red in the window, None where unknown (offline): the KPI then sums the parts known."""
    n = len(rows)
    delay_h = sum(r["waste"] for r in rows) / 3600
    ci_h = ci_min["waste"] / 60
    local_h = local_s / 3600
    red_h = red_s / 3600 if red_s is not None else None
    return {"landed": n, "delay_h": round(delay_h, 2), "ci_h": round(ci_h, 2), "local_h": round(local_h, 2),
            "red_h": round(red_h, 2) if red_h is not None else None,
            "kpi": round((delay_h + ci_h + local_h + (red_h or 0)) / n, 3) if n else None,
            "delay_per_stage_h": round(delay_h / n, 3) if n else None,
            "ci_per_stage_h": round(ci_h / n, 3) if n else None,
            "local_per_stage_h": round(local_h / n, 3) if n else None,
            "red_per_stage_h": round(red_h / n, 3) if n and red_h is not None else None}


# ------------------------------------------------------------------ gathering (the logs, GitHub)

def covered_since(train_lines, queue, now):
    """The first moment every log covers: the train's log's first line and the queue's first change, whichever is later
    (a window reaching before them would count runs and waits for stages it cannot measure)."""
    first_train = next((when(*m.groups()[:5], now) for m in map(LINE.match, train_lines) if m), None)
    first_queue = queue[0][0] if queue else None
    known = [t for t in (first_train, first_queue) if t is not None]
    return max(known) if known else None


def gather(since, until, offline=False):
    import ci
    land = os.path.join(cache_root(), "land")
    train_lines = open(os.path.join(land, "train.log"), errors="replace").read().splitlines()
    trains, landed, left = parse_train_log(train_lines, until)
    queue = parse_queue_log(open(os.path.join(land, "queue.log"), errors="replace"))
    asked = since
    since = max(since, covered_since(train_lines, queue, until) or since)
    floors = {}

    def floor_of(sha):
        t = trains.get(sha)
        if not t or not t.get("run") or offline:
            return None
        if sha not in floors:
            try:
                floors[sha] = 60 * float((ci.run_cost_of(t["run"]).get("shards") or {}).get("max_min") or 0) or None
            except Exception:  # (GitHub down: said, the median floor taken)
                floors[sha] = None
        return floors[sha]
    known = []
    rows = delays(queue, trains, landed, left, lambda sha: floor_of(sha) or 0.0, since, until)
    for r in rows:
        f = floor_of(r["train"])
        if f:
            known.append(f)
    typical = statistics.median(known) if known else 0.0
    for r in rows:  # (a train whose run is not known: the median floor)
        if not floor_of(r["train"]):
            r["floor"] = min(typical, r["total"])
            r["waste"] = r["total"] - r["floor"]
            key = "train: CI beyond the floor" if "train: CI beyond the floor" in r["parts"] else "queue"
            r["parts"][key] = max(0.0, r["parts"][key] - r["floor"])
    ci_min, by_workflow = {"total": 0.0, "waste": 0.0, "cancelled": 0.0, "superseded": 0.0, "failed train": 0.0}, {}
    red = None
    if not offline:
        day = time.strftime("%Y-%m-%d", time.gmtime(since - 86400))
        every = [r for r in ci.runs_since(day) if r.get("status") == "completed"]
        runs = [r for r in every if since <= ci.iso_s(r["created_at"]) <= until]
        use = ci.classify(runs, ci.lands_since(day), ci.on_main_of(held=ci.held_verdicts(train_lines)))
        ci_min, by_workflow = ci_waste(runs, use, ci.jobs_of)
        # (Stage 368) main red: its verifications' runs from a day before the window (a red it opened in)
        red = red_spans(main_runs(every, ci.KNOWN_WORKFLOWS, judged_of, infra_of), since, until)
    history = []
    path = os.path.join(cache_root(), "slots", "history.jsonl")
    if os.path.exists(path):
        for line in open(path, errors="replace"):
            try:
                history.append(json.loads(line))
            except ValueError:
                pass
    local_s, local_by_kind, refused = local_waits(history, since, until)
    red_s = sum(m["red_s"] for m in red) if red is not None else None
    return {"since": since, "asked": asked, "until": until, "rows": rows, "ci": ci_min, "ci_by_workflow": by_workflow,
            "local_s": local_s, "local_by_kind": local_by_kind, "refused": refused,
            "red": red_json(red) if red is not None else None, "red_s": red_s,
            "red_infra_s": sum(m["infra_s"] for m in red) if red is not None else None,
            "kpi": kpi(rows, ci_min, local_s, red_s)}


def judged_of(run):
    """(Stage 368) A passed run judged main: some job beyond `decide` ran (verify-main's decide alone, when main is
    not quiet or its commit is verified already, judges nothing). ci.jobs_of's (kept once read): a skipped job's 0 min."""
    import ci
    return any(j[1] > 0 for j in ci.jobs_of(run) if j[0] != "decide")


def infra_of(run):
    """(Stage 368) infra_failure of a failed run, its jobs read once and kept (ci_usage/infra-<id>.json)."""
    import ci
    path = os.path.join(ci.usage_dir(), f"infra-{run['id']}.json")
    try:
        got = json.load(open(path))
        return got["infra"], got["why"]
    except (OSError, ValueError, KeyError):
        pass
    infra, why = infra_failure(ci.run_jobs(run["id"]))
    os.makedirs(ci.usage_dir(), exist_ok=True)
    json.dump({"infra": infra, "why": why}, open(path, "w"))
    return infra, why


def said(g):
    k, h = g["kpi"], lambda s: f"{s / 3600:.1f} h"
    span = (g["until"] - g["since"]) / 3600
    if g.get("asked", g["since"]) < g["since"] - 60:
        print(f"(the logs begin {time.strftime('%m-%d %H:%M', time.localtime(g['since']))}: the window is the "
              f"{span:.0f} h they cover, not the {(g['until'] - g['asked']) / 3600:.0f} h asked)")
    print(f"dev KPI over the last {span:.0f} h: {k['kpi'] if k['kpi'] is not None else '-'} h wasted per landed stage "
          f"({k['landed']} landed)")
    red = (f"red {k['red_h']:.1f} h ({k['red_per_stage_h'] or 0:.2f})" if k.get("red_h") is not None
           else "red unknown (offline: not in the sum)")
    print(f"  delay {k['delay_h']:.1f} h ({k['delay_per_stage_h'] or 0:.2f} a stage) + CI {k['ci_h']:.1f} runner-h "
          f"({k['ci_per_stage_h'] or 0:.2f}) + local {k['local_h']:.1f} h ({k['local_per_stage_h'] or 0:.2f}) + main {red}")
    parts = {}
    for r in g["rows"]:
        for p, s in r["parts"].items():
            parts[p] = parts.get(p, 0.0) + s
    floor = sum(r["floor"] for r in g["rows"])
    total = sum(r["total"] for r in g["rows"])
    print(f"\n  delay: {h(total)} from queued to landed, {h(floor)} of it the tests' own (the floor); the rest by part:")
    for p, s in sorted(parts.items(), key=lambda kv: -kv[1]):
        if s > 0:
            print(f"    {p:28} {h(s):>8}")
    c = g["ci"]
    print(f"\n  CI: {c['total'] / 60:.1f} runner-h in all ({c['total'] / 60 / max(1, k['landed']):.1f} a landed stage, "
          f"used or not), {c['waste'] / 60:.1f} bought nothing: cancelled "
          f"{c['cancelled'] / 60:.1f}, superseded {c['superseded'] / 60:.1f}, failed trains {c['failed train'] / 60:.1f}")
    for name, w in sorted(g["ci_by_workflow"].items(), key=lambda kv: -kv[1]["waste"])[:6]:
        print(f"    {name:16} {w['runs']:4d} runs {w['minutes'] / 60:7.1f} runner-h, {w['waste'] / 60:6.1f} waste")
    print(f"\n  local: {h(g['local_s'])} waited for this machine's slots ({g['refused']} runs refused after a wait)")
    for k2, s in sorted(g["local_by_kind"].items(), key=lambda kv: -kv[1])[:6]:
        print(f"    {k2:28} {h(s):>8}")
    if g.get("red") is not None:
        red_said(g)
    worst = sorted(g["rows"], key=lambda r: -r["waste"])[:8]
    if worst:
        print("\n  the stages that waited longest (waste, its largest part):")
        for r in worst:
            p, s = max(r["parts"].items(), key=lambda kv: kv[1])
            print(f"    {r['branch']:10} {h(r['waste']):>7}  ({p}: {h(s)})")


def red_said(g):
    """(Stage 368) Main's red spans, each with what opened and what closed it."""
    h = lambda s: f"{s / 3600:.1f} h"
    at = lambda t: time.strftime("%m-%d %H:%M", time.localtime(t))
    run = lambda r: (f"{r['workflow']} on {r['sha'][:9]} ({r['url'] or r['run']})"
                     + (" (the runner's: " + "; ".join(r.get("why") or []) + ")" if r.get("infra") else ""))
    print(f"\n  main red: {h(g['red_s'])} of wall time in {len(g['red'])} spans, {h(g['red_infra_s'])} of it the "
          f"runner's alone (infrastructure: every failed job failed setting up)")
    for m in g["red"]:
        print(f"    {at(m['start'])} to {at(m['end']) if not m['open'] else 'now (still red)'}  {h(m['red_s'])}"
              + (f", {h(m['infra_s'])} infrastructure" if m["infra_s"] > 0 else ""))
        for p in m["parts"]:
            began = p["opened"]["completed"]
            print(f"      opened {at(began)} by {run(p['opened'])}" + (" (before the window)" if began < p["start"] else "")
                  + (f", {len(p['failures'])} failed runs in all" if len(p["failures"]) > 1 else ""))
            print(f"      closed {at(p['closed']['completed'])} by {run(p['closed'])}" if p["closed"] else
                  f"      still red ({p['workflow']})")


def history_path():
    return os.path.join(cache_root(), "kpi", "history.jsonl")


def trend():
    try:
        lines = [json.loads(l) for l in open(history_path())]
    except OSError:
        print("dev KPI: nothing recorded yet (make kpi records one)")
        return 0
    print(f"{'when':16} {'hours':>5} {'landed':>6} {'KPI':>6} {'delay':>6} {'CI':>6} {'local':>6} {'red':>6}")
    for e in lines:
        print(trend_line(e))
    print("(red '?': recorded before Stage 368 or offline, its KPI without main's red)")
    return 0


def trend_line(e):
    """One recorded measure as the trend's row; a record without main's red (before Stage 368, or offline) says '?'."""
    k = e["kpi"]
    red = k.get("red_per_stage_h")
    return (f"{time.strftime('%m-%d %H:%M', time.localtime(e['until'])):16} {e['hours']:5.0f} {k['landed']:6d} "
            f"{k['kpi'] if k['kpi'] is not None else '-':>6} {k['delay_per_stage_h'] or 0:6.2f} "
            f"{k['ci_per_stage_h'] or 0:6.2f} {k['local_per_stage_h'] or 0:6.2f} "
            f"{f'{red:.2f}' if red is not None else '?':>6}")


# ------------------------------------------------------------------ self-test

def self_test():
    bad = []
    now = time.mktime((2026, 12, 9, 12, 0, 0, 0, 0, -1))
    T = lambda h, m=0: time.mktime((2026, 12, 9, h, m, 0, 0, 0, -1))
    log = [
        "12-09 08:00:00 train: the train aaaaaaaaa on main's 000000000: stage-1, stage-2",
        "12-09 08:00:01 train: stage-3: conflict (x.cpp): left out",
        "12-09 08:30:00 train: the train aaaaaaaaa: CI failed https://github.com/o/r/actions/runs/11",
        "12-09 08:31:00 train: the train bbbbbbbbb on main's 000000000: stage-1",
        "12-09 08:35:00 train: bbbbbbbbb pushed to land/train: CI's full gate runs on it",
        "12-09 09:00:00 train: the train bbbbbbbbb: CI ok https://github.com/o/r/actions/runs/12",
        "12-09 09:00:05 train: landed stage-1: main at bbbbbbbbb",
        "12-09 10:00:00 train: the train ccccccccc on main's bbbbbbbbb: stage-3",
        "12-09 10:20:00 train: the train ccccccccc: CI ok https://github.com/o/r/actions/runs/13",
        "12-09 10:20:05 train: landed stage-3: main at ccccccccc",
        "not a train line",
    ]
    trains, landed, left = parse_train_log(log, now)
    if trains["aaaaaaaaa"]["members"] != ["stage-1", "stage-2"] or trains["aaaaaaaaa"]["result"] != "failed" \
            or trains["bbbbbbbbb"]["run"] != 12 or landed[1] != (T(10, 20) + 5, ["stage-3"], "ccccccccc") \
            or left != [(T(8) + 1, "stage-3", "conflict")]:
        bad.append(f"the train log read wrong: {trains} {landed} {left}")
    if when("12", "31", "23", "00", "00", now) > now:
        bad.append("a date past now is last year's")
    q = [json.dumps({"at": a, "after": b}) for a, b in [
        (T(7, 50), ["stage-1@x"]), (T(7, 55), ["stage-1@x", "stage-2@y", "stage-3@z"]),
        (T(8), ["stage-1@x", "stage-2@y"]),          # stage-3 left out (a conflict)
        (T(9, 30), ["stage-2@y", "stage-3@z2"]),     # stage-1 landed; stage-3 queued again
        (T(10, 20), ["stage-2@y"])]] + ["{bad json"]
    queue = parse_queue_log(q)
    rows = delays(queue, trains, landed, left, lambda sha: 600.0, T(0), now)
    by = {r["branch"]: r for r in rows}
    s1 = by.get("stage-1")
    if not s1 or s1["total"] != T(9) + 5 - T(7, 50) or s1["floor"] != 600 or s1["parts"]["failed trains"] != 1800 \
            or s1["parts"]["train: making"] != 240 or s1["parts"]["train: CI beyond the floor"] != 25 * 60 - 600 \
            or s1["parts"]["train: landing"] != 5 \
            or abs(s1["parts"]["queue"] - (s1["total"] - 600 - 1800 - 240 - 900 - 5)) > 1e-6:
        bad.append(f"stage-1's wait: {s1}")
    s3 = by.get("stage-3")
    if not s3 or s3["parts"].get("left out: conflict") != T(9, 30) - T(8) or s3["parts"]["failed trains"] != 0:
        bad.append(f"stage-3's wait: {s3}")
    if "stage-2" in by:
        bad.append("a branch not landed counted")
    runs = [{"id": 1, "name": "stage", "conclusion": "success", "head_branch": "stage-1"},
            {"id": 2, "name": "stage", "conclusion": "cancelled", "head_branch": "stage-1"},
            {"id": 3, "name": "preland", "conclusion": "failure", "head_branch": "land/train"},
            {"id": 4, "name": "preland", "conclusion": "success", "head_branch": "land/train"}]
    use = {1: "used", 2: "cancelled", 3: "used", 4: "superseded"}
    jobs = {1: [("a", 10.0, False, "success")],
            # (Stage 388) a cancelled run: its job that ran to the end used, the cancelled one's minutes waste
            2: [("a", 3.0, False, "success"), ("b", 2.0, False, "cancelled")],
            3: [("a", 100.0, False, "failure")], 4: [("a", 60.0, False, "success")]}
    c, w = ci_waste(runs, use, lambda r: jobs[r["id"]])
    if (c["total"], c["waste"], c["failed train"], c["superseded"], c["cancelled"]) != (175.0, 162.0, 100.0, 60.0, 2.0) \
            or w["preland"]["waste"] != 160.0 or w["stage"]["waste"] != 2.0 or c["used"] != 13.0:
        bad.append(f"CI's waste: {c} {w}")
    # (Stage 388) a cancelled run kept before its jobs' conclusions: all of it, as before
    import ci
    if ci.wasted_of("cancelled", [("a", 3.0, False), ("b", 2.0, False)]) != 5.0 or ci.wasted_of("used", jobs[1]) != 0.0:
        bad.append("a cancelled run without its jobs' conclusions")
    hist = [{"at": T(9), "wait_s": 100, "kind": "build", "worktree": "stage-1"},
            {"at": T(9), "wait_s": 50, "kind": "build", "worktree": "train"},
            {"at": T(9), "wait_s": 300, "kind": "test", "local": "only", "rc": 75, "worktree": "stage-2"},
            {"at": T(1) - 86400, "wait_s": 999, "kind": "build"}]
    total, by_kind, refused = local_waits(hist, T(0), now)
    if (total, refused, by_kind.get("test (only)")) != (400.0, 1, 300.0):
        bad.append(f"local waits: {total} {by_kind} {refused}")
    k = kpi(rows, c, total)
    want = (sum(r["waste"] for r in rows) / 3600 + 162 / 60 + 400 / 3600) / 2
    if k["landed"] != 2 or abs(k["kpi"] - want) > 1e-3:
        bad.append(f"the KPI: {k} (want {want:.3f})")
    if kpi([], c, 0)["kpi"] is not None:
        bad.append("no stage landed: no KPI")
    if covered_since(log, queue, now) != T(8):  # (the train log's first line, after the queue's first change)
        bad.append(f"the logs' cover: {covered_since(log, queue, now)}")
    bad += self_test_368()
    bad += self_test_421()
    bad += self_test_447()
    print("dev_kpi --self-test:", "ok" if not bad else "; ".join(bad))
    return 1 if bad else 0


def self_test_447():
    """(Stage 447) A branch the conductor took out for a failure, or for its own gate's, is out for that reason, not
    "by hand"."""
    bad = []
    now = time.mktime((2026, 12, 9, 12, 0, 0, 0, 0, -1))
    log = ["12-09 08:00:00 train: stage-4: failed alone: out of the queue",
           "12-09 08:01:00 train: stage-5: its merge brings the failures: out of the queue; stage-6 made a train again",
           "12-09 08:02:00 train: stage-7: its own gate failed on abcdef123 (lab_tests.x.1) https://x: out of the queue"]
    _, _, left = parse_train_log(log, now)
    if [(b, why) for _, b, why in left] != [("stage-4", "failed"), ("stage-5", "failed"), ("stage-7", "its own gate")]:
        bad.append(f"447: the reasons out of the queue: {left}")
    return bad


def self_test_421():
    """(Stage 421) A train failed on the conductor's own tier, and a stacked train dropped as its base failed: their
    branches' time a failed train's, not the queue's; one stacked on a train not landed said apart."""
    bad = []
    now = time.mktime((2026, 12, 9, 12, 0, 0, 0, 0, -1))
    T = lambda h, m=0: time.mktime((2026, 12, 9, h, m, 0, 0, 0, -1))
    log = ["12-09 08:00:00 train: the train aaaaaaaaa on main's 000000000: stage-1",
           "12-09 08:10:00 train: the train bbbbbbbbb on the train aaaaaaaaa (stacked): stage-2",
           "12-09 08:20:00 train: the stacked train bbbbbbbbb: the train aaaaaaaaa failed: its 1 branches wait for the next train",
           "12-09 08:20:00 train: the train aaaaaaaaa: local tier failed /x/train.gate.aaaaaaaaa.log",
           "12-09 08:30:00 train: the train ccccccccc on main's 000000000: stage-2",
           "12-09 08:40:00 train: the train ddddddddd on the train ccccccccc (stacked): stage-3",
           "12-09 08:45:00 train: the stacked train ddddddddd: the train ccccccccc did not land: its 1 branches wait for the next train",
           "12-09 09:00:00 train: the train ccccccccc: CI ok https://github.com/o/r/actions/runs/13",
           "12-09 09:00:05 train: landed stage-2: main at ccccccccc",
           "12-09 09:10:00 train: the train eeeeeeeee on main's ccccccccc: stage-3",
           "12-09 09:30:00 train: the train eeeeeeeee: CI ok https://github.com/o/r/actions/runs/14",
           "12-09 09:30:05 train: landed stage-3: main at eeeeeeeee"]
    trains, landed, left = parse_train_log(log, now)
    if [trains[x]["result"] for x in ("aaaaaaaaa", "bbbbbbbbb", "ddddddddd")] != ["failed", "failed", "unstacked"]:
        bad.append(f"421: the results read wrong: {trains}")
    queue = [(T(7, 55), {"stage-1", "stage-2", "stage-3"})]
    rows = {r["branch"]: r for r in delays(queue, trains, landed, left, lambda sha: 0.0, T(0), now)}
    two, three = rows["stage-2"]["parts"], rows["stage-3"]["parts"]
    if abs(two["failed trains"] - 600) > 1e-6 or abs(two["queue"] - 15 * 60 - 600) > 1e-6:
        bad.append(f"421: stage-2's time in the dropped stacked train is a failed train's: {two}")
    if abs(three.get("stacked on a train not landed", 0) - 300) > 1e-6:
        bad.append(f"421: stage-3's time stacked on a train not landed said apart: {three}")
    return bad


def self_test_368():
    """(Stage 368) Main red: its spans, which pass closes which, merged, open at the window's end, cancelled and
    decide-only runs judging nothing, a runner's failure told apart. Synthetic runs: no GitHub."""
    bad = []
    T = lambda h, m=0: time.mktime((2026, 12, 9, h, m, 0, 0, 0, -1))
    iso = lambda t: time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(t))
    ids = iter(range(100, 1000))

    def run(wf, sha, conclusion, created, done, status="completed", branch="main"):
        return {"id": next(ids), "path": f".github/workflows/{wf}.yml", "head_branch": branch, "head_sha": sha * 9,
                "status": status, "conclusion": conclusion, "created_at": iso(created), "updated_at": iso(done),
                "html_url": f"https://github.com/o/r/actions/runs/{sha}"}
    wfs = ("main.yml", "verify-main.yml")
    since, until = T(0), T(23)
    # a failure then a pass of the same workflow: one span, from the failure's end to the pass's
    one = red_spans(main_runs([run("main", "a", "success", T(1), T(2)), run("main", "b", "failure", T(3), T(4)),
                               run("main", "c", "success", T(5), T(6)),
                               run("main", "x", "cancelled", T(6, 30), T(7))], wfs), since, until)  # (no verdict)
    if len(one) != 1 or (one[0]["start"], one[0]["end"], one[0]["open"]) != (T(4), T(6), False) \
            or one[0]["parts"][0]["opened"]["sha"] != "b" * 9 or one[0]["parts"][0]["closed"]["sha"] != "c" * 9:
        bad.append(f"a failure then a pass: {red_json(one)}")
    # main's failure closed by main's pass alone, not verify-main's; verify-main's own failure overlapping, merged
    two = red_spans(main_runs([run("main", "b", "failure", T(3), T(4)),
                               run("verify-main", "b", "success", T(4), T(5)),
                               run("verify-main", "c", "failure", T(5), T(7)),
                               run("main", "d", "success", T(6), T(8)),
                               run("verify-main", "d", "success", T(9), T(10))], wfs), since, until)
    if len(two) != 1 or (two[0]["start"], two[0]["end"], two[0]["red_s"]) != (T(4), T(10), 6 * 3600.0) \
            or [p["workflow"] for p in two[0]["parts"]] != ["main", "verify-main"] \
            or two[0]["parts"][0]["closed"]["sha"] != "d" * 9 or two[0]["parts"][0]["end"] != T(8):
        bad.append(f"main closed by main alone, the two merged: {red_json(two)}")
    # still red at the window's end; a cancelled run and a decide-only pass judge nothing; a branch's run is not main's
    runs = [run("verify-main", "e", "failure", T(12), T(13)), run("verify-main", "f", "cancelled", T(14), T(15)),
            run("verify-main", "g", "success", T(16), T(16, 1)), run("verify-main", "h", "success", T(17), T(18),
                                                                     branch="stage-1"),
            run("verify-main", "i", "success", T(19), T(20), status="in_progress")]
    decide_only = {runs[2]["id"]}
    three = red_spans(main_runs(runs, wfs, judged_of=lambda r: r["id"] not in decide_only), since, until)
    if len(three) != 1 or (three[0]["start"], three[0]["end"], three[0]["open"]) != (T(13), until, True) \
            or three[0]["parts"][0]["closed"] is not None:
        bad.append(f"still red at the end, cancelled and decide-only ignored: {red_json(three)}")
    # an older run finishing after a newer one passed does not turn main red; a red before the window is clipped
    four = red_spans(main_runs([run("main", "j", "failure", T(0) - 7200, T(0) - 3600),
                                run("main", "k", "success", T(1), T(3)), run("main", "l", "failure", T(0, 30), T(4))],
                               wfs), since, until)
    if len(four) != 1 or (four[0]["start"], four[0]["end"]) != (since, T(3)):
        bad.append(f"an older failure finishing late, the window's edge: {red_json(four)}")
    # the runner's failure told apart: a job failed setting up (apt in setup-linux), the verdict after it
    jobs_infra = [{"name": "main (asan) / shard-linux (0)", "conclusion": "failure",
                   "steps": [{"name": "Set up job", "conclusion": "success"},
                             {"name": "Run ./.github/actions/setup-linux", "conclusion": "failure"}]},
                  {"name": "main (asan) / shard-linux (1)", "conclusion": "success", "steps": []},
                  {"name": "main (asan) / verdict", "conclusion": "failure",
                   "steps": [{"name": "merge", "conclusion": "failure"}, {"name": "verdict", "conclusion": "failure"}]}]
    jobs_code = [{"name": "asan (full) / shard-linux (2)", "conclusion": "failure",
                  "steps": [{"name": "run", "conclusion": "failure"}]},
                 {"name": "asan (full) / verdict", "conclusion": "failure", "steps": [{"name": "verdict",
                                                                                       "conclusion": "failure"}]}]
    jobs_lost = [{"name": "gate / build-linux", "conclusion": "failure", "steps": []}]
    if infra_failure(jobs_infra)[0] is not True or infra_failure(jobs_code)[0] is not False \
            or infra_failure(jobs_lost)[0] is not True or infra_failure(jobs_code[1:])[0] is not False:
        bad.append(f"infrastructure: {infra_failure(jobs_infra)} {infra_failure(jobs_code)} {infra_failure(jobs_lost)}")
    runs = [run("main", "m", "failure", T(1), T(2)), run("verify-main", "n", "failure", T(3), T(4)),
            run("verify-main", "o", "success", T(5), T(6)), run("main", "p", "success", T(7), T(8))]
    jobs = {runs[0]["id"]: jobs_infra, runs[1]["id"]: jobs_code}
    five = red_spans(main_runs(runs, wfs, infra_of=lambda r: infra_failure(jobs[r["id"]])), since, until)
    if len(five) != 1 or five[0]["red_s"] != 6 * 3600 or five[0]["infra_s"] != 4 * 3600 \
            or not five[0]["parts"][0]["infra"] or five[0]["parts"][1]["infra"]:
        bad.append(f"the runner's hours, red for the code's sake meanwhile not: {red_json(five)}")
    # the KPI with main's red; unknown (offline) is not 0 in the record, and the trend reads an old record
    k = kpi([{"waste": 3600.0}, {"waste": 3600.0}], {"waste": 60.0}, 0.0, red_s=2 * 3600.0)
    if (k["red_h"], k["red_per_stage_h"], k["kpi"]) != (2.0, 1.0, 2.5):
        bad.append(f"the KPI with main's red: {k}")
    k0 = kpi([{"waste": 3600.0}], {"waste": 0.0}, 0.0)
    if k0["red_h"] is not None or k0["red_per_stage_h"] is not None or k0["kpi"] != 1.0:
        bad.append(f"main's red unknown: {k0}")
    old = {"until": T(12), "hours": 44, "kpi": {"landed": 51, "kpi": 2.42, "delay_per_stage_h": 1.51,
                                                 "ci_per_stage_h": 0.42, "local_per_stage_h": 0.49}}
    if not trend_line(old).rstrip().endswith("?") or not trend_line({**old, "kpi": k}).rstrip().endswith("1.00"):
        bad.append(f"the trend: {trend_line(old)!r} {trend_line({**old, 'kpi': k})!r}")
    return bad


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--hours", type=float, default=72.0)
    p.add_argument("--until", type=float, default=None, help="the window's end (epoch; now)")
    p.add_argument("--json", help="the whole measure written here")
    p.add_argument("--record", action="store_true", help="appended to the KPI's history (--trend)")
    p.add_argument("--offline", action="store_true",
                   help="the logs alone: no GitHub (no CI part, median floors 0, main's red unknown)")
    p.add_argument("--trend", action="store_true")
    p.add_argument("--self-test", action="store_true")
    a = p.parse_args(argv)
    if a.self_test:
        return self_test()
    if a.trend:
        return trend()
    until = a.until or time.time()
    g = gather(until - a.hours * 3600, until, offline=a.offline)
    said(g)
    if a.json:
        json.dump(g, open(a.json, "w"), indent=1)
    if a.record:
        os.makedirs(os.path.dirname(history_path()), exist_ok=True)
        with open(history_path(), "a") as f:
            f.write(json.dumps({"at": int(time.time()), "since": g["since"], "until": g["until"],
                                "hours": round((g["until"] - g["since"]) / 3600, 1),
                                "kpi": g["kpi"], "ci": g["ci"], "local_s": g["local_s"],
                                "red_s": g.get("red_s"), "red_infra_s": g.get("red_infra_s"),
                                "red_spans": len(g["red"]) if g.get("red") is not None else None,
                                "parts": {p: round(sum(r["parts"].get(p, 0) for r in g["rows"]) / 3600, 2)
                                          for p in sorted({p for r in g["rows"] for p in r["parts"]})}}) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
