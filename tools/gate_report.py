#!/usr/bin/env python3
"""The gates' history (Stage 118, docs/WORKFLOW.md): every gate run a line of a file every worktree shares, so what a
change to the workflow buys is measured, not guessed, and a slow day is seen against the machine's load.

  gate_report.py record --level L --status S --logs DIR    # (gates.sh, at its end: a line of the history)
  gate_report.py [--days D] [--level L]                    # the history: each run, then each level's medians
  gate_report.py backfill                                  # the runs before it, from $TMPDIR/chem_gates.* left

A line: when it ended, the worktree and branch, the level, the status, the wall seconds, the seconds it waited for its
turn in the queue, the machine's load (1 minute) as it started, each gate's seconds and result, and each ctest run's
entries run and kept by the result cache. GATE_HISTORY_FILE over the default
~/Library/Caches/chem-game-v2/gate_history.jsonl (XDG_CACHE_HOME elsewhere).
"""
import argparse
import json
import os
import re
import statistics
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def history_file():
    if os.environ.get("GATE_HISTORY_FILE"):
        return os.environ["GATE_HISTORY_FILE"]
    if sys.platform == "darwin":
        base = os.path.expanduser("~/Library/Caches")
    else:
        base = os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache")
    return os.path.join(base, "chem-game-v2", "gate_history.jsonl")


def branch():
    try:
        return subprocess.run(["git", "-C", ROOT, "rev-parse", "--abbrev-ref", "HEAD"], capture_output=True,
                              text=True).stdout.strip()
    except OSError:
        return ""


def runs_of(logs):
    """Each ctest run's entries run and kept, from gate_cache.py's line in its log."""
    out = {}
    for run in ("ctest", "asan"):
        try:
            text = open(os.path.join(logs, f"{run}.log")).read()
        except OSError:
            continue
        m = re.search(r"gate_cache: (\d+) ctest entries to run, (\d+) unchanged", text)
        if m:
            out[run] = {"ran": int(m.group(1)), "cached": int(m.group(2))}
        times = os.path.join(logs, f"{run}.times")
        if os.path.exists(times):
            secs = [float(l.split()[0]) for l in open(times) if l.strip()]
            if secs:
                out.setdefault(run, {})["summed_s"] = round(sum(secs))
                out[run]["longest_s"] = round(max(secs))
    return out


def record(args):
    names = os.environ.get("GATE_RECORD_NAMES", "").split()
    secs = os.environ.get("GATE_RECORD_SECS", "").split()
    results = os.environ.get("GATE_RECORD_RESULTS", "").split()
    try:
        load = float(os.environ.get("GATE_RECORD_LOAD", "") or "nan")
    except ValueError:
        load = float("nan")
    line = {
        "ended": int(time.time()),
        "worktree": os.path.basename(ROOT),
        "branch": branch(),
        "level": args.level,
        "status": "ok" if args.status == "0" else "FAIL",
        "wall_s": int(os.environ.get("GATE_RECORD_WALL", "0") or 0),
        "waited_s": int(os.environ.get("GATE_QUEUE_WAITED_S", os.environ.get("GATE_RECORD_WAITED", "0")) or 0),
        "load": None if load != load else load,
        "ncpu": os.cpu_count(),
        "gates": {n: {"s": int(s), "result": r} for n, s, r in zip(names, secs, results)},
        "runs": runs_of(args.logs) if args.logs else {},
        "skip_godot": bool(os.environ.get("SKIP_GODOT")),
        "logs": args.logs,
    }
    path = history_file()
    os.makedirs(os.path.dirname(path), exist_ok=True)
    # (one write of one line: appends by several gates at once do not interleave)
    with open(path, "a") as f:
        f.write(json.dumps(line, sort_keys=True) + "\n")
    return 0


def backfill(args):
    """The runs before the history (Stage 118's baseline), from the gates' log directories that are left
    ($TMPDIR/chem_gates.*): each its start (the directory's birth), its end (its newest file), its level (a merge gate
    ran the sanitizers), its worktree (named in its logs) and its ctest runs; marked backfilled (no load, no wait)."""
    import glob
    path = history_file()
    have = set()
    try:
        have = {l.get("logs") for l in map(json.loads, open(path)) if l.get("logs")}
    except OSError:
        pass
    tmp = os.environ.get("TMPDIR", "/tmp")
    rows = []
    for d in sorted(glob.glob(os.path.join(tmp, "chem_gates.*"))):
        if d in have or not os.path.isdir(d):
            continue
        files = [os.path.join(d, f) for f in os.listdir(d)]
        if not files:
            continue
        st = os.stat(d)
        start = getattr(st, "st_birthtime", st.st_ctime)
        end = max(os.path.getmtime(f) for f in files)
        if time.time() - end < 600:
            continue  # (a gate still running, or just ended: the next backfill takes it)
        text = ""
        for f in files:
            if f.endswith(".log"):
                try:
                    text += open(f, errors="replace").read(200000)
                except OSError:
                    pass
        m = re.search(r"/\.claude/worktrees/([^/\s]+)/", text)
        failed = bool(re.search(r"[1-9]\d* tests? failed out of|\*\*\*Failed|\(Failed\)|^FAILED:", text, re.M))
        rows.append({
            "ended": int(end), "worktree": m.group(1) if m else "main", "branch": "", "logs": d,
            "level": "merge" if os.path.exists(os.path.join(d, "asan.log")) else "commit",
            "status": "FAIL" if failed else "ok", "wall_s": int(end - start), "waited_s": 0, "load": None,
            "ncpu": os.cpu_count(), "gates": {}, "runs": runs_of(d), "skip_godot": not os.path.exists(os.path.join(d, "godot.log")),
            "backfilled": True,
        })
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "a") as f:
        for r in sorted(rows, key=lambda r: r["ended"]):
            f.write(json.dumps(r, sort_keys=True) + "\n")
    print(f"backfilled {len(rows)} runs into {path}")
    return 0


def report(args):
    try:
        lines = [json.loads(l) for l in open(history_file()) if l.strip()]
    except OSError:
        print(f"no history yet ({history_file()})")
        return 0
    since = time.time() - args.days * 86400
    lines = [l for l in lines if l.get("ended", 0) >= since and (not args.level or l.get("level") == args.level)]
    print(f"{'ended':16} {'worktree':12} {'level':6} {'st':4} {'wall':>6} {'wait':>6} {'load':>5}  ran/cached")
    for l in lines:
        when = time.strftime("%m-%d %H:%M", time.localtime(l["ended"]))
        runs = " ".join(f"{k} {v.get('ran', '?')}/{v.get('cached', '?')}" for k, v in sorted(l.get("runs", {}).items()))
        load = "" if l.get("load") is None else f"{l['load']:.1f}"
        print(f"{when:16} {l.get('worktree', '')[:12]:12} {l['level']:6} {l['status']:4} {l['wall_s']:6d} "
              f"{l.get('waited_s', 0):6d} {load:>5}  {runs}")
    print()
    for level in sorted({l["level"] for l in lines}):
        ok = [l for l in lines if l["level"] == level and l["status"] == "ok"]
        if not ok:
            continue
        med = lambda key: statistics.median(l.get(key, 0) for l in ok)
        print(f"{level}: {len(ok)} passed, median wall {med('wall_s'):.0f} s, median wait {med('waited_s'):.0f} s")
    return 0


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("command", nargs="?", default="report", choices=["record", "report", "backfill"])
    p.add_argument("--level", default="")
    p.add_argument("--status", default="0")
    p.add_argument("--logs", default="")
    p.add_argument("--days", type=float, default=7.0)
    args = p.parse_args(argv)
    return {"record": record, "report": report, "backfill": backfill}[args.command](args)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
