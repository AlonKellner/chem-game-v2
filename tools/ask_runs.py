#!/usr/bin/env python3
"""(Stage 1015, docs/TDD_1015_CITED_RUNS_CHECKED.md; the inbox, 2026-12-23) A gate run an ask cites is checked: did it
reach and finish the golden comparison? Twice on 2026-12-23 an ask said "every golden the same" citing a CI run that
had stopped in its build job before any golden was compared (998, request 705; Watch read one the same way).

A gate's goldens (`verify_golden.*`) are compared in its shards: a run whose build failed, or that stopped before them
(Stage 938's quick checks), skips every shard and compares none. `said(text, head)` says, for each run TEXT cites, what
it reached; `check(...)` refuses the ask where a cited run compared no golden, or is still running.

    ask_runs.py TEXT [--head SHA]     # what the runs TEXT cites reached; exit 1 where one compared no golden
"""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CITED = re.compile(r"actions/runs/(\d{8,})|\b[Rr]un (\d{9,})\b")


def cited(text):
    """The run ids TEXT names (a run's URL, or 'run N'), in order, once each."""
    out = []
    for m in CITED.finditer(text or ""):
        r = m[1] or m[2]
        if r not in out:
            out.append(r)
    return out


def view(run):
    """The run as GitHub has it (through tools/ci.py, the one reader): None where it cannot be read."""
    r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "ci.py"), "gh", "run", "view", run, "--json",
                        "status,conclusion,headSha,workflowName,jobs"], cwd=ROOT, capture_output=True, text=True)
    try:
        return json.loads(r.stdout)
    except ValueError:
        return None


def reached(run, got, head=None):
    """(ok, what): OK False where the run compared no golden (its shards did not finish) or is not finished."""
    if got is None:
        return True, f"run {run}: not read from GitHub (said as it is)"
    jobs = {j.get("name", ""): (j.get("conclusion") or j.get("status") or "") for j in got.get("jobs", [])}
    shards = {n: c for n, c in jobs.items() if "shard" in n}
    build = next((c for n, c in jobs.items() if n.endswith("build-linux") or n.endswith("/ build")), None)
    sha = (got.get("headSha") or "")[:9]
    on = "" if not head else (" (the asked tip)" if (got.get("headSha") or "").startswith(head[:9]) else
                              f" (not the asked tip {head[:9]})")
    where = f"run {run} ({got.get('workflowName', '?')} on {sha}{on})"
    if got.get("status") != "completed":
        return False, f"{where}: still running: no golden compared yet"
    ran = [n for n, c in shards.items() if c in ("success", "failure")]
    if build == "success" and shards and not ran and set(shards.values()) == {"skipped"} and got.get("conclusion") == "success":
        return True, f"{where}: every entry unchanged since it passed (the result cache): no shard needed"
    if not shards or not ran:
        stop = f"its build {build}" if build and build != "success" else "before its shards"
        return False, f"{where}: stopped at {stop}: no golden compared (every shard {', '.join(sorted(set(shards.values()))) or 'absent'})"
    failed = [n for n, c in shards.items() if c == "failure"]
    if len(ran) < len(shards):
        return False, f"{where}: {len(ran)} of {len(shards)} shards finished: not every golden compared"
    if failed:
        return True, f"{where}: reached the goldens; {len(failed)} of {len(shards)} shards FAILED (conclusion {got.get('conclusion')})"
    return True, f"{where}: reached and finished the golden comparison ({len(shards)} shards passed)"


def check(text, head=None, look=view):
    """[(ok, what)] for each run TEXT cites."""
    return [reached(r, look(r), head) for r in cited(text)]


def self_test():
    assert cited("its gate https://github.com/a/b/actions/runs/51398369002 and run 51393235466, again "
                 "actions/runs/51398369002") == ["51398369002", "51393235466"]
    assert cited("Stage 998, 23 readings") == []
    job = lambda n, c: {"name": n, "conclusion": c}
    stopped = {"status": "completed", "conclusion": "failure", "headSha": "abc123456789", "workflowName": "stage",
               "jobs": [job("decide", "success"), job("gate (commit) / build-linux", "failure"),
                        job("gate (commit) / shard-linux", "skipped"), job("gate (commit) / verdict", "failure")]}
    ok, what = reached("1", stopped, "abc123456")
    assert not ok and "stopped at its build failure" in what and "the asked tip" in what, what
    passed = {"status": "completed", "conclusion": "success", "headSha": "def", "workflowName": "preland",
              "jobs": [job("gate (full) / build-linux", "success")] + [job(f"gate (full) / shard-linux ({k})", "success") for k in range(3)]}
    ok, what = reached("2", passed, "abc")
    assert ok and "3 shards passed" in what and "not the asked tip abc" in what, what
    red = dict(passed, conclusion="failure", jobs=passed["jobs"][:2] + [job("gate (full) / shard-linux (1)", "failure")])
    ok, what = reached("3", red)
    assert ok and "1 of 2 shards FAILED" in what, what
    assert not reached("4", dict(passed, status="in_progress"))[0]
    cut = dict(passed, jobs=passed["jobs"][:2] + [job("gate (full) / shard-linux (1)", "cancelled")])
    assert not reached("5", cut)[0]
    assert reached("6", None)[0]
    cached = dict(passed, jobs=[job("gate (full) / build-linux", "success"), job("gate (full) / shard-linux", "skipped")])
    assert reached("7", cached)[0] and "unchanged since it passed" in reached("7", cached)[1]
    assert not reached("8", dict(cached, conclusion="failure"))[0]
    assert check("run 123456789", look=lambda r: stopped)[0][0] is False
    print("ask_runs: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    head = argv[argv.index("--head") + 1] if "--head" in argv else None
    bad = 0
    for ok, what in check(argv[0] if argv else "", head):
        print(("" if ok else "!! ") + what)
        bad += not ok
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
