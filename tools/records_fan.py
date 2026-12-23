#!/usr/bin/env python3
"""(Stage 458, docs/TDD_458_RECORDS_SIDE_BY_SIDE.md) The Mac's records made with the experiments side by side: each
experiment its own `chem_tool verify ID`, JOBS of them at a time, the longest first. The same records as one
`chem_tool verify` over the catalogue (an experiment's run is its own: no state passes between two), in a fifth of
the time or less: `make verify-record` took 16 to 27 minutes, `make times-record` 12 to 20, every behaviour stage.

    records_fan.py record TOOL [--approved | --later] [--jobs N] [--ids a,b]   # bench/verify (make verify-record)
    records_fan.py times TOOL [--jobs N] [--ids a,b]                 # data/times.json (make times-record)
    records_fan.py remote [--approved | --later] [--ids a,b]         # (Stage 801) bench/verify made on the runners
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


def ids_asked(argv, every):
    """(Stage 878) The ids to run: --ids' in the catalogue's order, or EVERY one. A name the catalogue
    does not have is refused, never passed over."""
    if "--ids" not in argv:
        return every
    names = argv[argv.index("--ids") + 1].split(",")
    none = [i for i in names if i not in every]
    if none:
        sys.exit(f"records_fan: no such experiment in {CATALOGUE}: {', '.join(none)}")
    return [i for i in every if i in names]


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


def cost_of(cost, i):
    """(Stage 952) I's measured seconds: its one entry's, or a parted experiment's parts' (verify_golden.I.person, .0, ...)
    together, whichever is more; 0 where nothing is known."""
    parts = sum(v or 0 for k, v in cost.items() if k.startswith(f"verify_golden.{i}."))
    return max(cost.get(f"verify_golden.{i}") or 0, parts)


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


# (Stage 801, docs/TDD_801_DIGESTS_ON_RUNNERS.md; the user, 2026-12-22, inbox q371) the digest records made on GitHub's
# runners (tools/remote.py cmd, the experiments over its shards) and written back here: each one's files in
# bench/verify, its output and exit code as `record` gives them, a reading beyond its resolution listed for the user
# here (LATER). Times and pace stay the Mac's (make times-record, pace-parts). LOCAL=only: `record`, on this Mac
REMOTE_CMD = ("native/build-core/chem_tool verify {item} --record bench/verify $FLAG > $OUT/out1.txt 2>&1; "
              "echo $? > $OUT/code1; if [ \"$(cat $OUT/code1)\" = 1 ] && [ -n \"$LATER\" ]; then "
              "native/build-core/chem_tool verify {item} --record bench/verify --approved > $OUT/out2.txt 2>&1; "
              "echo $? > $OUT/code2; fi; mkdir -p $OUT/files; cp bench/verify/{item}.jsonl bench/verify/{item}.readings.jsonl "
              "$OUT/files/ 2>/dev/null; true")
# (Stage 801) what comes back from a runner: the digests and the readings alone, proven byte for byte the Mac's (runs
# 51155867679, 51158112445: 20 files of 20). A points file is placed by the machine's CPU share (alum's and
# solubility's differed): a timing record, the Mac's (make pace-parts here), refused from a runner
def from_runner(name, i):
    """(Stage 801) Whether file NAME, back from a runner for experiment I, may be written here: I's digests or readings."""
    return name in (f"{i}.jsonl", f"{i}.readings.jsonl")


def read(path, default=""):
    try:
        with open(path) as f:
            return f.read()
    except OSError:
        return default


NOTHING_EXPECTED = "no tutorial to play"  # (Stage 863) what a run that writes no record says


def remote_records(ids, approved, later, remote=None, root=None):
    """IDS' records made on the runners and written into bench/verify here: {id: (code, output)}, as `record` gives
    them (LATER: one kept for a move beyond its resolution is listed for the user, here). REMOTE(command, ids) -> the
    directory with a folder per id (tools/remote.py's files), or None where the run gave none."""
    flag = "--approved" if approved else ""
    cmd = f"FLAG='{flag}' LATER='{'1' if later and not approved else ''}'; " + REMOTE_CMD
    where = (remote or remote_run)(cmd, ids)
    done = {}
    for i in ids:
        d = next((os.path.join(r, i) for r in [where] if r and os.path.isdir(os.path.join(r, i))), None)
        if d is None:
            for at, _, _ in os.walk(where or "/nonexistent"):
                # (Stage 863) or its code alone: an experiment whose run wrote nothing (no tutorial to play: 12 of 731's)
                if os.path.basename(at) == i and any(os.path.exists(os.path.join(at, x)) for x in ("files", "code1")):
                    d = at
                    break
        if d is None:
            done[i] = (2, f"{i}: no files came back from the runners\n")
            continue
        code1, out1 = int(read(os.path.join(d, "code1"), "2").strip() or 2), read(os.path.join(d, "out1.txt"))
        second = os.path.exists(os.path.join(d, "code2"))
        answers = iter([(code1, out1)] + ([(int(read(os.path.join(d, "code2"), "2").strip() or 2),
                                            read(os.path.join(d, "out2.txt")))] if second else []))
        code, said = recorded(i, ["remote", i], later and not approved, run=lambda c: next(answers, (code1, out1)))
        files = os.path.join(d, "files")
        # (Stage 863; the inbox, request 477) a run that wrote nothing passes only where nothing was expected: no record
        # of it here, and its run says why. One with a record here that wrote none is an error naming it
        wrote = os.path.isdir(files) and any(from_runner(f, i) for f in os.listdir(files))
        if not wrote and code == 0:
            had = os.path.exists(os.path.join(root or ROOT, RECORDS, f"{i}.jsonl"))
            if had or NOTHING_EXPECTED not in out1:
                done[i] = (2, f"{i}: its run on the runners passed but wrote no record" + (
                    f", and {RECORDS}/{i}.jsonl exists: a record that should have come back did not\n" if had else
                    f", and did not say why ('{NOTHING_EXPECTED}')\n"))
                continue
        for f in sorted(os.listdir(files)) if os.path.isdir(files) else []:
            if not from_runner(f, i):
                print(f"records_fan: {f} from the runners refused: a timing record, the Mac's (make pace-parts)",
                      file=sys.stderr)
                continue
            shutil.copyfile(os.path.join(files, f), os.path.join(root or ROOT, RECORDS, f))
        done[i] = (code, said)
    return done


# (Stage 952, docs/TDD_952_RECORDS_SIDE_BY_SIDE_ON_RUNNERS.md) this many experiments at once on a runner's four cores
REMOTE_TOGETHER = 4


def remote_args(ids, cost):
    """(Stage 952) tools/remote.py cmd's words for IDS: REMOTE_TOGETHER at once on each runner, dealt by their COST (an
    experiment never timed: the median)."""
    known = sorted(c for c in (cost_of(cost, i) for i in ids) if c)
    median = known[len(known) // 2] if known else 1.0
    return ["cmd", "--build", "chem_tool", "--together", str(REMOTE_TOGETHER),
            "--costs", json.dumps({i: round(cost_of(cost, i) or median, 1) for i in ids}), "--items", " ".join(ids)]


def remote_run(cmd, ids):
    r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "remote.py"), *remote_args(ids, costs()),
                        "--", cmd], cwd=ROOT, capture_output=True, text=True)
    said = r.stdout + r.stderr
    print(said.strip().splitlines()[-1] if said.strip() else "remote: no answer", file=sys.stderr)
    import re
    m = re.search(r"files in (\S+);", said)
    return m.group(1) if m else None


def main(argv):
    if argv and argv[0] == "remote":  # (Stage 801)
        ids = ids_asked(argv, ids_of())
        done = remote_records(ids, "--approved" in argv, "--later" in argv)
        for i in ids:
            print(done[i][1], end="" if done[i][1].endswith("\n") else "\n")
        return status_of([c for c, _ in done.values()])
    if not argv or argv[0] not in ("record", "times") or len(argv) < 2:
        print(__doc__)
        return 2
    what, tool = argv[0], os.path.abspath(argv[1])

    def value(flag, default=None):
        return argv[argv.index(flag) + 1] if flag in argv and argv.index(flag) + 1 < len(argv) else default
    jobs = int(value("--jobs") or os.environ.get("JOBS") or max(1, (os.cpu_count() or 2) // 2))
    ids = ids_asked(argv, ids_of())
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
    # (Stage 878) a name the catalogue does not have is refused, alone or beside a good one
    assert ids_asked(["remote"], ["a", "b"]) == ["a", "b"] and ids_asked(["remote", "--ids", "b,a"], ["a", "b"]) == ["a", "b"]
    for name in ("typo", "a,typo"):
        try:
            ids_asked(["remote", "--ids", name], ["a", "b"])
            assert False, f"{name} passed over"
        except SystemExit as e:
            assert name.split(",")[-1] in str(e), e
    assert status_of([0, 0]) == 0 and status_of([0, 3, 1]) == 1 and status_of([0, 3]) == 3 and status_of([]) == 0
    # (Stage 952) the runners' words: several at once, dealt by cost; a parted experiment costs its parts together
    cost = {"verify_golden.a": 5.0, "verify_golden.a.person": 30.0, "verify_golden.a.0": 20.0, "verify_golden.b": 7.0, "verify_golden.ab": 90.0}
    assert [cost_of(cost, i) for i in ("a", "b", "ab", "new")] == [50.0, 7.0, 90.0, 0]
    said = remote_args(["a", "b", "new"], cost)
    assert said[said.index("--together") + 1] == str(REMOTE_TOGETHER) and said[-1] == "a b new", said
    assert json.loads(said[said.index("--costs") + 1]) == {"a": 50.0, "b": 7.0, "new": 50.0}, said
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
        approvals.done("all")
        # (Stage 801) made on the runners: each one's files written here, a move kept listed here, one with no files
        # back a failure; the command a record of bench/verify alone (remote.py lets it go to the runners)
        with tempfile.TemporaryDirectory() as root, tempfile.TemporaryDirectory() as back, \
                tempfile.TemporaryDirectory() as lists2:
            os.environ["CHEM_APPROVALS"] = lists2  # (a list like one taken already is not listed again)
            os.makedirs(os.path.join(root, RECORDS))
            # (Stage 863) runs that wrote nothing, their codes alone: iodine expected nothing (no record, and says why);
            # dew has a record here, and mercury says no why: both errors
            open(os.path.join(root, RECORDS, "dew.jsonl"), "w").write("dew digests\n")
            for i, out1 in (("iodine", "ok iodine (opened; no tutorial to play)\n"), ("dew", "ok dew (opened; no tutorial to play)\n"),
                            ("mercury", "ok mercury\n")):
                os.makedirs(os.path.join(back, ".ci", "out", i))
                open(os.path.join(back, ".ci", "out", i, "code1"), "w").write("0\n")
                open(os.path.join(back, ".ci", "out", i, "out1.txt"), "w").write(out1)
            for i, code1, out1, code2 in (("a", 0, "golden     a: the same\n", None), ("ksp", 1, said, 0)):
                os.makedirs(os.path.join(back, ".ci", "out", i, "files"))
                open(os.path.join(back, ".ci", "out", i, "files", f"{i}.jsonl"), "w").write(f"{i} digests\n")
                open(os.path.join(back, ".ci", "out", i, "files", f"{i}.points.jsonl"), "w").write("timed\n")
                open(os.path.join(back, ".ci", "out", i, "code1"), "w").write(f"{code1}\n")
                open(os.path.join(back, ".ci", "out", i, "out1.txt"), "w").write(out1)
                if code2 is not None:
                    open(os.path.join(back, ".ci", "out", i, "code2"), "w").write(f"{code2}\n")
                    open(os.path.join(back, ".ci", "out", i, "out2.txt"), "w").write("golden     ksp: recorded\n")
            asked = []
            got = remote_records(["a", "ksp", "gone", "iodine", "dew", "mercury"], False, True,
                                 remote=lambda c, ids: (asked.append(c), back)[1], root=root)
            assert got["a"] == (0, "golden     a: the same\n") and got["ksp"][0] == 0 and got["gone"][0] == 2, got
            assert got["iodine"][0] == 0, got  # (Stage 863: nothing expected)
            assert got["dew"][0] == 2 and "dew.jsonl exists" in got["dew"][1], got  # (a record that did not come back)
            assert got["mercury"][0] == 2 and "did not say why" in got["mercury"][1], got
            assert open(os.path.join(root, RECORDS, "ksp.jsonl")).read() == "ksp digests\n"
            assert not os.path.exists(os.path.join(root, RECORDS, "a.points.jsonl")), "a points file from a runner"
            assert from_runner("a.readings.jsonl", "a") and not from_runner("a.points.jsonl", "a")
            assert not from_runner("b.jsonl", "a")
            assert [e["what"] for _, _, e in approvals.pending()] == ["golden records (ksp) made again"], approvals.pending()
            import remote
            assert not remote.writes_records(asked[0]) and "LATER='1'" in asked[0], asked
            assert remote.writes_records("chem_tool times --record data/times.json")
        del os.environ["CHEM_APPROVALS"]
    print("records_fan: self-test ok")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        sys.exit(self_test())
    sys.exit(main(sys.argv[1:]))
