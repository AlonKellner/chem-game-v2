#!/usr/bin/env python3
"""(Stage 458, docs/TDD_458_RECORDS_SIDE_BY_SIDE.md) The Mac's records made with the experiments side by side: each
experiment its own `chem_tool verify ID`, JOBS of them at a time, the longest first. The same records as one
`chem_tool verify` over the catalogue (an experiment's run is its own: no state passes between two), in a fifth of
the time or less: `make verify-record` took 16 to 27 minutes, `make times-record` 12 to 20, every behaviour stage.

    records_fan.py record TOOL [--approved | --later] [--jobs N] [--ids a,b]   # bench/verify (make verify-record)
    records_fan.py times TOOL [--jobs N] [--ids a,b]                 # data/times.json (make times-record)
    records_fan.py --self-test

Each experiment's output in the catalogue's order, on stdout, as the one run printed it. Exit 0 where every one is
0; else 1 where any is 1 (a run failed, or a reading beyond its resolution kept); else the largest. A record goes
to its own files (bench/verify/ID.*), so the runs never meet. The times file is the experiments' together: each run
writes a copy of its own, and their entries are merged into data/times.json as chem_tool writes it (its JSON
dumped with a tab, every other experiment as it was).
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # (Stage 597: approvals; -I leaves the tools out)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CATALOGUE = "data/experiments.json"
TIMES = "data/times.json"
RECORDS = "bench/verify"


def ids_of(catalogue=None):
    with open(catalogue or os.path.join(ROOT, CATALOGUE)) as f:
        return [e["id"] for e in json.load(f)["experiments"]]


def costs():
    """verify_golden.ID's measured seconds where known (this machine's quiet costs): the longest started first."""
    try:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import gate_cache
        got = {}
        for kind in ("build-core",):
            got.update(gate_cache.costs_of(gate_cache.shared_costs(kind)))
            got.update(gate_cache.quiet_costs(kind))
        return got
    except Exception:  # (an order, no more: without costs, the catalogue's)
        return {}


def order(ids, cost):
    known = [cost.get(f"verify_golden.{i}") for i in ids]
    middle = sorted(c for c in known if c) or [0.0]
    median = middle[len(middle) // 2]
    return sorted(ids, key=lambda i: -(cost.get(f"verify_golden.{i}") or median))


def status_of(codes):
    """The runs' exit codes as one: 0 where all are; 1 where any is; else the largest."""
    if all(c == 0 for c in codes):
        return 0
    return 1 if 1 in codes else max(codes)


def fan(ids, run, jobs, progress=None):
    """RUN(id) -> (exit code, its output), JOBS at a time, IDS in their order: {id: (code, output)}."""
    done, lock = {}, threading.Lock()
    queue = list(ids)

    def worker():
        while True:
            with lock:
                if not queue:
                    return
                i = queue.pop(0)
            got = run(i)
            with lock:
                done[i] = got
                if progress:
                    progress(i, got, len(done), len(ids))

    threads = [threading.Thread(target=worker) for _ in range(max(1, min(jobs, len(ids))))]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    return done


def merged_times(kept_text, runs):
    """KEPT_TEXT (data/times.json) with each run's entry (RUNS {id: its copy's text}) put in, as chem_tool writes it."""
    doc = json.loads(kept_text)
    for i, text in runs.items():
        entry = json.loads(text).get("experiments", {}).get(i)
        if entry is not None:
            doc["experiments"][i] = entry
    doc["experiments"] = dict(sorted(doc["experiments"].items()))
    return json.dumps(doc, indent="\t", ensure_ascii=False) + "\n"


def recorded(i, cmd, later, run=None):
    """(Stage 597) I's record made (CMD: chem_tool verify I --record ...): (exit code, its output). LATER: one kept for
    a reading beyond its resolution is made with --approved, its moved readings listed for the user
    (tools/approvals.py): the stage goes on, approved after. RUN(cmd) -> (code, stdout) (tests give their own)."""
    run = run or (lambda c: (lambda r: (r.returncode, r.stdout + r.stderr))(
        subprocess.run(c, cwd=ROOT, capture_output=True, text=True)))
    code, out = run(cmd)
    if code == 1 and later:
        import approvals
        lines = approvals.moved_of(out)
        if lines and approvals.LATER:
            again, said = run(cmd + ["--approved"])
            if again in (0, 3):
                approvals.listed(f"golden records ({i}) made again", lines, cwd=ROOT, id=i)
                return again, "\n".join(lines) + "\n" + said
    return code, out


def main(argv):
    if not argv or argv[0] not in ("record", "times") or len(argv) < 2:
        print(__doc__)
        return 2
    what, tool = argv[0], os.path.abspath(argv[1])

    def value(flag, default=None):
        return argv[argv.index(flag) + 1] if flag in argv and argv.index(flag) + 1 < len(argv) else default
    jobs = int(value("--jobs") or os.environ.get("JOBS") or max(1, (os.cpu_count() or 2) // 2))
    every = ids_of()
    ids = [i for i in every if i in value("--ids").split(",")] if value("--ids") else every
    scratch = tempfile.mkdtemp(prefix="records_fan.")
    try:
        def run(i):
            cmd = [tool, "verify", i, "--catalogue", CATALOGUE]
            if what == "record":
                cmd += ["--record", RECORDS] + (["--approved"] if "--approved" in argv else [])
                return recorded(i, cmd, "--later" in argv and "--approved" not in argv)
            else:
                copy = os.path.join(scratch, f"{i}.times.json")
                shutil.copyfile(os.path.join(ROOT, TIMES), copy)
                cmd += ["--times", copy]
            r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
            return r.returncode, r.stdout + r.stderr

        def progress(i, got, n, total):
            print(f"records_fan: {n}/{total} {i}" + ("" if got[0] == 0 else f" (exit {got[0]})"), file=sys.stderr, flush=True)
        done = fan(order(ids, costs()), run, jobs, progress)
        for i in ids:
            sys.stdout.write(done[i][1])
        if what == "times":
            runs = {}
            for i in ids:
                p = os.path.join(scratch, f"{i}.times.json")
                if done[i][0] == 0 and os.path.exists(p):
                    with open(p) as f:
                        runs[i] = f.read()
            with open(os.path.join(ROOT, TIMES)) as f:
                kept = f.read()
            text = merged_times(kept, runs)
            if text != kept:
                with open(os.path.join(ROOT, TIMES) + ".tmp", "w") as f:
                    f.write(text)
                os.replace(os.path.join(ROOT, TIMES) + ".tmp", os.path.join(ROOT, TIMES))
        return status_of([done[i][0] for i in ids])
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def self_test():
    assert status_of([0, 0]) == 0 and status_of([0, 3, 1]) == 1 and status_of([0, 3]) == 3 and status_of([]) == 0
    # the longest first; one not measured taken as the median of those measured
    assert order(["a", "b", "c", "d"], {"verify_golden.a": 1.0, "verify_golden.c": 9.0, "verify_golden.d": 5.0}) == ["c", "b", "d", "a"]
    assert order(["a", "b"], {}) == ["a", "b"]  # (no costs: the catalogue's order)
    # side by side: every id run once, JOBS at a time at most
    running, most, lock = [0], [0], threading.Lock()

    def slow(i):
        with lock:
            running[0] += 1
            most[0] = max(most[0], running[0])
        import time
        time.sleep(0.02)
        with lock:
            running[0] -= 1
        return (0, f"ok {i}\n")
    done = fan([str(k) for k in range(10)], slow, 3)
    assert sorted(done) == sorted(str(k) for k in range(10)) and 1 < most[0] <= 3, (done, most)
    # the times merged as chem_tool writes them: the file read back the same; an entry put in, the rest as it was
    kept = open(os.path.join(ROOT, TIMES)).read()
    assert merged_times(kept, {}) == kept, "data/times.json not written back as chem_tool writes it"
    doc = json.loads(kept)
    first = sorted(doc["experiments"])[0]
    copy = json.loads(kept)
    copy["experiments"][first] = {"screen_s": 1.5, "reading_s": 2.0, "minutes": 1}
    copy["experiments"]["zz_new"] = {"screen_s": 3.0, "reading_s": 0.0, "minutes": 1}
    got = json.loads(merged_times(kept, {first: json.dumps(copy), "zz_new": json.dumps(copy)}))
    assert got["experiments"][first]["screen_s"] == 1.5 and "zz_new" in got["experiments"]
    assert {k: v for k, v in got["experiments"].items() if k not in (first, "zz_new")} == \
        {k: v for k, v in doc["experiments"].items() if k != first}
    assert list(got["experiments"]) == sorted(got["experiments"])
    assert len(ids_of()) > 10
    # (Stage 597) a record kept for a move beyond its resolution: made with --approved and listed (LATER); a run that
    # failed otherwise, or no --later, as before
    import approvals
    with tempfile.TemporaryDirectory() as lists:
        os.environ["CHEM_APPROVALS"] = lists
        said = ("MOVED      ksp: its Ksp 1.9e-10 (kept 1.7e-10)\n"
                "           (kept: --approved, only after the user approved the change)\n")
        fake = lambda c: (0, "golden     ksp: recorded\n") if "--approved" in c else (1, said)
        assert recorded("ksp", ["t", "verify", "ksp"], False, fake) == (1, said) and not approvals.pending()
        code, out = recorded("ksp", ["t", "verify", "ksp"], True, fake)
        assert code == 0 and "MOVED      ksp" in out and [e["what"] for _, _, e in approvals.pending()] == \
            ["golden records (ksp) made again"], (code, out, approvals.pending())
        assert recorded("ksp", ["t"], True, lambda c: (1, "FAILED ksp: its run stopped\n"))[0] == 1
        del os.environ["CHEM_APPROVALS"]
    print("records_fan: self-test ok")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        sys.exit(self_test())
    sys.exit(main(sys.argv[1:]))
