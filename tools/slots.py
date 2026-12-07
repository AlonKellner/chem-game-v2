#!/usr/bin/env python3
"""This machine's CPU, shared by every worktree and session (Stage 210, docs/WORKFLOW.md "Local runs").

The user's rule (2026-12-05): no session waits more than five minutes for this machine's resources, and better under
one; only what needs this machine (the GPU, the Godot host, a profiler) is excepted, and the rest runs on GitHub's
runners (tools/remote.py). So every build and test run of the Makefile takes slots here first: SLOTS (the machine's
cores less two, kept for the screen and the GPU's driver) between them all, a slot a core, each run holding as many
as its -j. Admitted in the order they asked; nested runs (a make inside a make) take none again.

A run that would not be done within LOCAL_MOST_S (300) seconds is refused before it starts (exit 75), with what to run
remotely instead: its wait for slots (from what holds them and how long those take) and its own length (from its past
runs, the history). A build is not refused on its estimate (ninja's dry run, each object's last real compile on the
machine: a compiler cache's hits make it a guess), only on its wait. A run
whose estimate was short but whose wait for slots passes LOCAL_MOST_S gives up waiting, said the same way. Excepted:
LOCAL=gpu (Godot, the pictures and timings of the optical pass, the extension they need) and LOCAL=only with a
REASON (a profiler, a reading of this machine's own CPU): they wait as long as they must, and are logged.

  slots.py run [--slots N] [--kind K] [--name NAME] [--build DIR [--targets T ...]] [--hint TEXT] -- COMMAND...
  slots.py gpu [--name NAME] -- COMMAND...   # (Stage 224) the GPU alone: one run at a time times or pictures it
  slots.py status            # who holds slots, who waits, who holds the GPU
  slots.py report [HOURS]    # every run's wait and length by kind (24 h): those over LOCAL_MOST_S, the 90th percentile
  slots.py --self-test

Its state: ~/Library/Caches/chem-game-v2/slots/ (a lock file a slot, held by flock so a run that dies frees its slots;
the queue; the history, history.jsonl).
"""
import fcntl
import json
import os
import re
import statistics
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NCPU = os.cpu_count() or 4
SLOTS = int(os.environ.get("LOCAL_SLOTS") or max(2, NCPU - 2))
MOST_S = float(os.environ.get("LOCAL_MOST_S", "300"))
# (Stage 276) the longest wait for slots, if shorter (a train's local tier: CI's gate runs it all anyway)
WAIT_MOST_S = min(MOST_S, float(os.environ.get("SLOTS_WAIT_MOST_S") or MOST_S))
EXEMPT = ("gpu", "only")
POLL_S = 0.5


def state_dir():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    d = os.environ.get("SLOTS_DIR") or os.path.join(base, "chem-game-v2", "slots")
    os.makedirs(os.path.join(d, "queue"), exist_ok=True)
    os.makedirs(os.path.join(d, "holders"), exist_ok=True)
    return d


def alive(pid):
    try:
        os.kill(pid, 0)
        return True
    except (OSError, TypeError):
        return False


def read_json(path, default=None):
    try:
        return json.load(open(path))
    except (OSError, ValueError):
        return default


# ---------------------------------------------------------------- estimates (pure parts: the self-test's)

def ninja_log(build):
    """Each output's last build: {output: seconds} (.ninja_log v5: start end mtime output hash, in ms)."""
    out = {}
    try:
        for line in open(os.path.join(build, ".ninja_log")):
            f = line.rstrip("\n").split("\t")
            if len(f) >= 4 and f[0].isdigit():
                out[f[3]] = (int(f[1]) - int(f[0])) / 1000.0
    except OSError:
        pass
    return out


def compile_table_path():
    return os.path.join(state_dir(), "compile_times.json")


def learn_compiles(table, log, least=1.0):
    """Each object's last real compile (over LEAST seconds: a compiler cache's hit is not one), every worktree's."""
    for o, t in log.items():
        if t >= least and o.endswith(".o"):
            table[o] = round(t, 2)
    return table


def build_estimate(outputs, log, jobs):
    """A build's seconds: its outputs' last times (an unknown one, the tree's median), over JOBS cores, the longest at least."""
    if not outputs:
        return 0.0
    typical = statistics.median(log.values()) if log else 10.0  # (an object never built: the tree's typical one)
    times = [log.get(o, typical) for o in outputs]
    return max(sum(times) / max(jobs, 1), max(times))


def dry_run_outputs(build, targets):
    """What ninja would build for TARGETS (its dry run's commands' outputs), or None when it cannot say."""
    manifest = os.path.join(build, "build.ninja")
    if not os.path.isfile(manifest):
        return None
    # from a copy of the manifest: ninja's dry run of the manifest itself stops at CMake's glob check and the
    # regeneration (CONFIGURE_DEPENDS: always out of date), naming no compile
    copy = os.path.join(build, f".slots_dry.{os.getpid()}.ninja")
    try:
        with open(manifest) as src, open(copy, "w") as dst:
            dst.write(src.read())
        done = subprocess.run(["ninja", "-C", build, "-f", os.path.basename(copy), "-n", "-v", *targets],
                              capture_output=True, text=True)
    except OSError:
        return None
    finally:
        try:
            os.unlink(copy)
        except OSError:
            pass
    if done.returncode != 0:
        return None
    outs = []
    for line in done.stdout.splitlines():
        m = re.search(r" -o (\S+)", line)
        if m and line.startswith("["):
            outs.append(os.path.relpath(os.path.join(build, m.group(1)), build) if not os.path.isabs(m.group(1))
                        else os.path.relpath(m.group(1), build))
    return outs


def history_estimate(history, key):
    """A run's seconds from its last five runs of the same key (the median), or None."""
    runs = [h["run_s"] for h in history if h.get("key") == key and h.get("rc") == 0][-5:]
    return statistics.median(runs) if runs else None


def wait_estimate(holders, free, need, now):
    """Seconds until NEED slots are free: FREE now, then each holder's slots as it is expected to end (its estimate
    from its start; one past its estimate, a quarter of what it has run more)."""
    if free >= need:
        return 0.0
    ends = []
    for h in holders:
        left = h.get("estimate") or 0.0
        ran = now - h.get("started", now)
        ends.append((max(left - ran, ran * 0.25, 1.0), h.get("slots", 1)))
    for t, n in sorted(ends):
        free += n
        if free >= need:
            return t
    return float("inf")


def report_rows(history, since):
    """By kind: runs, those over MOST_S (wait and run), the 90th percentile, the longest."""
    rows = {}
    for h in history:
        if h.get("at", 0) < since:
            continue
        total = h.get("wait_s", 0) + h.get("run_s", 0)
        r = rows.setdefault(h.get("kind", "?") + (f" ({h['local']})" if h.get("local") else ""), [])
        r.append(total)
    out = []
    for kind, totals in sorted(rows.items()):
        totals.sort()
        p90 = totals[min(len(totals) - 1, int(0.9 * len(totals)))]
        out.append((kind, len(totals), sum(1 for t in totals if t > MOST_S), p90, totals[-1]))
    return out


# ---------------------------------------------------------------- admission

class Slots:
    def __init__(self, d=None):
        self.d = d or state_dir()
        self.held = []

    def files(self):
        return [os.path.join(self.d, f"slot.{i}") for i in range(SLOTS)]

    def free_count(self):
        n = 0
        for f in self.files():
            fd = os.open(f, os.O_CREAT | os.O_RDWR, 0o644)
            try:
                fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
                fcntl.flock(fd, fcntl.LOCK_UN)
                n += 1
            except OSError:
                pass
            finally:
                os.close(fd)
        return n

    def try_take(self, need):
        got = []
        for f in self.files():
            fd = os.open(f, os.O_CREAT | os.O_RDWR, 0o644)
            try:
                fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
                got.append(fd)
                if len(got) == need:
                    self.held = got
                    return True
            except OSError:
                os.close(fd)
        for fd in got:
            os.close(fd)
        return False

    def release(self):
        for fd in self.held:
            os.close(fd)
        self.held = []

    def holders(self):
        out = []
        hd = os.path.join(self.d, "holders")
        for f in os.listdir(hd):
            h = read_json(os.path.join(hd, f))
            if h and alive(h.get("pid")):
                out.append(h)
            elif h is not None:
                try:
                    os.unlink(os.path.join(hd, f))
                except OSError:
                    pass
        return out

    def queue(self):
        qd = os.path.join(self.d, "queue")
        out = []
        for f in sorted(os.listdir(qd)):
            q = read_json(os.path.join(qd, f))
            if q and alive(q.get("pid")):
                out.append((f, q))
            else:
                try:
                    os.unlink(os.path.join(qd, f))
                except OSError:
                    pass
        return out


def history_path():
    return os.path.join(state_dir(), "history.jsonl")


def history():
    try:
        return [json.loads(l) for l in open(history_path()) if l.strip()]
    except (OSError, ValueError):
        return []


def log(entry):
    with open(history_path(), "a") as f:
        f.write(json.dumps(entry, sort_keys=True) + "\n")


def refuse(what, why, hint):
    print(f"!! slots: {what} {why}: more than LOCAL_MOST_S ({MOST_S:.0f} s) of this machine "
          f"(docs/WORKFLOW.md \"Local runs\").", file=sys.stderr)
    print(f"!! slots: on GitHub's runners instead: {hint or 'tools/remote.py (make remote-check, make remote)'}; "
          "or LOCAL=only REASON='...' when it must run here", file=sys.stderr)
    return 75


def run(argv):
    opts, i = {"slots": None, "kind": "run", "name": None, "build": None, "targets": [], "hint": ""}, 0
    while i < len(argv) and argv[i] != "--":
        k = argv[i][2:]
        if k == "targets":
            i += 1
            while i < len(argv) and not argv[i].startswith("--"):
                opts["targets"].append(argv[i])
                i += 1
            continue
        opts[k] = argv[i + 1]
        i += 2
    cmd = argv[i + 1:]
    if not cmd:
        print(__doc__)
        return 2
    if os.environ.get("SLOTS_HELD"):  # nested: the outer run holds them
        return subprocess.run(cmd).returncode
    local = os.environ.get("LOCAL", "")
    if local == "only" and not os.environ.get("REASON"):
        print("!! slots: LOCAL=only needs REASON='why this must run on this machine'", file=sys.stderr)
        return 2
    need = max(1, min(int(opts["slots"] or SLOTS // 2), SLOTS))
    name = opts["name"] or " ".join(cmd)[:80]
    key = name
    s = Slots()
    est = None
    if opts["build"]:
        outs = dry_run_outputs(opts["build"], opts["targets"])
        if outs is not None:
            known = dict(ninja_log(opts["build"]), **(read_json(compile_table_path(), {}) or {}))
            est = build_estimate(outs, known, need)
    if est is None:
        est = history_estimate(history(), key)
    ticket = f"{time.time():.6f}-{os.getpid()}"
    qpath = os.path.join(s.d, "queue", ticket)
    with open(qpath, "w") as f:
        json.dump({"pid": os.getpid(), "name": name, "slots": need, "asked": time.time()}, f)
    t0 = time.time()
    exempt = local in EXEMPT
    try:
        ahead = [q for f, q in s.queue() if f < ticket]
        wait0 = wait_estimate(s.holders() + [dict(q, started=time.time(), estimate=history_estimate(history(), q["name"]) or 60)
                                            for q in ahead], s.free_count() - sum(q["slots"] for q in ahead), need, time.time())
        # (a build is not refused on its estimate: a compiler cache's hits make it a guess; it waits as any run)
        if not exempt and opts["kind"] != "build" and est is not None and wait0 + est > MOST_S:
            log({"at": int(t0), "key": key, "kind": opts["kind"], "slots": need, "wait_s": 0, "run_s": 0, "rc": 75,
                 "refused": f"wait {wait0:.0f} s + run {est:.0f} s", "worktree": os.path.basename(ROOT)})
            return refuse(name, f"would take about {(wait0 + est) / 60:.1f} min here (a wait of {wait0:.0f} s for "
                                f"{need} slots, then about {est:.0f} s)", opts["hint"])
        said = False
        while True:
            head = s.queue()
            if head and head[0][0] == ticket and s.try_take(need):
                break
            waited = time.time() - t0
            if not said and waited > 5:
                hs = s.holders()
                print(f"slots: {name}: waiting for {need} of {SLOTS} slots (held: "
                      + ", ".join(f"{h['name']} {h['slots']}" for h in hs[:4]) + ")", file=sys.stderr, flush=True)
                said = True
            if not exempt and waited > WAIT_MOST_S:
                log({"at": int(t0), "key": key, "kind": opts["kind"], "slots": need, "wait_s": waited, "run_s": 0,
                     "rc": 75, "refused": "waited too long", "worktree": os.path.basename(ROOT)})
                return refuse(name, f"waited {waited:.0f} s for slots", opts["hint"])
            time.sleep(POLL_S)
    finally:
        try:
            os.unlink(qpath)
        except OSError:
            pass
    wait_s = time.time() - t0
    hpath = os.path.join(s.d, "holders", f"{os.getpid()}.json")
    with open(hpath, "w") as f:
        json.dump({"pid": os.getpid(), "name": name, "slots": need, "started": time.time(), "estimate": est}, f)
    t1 = time.time()
    try:
        rc = subprocess.run(cmd, env=dict(os.environ, SLOTS_HELD=str(need))).returncode
    except KeyboardInterrupt:
        rc = 130
    finally:
        s.release()
        try:
            os.unlink(hpath)
        except OSError:
            pass
    run_s = time.time() - t1
    if opts["build"]:
        try:
            table = learn_compiles(read_json(compile_table_path(), {}) or {}, ninja_log(opts["build"]))
            tmp = compile_table_path() + f".{os.getpid()}"
            json.dump(table, open(tmp, "w"), sort_keys=True)
            os.replace(tmp, compile_table_path())
        except OSError:
            pass
    log({"at": int(t0), "key": key, "kind": opts["kind"], "slots": need, "wait_s": round(wait_s, 1),
         "run_s": round(run_s, 1), "rc": rc, "estimate": est and round(est, 1), "local": local or None,
         "reason": os.environ.get("REASON") if local else None, "worktree": os.path.basename(ROOT)})
    if not exempt and wait_s + run_s > MOST_S:
        print(f"!! slots: {name} took {(wait_s + run_s) / 60:.1f} min here (over LOCAL_MOST_S): next time on GitHub's "
              f"runners ({opts['hint'] or 'tools/remote.py'})", file=sys.stderr)
    return rc


def is_godot(cmd):
    """Whether a process's command is Godot's own, in a window. (Stage 272) By the program it runs, not by any word of
    its line: a tool given the project's folder (`--project .../engines/godot`) was counted as a Godot sharing the GPU."""
    return re.match(r"(\S*/)?[Gg]odot[^/ ]*( |$)", cmd) is not None and "--headless" not in cmd


def other_godots(own=None):
    """(Stage 224) Godot's processes on this machine outside OWN's tree of processes: what shares the GPU with a run."""
    try:
        out = subprocess.run(["ps", "-axo", "pid=,ppid=,command="], capture_output=True, text=True, timeout=10).stdout
    except (OSError, subprocess.TimeoutExpired):
        return []
    procs = {}
    for line in out.splitlines():
        parts = line.split(None, 2)
        if len(parts) == 3 and parts[0].isdigit():
            procs[int(parts[0])] = (int(parts[1]), parts[2])
    def under(pid, root):
        seen = 0
        while pid and pid in procs and seen < 64:
            if pid == root:
                return True
            pid, seen = procs[pid][0], seen + 1
        return False
    return [(pid, cmd) for pid, (_, cmd) in procs.items()
            if is_godot(cmd) and not (own and under(pid, own))]


def gpu(argv):
    """(Stage 224) The GPU alone: a run that times or pictures the optical pass holds this machine's one GPU lock (a
    peer's timings overlapped another's screenshots unnoticed, 2026-12-05). It waits as long as it must (the GPU is
    the rule's exception), says who holds the lock, and says when a Godot outside the lock (make run) shares the GPU."""
    name, i = None, 0
    while i < len(argv) and argv[i] != "--":
        if argv[i] == "--name" and i + 1 < len(argv):
            name, i = argv[i + 1], i + 2
        else:
            i += 1
    cmd = argv[i + 1:]
    if not cmd:
        print(__doc__)
        return 2
    if os.environ.get("GPU_HELD"):
        return subprocess.run(cmd).returncode
    name = name or " ".join(cmd)[:80]
    d = state_dir()
    holder = os.path.join(d, "gpu.json")
    fd = os.open(os.path.join(d, "gpu.lock"), os.O_CREAT | os.O_RDWR, 0o644)
    t0 = time.time()
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        h = read_json(holder, {}) or {}
        print(f"slots: {name}: waiting for the GPU (held by {h.get('name', '?')} in {h.get('worktree', '?')}, "
              f"pid {h.get('pid', '?')})", file=sys.stderr, flush=True)
        fcntl.flock(fd, fcntl.LOCK_EX)
    waited = time.time() - t0
    with open(holder, "w") as f:
        json.dump({"pid": os.getpid(), "name": name, "worktree": os.path.basename(ROOT), "started": time.time()}, f)
    shared = other_godots()
    if shared:
        print(f"!! slots: {name}: the GPU is shared with Godot outside the lock: "
              + ", ".join(f"{p} ({c[:60]})" for p, c in shared[:3]) + " (its timings read both)", file=sys.stderr, flush=True)
    t1 = time.time()
    try:
        rc = subprocess.run(cmd, env=dict(os.environ, GPU_HELD="1")).returncode
    except KeyboardInterrupt:
        rc = 130
    finally:
        try:
            os.unlink(holder)
        except OSError:
            pass
        os.close(fd)
    log({"at": int(t0), "key": name, "kind": "gpu", "slots": 0, "wait_s": waited, "run_s": time.time() - t1, "rc": rc,
         "local": "gpu", "shared": len(shared), "worktree": os.path.basename(ROOT)})
    return rc


def status():
    s = Slots()
    hs = s.holders()
    print(f"slots: {s.free_count()} of {SLOTS} free")
    for h in hs:
        print(f"  holds {h['slots']}: {h['name']} (pid {h['pid']}, for {time.time() - h['started']:.0f} s"
              + (f", about {h['estimate']:.0f} s" if h.get("estimate") else "") + ")")
    for _, q in s.queue():
        print(f"  waits for {q['slots']}: {q['name']} (pid {q['pid']}, for {time.time() - q['asked']:.0f} s)")
    g = read_json(os.path.join(s.d, "gpu.json"), None)
    if g:
        print(f"  the GPU: {g['name']} in {g['worktree']} (pid {g['pid']}, for {time.time() - g['started']:.0f} s)")
    return 0


def report(hours=24.0):
    rows = report_rows(history(), time.time() - hours * 3600)
    print(f"local runs in the last {hours:g} h (wait + run; the rule: none over {MOST_S:.0f} s but the exceptions)")
    print(f"{'kind':28s} {'runs':>5s} {'over':>5s} {'p90 s':>7s} {'longest s':>10s}")
    for kind, n, over, p90, longest in rows:
        print(f"{kind:28s} {n:5d} {over:5d} {p90:7.0f} {longest:10.0f}")
    refused = [h for h in history() if h.get("rc") == 75 and h.get("at", 0) > time.time() - hours * 3600]
    if refused:
        print(f"refused (sent to GitHub's runners): {len(refused)}")
    return 0


def self_test():
    import tempfile
    # a build's estimate: its objects' last times over the cores, the longest at least; an unknown one the median
    log_ = {"a.o": 10.0, "b.o": 20.0, "c.o": 30.0}
    assert build_estimate(["a.o", "b.o", "c.o"], log_, 3) == 30.0
    assert build_estimate(["a.o", "x.o"], log_, 1) == 30.0  # x.o: the median, 20
    assert build_estimate([], log_, 4) == 0.0
    # the machine's compile times: real compiles only
    assert learn_compiles({"a.o": 5.0}, {"a.o": 0.2, "b.o": 3.0, "lib.a": 9.0}) == {"a.o": 5.0, "b.o": 3.0}
    # the history: the median of the last five passes of the same key
    h = [{"key": "k", "run_s": t, "rc": 0} for t in (100, 1, 2, 3, 4, 5)] + [{"key": "k", "run_s": 999, "rc": 2}]
    assert history_estimate(h, "k") == 3 and history_estimate(h, "other") is None
    # the wait: none with enough free; else until enough holders end
    assert wait_estimate([], 4, 4, 0) == 0.0
    hs = [{"slots": 4, "started": 0, "estimate": 100}, {"slots": 4, "started": 0, "estimate": 300}]
    assert wait_estimate(hs, 2, 6, 50) == 50.0      # the first ends in 50 s: 6 free
    assert wait_estimate(hs, 0, 8, 50) == 250.0     # both: 250 s
    assert wait_estimate(hs, 0, 9, 50) == float("inf")
    over = [{"slots": 2, "started": 0, "estimate": 10}]
    assert wait_estimate(over, 0, 2, 100) == 25.0   # past its estimate: a quarter of what it ran
    # the report: by kind, over the rule, the 90th percentile
    rows = report_rows([{"at": 10, "kind": "build", "wait_s": 0, "run_s": 30}, {"at": 10, "kind": "build", "wait_s": 200, "run_s": 200},
                        {"at": 10, "kind": "gpu", "wait_s": 0, "run_s": 900, "local": "gpu"}, {"at": 0, "kind": "old", "run_s": 1}], 5)
    assert rows == [("build", 2, 1, 400, 400), ("gpu (gpu)", 1, 1, 900, 900)], rows
    # the slots themselves: taken, counted, freed; two runs cannot hold more than there are
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, "queue"))
        os.makedirs(os.path.join(d, "holders"))
        a, b = Slots(d), Slots(d)
        assert a.free_count() == SLOTS
        assert a.try_take(SLOTS - 1) and a.free_count() == 1
        assert not b.try_take(2) and b.try_take(1) and a.free_count() == 0
        a.release()
        assert b.free_count() == SLOTS - 1
        b.release()
    # (Stage 224) the GPU: two runs never hold it at once (each writes when it starts and ends; the spans do not cross)
    with tempfile.TemporaryDirectory() as d:
        marks = os.path.join(d, "marks")
        env = dict(os.environ, SLOTS_DIR=d)
        env.pop("GPU_HELD", None)
        step = f"import time,sys; open({marks!r},'a').write('s %f\\n' % time.time()); time.sleep(0.4); open({marks!r},'a').write('e %f\\n' % time.time())"
        ps = [subprocess.Popen([sys.executable, "-I", os.path.abspath(__file__), "gpu", "--name", f"t{i}", "--", sys.executable, "-c", step],
                               env=env, stderr=subprocess.DEVNULL) for i in range(2)]
        assert all(p.wait(timeout=30) == 0 for p in ps)
        ev = sorted((float(t), k) for k, t in (l.split() for l in open(marks)))
        assert [k for _, k in ev] == ["s", "e", "s", "e"], ev
        assert not os.path.exists(os.path.join(d, "gpu.json"))
    # Godot outside a run's own processes: a process of its tree is not counted
    assert all(pid != os.getpid() for pid, _ in other_godots(os.getpid()))
    assert is_godot("godot --disable-vsync --path engines/godot -s tools/play.gd") and is_godot("/Applications/Godot.app/Contents/MacOS/Godot --path x")
    assert is_godot("Godot") and not is_godot("godot --headless --path engines/godot")
    # (Stage 272) a tool that names Godot or the project's folder in its line is not one
    assert not is_godot("python3 -I tools/pass_times.py --godot godot --project /x/engines/godot --play data/plays/cost.json")
    assert not is_godot("/opt/conda/bin/python3 -I /x/tools/slots.py gpu --name t -- perl -e alarm 9 /Applications/Godot.app/Contents/MacOS/Godot --path x")
    print("slots: self-test ok")
    return 0


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    if argv[0] == "--self-test":
        return self_test()
    if argv[0] == "run":
        return run(argv[1:])
    if argv[0] == "gpu":
        return gpu(argv[1:])
    if argv[0] == "status":
        return status()
    if argv[0] == "report":
        return report(float(argv[1]) if len(argv) > 1 else 24.0)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
