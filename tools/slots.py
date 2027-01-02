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
(Stage 541) A build or a picture starts on the slots that are free, LEAST (3) of them or more, its -j cut to what it
got: two runs of six never fitted in ten. A gate, a test or a record keeps its width (a gate chooses what it runs by
it). Beside the slots there are QUICK (2) places for a build or picture expected to take QUICK_S (15) seconds or less,
which no ordinary slot would take now: on the cores kept for the screen and the GPU's driver, so closed while the GPU
is held or a game's window is open.

  slots.py run [--slots N] [--kind K] [--name NAME] [--build DIR [--targets T ...]] [--hint TEXT]
               [--estimate S] [--most S] [--away COMMAND] -- COMMAND...
      (Stage 723: --away, the same run on GitHub's runners: run instead, at once, where the slots cannot start it
      within SLOTS_AWAY_WAIT_S (20) and it is a gate or expected to take over SLOTS_AWAY_S (60) seconds, or where its
      wait or length would pass LOCAL_MOST_S; LOCAL=here: it waits here as before)
      (Stage 307: --estimate, the run's length if its caller knows it; --most, its bound if under LOCAL_MOST_S: its
      wait and run past it refused at once, its wait given up past it less the run, no grace)
  slots.py free [--wait]   # (Stage 1602) may this Mac be used in full, no person playing: "yes" (exit 0) or "no: why" (exit
                           # 1); --wait: comes back once it may. What a script asks, never play_hold.json or a process
  slots.py gpu [--name NAME] [--class short|long] -- COMMAND...   # (Stage 224) the GPU alone: one run at a time times
      or pictures it; (Stage 373) its waiters queued, short runs before long ones (SLOTS_GPU_CLASS: the class)
      (Stage 448) --most S: the run's hard limit (SLOTS_GPU_MOST_S, two hours): past it, ended (renew moves it);
      --quiet S: once it holds the GPU, it starts after S seconds with no Godot outside it (a headless one too: a
      train's Godot suite is in no queue), 10 minutes at most. A study of many runs (a script, an A/B) holds the GPU
      once for them all: the runs it makes through the Makefile's GPU targets pass straight through (GPU_HELD).
      (Stage 516; since Stage 1963 `run` too, of every kind) The Godot it runs opens no window on the screen and takes no focus (tools/quiet_godot.py);
      GPU_WINDOW=1: shown, behind every other window and never in focus (Stage 1211); GPU_WINDOW=front: in front. (Stage 1030) and plays no sound on the speakers (`--audio-driver Dummy`); GPU_AUDIO=1: heard.
      (Stage 641) --minutes M (SLOTS_GPU_MINUTES): its expected length, declared; else its name's past runs' median,
      else its class's (short 2, long 30). Its waiters ranked by their minutes, the shortest first (the class no
      longer ranks: a 3-minute look waited behind a 2-hour study as both were "long"). A hold past its minutes gives
      the GPU to whoever waits at its next turn (a run it makes through the GPU, GPU_HELD), then takes it back.
  slots.py renew [--for S]   # (Stage 448) from inside a hold: its limit S seconds from now (its --most again)
  slots.py holder [--json]   # (Stage 448) one line: who holds the GPU, since when, until when; "free"
  slots.py foreign [--windows]  # (Stage 448) exit 0 and their lines where a Godot outside the GPU's holder runs (a
                             # window, or with --headless; --windows: windows alone); exit 1 where none (make run
                             # never waits for the GPU: a holder asks this and stops its own turn)
  slots.py status            # who holds slots, who waits, who holds the GPU, who waits for it
  slots.py report [HOURS]    # every run's wait and length by kind (24 h): those over LOCAL_MOST_S, the 90th percentile;
                             # the GPU's waits by class, its queue now
  slots.py --self-test

Its state: ~/Library/Caches/chem-game-v2/slots/ (a lock file a slot, held by flock so a run that dies frees its slots;
the queue; the history, history.jsonl).

(Stage 432) One build of a tree at a time: a run with --build DIR holds DIR's lock (slots/trees/) while it builds, taken
once it has its slots (a nested run's, its parent's), so whoever holds a tree waits for nothing; a second build of the
tree waits for it. Two ninjas in one tree (a gate's and a play-ready's) each record their objects' headers in one deps
log, and one reads a depfile the other's compile has just begun: an object recorded with no headers at all, never built
again when one changes. Before building, such objects are removed (ninja builds them again, their headers recorded),
each logged in ~/Library/Caches/chem-game-v2/stale_deps.jsonl.
"""
import fcntl
import hashlib
import json
import os
import re
import signal
import statistics
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import memory_cap  # noqa: E402
import playing  # noqa: E402
import quiet_godot  # noqa: E402
NCPU = os.cpu_count() or 4
SLOTS = int(os.environ.get("LOCAL_SLOTS") or max(2, NCPU - 2))
MOST_S = float(os.environ.get("LOCAL_MOST_S", "300"))
# (Stage 276) the longest wait for slots, if shorter (a train's local tier: CI's gate runs it all anyway)
WAIT_MOST_S = min(MOST_S, float(os.environ.get("SLOTS_WAIT_MOST_S") or MOST_S))
EXEMPT = ("gpu", "only")
# (Stage 1586, docs/TDD_1586_WHILE_A_PERSON_PLAYS.md; the user, 2026-12-26) the slots held in all while a person plays on this
# Mac (tools/playing.py); no GPU run starts then
PLAY_SLOTS = int(os.environ.get("SLOTS_PLAYING") or 4)
# (Stage 541, docs/TDD_541_FREE_CORES.md) who may start narrow, and on how few; the places for what is soon done
NARROW_KINDS = ("build", "pictures")
LEAST = int(os.environ.get("SLOTS_LEAST") or 3)
QUICK = max(0, min(int(os.environ.get("SLOTS_QUICK") or 2), NCPU - SLOTS))
QUICK_S = float(os.environ.get("SLOTS_QUICK_S") or 15)
# (Stage 723, docs/TDD_723_GATES_AWAY.md) where a run with --away goes to GitHub's runners instead of waiting here
AWAY_S = float(os.environ.get("SLOTS_AWAY_S") or 60)
AWAY_WAIT_S = float(os.environ.get("SLOTS_AWAY_WAIT_S") or 20)
# (Stage 778, docs/TDD_778_SLOTS_FAIR.md; the inbox, 2026-12-22 17:31: 4 of 10 slots free while ten runs waited 6-10
# min, five of them asking 6 slots, smaller runs slipping in ahead) a run queued past STARVE_S is backfilled past by none;
# a run whose jobs can be cut takes SHARE slots at most, so two of the big ones run at once
STARVE_S = float(os.environ.get("SLOTS_STARVE_S") or 120)
SHARE = max(1, int(os.environ.get("SLOTS_SHARE") or SLOTS // 2))
# (Stage 792, docs/TDD_792_USER_FIRST.md; the inbox, urgent: the user's `make run` waited for slots on a load of 23 and
# never had them; the user never waits on a build) SLOTS_FIRST=1 (make run, make play-ready: the Makefile sets it): the
# run's ticket ahead of every other, no refusal, whatever slots are free taken; none free after FIRST_WAIT_S, it runs
# over the cap, holding none
FIRST = os.environ.get("SLOTS_FIRST", "") == "1"
# (Stage 988, docs/TDD_988_USER_BUILDS_WHOLE.md; the inbox, urgent: at 16:05 on 2026-12-23 the user's `make run` in a
# branch not play-ready took one free slot, so ninja -j 1, about ten minutes on a load of 28 with five builds queued
# behind) SLOTS_USER=1 (make run, make play-ready: the Makefile sets it, with SLOTS_FIRST): the user's own run keeps
# every job it asked for (never cut to the slots it found), and while one runs no other run starts (each waits, not
# refused for it); runs already going go on
USER = os.environ.get("SLOTS_USER", "") == "1"
FIRST = FIRST or USER
# (Stage 981; Watch, 2026-12-23 14:52) SLOTS_TRAIN=1 (the train's records steps, land.records_env): its ticket goes
# ahead of every other waiting one but the user's own (SLOTS_FIRST), not ahead of what runs nor past the cap: twenty
# signed stages wait on it where one session waits on its record
TRAIN = os.environ.get("SLOTS_TRAIN", "") == "1"
# (Stage 1238, docs/TDD_1238_LANDS_BEFORE_BUILDS.md; Watch, 2026-12-24 17:59) SLOTS_LAND=1 (a signed branch's own hold at make
# land, land.pace_held): after the train's tickets, ahead of the other sessions' builds and tests
LAND = os.environ.get("SLOTS_LAND", "") == "1"


def user_running(s):
    """(Stage 988) Whether a run of the user's own (SLOTS_USER) is running now: no other starts meanwhile."""
    return any(h.get("user") for h in s.holders())


def ticket_name(t, pid, first=False, train=False, land=False):
    """(Stage 792, 981, 1238) A queue ticket's name: the queue is in their order: "0-" the user's, "1-" the train's, "1.-" a
    land's (all sort before every time), then by when asked."""
    return ("0-" if first else "1-" if train else "1.-" if land else "") + f"{t:.6f}-{pid}"
FIRST_WAIT_S = float(os.environ.get("SLOTS_FIRST_WAIT_S") or 10)
GRACE_S = 60.0  # (Stage 283) a wait past LOCAL_MOST_S kept while the slots are this near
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


# ---------------------------------------------------------------- a build tree, one build at a time (Stage 432)

DEPS_ENTRY = re.compile(r"^(\S.*): #deps (\d+), deps mtime (\d+) \((VALID|STALE)\)$")
TREES_ENV = "SLOTS_TREES"  # the trees this run's parents hold, os.pathsep between them


def no_deps(text):
    """(Stage 432) The objects ninja's deps log (ninja -t deps) holds with no header at all: [(output, mtime ns)]. A C or
    C++ object compiled with -MD names at least its source, so none is so but by two ninjas in one tree."""
    out = []
    for line in text.splitlines():
        m = DEPS_ENTRY.match(line)
        if m and m.group(2) == "0" and m.group(1).endswith((".o", ".obj")):
            out.append((m.group(1), int(m.group(3))))
    return out


def stale_deps_path():
    return os.path.join(os.path.dirname(state_dir()), "stale_deps.jsonl")


def heal_deps(build, name):
    """(Stage 432) Removes the objects held with no header, so this build makes them again; logged. Their outputs."""
    if not os.path.exists(os.path.join(build, ".ninja_deps")):
        return []
    try:
        done = subprocess.run(["ninja", "-C", build, "-t", "deps"], capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        return []
    bad = no_deps(done.stdout)
    for out, _ in bad:
        try:
            os.unlink(out if os.path.isabs(out) else os.path.join(build, out))
        except OSError:
            pass  # (gone already: built again all the same)
    if bad:
        print(f"slots: {name}: {len(bad)} object(s) held with no headers, built again (two builds of the tree at once "
              f"before Stage 432's lock; {stale_deps_path()}): {', '.join(os.path.basename(o) for o, _ in bad[:4])}"
              + (", ..." if len(bad) > 4 else ""), file=sys.stderr, flush=True)
        try:
            with open(stale_deps_path(), "a") as f:
                f.write(json.dumps({"at": int(time.time()), "worktree": os.path.basename(ROOT),
                                    "build": os.path.realpath(build), "by": name,
                                    "objects": [o for o, _ in bad], "mtimes_ns": [t for _, t in bad]}) + "\n")
        except OSError:
            pass
    return [o for o, _ in bad]


def tree_lock_path(build, d=None):
    d = os.path.join(d or state_dir(), "trees")
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, hashlib.sha1(os.path.realpath(build).encode()).hexdigest()[:16] + ".lock")


def tree_lock(build, name, d=None):
    """(Stage 432) DIR's lock, waited for (said once): its fd, or None where a parent run holds it."""
    key = os.path.realpath(build)
    if key in os.environ.get(TREES_ENV, "").split(os.pathsep):
        return None
    path = tree_lock_path(build, d)
    fd = os.open(path, os.O_CREAT | os.O_RDWR, 0o644)
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        who = read_json(path + ".who", {}) or {}
        print(f"slots: {name}: waiting for another build of {os.path.relpath(key, ROOT)} ({who.get('name', '?')}, "
              f"pid {who.get('pid', '?')}): one build a tree (Stage 432)", file=sys.stderr, flush=True)
        fcntl.flock(fd, fcntl.LOCK_EX)
    try:
        with open(path + ".who", "w") as f:
            json.dump({"pid": os.getpid(), "name": name, "tree": key, "since": time.time()}, f)
    except OSError:
        pass
    return fd


def tree_free(build, d=None):
    """(Stage 541) Whether nobody builds DIR now: a build that would wait for another takes no place for soon done."""
    fd = os.open(tree_lock_path(build, d), os.O_CREAT | os.O_RDWR, 0o644)
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        return True
    except BlockingIOError:
        return False
    finally:
        os.close(fd)


def tree_env(build, env=None):
    env = dict(os.environ if env is None else env)
    held = [t for t in env.get(TREES_ENV, "").split(os.pathsep) if t]
    env[TREES_ENV] = os.pathsep.join(held + [os.path.realpath(build)])
    return env


FILTERED = re.compile(r"(-tc=|-sf=|-ts=|--test-case=| -R )")


def history_estimate(history, key):
    """A run's seconds from its last five runs of the same key (the median), or None. (Stage 825) A failed test's run
    (rc 1) counts: it ran (a session's run of one failing test case is its most common). A filtered test's key not
    seen (`lab_tests -tc=x`): the median of the last twenty filtered runs of the same binary."""
    runs = [h["run_s"] for h in history if h.get("key") == key and h.get("rc") in (0, 1)][-5:]
    if runs:
        return statistics.median(runs)
    if key and FILTERED.search(key):
        head = key.split()[0]
        runs = [h["run_s"] for h in history if h.get("rc") in (0, 1) and str(h.get("key", "")).split(" ")[0] == head
                and FILTERED.search(str(h.get("key", "")))][-20:]
        return statistics.median(runs) if runs else None
    return None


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


def wait_now(need, d=None, now=None):
    """(Stage 307) Seconds until NEED slots would be had now, behind the runs queued (a train asks it before it
    chooses this machine or CI's runners)."""
    s, hist, now = Slots(d), history(), time.time() if now is None else now
    ahead = [q for _, q in s.queue()]
    return wait_estimate(with_estimates(s.holders(), hist) + [dict(q, started=now) for q in with_estimates(ahead, hist)],
                         s.free_count() - sum(q.get("slots", 1) for q in ahead), need, now)


def typical(history, kind):
    """(Stage 283) A kind's usual length: the median of its last 50 passed runs (60 s if none): what a run with no
    estimate of its own is taken to hold its slots for, so the runs behind it are told their wait right."""
    runs = [h["run_s"] for h in history if h.get("kind") == kind and h.get("rc") == 0 and h.get("run_s")][-50:]
    return statistics.median(runs) if runs else 60.0


def with_estimates(runs, history):
    """RUNS (holders or queued) each with an estimate: its own, its key's past runs', or its kind's usual."""
    return [dict(r, estimate=r.get("estimate") or history_estimate(history, r.get("name")) or typical(history, r.get("kind")))
            for r in runs]


HELD_READERS = ("check_pace.py", "gate_cache.py")  # (Stage 778) their width is SLOTS_HELD's: held to fewer as they are


def shared(cmd, need):
    """(Stage 778) CMD held to SHARE slots (its -j/--jobs cut, or one that reads SLOTS_HELD as it is); None where it
    cannot be held to fewer."""
    cut = with_jobs(cmd, need, SHARE)
    if cut is not None:
        return cut
    return list(cmd) if any(str(a).endswith(HELD_READERS) for a in cmd) else None


def starved(ahead, now):
    """(Stage 778) Whether a run queued ahead (AHEAD: [(ticket, entry)]) has waited past STARVE_S: none slips past it."""
    return any(now - (a.get("asked") or now) > STARVE_S for _, a in ahead)


def backfills(est, free, need, ahead_waits):
    """(Stage 283) Whether a run of EST seconds may take NEED of FREE slots before the runs ahead of it: it ends
    before any of them could start (AHEAD_WAITS: each one's wait for its own slots)."""
    return est is not None and free >= need and all(est <= w for w in ahead_waits)


def with_jobs(cmd, asked, got):
    """(Stage 541) CMD with the jobs it was given for ASKED slots (-j N, --jobs N) cut to GOT; None where it names none:
    what it would run could not be held to fewer."""
    out, cut = list(cmd), False
    for i in range(1, len(out)):
        if out[i - 1] in ("-j", "--jobs") and out[i] == str(asked):
            out[i], cut = str(got), True
    return out if cut else None


# (Stage 825, docs/TDD_825_SHORT_RUNS_FIRST.md; the inbox, 2026-12-22 21:45: 4 s test runs waited 230 s behind wide
# builds) a short small run, SHORT_SLOTS slots at most and SHORT_S seconds at most by its history, takes a place beside
# the slots like a quick build, and a free slot ahead of runs waiting long (starved): its wait bounded, theirs by it too
SHORT_S = float(os.environ.get("SLOTS_SHORT_S") or 30)
SHORT_SLOTS = int(os.environ.get("SLOTS_SHORT_SLOTS") or 2)


# (Stage 866, docs/TDD_866_SHORT_PLACES.md) places of their own for short small runs, beside the slots and the quick
# places: from 23:42 to 00:42 on 2026-12-23 short runs (2 slots or fewer, 30 s or less) waited 139 s at p90, 4 to 6 of
# them at once behind two quick places while records' runs held the slots. Each takes at most 2 cores for 30 s on a
# machine of 12 (10 slots, 2 quick places). SLOTS_SHORT_PLACES=0: none
SHORT_PLACES = max(0, int(os.environ.get("SLOTS_SHORT_PLACES") or 2))


def short_run(need, est):
    """(Stage 825) Whether a run is short and small: NEED slots and EST seconds."""
    return est is not None and need <= SHORT_SLOTS and est <= SHORT_S


def quick_run(kind, est, need=None):
    """(Stage 541) Whether a run may take one of the places beside the slots: a build or a picture soon done. (Stage
    824) Any short small run too."""
    return QUICK > 0 and est is not None and ((kind in NARROW_KINDS and est <= QUICK_S)
                                               or (need is not None and short_run(need, est)))


def quick_open(d, godots=None):
    """(Stage 541) Whether those places are open: nobody holds the GPU (its timings would read them) and no game's
    window is open."""
    h = read_json(os.path.join(d, "gpu.json"), None) or {}
    if h.get("pid") and alive(h["pid"]):
        return False
    return not ((other_godots() or playing.people()) if godots is None else godots)


def held_text(holders, history, now):
    """Who holds the slots and about how long each has left: 'land 6 (about 40 s left), gate 4 (over its 90 s)'."""
    out = []
    for h in with_estimates([h for h in holders if h.get("slots") != 0], history)[:4]:
        left = h["estimate"] - (now - h.get("started", now))
        out.append(f"{h.get('name', '?')} {h.get('slots', '?')} " +
                   (f"(about {left:.0f} s left)" if left > 0 else f"(over its {h['estimate']:.0f} s)"))
    return ", ".join(out) or "nobody: the queue ahead"


def report_rows(history, since):
    """By kind: runs, those over MOST_S (wait and run), the 90th percentile, the longest."""
    rows = {}
    for h in history:
        if h.get("at", 0) < since:
            continue
        total = h.get("wait_s", 0) + h.get("run_s", 0)
        r = rows.setdefault(h.get("kind", "?") + (f" {h['class']}" if h.get("class") else "")
                            + (f" ({h['local']})" if h.get("local") else ""), [])
        r.append(total)
    out = []
    for kind, totals in sorted(rows.items()):
        totals.sort()
        p90 = totals[min(len(totals) - 1, int(0.9 * len(totals)))]
        out.append((kind, len(totals), sum(1 for t in totals if t > MOST_S), p90, totals[-1]))
    return out


def gpu_waits(history, since):
    """(Stage 373) The GPU's runs by class since SINCE: (class, hours waited, hours run, runs); a record from before
    Stage 373 has none ("unclassed")."""
    by = {}
    for h in history:
        if h.get("kind") == "gpu" and h.get("at", 0) >= since:
            r = by.setdefault(h.get("class") or "unclassed", [0.0, 0.0, 0])
            r[0] += (h.get("wait_s") or 0) / 3600
            r[1] += (h.get("run_s") or 0) / 3600
            r[2] += 1
    return [(c, w, r, n) for c, (w, r, n) in sorted(by.items())]


# ---------------------------------------------------------------- admission

class Slots:
    def __init__(self, d=None):
        self.d = d or state_dir()
        self.held = []

    def files(self, quick=False):
        if quick == "short":  # (Stage 866)
            return [os.path.join(self.d, f"short.{i}") for i in range(SHORT_PLACES)]
        return [os.path.join(self.d, f"quick.{i}") for i in range(QUICK)] if quick else [
            os.path.join(self.d, f"slot.{i}") for i in range(SLOTS)]

    def most(self):
        """(Stage 1586) The slots that may be held now, all runs together: fewer while a person plays, but by the user's own."""
        return SLOTS if USER or not playing.people() else min(SLOTS, PLAY_SLOTS)

    def free_count(self, quick=False):
        n = self.free_files(quick)
        return n if quick else min(n, self.room(n))

    def room(self, free):
        """(Stage 1586) How many more may be held, FREE being free, none of them for play_hold (Stage 1590)."""
        return max(0, self.most() - max(0, SLOTS - free - play_held(self.d)))

    def free_files(self, quick=False):
        n = 0
        for f in self.files(quick):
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

    def try_take(self, need, least=None, quick=False):
        """NEED slots (the places beside them: QUICK), or (Stage 541) as many as are free, LEAST or more; how many. (Stage
        1586) While a person plays, no more than most() in all."""
        if not quick and (most := self.most()) < SLOTS:
            room = self.room(self.free_files())
            if room < (least or need):
                return 0
            need = min(need, room)
        got = []
        for f in self.files(quick):
            fd = os.open(f, os.O_CREAT | os.O_RDWR, 0o644)
            try:
                fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
                got.append(fd)
                if len(got) == need:
                    break
            except OSError:
                os.close(fd)
        if got and len(got) >= (least or need):
            self.held = got
            return len(got)
        for fd in got:
            os.close(fd)
        return 0

    def widen(self, more, least):
        """(Stage 1602) MORE slots beside those held, or as many as are free, LEAST or more; how many."""
        had, self.held = self.held, []
        got = self.try_take(more, least)
        self.held = had + self.held
        return got

    def release(self):
        for fd in self.held:
            os.close(fd)
        self.held = []

    def holders(self):
        out = []
        hd = os.path.join(self.d, "holders")
        for f in os.listdir(hd):
            if f.endswith(".tmp"):
                continue  # (Stage 856: one being written)
            h = read_json(os.path.join(hd, f))
            if h and alive(h.get("pid")):
                out.append(h)
            elif h is not None or not alive(pid_of(f)):
                # (Stage 856) an empty or broken one whose name's process is gone: its run died as it began (three
                # such were left from 21:54 and 22:36 on 2026-12-22); one being written by a live process is kept
                try:
                    os.unlink(os.path.join(hd, f))
                except OSError:
                    pass
        return out

    def queue(self):
        qd = os.path.join(self.d, "queue")
        out = []
        for f in sorted(os.listdir(qd)):
            if f.endswith(".tmp"):
                continue  # (Stage 856: one being written)
            q = read_json(os.path.join(qd, f))
            if q and alive(q.get("pid")):
                out.append((f, q))
            elif q is not None or not alive(pid_of(f)):
                # (Stage 856) only a ticket whose process is gone. One read while its writer still wrote it was empty,
                # and was taken away here: its waiter, no longer in the queue, waited for ever where nothing refuses it
                # (LOCAL=only: 8 h 39 min, 2026-12-22)
                try:
                    os.unlink(os.path.join(qd, f))
                except OSError:
                    pass
        return out


PLAY_HOLD_POLL_S = float(os.environ.get("SLOTS_PLAY_HOLD_POLL_S") or 3)


def kept_back():
    """(Stage 1602) Why this Mac's slots are kept back now, whatever our own runs hold (those are waited for in the queue): a
    person plays, the hold for one still has slots, or memory is short; "" where nothing does. play_hold's process lives
    on after a game, so whether it runs says nothing."""
    if who := playing.people():
        return f"a person plays ({playing.said(who)})"
    if n := play_held(state_dir()):
        return f"{n} slots are still held for a person's play"
    return "this Mac is short of memory" if memory_cap.short() else ""


def free(argv):
    """(Stage 1602) kept_back() for a script: "yes" and 0, or "no: why" and 1; --wait: once it is yes."""
    while (why := kept_back()) and "--wait" in argv:
        time.sleep(PLAY_HOLD_POLL_S)
    print(f"no: {why}" if why else "yes")
    return 1 if why else 0


def play_held(d):
    """(Stage 1590) The slots play_hold has now."""
    h = read_json(os.path.join(d, "play_hold.json"), None)
    return h["slots"] if h and alive(h.get("pid")) else 0


def play_hold():
    """(Stage 1590) A worktree runs its own slots.py, and one without Stage 1586 knows nothing of a person's game: while a
    person plays this process holds the slots past PLAY_SLOTS and the GPU's lock, as each comes free, which every copy
    heeds. Copies from here on do not count its slots against theirs. One a machine; the conductor starts it. The user's own
    GPU run (gpu_user.json) has the GPU from it at once. One of its files changed: it starts again on the new ones."""
    d = state_dir()
    lock = open(os.path.join(d, "play_hold.lock"), "a")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        return 0  # (one runs)
    me = os.path.abspath(__file__)
    parts = [me, os.path.abspath(playing.__file__), os.path.abspath(memory_cap.__file__)]  # (Stage 1592: what it runs on)
    mine = [os.path.getmtime(f) for f in parts]
    memory_cap.guard("the play guard's hold", again=[sys.executable, "-I", me, "play-hold"])
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(0))
    slots, gpu_fd, since = {}, None, None
    state, holder = os.path.join(d, "play_hold.json"), os.path.join(d, "holders", f"{os.getpid()}.json")
    gpu_said = os.path.join(d, "gpu.json")

    def say():
        # (written after a slot is taken and before one is let go: between the two the others count one too many, never too few)
        write_holder(state, {"pid": os.getpid(), "slots": len(slots)})
        if slots:
            write_holder(holder, {"pid": os.getpid(), "name": "a person plays", "slots": len(slots), "places": 0, "started": since,
                                  "estimate": 4 * 3600, "kind": "test"})
        else:
            unlinked(holder)

    def let_gpu_go():
        nonlocal gpu_fd
        if gpu_fd is not None:
            unlinked(gpu_said)
            os.close(gpu_fd)
            gpu_fd = None

    def let_go():
        fds = list(slots.values())
        slots.clear()
        say()
        for fd in fds:
            os.close(fd)
        let_gpu_go()

    try:
        while True:
            try:
                changed = [os.path.getmtime(f) for f in parts]
            except OSError:
                changed = mine
            if changed != mine and time.time() - max(changed) > 5:  # (whole by then)
                let_go()
                os.execv(sys.executable, [sys.executable, "-I", me, "play-hold"])
            if playing.people():
                since = since or time.time()
                had = len(slots)
                for f in reversed(Slots(d).files()):
                    if len(slots) < SLOTS - PLAY_SLOTS and f not in slots and (fd := locked(f)) is not None:
                        slots[f] = fd
                if len(slots) != had:
                    say()
                user = read_json(os.path.join(d, "gpu_user.json"), None)
                if user and alive(user.get("pid")):
                    let_gpu_go()
                elif gpu_fd is None and (fd := locked(os.path.join(d, "gpu.lock"))) is not None:
                    gpu_fd = fd
                    write_holder(gpu_said, {"pid": os.getpid(), "name": "a person plays", "worktree": os.path.basename(ROOT),
                                            "started": time.time(), "class": "long"})
            elif since:
                since = None
                let_go()
            time.sleep(PLAY_HOLD_POLL_S)
    finally:
        let_go()


def locked(path):
    """PATH's lock, taken now: its descriptor; None where another has it."""
    fd = os.open(path, os.O_CREAT | os.O_RDWR, 0o644)
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        return fd
    except OSError:
        os.close(fd)
        return None


def unlinked(path):
    try:
        os.unlink(path)
    except OSError:
        pass


def start_play_hold():
    """(Stage 1590) play_hold in a process of its own, on this Mac; where one runs the new one ends at once."""
    if sys.platform == "darwin":
        subprocess.Popen([sys.executable, "-I", os.path.abspath(__file__), "play-hold"], start_new_session=True,
                         stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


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


# (Stage 883) the same key refused this often in AGAIN_S here: a loop asking again, told plainly
AGAIN_S, AGAIN_N = 600.0, 3


def refused_again(hist, key, worktree, now):
    """(Stage 883) How many times KEY was refused here (WORKTREE's) in the last AGAIN_S, this one not counted."""
    return sum(1 for h in hist if h.get("key") == key and h.get("worktree") == worktree and h.get("rc") == 75
               and h.get("refused") and now - h.get("at", 0) <= AGAIN_S)


def plainly(name, est, kind, most, again):
    """(Stage 883) Why asking again does not help, where it does not: the run alone past MOST (it is refused at any
    wait), or the same run refused AGAIN times already in ten minutes; "" otherwise. Watch, 2026-12-23: 102 refusals
    an hour, nearly all scripts asking again each minute (s720-alum: 15 times, for a run of 475 s)."""
    if kind != "build" and est and est > most:
        return (f"{name} never starts here: the run alone is about {est:.0f} s, over LOCAL_MOST_S ({most:.0f} s), "
                "whatever the wait; asking again does not help")
    if again + 1 >= AGAIN_N:
        return (f"{name} refused {again + 1} times here in {AGAIN_S / 60:.0f} min; asking again does not help: the "
                "machine is full")
    return ""


def refuse(what, why, hint, plain=""):
    print(f"!! slots: {what} {why}: more than LOCAL_MOST_S ({MOST_S:.0f} s) of this machine "
          f"(docs/WORKFLOW.md \"Local runs\").", file=sys.stderr)
    if plain:  # (Stage 883) the remote line alone, no other way offered first
        print(f"!! slots: {plain}. Run it on GitHub's runners: "
              f"{hint or 'tools/remote.py (make remote-check, make remote)'}", file=sys.stderr)
        return 75
    print(f"!! slots: on GitHub's runners instead: {hint or 'tools/remote.py (make remote-check, make remote)'}; "
          "or LOCAL=only REASON='...' when it must run here", file=sys.stderr)
    return 75


class Away(Exception):
    """(Stage 723) Leave the queue, then run --away's command instead."""


def goes_away(away, local, kind, est, wait0):
    """(Stage 723) Whether a run goes to GitHub's runners now: it names how (AWAY), it is not held here (LOCAL=gpu, only,
    here), the slots cannot start it soon, and it is a gate or a run of more than AWAY_S (a quick check stays)."""
    return bool(away) and local not in EXEMPT + ("here",) and wait0 > AWAY_WAIT_S and (kind == "gate" or (est or 0) > AWAY_S)


def go_away(name, why, command, entry):
    """(Stage 723) The run on GitHub's runners (its command, at the repository's root), logged as gone."""
    print(f"slots: {name}: {why}: on GitHub's runners instead (LOCAL=here: wait here): {command}", file=sys.stderr, flush=True)
    t1 = time.time()
    try:
        rc = subprocess.run(["sh", "-c", command], cwd=ROOT).returncode
    except KeyboardInterrupt:
        rc = 130
    log(dict(entry, away=round(time.time() - t1, 1), rc=rc))
    return rc


def run(argv):
    opts, i = {"slots": None, "kind": "run", "name": None, "build": None, "targets": [], "hint": "", "estimate": None,
               "most": None, "away": None}, 0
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
    opts["name"] = opts["name"] or " ".join(cmd)[:80]
    cmd, base = quiet_godot.quieted(cmd, dict(os.environ))  # (Stage 1963) a Godot of any kind of run takes no focus
    if os.environ.get("SLOTS_HELD"):  # nested: the outer run holds them
        if not opts["build"]:
            return subprocess.run(cmd, env=base).returncode
        name = opts["name"] or " ".join(cmd)[:80]
        fd = tree_lock(opts["build"], name)  # (Stage 432) its parent holds the slots: the tree's lock at once
        try:
            heal_deps(opts["build"], name)
            return subprocess.run(cmd, env=tree_env(opts["build"], base)).returncode
        finally:
            if fd is not None:
                os.close(fd)
    local = os.environ.get("LOCAL", "")
    if local == "only" and not os.environ.get("REASON"):
        print("!! slots: LOCAL=only needs REASON='why this must run on this machine'", file=sys.stderr)
        return 2
    need = max(1, min(int(opts["slots"] or SLOTS // 2), SLOTS))
    if need > SHARE and not USER and (cut := shared(cmd, need)) is not None:  # (Stage 778) half the slots at most (Stage 988: not the user's)
        cmd, need, opts["slots"] = cut, SHARE, str(SHARE)
    name = opts["name"] or " ".join(cmd)[:80]
    key = name
    s = Slots()
    est = None
    hist = history()
    if opts["build"]:
        outs = dry_run_outputs(opts["build"], opts["targets"])
        if outs is not None:
            known = dict(ninja_log(opts["build"]), **(read_json(compile_table_path(), {}) or {}))
            # (Stage 283) a build takes no more slots than it has objects to compile (and one for nothing): a single
            # target's few objects do not wait for six
            need = max(1, min(need, len(outs)))
            est = build_estimate(outs, known, need)
    if est is None and opts["estimate"] is not None:  # (Stage 307) the caller's own (a train's run, from its plan)
        est = float(opts["estimate"])
    if est is None:
        est = history_estimate(hist, key)
    # (Stage 307) --most S: this run's bound, if shorter than LOCAL_MOST_S (a train's local gate: CI's expected finish)
    most = min(MOST_S, float(opts["most"])) if opts["most"] is not None else MOST_S
    wait_most = min(WAIT_MOST_S, max(0.0, most - (est or 0))) if opts["most"] is not None else WAIT_MOST_S
    # (Stage 541) the fewest it starts on; one that names no jobs of its own cannot be held to fewer
    asked = int(opts["slots"] or SLOTS // 2)
    narrows = opts["kind"] in NARROW_KINDS and with_jobs(cmd, asked, 1) is not None
    least = min(need, LEAST) if narrows else need
    # (Stage 1586) one whose jobs can be cut starts on what a person's play leaves; another, of more slots, waits for its end
    bends = with_jobs(cmd, asked, 1) is not None or any(str(a).endswith(HELD_READERS) for a in cmd)
    fewest = lambda: 1 if bends and s.most() < SLOTS else least
    quick, got, in_quick, looked, is_open = quick_run(opts["kind"], est, need), 0, False, 0.0, False
    ticket = ticket_name(time.time(), os.getpid(), FIRST, TRAIN, LAND)  # (Stage 792, 981, 1238)
    if FIRST:
        least = 1
    qpath = os.path.join(s.d, "queue", ticket)
    asked_q = {"pid": os.getpid(), "name": name, "slots": need, "least": least, "bends": bends, "asked": time.time(), "kind": opts["kind"],
               "estimate": est}
    write_holder(qpath, asked_q)  # (Stage 856) whole: a reader never sees it empty
    t0 = time.time()
    exempt = local in EXEMPT or FIRST
    over = False  # (Stage 792) the user's run, over the cap    wait0 = 0.0
    try:
        ahead = [q for f, q in s.queue() if f < ticket]
        hs = s.holders()
        wait0 = wait_estimate(with_estimates(hs, hist) + [dict(q, started=time.time()) for q in with_estimates(ahead, hist)],
                              s.free_count() - sum(q["slots"] for q in ahead), fewest(), time.time())
        # (Stage 283) told at once, never after the whole wait: the wait alone (a build's own length a guess: a
        # compiler cache's hits), or the wait and the run, past LOCAL_MOST_S
        long_by = wait0 + (est or 0) if opts["kind"] != "build" else wait0
        if goes_away(opts["away"], local, opts["kind"], est, wait0) or (
                opts["away"] and not exempt and local != "here" and long_by > most and wait0 != float("inf")):
            raise Away(f"{least} slots not free here for about {min(wait0, 1e6):.0f} s (held: "
                       f"{held_text(hs, hist, time.time())})")
        # (inf: slots held by none it can see; a quick one has places of its own: it waits and sees)
        if not exempt and not quick and long_by > most and wait0 != float("inf"):
            log({"at": int(t0), "key": key, "kind": opts["kind"], "slots": need, "wait_s": 0, "run_s": 0, "rc": 75,
                 "refused": f"wait {wait0:.0f} s + run {est or 0:.0f} s", "wait_est": round(min(wait0, 1e6), 1),
                 "worktree": os.path.basename(ROOT)})
            return refuse(name, f"would take about {long_by / 60:.1f} min here (a wait of {wait0:.0f} s for "
                                f"{least} slots" + (f", then about {est:.0f} s" if est and opts["kind"] != "build" else "")
                                + f"; held: {held_text(hs, hist, time.time())})", opts["hint"],
                          plainly(name, est, opts["kind"], most, refused_again(hist, key, os.path.basename(ROOT), t0)))
        said = False
        while True:
            if not USER and user_running(s):  # (Stage 988) the user's own runs: none starts beside it, none refused for it
                if not said:
                    print(f"slots: {name}: waiting: the user's own run is building (SLOTS_USER)", file=sys.stderr, flush=True)
                    said = True
                t0 += POLL_S  # (its wait not counted toward a refusal)
                time.sleep(POLL_S)
                continue
            q = s.queue()
            mine = [i for i, (f, _) in enumerate(q) if f == ticket]
            if not mine:  # (Stage 856) its ticket gone (taken by a tool from before 856): put back, in its place
                write_holder(qpath, asked_q)
                q = s.queue()
                mine = [i for i, (f, _) in enumerate(q) if f == ticket]
            if not USER and memory_cap.short():  # (Stage 1586) too little memory free: nothing of ours starts
                if not said:
                    print(f"slots: {name}: waiting: {memory_cap.free_percent()} % of this Mac's memory is free: nothing starts",
                          file=sys.stderr, flush=True)
                    said = True
                t0 += POLL_S  # (its wait not counted toward a refusal)
                time.sleep(POLL_S)
                continue
            if (most_now := s.most()) < SLOTS:  # (Stage 1586) those that wait for the game's end hold up nobody behind them
                q = [(f, x) for f, x in q if f == ticket or x.get("bends") or (x.get("least") or x["slots"]) <= most_now]
                mine = [i for i, (f, _) in enumerate(q) if f == ticket]
            at_head = bool(q) and q[0][0] == ticket
            got = s.try_take(need, fewest()) if at_head else 0
            if got:
                break
            if FIRST and time.time() - t0 > FIRST_WAIT_S and most_now == SLOTS:
                over = True
                print(f"slots: {name}: the user's own run: over the cap, no slot held (SLOTS_FIRST)", file=sys.stderr, flush=True)
                break
            # (Stage 283) a short run takes slots the runs ahead cannot use yet, if it ends before any of them could
            # start (each one's wait from what holds the slots now): it delays none of them
            if not at_head and mine and est is not None and (short_run(need, est) or not starved(q[:mine[0]], time.time())):
                hs = with_estimates(s.holders(), hist)
                free = s.free_count()
                ahead_waits = [wait_estimate(hs, free, a.get("least") or a["slots"], time.time()) for _, a in q[:mine[0]]]
                got = s.try_take(need) if backfills(est, free, need, ahead_waits) else 0
                if got:
                    break
            # (Stage 541) no slot for it now: a place beside them, if it is soon done (who has the GPU or a window open
            # is asked every two seconds at most: it lists the machine's processes)
            if quick and s.free_count(quick=True):
                if time.time() - looked > 2:
                    is_open, looked = quick_open(s.d), time.time()
                got = (s.try_take(need, 1 if narrows else need, quick=True)
                       if is_open and (not opts["build"] or tree_free(opts["build"], s.d)) else 0)
                if got:
                    in_quick = True
                    break
            # (Stage 866) a short small run: a place of its own when the quick places are full
            if quick and short_run(need, est) and s.free_count(quick="short") >= need:
                if time.time() - looked > 2:
                    is_open, looked = quick_open(s.d), time.time()
                got = s.try_take(need, need, quick="short") if is_open else 0
                if got:
                    in_quick = True
                    break
            waited = time.time() - t0
            if not said and waited > 5:
                hs = s.holders()
                print(f"slots: {name}: waiting for {fewest()} of {most_now} slots (held: {held_text(hs, hist, time.time())})"
                      + (f"; a person plays on this Mac: {most_now} at most" if most_now < SLOTS else ""), file=sys.stderr, flush=True)
                said = True
            if not exempt and waited > wait_most:
                # (Stage 283) a wait that ran past its estimate is not thrown away when the slots are a minute off
                hs = with_estimates(s.holders(), hist)
                left = wait_estimate(hs, s.free_count(), least, time.time())
                if left <= GRACE_S and waited <= wait_most + 2 * GRACE_S and opts["most"] is None:
                    time.sleep(POLL_S)
                    continue
                if opts["away"] and local != "here":
                    raise Away(f"waited {waited:.0f} s for slots (held: {held_text(hs, hist, time.time())})")
                log({"at": int(t0), "key": key, "kind": opts["kind"], "slots": need, "wait_s": waited, "run_s": 0,
                     "rc": 75, "refused": "waited too long", "wait_est": round(min(wait0, 1e6), 1),
                     "worktree": os.path.basename(ROOT)})
                return refuse(name, f"waited {waited:.0f} s for slots (held: {held_text(hs, hist, time.time())})",
                              opts["hint"], plainly(name, None, opts["kind"], most,
                                                    refused_again(hist, key, os.path.basename(ROOT), time.time())))
            time.sleep(POLL_S)
    except Away as e:
        gone = str(e)
    else:
        gone = None
    finally:
        try:
            os.unlink(qpath)
        except OSError:
            pass
    if gone is not None:
        return go_away(name, gone, opts["away"], {"at": int(t0), "key": key, "kind": opts["kind"], "slots": need,
                                                    "wait_s": round(time.time() - t0, 1), "run_s": 0,
                                                    "wait_est": round(min(wait0, 1e6), 1), "worktree": os.path.basename(ROOT)})
    wait_s = time.time() - t0
    hpath = os.path.join(s.d, "holders", f"{os.getpid()}.json")
    # (a place's: no slots, as a tool from before Stage 541 adds them up; Stage 856: written whole, so a run that dies
    # as it is written leaves no empty file: 22:36's two, below, were)
    write_holder(hpath, {"pid": os.getpid(), "name": name, "slots": 0 if in_quick else got, "places": got if in_quick else 0,
                         "started": time.time(), "estimate": est and est * need / max(got, 1), "kind": opts["kind"],
                         **({"user": True} if USER else {})})  # (Stage 988)
    # (Stage 834: a SLOTS_FIRST run over the cap holds none: it divided by zero, and every train's recheck and the
    # user's own `make run` with it failed whenever every slot was held, 12-22 22:36)
    if got < need and not over and not USER:  # (Stage 988) the user's own run keeps every job it asked for
        whole, cmd = cmd, with_jobs(cmd, asked, got) or cmd  # (Stage 1586: or it reads SLOTS_HELD)
        print(f"slots: {name}: starts on {got} (asked {need}): no wait for the rest", file=sys.stderr, flush=True)
    tree, peak, widened = None, None, None
    # (Stage 1602) a build cut to what a person's play left goes on wider once they stop
    narrow = opts["build"] and got < need and most_now < SLOTS and not (over or USER or in_quick) and with_jobs(whole, asked, got)

    def wider():
        """Once: the build's command and environment for the slots free now, where they at least double its own and nobody
        who asked before it waits for them."""
        nonlocal got, widened
        if widened or playing.people() or memory_cap.short() or user_running(s):
            return None
        if any((q.get("asked") or 0) < asked_q["asked"] for _, q in s.queue()):
            return None
        more = s.widen(need - got, min(got, need - got))
        if not more:
            return None
        widened = {"from": got, "after_s": round(time.time() - t1, 1)}
        got += more
        write_holder(hpath, {**(read_json(hpath, {}) or {}), "slots": got})
        print(f"slots: {name}: nobody plays now: goes on with {got} slots (it had {widened['from']})", file=sys.stderr, flush=True)
        return (with_jobs(whole, asked, got) if got < need else whole), dict(env, SLOTS_HELD=str(got))

    t1 = time.time()
    try:
        env = dict(base, SLOTS_HELD=str(got))
        if opts["build"]:
            # (Stage 432) the tree's lock, once the slots are held: whoever holds a tree waits for nothing more
            tree = tree_lock(opts["build"], name)
            heal_deps(opts["build"], name)
            env = tree_env(opts["build"], env)
        # (Stage 1586) its memory watched and capped; paused while the machine is short of it (not the user's own)
        woken = playing.Woken() if times(name) else None  # (Stage 1797)
        rc, peak = memory_cap.run_job(cmd, env=env, name=name, pauses=not USER, again=wider if narrow else None, stop=woken)
        if woken and woken():
            woke_said(name)
            rc = playing.WOKE_RC
    except KeyboardInterrupt:
        rc = 130
    finally:
        if tree is not None:
            os.close(tree)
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
    log({"at": int(t0), "key": key, "kind": opts["kind"], "slots": got, "asked": need, "quick": in_quick or None,
         "wait_s": round(wait_s, 1), **({"widened": widened} if widened else {}),
         "run_s": round(run_s, 1), "rc": rc, "estimate": est and round(est, 1), "local": local or None,
         "wait_est": round(min(wait0, 1e6), 1),
         "reason": os.environ.get("REASON") if local else None, "worktree": os.path.basename(ROOT),
         **memory_said(name, peak)})
    if not exempt and wait_s + run_s > MOST_S:
        print(f"!! slots: {name} took {(wait_s + run_s) / 60:.1f} min here (over LOCAL_MOST_S): next time on GitHub's "
              f"runners ({opts['hint'] or 'tools/remote.py'})", file=sys.stderr)
    return rc


def memory_said(name, watch):
    """(Stage 1586) What a job took at most, for its line of the log; one ended for it told to the error ledger too."""
    if watch is None:
        return {}
    if watch.ended:
        memory_cap.tell(f"slots: {name} ({os.path.basename(ROOT)}): {watch.ended[:200]}")
    return watch.entry()


def is_godot(cmd, headless=False):
    """Whether a process's command is Godot's own, in a window (HEADLESS: or headless, Stage 448). (Stage 272) By the
    program it runs, not by any word of its line: a tool given the project's folder (`--project .../engines/godot`)
    was counted as a Godot sharing the GPU."""
    return re.match(r"(\S*/)?[Gg]odot[^/ ]*( |$)", cmd) is not None and (headless or "--headless" not in cmd)


def other_godots(own=None, headless=False):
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
            if is_godot(cmd, headless) and not (own and under(pid, own)) and playing.asleep(pid) is None]  # (Stage 1797: asleep it draws nothing)


# (Stage 373) The GPU's queue: short runs (a look someone waits for) before long measurements (batches of timings),
# each class in the order it asked; a long one passed over no longer than GPU_STARVE_S, nor by more than GPU_PASS_MOST
# short runs that asked after it. The hold itself stays the one exclusive flock: nothing runs beside a measurement.
GPU_SHORT = ("screenshots", "gpu-parity", "prism-shots")  # the Makefile's targets: one look, waited for
GPU_LONG = ("pass-times", "pass-cost", "compile-cost")    # measurements, run in batches (census: pass-times)
CPU_TIMES = ("pace-", "times-record")  # (Stage 1797) the runs that time or count the processor


def times(name, cls=None):
    """(Stage 1797) Whether a run measures time (CLS: a GPU run's class; None: a run on the slots): ended, and nothing of it
    kept, where a game that slept as it began wakes. A picture's run ends by its own limit; the smells' long ones time nothing."""
    word = (name or "").split(" ")[0]
    if cls is None:
        return word.startswith(CPU_TIMES)
    return word in GPU_LONG or (cls == "long" and not word.startswith("smell"))


def woke_said(name):
    print(f"!! slots: {name}: {playing.WOKE}: ended, its timings thrown away", file=sys.stderr, flush=True)


GPU_SHORT_S = 120.0   # a name neither lists: short when its past runs' median is under this
GPU_STARVE_S = float(os.environ.get("SLOTS_GPU_STARVE_S") or 900)
GPU_PASS_MOST = int(os.environ.get("SLOTS_GPU_PASS_MOST") or 3)
GPU_POLL_S = float(os.environ.get("SLOTS_GPU_POLL_S") or POLL_S)


def gpu_class(name, given=None, hist=()):
    """(Stage 373) A GPU run's class: GIVEN (--class, SLOTS_GPU_CLASS), else its name's first word's (the Makefile's
    target, or the tool's), else short when its name's past runs' median is under GPU_SHORT_S, else long."""
    if given in ("short", "long"):
        return given
    word = (name or "").split(" ")[0]
    if word in GPU_SHORT:
        return "short"
    if word in GPU_LONG:
        return "long"
    runs = [h["run_s"] for h in hist if h.get("kind") == "gpu" and h.get("rc") == 0 and h.get("run_s") is not None
            and (h.get("key") or "").split(" ")[0] == word][-20:]
    return "short" if runs and statistics.median(runs) < GPU_SHORT_S else "long"


# (Stage 641) a run's minutes when it declares none and has no past runs: its class's
GPU_SHORT_MIN, GPU_LONG_MIN = 2.0, 30.0
GPU_YIELD_MOST_S = float(os.environ.get("SLOTS_GPU_YIELD_MOST_S") or 3 * 3600)  # a turn's longest wait to resume


def bare_name(name):
    """A GPU run's name without its worktree: 'carry-gpu (stage-621)' -> 'carry-gpu'."""
    return re.sub(r"\s*\([^()]*\)$", "", name or "")


def gpu_minutes(name, given=None, cls=None, hist=()):
    """(Stage 641) A GPU run's expected minutes: GIVEN (--minutes, SLOTS_GPU_MINUTES), else the median of its name's
    last 20 runs that passed (its worktree aside; else of its first word's), else its class's."""
    if given not in (None, ""):
        return max(float(given), 0.01)
    ok = [h for h in hist if h.get("kind") == "gpu" and h.get("rc") == 0 and h.get("run_s") is not None]
    key = bare_name(name)
    runs = [h["run_s"] for h in ok if bare_name(h.get("key")) == key][-20:]
    if not runs:
        word = key.split(" ")[0]
        runs = [h["run_s"] for h in ok if (h.get("key") or "").split(" ")[0] == word][-20:]
    if runs:
        return max(statistics.median(runs) / 60.0, 0.01)
    return GPU_SHORT_MIN if cls == "short" else GPU_LONG_MIN


def ticket_minutes(t):
    """A ticket's minutes (one asked before Stage 641: its class's)."""
    m = t.get("minutes")
    return float(m) if m else (GPU_SHORT_MIN if t.get("class") == "short" else GPU_LONG_MIN)


def gpu_ranks_short(t, now):
    """(Stage 373) Whether a ticket goes before the rest whatever its minutes: passed over long enough (waited past
    GPU_STARVE_S, or GPU_PASS_MOST runs asked after it went first). (Stage 641: no longer for a short class alone.)"""
    return now - t.get("asked", now) > GPU_STARVE_S or t.get("passed", 0) >= GPU_PASS_MOST


def gpu_order(tickets, now):
    """The GPU's waiters in the order they take it: (Stage 373) those passed over long enough first, in the order they
    asked; (Stage 641) then the rest by their minutes, the shortest first, then the order they asked. A hold that gave
    way (yielded) comes back after every waiter that asked before it gave way."""
    order = sorted(tickets, key=lambda t: (0, 0.0, t.get("asked", now), t.get("pid", 0)) if gpu_ranks_short(t, now)
                   else (1, ticket_minutes(t), t.get("asked", now), t.get("pid", 0)))
    for t in [t for t in order if t.get("yielded")]:
        before = [u for u in order if u is not t and not u.get("yielded") and u.get("asked", now) < t.get("asked", now)]
        if before:
            order.remove(t)
            order.insert(max(order.index(u) for u in before) + 1, t)
    return order


class GpuQueue:
    """(Stage 373) The GPU's waiters, a ticket a file under gpu_queue/, every change made under gpu_queue.lock."""

    def __init__(self, d):
        self.dir = os.path.join(d, "gpu_queue")
        os.makedirs(self.dir, exist_ok=True)
        self.lock_path = os.path.join(d, "gpu_queue.lock")

    def locked(self):
        q = self

        class Held:
            def __enter__(self):
                self.fd = os.open(q.lock_path, os.O_CREAT | os.O_RDWR, 0o644)
                fcntl.flock(self.fd, fcntl.LOCK_EX)  # held a few milliseconds at a time

            def __exit__(self, *_):
                os.close(self.fd)
        return Held()

    def write(self, t):
        path = os.path.join(self.dir, t["file"])
        tmp = f"{path}.{os.getpid()}.tmp"
        with open(tmp, "w") as f:
            json.dump({k: v for k, v in t.items() if k != "file"}, f)
        os.replace(tmp, path)

    def tickets(self, drop=True):
        """The live tickets ({..., file}); a dead waiter's dropped (DROP: under the lock)."""
        out = []
        try:
            names = sorted(os.listdir(self.dir))
        except OSError:
            return out
        for f in names:
            if not f.endswith(".json"):
                continue
            t = read_json(os.path.join(self.dir, f))
            if t and alive(t.get("pid")):
                out.append(dict(t, file=f))
            elif drop:
                try:
                    os.unlink(os.path.join(self.dir, f))
                except OSError:
                    pass
        return out

    def ask(self, name, cls, minutes=None, yielded=False):
        asked = time.time()
        t = {"pid": os.getpid(), "name": name, "class": cls, "asked": asked, "passed": 0,
             "worktree": os.path.basename(ROOT), "file": f"{asked:.6f}-{os.getpid()}.json"}
        if minutes:
            t["minutes"] = round(float(minutes), 2)
        if yielded:
            t["yielded"] = True
        with self.locked():
            self.write(t)
        return t

    def leave(self, t):
        with self.locked():
            try:
                os.unlink(os.path.join(self.dir, t["file"]))
            except OSError:
                pass

    def take(self, me, fd):
        """At the queue's head, the GPU's lock taken without waiting: the ticket gone, each waiter that asked before it
        counted as passed over once (GPU_PASS_MOST). (True, passed) when taken; (False, place) when not."""
        with self.locked():
            now = time.time()
            order = gpu_order(self.tickets(), now)
            place = next((i for i, t in enumerate(order) if t["file"] == me["file"]), None)
            if place is None:  # (removed from under it by hand: asked again, as of its first asking)
                self.write(me)
                order = gpu_order(self.tickets(), now)
                place = next(i for i, t in enumerate(order) if t["file"] == me["file"])
            if place != 0:
                return False, place
            try:
                fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except OSError:
                return False, 0
            passed = order[0].get("passed", 0)
            for t in order[1:]:
                if t.get("asked", now) < me["asked"]:
                    t["passed"] = t.get("passed", 0) + 1
                    self.write(t)
            try:
                os.unlink(os.path.join(self.dir, me["file"]))
            except OSError:
                pass
            return True, passed


def gpu_queue_lines(d, now=None):
    """(Stage 373) The GPU's waiters as `slots.py status` and `report` show them, in the order they take it."""
    now = time.time() if now is None else now
    out = []
    for i, t in enumerate(gpu_order(GpuQueue(d).tickets(drop=False), now)):
        ranked = (", ranked first: passed over enough" if gpu_ranks_short(t, now) else "") + (", gave way" if t.get("yielded") else "")
        out.append(f"  GPU queue {i + 1}: {t.get('name', '?')} in {t.get('worktree', '?')} ({ticket_minutes(t):g} min{ranked}; "
                   f"pid {t.get('pid', '?')}, waiting {now - t.get('asked', now):.0f} s, passed over {t.get('passed', 0)})")
    return out


def gpu(argv):
    """(Stage 224) The GPU alone: a run that times or pictures the optical pass holds this machine's one GPU lock (a
    peer's timings overlapped another's screenshots unnoticed, 2026-12-05). It waits as long as it must (the GPU is
    the rule's exception), says who holds the lock, and says when a Godot outside the lock (make run) shares the GPU.
    (Stage 373) Its waiters take it from a queue, short runs before long ones (GpuQueue, gpu_order)."""
    name, given, i = None, os.environ.get("SLOTS_GPU_CLASS"), 0
    most, quiet, minutes = GPU_MOST_S, 0.0, os.environ.get("SLOTS_GPU_MINUTES")
    while i < len(argv) and argv[i] != "--":
        if argv[i] == "--name" and i + 1 < len(argv):
            name, i = argv[i + 1], i + 2
        elif argv[i] == "--class" and i + 1 < len(argv):
            given, i = argv[i + 1], i + 2
        elif argv[i] == "--most" and i + 1 < len(argv):
            most, i = float(argv[i + 1]), i + 2
        elif argv[i] == "--quiet" and i + 1 < len(argv):
            quiet, i = float(argv[i + 1]), i + 2
        elif argv[i] == "--minutes" and i + 1 < len(argv):
            minutes, i = argv[i + 1], i + 2
        else:
            i += 1
    cmd = argv[i + 1:]
    try:
        minutes = float(minutes) if minutes not in (None, "") else None
    except ValueError:
        minutes = -1.0
    if not cmd or given not in (None, "", "short", "long") or (minutes is not None and minutes <= 0):
        print(__doc__)
        return 2
    if os.environ.get("GPU_HELD"):
        turn(name or " ".join(cmd)[:80])  # (Stage 641) a turn: past its minutes, the hold gives way to who waits
        cmd, env = quiet_godot.quieted(cmd, dict(os.environ))  # (the hold may be an older tree's, its Godot's window shown)
        return subprocess.run(cmd, env=env).returncode
    name = name or " ".join(cmd)[:80]
    d = state_dir()
    holder = os.path.join(d, "gpu.json")
    fd = os.open(os.path.join(d, "gpu.lock"), os.O_CREAT | os.O_RDWR, 0o644)
    t0 = time.time()
    hist = history()
    cls = gpu_class(name, given, hist)
    minutes = gpu_minutes(name, minutes, cls, hist)
    queue = GpuQueue(d)
    me = queue.ask(name, cls, minutes)
    if USER:
        write_holder(os.path.join(d, "gpu_user.json"), {"pid": os.getpid()})  # (Stage 1590) play_hold lets the GPU go
    taken, said, told = False, False, False
    try:
        while True:
            if not USER and ((who := playing.people()) or memory_cap.short()):  # (Stage 1586) none starts then; one that runs ends
                if not told:
                    print(f"slots: {name}: waiting: " + (f"a person plays on this Mac ({playing.said(who)})" if who else
                          f"{memory_cap.free_percent()} % of this Mac's memory is free") + ": no GPU run starts", file=sys.stderr, flush=True)
                    told = True
                time.sleep(GPU_POLL_S)
                continue
            taken, got = queue.take(me, fd)
            if taken:
                passed = got
                break
            if not said:
                h = read_json(holder, {}) or {}
                # (Stage 283) with the holder's time left, from its past runs: a batch's end can be planned for
                est = history_estimate([x for x in hist if x.get("kind") == "gpu"], h.get("name"))
                left = est - (time.time() - h.get("started", time.time())) if est else None
                print(f"slots: {name}: waiting for the GPU (held by {h.get('name', '?')} in {h.get('worktree', '?')}, "
                      f"pid {h.get('pid', '?')}" + ("" if left is None else f", about {left / 60:.0f} min left by its past runs"
                                                        if left > 0 else f", over its usual {est / 60:.0f} min")
                      + f"; {minutes:g} min, {got} ahead of it in the GPU's queue)", file=sys.stderr, flush=True)
                said = True
            time.sleep(GPU_POLL_S)
    finally:
        if not taken:
            queue.leave(me)
            os.close(fd)
    waited = time.time() - t0
    now = time.time()
    write_holder(holder, {"pid": os.getpid(), "name": name, "worktree": os.path.basename(ROOT), "started": now,
                          "class": cls, "until": now + most, "most": most, "minutes": minutes, "turn_from": now})
    if quiet > 0:  # (Stage 448) a quiet start: no Godot outside this run for QUIET seconds, GPU_QUIET_MOST_S at most
        got = quiet_start(quiet, lambda: other_godots(own=os.getpid(), headless=True))
        if got:
            print(f"!! slots: {name}: not quiet after {GPU_QUIET_MOST_S / 60:.0f} min, started all the same: "
                  + ", ".join(f"{p} ({c[:60]})" for p, c in got[:3]), file=sys.stderr, flush=True)
    shared = other_godots()
    if shared:
        print(f"!! slots: {name}: the GPU is shared with Godot outside the lock: "
              + ", ".join(f"{p} ({c[:60]})" for p, c in shared[:3]) + " (its timings read both)", file=sys.stderr, flush=True)
    t1 = time.time()
    peaks = []  # (Stage 1586) its memory
    gave = []  # (Stage 641) each time it gave way: (seconds without the GPU)

    def give_way():
        """(Stage 641) Asked by a turn of its own (gpu_yield.json): the GPU let go, asked again after those waiting,
        taken back; its limit moved by the time without it."""
        path = os.path.join(d, "gpu_yield.json")
        req = read_json(path, None)
        if not req or req.get("holder") != os.getpid():
            return
        h = read_json(holder, {}) or {}
        t2 = time.time()
        back = queue.ask(name, cls, minutes, yielded=True)
        fcntl.flock(fd, fcntl.LOCK_UN)
        try:
            os.unlink(holder)
        except OSError:
            pass
        try:
            while True:
                taken, _ = queue.take(back, fd)
                if taken:
                    break
                time.sleep(GPU_POLL_S)
        except BaseException:
            queue.leave(back)
            raise
        away = time.time() - t2
        gave.append(away)
        h.update(until=h.get("until", t2 + most) + away, turn_from=time.time(), gave=len(gave))
        write_holder(holder, h)
        try:
            os.unlink(path)
        except OSError:
            pass
        print(f"slots: {name}: the GPU back after {away:.0f} s given to those waiting", file=sys.stderr, flush=True)

    try:
        woken = playing.Woken() if times(name, cls) else None  # (Stage 1797)
        rc = held_run(cmd, holder, name, poll_s=min(5.0, GPU_POLL_S), between=give_way, peaks=peaks, stop=woken)
        rc = 128 - rc if rc < 0 else rc  # (a run ended by a signal: as a shell says it, 128 and the signal)
        if woken and woken():
            woke_said(name)
            rc = playing.WOKE_RC
    except KeyboardInterrupt:
        rc = 130
    finally:
        try:
            os.unlink(holder)
        except OSError:
            pass
        os.close(fd)
    log({"at": int(t0), "key": name, "kind": "gpu", "slots": 0, "wait_s": waited, "run_s": time.time() - t1, "rc": rc,
         "local": "gpu", "shared": len(shared), "worktree": os.path.basename(ROOT), "class": cls, "passed": passed,
         "minutes": round(minutes, 2), "gave": len(gave), "gave_s": round(sum(gave), 1),
         **memory_said(name, peaks[0] if peaks else None)})
    return rc


def turn(name, now=time.time, sleep=time.sleep):
    """(Stage 641) A run made inside a hold (GPU_HELD) is the hold's turn: a hold past its declared minutes since it
    last took the GPU, with a waiter in the queue, gives way (gpu_yield.json, done by its held_run) and this turn waits
    until it has the GPU back (GPU_YIELD_MOST_S at most, or until the hold is gone). True when it gave way."""
    path = os.environ.get("GPU_HOLDER")
    h = read_json(path, None) if path else None
    try:
        pid = int(os.environ.get("GPU_HOLDER_PID") or 0)
    except ValueError:
        pid = 0
    if not h or not pid or h.get("pid") != pid or not h.get("minutes"):
        return False
    if now() - h.get("turn_from", h.get("started", now())) <= float(h["minutes"]) * 60.0:
        return False
    d = os.path.dirname(path)
    if not GpuQueue(d).tickets(drop=False):
        return False
    req = os.path.join(d, "gpu_yield.json")
    write_holder(req, {"holder": pid, "pid": os.getpid(), "at": now(), "name": name})
    print(f"slots: {name}: its hold past its {float(h['minutes']):g} min, the GPU given to those waiting first",
          file=sys.stderr, flush=True)
    t0 = now()
    while os.path.exists(req) and alive(pid) and now() - t0 < GPU_YIELD_MOST_S:
        sleep(min(GPU_POLL_S, 1.0))
    return True


# (Stage 448, docs/TDD_448_SESSIONS_TOLD.md) A hold's hard limit (renew moves it), and a quiet start's longest wait
GPU_MOST_S = float(os.environ.get("SLOTS_GPU_MOST_S") or 7200)
GPU_QUIET_MOST_S = float(os.environ.get("SLOTS_GPU_QUIET_MOST_S") or 600)
GPU_END_GRACE_S = 30.0  # past its limit: ended (SIGTERM), then killed this long after


def pid_of(name):
    """(Stage 856) The process a queue ticket's or a holder's file name ends with ("<time>-<pid>", "<pid>.json"); 0: none."""
    m = re.search(r"-?(\d+)(\.json)?$", name)
    return int(m.group(1)) if m else 0


def write_holder(path, h):
    tmp = f"{path}.{os.getpid()}.tmp"
    for _ in range(5):  # (Stage 856) a tool from before 856 takes an empty file it reads, a temporary one too: again
        with open(tmp, "w") as f:
            json.dump(h, f)
        try:
            os.replace(tmp, path)
            return
        except FileNotFoundError:
            continue
    with open(path, "w") as f:
        json.dump(h, f)


def quiet_start(quiet, others, now=time.time, sleep=time.sleep, most=None):
    """(Stage 448) Waits until OTHERS() (Godots outside the run) has been empty QUIET seconds running, MOST
    (GPU_QUIET_MOST_S) at most: [] once quiet, else what was last seen."""
    most = GPU_QUIET_MOST_S if most is None else most
    t0 = now()
    quiet_since = t0
    while True:
        seen = others()
        if seen:
            quiet_since = now()
        elif now() - quiet_since >= quiet:
            return []
        if now() - t0 >= most:
            return seen or []
        sleep(min(5.0, max(0.5, quiet / 10)))


def held_run(cmd, holder, name, popen=subprocess.Popen, now=time.time, poll_s=5.0, between=None, peaks=None, stop=None):
    """(Stage 448) CMD run holding the GPU (GPU_HELD: the runs it makes pass straight through), ended past the
    holder's "until" (renew moves it): its return code. (Stage 641) BETWEEN, at each poll: where one of its turns asks
    it, the GPU given way and taken back. (Stage 1797) STOP, at each poll: once true the run is ended."""
    cmd, env = quiet_godot.quieted(cmd, dict(os.environ))  # (Stage 516) its Godot's window is never shown
    p = popen(cmd, env=dict(env, GPU_HELD="1", GPU_HOLDER=holder, GPU_HOLDER_PID=str(os.getpid())))
    ending = None
    watch, looked = memory_cap.Watch(p, name, memory_cap.GPU_JOB_MOST_GB, "SLOTS_GPU_MEMORY_MOST_GB", not USER) if peaks is not None else None, 0.0
    if watch:
        peaks.append(watch)  # (Stage 1586)
    while True:
        try:
            return p.wait(timeout=poll_s)
        except subprocess.TimeoutExpired:
            pass
        if watch and now() - looked >= watch.LOOK_S:
            looked = now()
            if (rc := watch.look()) is not None:
                return rc
        if stop is not None and stop():
            memory_cap.end_tree(p.pid)
            return p.wait()
        if between is not None and ending is None:
            between()
        until = (read_json(holder, {}) or {}).get("until")
        if ending is None and until and now() > until:
            print(f"!! slots: {name}: past its limit ({time.strftime('%H:%M', time.localtime(until))}; slots.py renew "
                  "moves it): ended", file=sys.stderr, flush=True)
            p.terminate()
            ending = now()
        elif ending is not None and now() - ending > GPU_END_GRACE_S:
            p.kill()


def renew(argv):
    """(Stage 448) From inside a hold (GPU_HOLDER): its limit FOR seconds from now (its --most)."""
    path = os.environ.get("GPU_HOLDER")
    h = read_json(path, None) if path else None
    if not h:
        print("slots renew: not inside a run that holds the GPU (GPU_HOLDER)", file=sys.stderr)
        return 1
    s = float(argv[argv.index("--for") + 1]) if "--for" in argv and argv.index("--for") + 1 < len(argv) else float(h.get("most") or GPU_MOST_S)
    h["until"] = time.time() + s
    write_holder(path, h)
    print(f"slots renew: {h.get('name')} holds the GPU until {time.strftime('%H:%M', time.localtime(h['until']))}")
    return 0


def holder_line(h, now=None):
    """(Stage 448) Who holds the GPU, in one line; "free"."""
    now = time.time() if now is None else now
    if not h or not h.get("pid") or not alive(h["pid"]):
        return "free"
    until = h.get("until")
    return (f"{h.get('name', '?')} in {h.get('worktree', '?')}, pid {h.get('pid')}, since "
            f"{time.strftime('%H:%M:%S', time.localtime(h.get('started', now)))} ({now - h.get('started', now):.0f} s)"
            + (f", until {time.strftime('%H:%M', time.localtime(until))}" if until else ""))


def holder_cmd(argv):
    h = read_json(os.path.join(state_dir(), "gpu.json"), None)
    if "--json" in argv:
        print(json.dumps(h if h and h.get("pid") and alive(h["pid"]) else None))
    else:
        print(holder_line(h))
    return 0


def foreign(argv):
    """(Stage 448) Godots outside the GPU's holder's tree (none holding: every one): exit 0 with their lines, else 1."""
    h = read_json(os.path.join(state_dir(), "gpu.json"), None) or {}
    own = h.get("pid") if h and h.get("pid") and alive(h["pid"]) else None
    seen = other_godots(own=own, headless="--windows" not in argv)
    for pid, cmd in seen:
        print(f"{pid} {cmd[:120]}")
    return 0 if seen else 1


def status():
    s = Slots()
    hs = s.holders()
    print(f"slots: {s.free_count()} of {SLOTS} free; places for what is soon done: {s.free_count(quick=True)} of {QUICK}"
          + ("" if quick_open(s.d) else " (closed: the GPU is held, or a game's window is open)"))
    for h in with_estimates(hs, history()):
        left = h["estimate"] - (time.time() - h["started"])
        print(f"  holds {h['slots'] or str(h.get('places')) + ' beside'}: {h['name']} (pid {h['pid']}, for {time.time() - h['started']:.0f} s, "
              + (f"about {left:.0f} s left)" if left > 0 else f"over its {h['estimate']:.0f} s)"))
    for _, q in s.queue():
        print(f"  waits for {q['slots']}: {q['name']} (pid {q['pid']}, for {time.time() - q['asked']:.0f} s)")
    g = read_json(os.path.join(s.d, "gpu.json"), None)
    if g:
        print(f"  the GPU: {g['name']} in {g['worktree']} (pid {g['pid']}, for {time.time() - g['started']:.0f} s"
              + (f", {g['class']}" if g.get("class") else "")
              + (f", until {time.strftime('%H:%M', time.localtime(g['until']))})" if g.get("until") else ")"))
    for line in gpu_queue_lines(s.d):
        print(line)
    return 0


def report(hours=24.0):
    rows = report_rows(history(), time.time() - hours * 3600)
    print(f"local runs in the last {hours:g} h (wait + run; the rule: none over {MOST_S:.0f} s but the exceptions)")
    print(f"{'kind':28s} {'runs':>5s} {'over':>5s} {'p90 s':>7s} {'longest s':>10s}")
    for kind, n, over, p90, longest in rows:
        print(f"{kind:28s} {n:5d} {over:5d} {p90:7.0f} {longest:10.0f}")
    refused = [h for h in history() if h.get("rc") == 75 and h.get("at", 0) > time.time() - hours * 3600]
    if refused:
        waited = [h.get("wait_s", 0) for h in refused]
        late = [w for w in waited if w > 5]
        # (Stage 283) a refusal costs what was waited first: at once is the rule's aim
        print(f"refused (sent to GitHub's runners): {len(refused)}, {len(refused) - len(late)} at once, {len(late)} "
              f"after waiting ({sum(late) / 60:.0f} min waited for nothing)")
    ran = [h for h in history() if h.get("asked") and h.get("at", 0) > time.time() - hours * 3600]
    if ran:
        print(f"(Stage 541) {sum(h['slots'] < h['asked'] for h in ran)} of {len(ran)} runs started on fewer slots than "
              f"they asked, {sum(bool(h.get('quick')) for h in ran)} in the places for what is soon done")
    # (Stage 1586) the largest by memory: a leak names itself
    big = sorted((h for h in history() if h.get("peak_gb") and h.get("at", 0) > time.time() - hours * 3600), key=lambda h: -h["peak_gb"])
    for h in big[:3]:
        print(f"memory: {h['peak_gb']:.1f} GB in one process, {h['peak_all_gb']:.1f} in all: {h['key'][:60]} ({h.get('worktree')})"
              + (", ended for it" if h.get("memory") else ""))
    # (Stage 373) the GPU's waits by class, and who waits for it now
    for cls, wait_h, run_h, n in gpu_waits(history(), time.time() - hours * 3600):
        print(f"the GPU, {cls}: {n} runs waited {wait_h:.1f} h for {run_h:.1f} h of running")
    lines = gpu_queue_lines(state_dir())
    if lines:
        print("the GPU's queue now:")
        for line in lines:
            print(line)
    return 0


def hold_self_test():
    """(Stage 448) A hold's parts: a headless Godot counted where asked, a quiet start, the limit and renew, one line."""
    import tempfile
    assert is_godot("/opt/homebrew/bin/godot --path x") and not is_godot("godot --headless --path x")
    assert is_godot("godot --headless --path x", headless=True) and not is_godot("python3 tools/x.py --project godot")
    # a quiet start: quiet once nothing was seen QUIET seconds running; past MOST, what was last seen
    clock = [0.0]
    seen = iter([[1], [1], [], [], [], [], [], [], [], [], [], [], [], [], []])
    got = quiet_start(10, lambda: next(seen, []), now=lambda: clock[0], sleep=lambda s: clock.__setitem__(0, clock[0] + 5),
                      most=600)
    assert got == [] and clock[0] >= 15, (got, clock)
    clock[0] = 0.0
    got = quiet_start(10, lambda: [(7, "godot")], now=lambda: clock[0], sleep=lambda s: clock.__setitem__(0, clock[0] + 5),
                      most=30)
    assert got == [(7, "godot")] and clock[0] >= 30, (got, clock)
    # the limit: a run past its holder's "until" ended, then killed; a renewed one goes on
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "gpu.json")

        class Fake:
            def __init__(self, ends_at):
                self.ends_at, self.terminated, self.killed, self.t = ends_at, None, None, 0.0

            def wait(self, timeout):
                self.t += timeout
                if self.killed is not None or (self.terminated is not None and self.t - self.terminated > 10) \
                        or self.t >= self.ends_at:
                    return -9 if self.killed is not None else (-15 if self.terminated is not None else 0)
                raise subprocess.TimeoutExpired("x", timeout)

            def terminate(self):
                self.terminated = self.t

            def kill(self):
                self.killed = self.t
        write_holder(path, {"name": "s", "until": 100.0})
        fake = Fake(ends_at=1000)
        import io
        err, sys.stderr = sys.stderr, io.StringIO()
        try:
            rc = held_run(["x"], path, "s", popen=lambda cmd, env: fake, now=lambda: fake.t, poll_s=5.0)
        finally:
            sys.stderr = err
        assert rc == -15 and 100 <= fake.terminated <= 110, (rc, fake.terminated)
        write_holder(path, {"name": "s", "until": 100.0})
        fake = Fake(ends_at=60)
        assert held_run(["x"], path, "s", popen=lambda cmd, env: fake, now=lambda: fake.t) == 0 and fake.terminated is None
        # renew, from inside: the limit moved
        os.environ["GPU_HOLDER"] = path
        try:
            out, sys.stdout = sys.stdout, io.StringIO()
            try:
                assert renew(["--for", "3600"]) == 0
            finally:
                sys.stdout = out
            assert read_json(path)["until"] > time.time() + 3500
        finally:
            os.environ.pop("GPU_HOLDER", None)
    assert holder_line(None) == "free" and holder_line({"pid": 0}) == "free"
    line = holder_line({"pid": os.getpid(), "name": "study", "worktree": "stage-1", "started": 1000.0, "until": 8200.0},
                       now=1100.0)
    assert line.startswith("study in stage-1, pid ") and "(100 s)" in line and ", until " in line, line


def gpu_self_test():
    """(Stage 373) The GPU's queue: real runs in a slots directory of their own, a few tenths of a second each."""
    import tempfile
    me = [sys.executable, "-I", os.path.abspath(__file__), "gpu"]
    # the pure parts: a class by its given word, its name, its past runs; the order by rank, then asking
    assert gpu_class("x", "long") == "long" and gpu_class("pass-times the tree 1 (s)", "short") == "short"
    assert gpu_class("screenshots (stage-1)") == "short" and gpu_class("prism-shots (s)") == "short"
    assert gpu_class("pass-times the tree 1 (s)") == "long" and gpu_class("compile-cost base (s)") == "long"
    quick = [{"kind": "gpu", "key": "look (a)", "run_s": 30, "rc": 0}] * 3 + [{"kind": "gpu", "key": "slow", "run_s": 400, "rc": 0}]
    assert gpu_class("look (b)", None, quick) == "short" and gpu_class("slow", None, quick) == "long"
    assert gpu_class("never seen", None, quick) == "long"
    now = 10000.0
    long_old = {"pid": 1, "class": "long", "asked": now - GPU_STARVE_S - 1}
    long_new = {"pid": 2, "class": "long", "asked": now - 10}
    long_passed = {"pid": 3, "class": "long", "asked": now - 20, "passed": GPU_PASS_MOST}
    short = {"pid": 4, "class": "short", "asked": now - 5}
    # (d) a long ticket waiting past the starvation limit, or passed over GPU_PASS_MOST times, ranks as short
    assert gpu_ranks_short(long_old, now) and gpu_ranks_short(long_passed, now) and not gpu_ranks_short(long_new, now)
    assert [t["pid"] for t in gpu_order([short, long_new, long_passed, long_old], now)] == [1, 3, 4, 2]
    assert [t["pid"] for t in gpu_order([long_new, short], now)] == [4, 2]

    def scenario(d, runs, env_more=None, hold_s=0.0):
        """RUNS: (name, class, seconds), each asked once the one before is in the queue (the first, once it holds
        the GPU); the first holds it until every one has asked, and HOLD_S more. The names in the order they held
        it; the spans never cross (nothing runs beside another)."""
        marks, go = os.path.join(d, "marks"), os.path.join(d, "go")
        env = dict(os.environ, SLOTS_DIR=d, SLOTS_GPU_POLL_S="0.02", **(env_more or {}))
        for k in ("GPU_HELD", "SLOTS_GPU_CLASS"):
            env.pop(k, None)
        ps = []
        for i, (name, cls, secs) in enumerate(runs):
            hold = (f"import os; e = time.time() + 20\nwhile not os.path.exists({go!r}) and time.time() < e: time.sleep(0.01)\n"
                    if i == 0 else f"time.sleep({secs})\n")
            step = (f"import time; open({marks!r},'a').write('s {name} %f\\n' % time.time())\n" + hold +
                    f"open({marks!r},'a').write('e {name} %f\\n' % time.time())")
            ps.append(subprocess.Popen(me + ["--name", name, "--class", cls, "--", sys.executable, "-c", step], env=env,
                                       stderr=subprocess.DEVNULL))
            end = time.time() + 10
            while time.time() < end:  # (bounded) its ticket asked, or the GPU held
                held = (read_json(os.path.join(d, "gpu.json"), {}) or {}).get("name") == name
                asked = any(t.get("name") == name for t in GpuQueue(d).tickets(drop=False))
                if (held if i == 0 else asked or held):
                    break
                time.sleep(0.01)
        time.sleep(hold_s)
        open(go, "w").close()
        assert all(p.wait(timeout=30) == 0 for p in ps)
        ev = sorted((float(t), k, n) for k, n, t in (l.split() for l in open(marks)))
        assert [k for _, k, _ in ev] == ["s", "e"] * len(runs), ev
        return [n for _, k, n in ev if k == "s"]

    # (a) a long holder; a long waiter, then a short one: the short runs first; (b) two shorts keep their order
    with tempfile.TemporaryDirectory() as d:
        assert scenario(d, [("H", "long", 0), ("L", "long", 0.05), ("S1", "short", 0.05), ("S2", "short", 0.05)]) == \
            ["H", "S1", "S2", "L"]
        logged = {h["key"]: h for h in history_of(d)}
        assert logged["L"]["class"] == "long" and logged["L"]["passed"] == 2 and logged["S1"]["class"] == "short"
    # the count bound: past GPU_PASS_MOST short runs ahead of it, the long one goes next
    with tempfile.TemporaryDirectory() as d:
        assert scenario(d, [("H", "long", 0), ("L", "long", 0.05), ("S1", "short", 0.05), ("S2", "short", 0.05),
                            ("S3", "short", 0.05)], {"SLOTS_GPU_PASS_MOST": "2"}) == ["H", "S1", "S2", "L", "S3"]
    # (d) the time bound: a long one waiting past SLOTS_GPU_STARVE_S goes before a short one asked after it
    with tempfile.TemporaryDirectory() as d:
        env_more = {"SLOTS_GPU_STARVE_S": "0.3"}
        assert scenario(d, [("H", "long", 0), ("L", "long", 0.05), ("S", "short", 0.05)], env_more, 0.4) == ["H", "L", "S"]
    # (c) a dead waiter's ticket is dropped; (e) a run alone takes the GPU at once, its wait none
    with tempfile.TemporaryDirectory() as d:
        dead = subprocess.Popen([sys.executable, "-c", "pass"])
        dead.wait()
        q = GpuQueue(d)
        ghost = {"pid": dead.pid, "name": "ghost", "class": "short", "asked": time.time() - 60, "passed": 0,
                 "file": f"{time.time() - 60:.6f}-{dead.pid}.json"}
        q.write(ghost)
        env = dict(os.environ, SLOTS_DIR=d)
        for k in ("GPU_HELD", "SLOTS_GPU_CLASS", "SLOTS_GPU_POLL_S"):
            env.pop(k, None)
        t0 = time.time()
        r = subprocess.run(me + ["--name", "alone", "--", "true"], env=env, capture_output=True, timeout=30)
        assert r.returncode == 0 and b"waiting" not in r.stderr and time.time() - t0 < 5, r
        assert not os.path.exists(os.path.join(q.dir, ghost["file"])) and q.tickets() == []
        assert history_of(d)[-1]["wait_s"] < 0.5, history_of(d)
        # the class given by the environment; a class not known refused
        env["SLOTS_GPU_CLASS"] = "short"
        assert subprocess.run(me + ["--name", "pass-times x", "--", "true"], env=env, capture_output=True).returncode == 0
        assert history_of(d)[-1]["class"] == "short"
        assert subprocess.run(me + ["--class", "soon", "--", "true"], env=env, capture_output=True).returncode == 2
    # the report's rows of the GPU by class; the queue as status shows it
    assert gpu_waits([{"kind": "gpu", "at": 5, "class": "short", "wait_s": 3600, "run_s": 1800},
                      {"kind": "gpu", "at": 5, "wait_s": 0, "run_s": 3600}, {"kind": "test", "at": 5}], 0) == \
        [("short", 1.0, 0.5, 1), ("unclassed", 0.0, 1.0, 1)]
    with tempfile.TemporaryDirectory() as d:
        GpuQueue(d).write({"pid": os.getpid(), "name": "pass-times", "class": "long", "asked": time.time() - 2000,
                           "passed": 0, "worktree": "w", "file": "1-1.json"})
        lines = gpu_queue_lines(d)
        assert len(lines) == 1 and "ranked first" in lines[0] and "pass-times in w (30 min" in lines[0], lines
    gpu_minutes_self_test()


def gpu_minutes_self_test():
    """(Stage 641) Declared minutes: the queue by them, a hold past them giving way at its next turn."""
    import tempfile
    me = [sys.executable, "-I", os.path.abspath(__file__), "gpu"]
    # its minutes: declared, else its name's past runs (worktree aside), else its first word's, else its class's
    past = ([{"kind": "gpu", "key": "carry-gpu (stage-621)", "run_s": 150, "rc": 0}] * 3
            + [{"kind": "gpu", "key": "smell-dream (s)", "run_s": 360, "rc": 0}, {"kind": "gpu", "key": "x (s)", "run_s": 9, "rc": 1}])
    assert gpu_minutes("carry-gpu (w_1)", None, "long", past) == 2.5
    assert gpu_minutes("carry-gpu (w_1)", "7", "long", past) == 7.0
    assert gpu_minutes("smell-dream timing (s)", None, None, past) == 6.0  # (its first word's)
    assert gpu_minutes("x (s)", None, "short", past) == GPU_SHORT_MIN and gpu_minutes("y", None, "long", past) == GPU_LONG_MIN
    assert bare_name("pass-times the tree 1 (stage-634)") == "pass-times the tree 1"
    # the order: the shortest first whatever its class (the 3-minute carry before a 2-hour study, both "long");
    # those passed over long enough first; one that gave way after those asked before it gave way
    now = 10000.0
    study = {"pid": 1, "class": "long", "minutes": 120, "asked": now - 60}
    carry = {"pid": 2, "class": "long", "minutes": 3, "asked": now - 10}
    look = {"pid": 3, "class": "short", "asked": now - 5}  # (no minutes: its class's, 2)
    old = {"pid": 4, "class": "long", "minutes": 120, "asked": now - GPU_STARVE_S - 1}
    assert [t["pid"] for t in gpu_order([study, carry, look], now)] == [3, 2, 1]
    assert [t["pid"] for t in gpu_order([study, carry, old], now)] == [4, 2, 1]
    back = {"pid": 5, "class": "long", "minutes": 1, "asked": now - 1, "yielded": True}
    later = {"pid": 6, "class": "long", "minutes": 5, "asked": now}
    assert [t["pid"] for t in gpu_order([back, study, later], now)] == [6, 1, 5]  # (later: shorter than the study)
    assert [t["pid"] for t in gpu_order([back, carry, later], now)] == [2, 5, 6]
    assert subprocess.run(me + ["--minutes", "0", "--", "true"], capture_output=True).returncode == 2

    def hold_and_wait(d, minutes, gap_s):
        """H holds (MINUTES declared), W asks; GAP_S after H took it, H's own GPU run (its turn): the order of
        their marks."""
        marks, go = os.path.join(d, "marks"), os.path.join(d, "go")
        env = dict(os.environ, SLOTS_DIR=d, SLOTS_GPU_POLL_S="0.02")
        for k in ("GPU_HELD", "GPU_HOLDER", "GPU_HOLDER_PID", "SLOTS_GPU_CLASS", "SLOTS_GPU_MINUTES"):
            env.pop(k, None)
        mark = lambda n: f"open({marks!r},'a').write('{n} %f\\n' % time.time())"
        inner = me + ["--name", "H turn", "--", sys.executable, "-c", f"import time; {mark('turn-H')}"]
        h_step = (f"import os, subprocess, sys, time; {mark('s-H')}\ne = time.time() + 20\n"
                  f"while not os.path.exists({go!r}) and time.time() < e: time.sleep(0.01)\n"
                  f"subprocess.run({inner!r}, check=True)\n{mark('e-H')}")
        h = subprocess.Popen(me + ["--name", "H", "--minutes", str(minutes), "--", sys.executable, "-c", h_step], env=env,
                             stderr=subprocess.DEVNULL)
        end = time.time() + 10
        while time.time() < end and (read_json(os.path.join(d, "gpu.json"), {}) or {}).get("name") != "H":
            time.sleep(0.01)
        w = subprocess.Popen(me + ["--name", "W", "--minutes", "1", "--", sys.executable, "-c",
                                   f"import time; {mark('s-W')}; time.sleep(0.05); {mark('e-W')}"], env=env,
                             stderr=subprocess.DEVNULL)
        while time.time() < end and not GpuQueue(d).tickets(drop=False):
            time.sleep(0.01)
        time.sleep(gap_s)
        open(go, "w").close()
        assert h.wait(timeout=30) == 0 and w.wait(timeout=30) == 0
        got = [n for _, n in sorted((float(t), n) for n, t in (l.split() for l in open(marks)))]
        return got, {x["key"]: x for x in history_of(d)}

    # past its minutes, with one waiting: its turn waits while W runs, then it goes on; its limit moved
    with tempfile.TemporaryDirectory() as d:
        got, logged = hold_and_wait(d, 0.01, 0.8)  # (0.6 s: the least minutes)
        assert got == ["s-H", "s-W", "e-W", "turn-H", "e-H"], got
        assert logged["H"]["gave"] == 1 and logged["H"]["minutes"] == 0.01 and logged["W"]["wait_s"] < 5, logged
        assert not os.path.exists(os.path.join(d, "gpu_yield.json"))
    # within its minutes: its turn goes on at once, W after it
    with tempfile.TemporaryDirectory() as d:
        got, logged = hold_and_wait(d, 10, 0.0)
        assert got == ["s-H", "turn-H", "e-H", "s-W", "e-W"], got
        assert logged["H"]["gave"] == 0


def history_of(d):
    try:
        return [json.loads(l) for l in open(os.path.join(d, "history.jsonl")) if l.strip()]
    except OSError:
        return []


def free_cores_self_test():
    """(Stage 541) A build starts on the slots that are free; what is soon done has places beside them."""
    import tempfile
    build = ["cmake", "--build", "b", "-j", "6", "--target", "6"]
    assert with_jobs(build, 6, 4) == ["cmake", "--build", "b", "-j", "4", "--target", "6"] and build[4] == "6"
    assert with_jobs(["p.py", "--jobs", "6"], 6, 3) == ["p.py", "--jobs", "3"]
    assert with_jobs(["./gates.sh"], 6, 3) is None and with_jobs(["make", "-j", "8"], 6, 3) is None
    assert quick_run("build", 0.0) == quick_run("pictures", QUICK_S) == (QUICK > 0)
    assert not any(quick_run(k, e) for k, e in (("build", QUICK_S + 1), ("build", None), ("test", 1), ("gate", 1)))
    with tempfile.TemporaryDirectory() as d:
        assert quick_open(d, []) and not quick_open(d, [(1, "godot --path x")])
        for pid, is_open in ((os.getpid(), False), (2 ** 30, True)):  # held; its holder gone
            with open(os.path.join(d, "gpu.json"), "w") as f:
                json.dump({"pid": pid}, f)
            assert quick_open(d, []) == is_open
    if SLOTS < 8:
        return  # (a machine of a few cores: the widths below are ten slots')
    # whole runs of this file, their slots held here: what each runs is told its own jobs
    with tempfile.TemporaryDirectory() as d:
        for sub in ("queue", "holders"):
            os.makedirs(os.path.join(d, sub))
        env = dict(os.environ, SLOTS_DIR=d)
        for k in ("SLOTS_HELD", "LOCAL", "SLOTS_WAIT_MOST_S"):
            env.pop(k, None)
        say = os.path.join(d, "say.py")
        with open(say, "w") as f:
            f.write("import os, sys\nprint(sys.argv[2], os.environ['SLOTS_HELD'])\n")

        def ask(kind, est, most="3"):
            r = subprocess.run([sys.executable, "-I", os.path.abspath(__file__), "run", "--slots", "6", "--kind", kind,
                                "--name", kind, "--estimate", str(est), "--most", most, "--", sys.executable, "-I", say,
                                "-j", "6"], env=env, capture_output=True, text=True)
            return r.returncode, r.stdout.split()
        other = Slots(d)
        assert ask("build", 100, "200") == (0, ["6", "6"])          # all free: its whole width
        assert other.try_take(SLOTS - 4) and ask("build", 100, "200") == (0, ["4", "4"])
        assert ask("test", 1)[0] == 75                              # (a test waits for its width)
        other.release()
        # (Stage 866) every slot and quick place held: a short small run takes a place of its own; a longer one waits
        if QUICK and SHORT_PLACES >= 2 and quick_open(d):
            quick_held = Slots(d)
            assert other.try_take(SLOTS) and quick_held.try_take(QUICK, quick=True)
            r = subprocess.run([sys.executable, "-I", os.path.abspath(__file__), "run", "--slots", "2", "--kind", "test",
                                "--name", "short", "--estimate", "5", "--most", "60", "--", sys.executable, "-I", say,
                                "-j", "2"], env=dict(env, SLOTS_WAIT_MOST_S="8"), capture_output=True, text=True)
            assert r.returncode == 0, (r.returncode, r.stderr[-300:])
            r = subprocess.run([sys.executable, "-I", os.path.abspath(__file__), "run", "--slots", "2", "--kind", "test",
                                "--name", "long", "--estimate", "40", "--most", "60", "--", sys.executable, "-I", say,
                                "-j", "2"], env=dict(env, SLOTS_WAIT_MOST_S="3"), capture_output=True, text=True)
            assert r.returncode == 75, (r.returncode, r.stderr[-300:])
            quick_held.release()
            other.release()
        assert other.try_take(SLOTS - 2) and ask("build", 16, "18")[0] == 75  # under LEAST, and not soon done
        if QUICK and quick_open(d):                                 # (a game open on this machine: closed)
            assert ask("build", 1) == (0, [str(QUICK), str(QUICK)])
            last = json.loads(open(os.path.join(d, "history.jsonl")).readlines()[-1])
            assert (last["slots"], last["asked"], last["quick"]) == (QUICK, 6, True), last
            assert ask("test", 1)[0] == 75
        assert Slots(d).free_count() == 2 and Slots(d).free_count(quick=True) == QUICK
        other.release()


def self_test_778():
    now = 1000.0
    assert not starved([("t", {"asked": now - 30})], now) and starved([("t", {"asked": now - 30}), ("u", {"asked": now - 200})], now)
    assert not starved([], now) and not starved([("t", {})], now)
    assert shared(["ctest", "-j", "6"], 6) == ["ctest", "-j", str(SHARE)]
    assert shared(["python3", "-I", "tools/check_pace.py", "--hold", "t"], 6) == ["python3", "-I", "tools/check_pace.py", "--hold", "t"]
    assert shared(["make", "x"], 6) is None


def self_test_792():
    """(Stage 792) A run with SLOTS_FIRST=1 runs at once though every slot is held and a run waits ahead of it."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, SLOTS_DIR=d, LOCAL_SLOTS="2", SLOTS_QUICK="0", LOCAL="", SLOTS_HELD="", SLOTS_FIRST_WAIT_S="1")
        me = [sys.executable, "-I", os.path.abspath(__file__), "run", "--slots", "2", "--kind", "test", "--name"]
        hold = subprocess.Popen(me + ["hold", "--", sys.executable, "-c", "import time; time.sleep(6)"], env=env)
        time.sleep(1.5)
        t0 = time.time()
        r = subprocess.run(me + ["first", "--estimate", "3", "--", sys.executable, "-c", "print('ran')"], env=dict(env, SLOTS_FIRST="1"),
                           capture_output=True, text=True, timeout=30)
        took = time.time() - t0
        hold.wait()
        assert r.returncode == 0 and "ran" in r.stdout and took < 4.5, (r.returncode, r.stdout, r.stderr, took)
        assert "over the cap" in r.stderr, r.stderr


def self_test_988():
    """(Stage 988) The user's own run (SLOTS_USER) keeps its -j though one slot alone is free; while it runs, a run asked
    after it waits for it (not refused), though slots are free."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, SLOTS_DIR=d, LOCAL_SLOTS="2", SLOTS_QUICK="0", SLOTS_SHORT_PLACES="0", LOCAL="", SLOTS_HELD="",
                   SLOTS_FIRST_WAIT_S="1")
        for k in ("SLOTS_FIRST", "SLOTS_USER"):
            env.pop(k, None)
        me = [sys.executable, "-I", os.path.abspath(__file__), "run", "--kind", "build", "--name"]
        # (Stage 1586: each step by what is seen, no longer by times that a busy machine overran: four of five failed at a
        # load of 25)
        ended = os.path.join(d, "ended")
        os.makedirs(os.path.join(d, "holders"))
        held = lambda name: any(h.get("name") == name for h in Slots(d).holders())
        until = lambda seen: any(seen() or time.sleep(0.05) for _ in range(600))
        hold = subprocess.Popen(me + ["hold", "--slots", "1", "--", sys.executable, "-c", "import time; time.sleep(3)"], env=env)
        assert until(lambda: held("hold")), "the first run never held its slot"
        show = ("import os, sys, time; print(' '.join(sys.argv[2:])); t = time.time()\n"
                "while not os.path.exists(sys.argv[1]) and time.time() - t < 30: time.sleep(0.05)")
        user = subprocess.Popen(me + ["mine", "--slots", "2", "--", sys.executable, "-c", show, ended, "-j", "2"],
                                env=dict(env, SLOTS_USER="1"), stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        assert until(lambda: held("mine")), "the user's run never started"
        hold.wait()
        other = subprocess.Popen(me + ["other", "--slots", "1", "--", sys.executable, "-c", "print('ran')"], env=env,
                                 stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        said = other.stderr.readline()  # (its first word is that it waits)
        time.sleep(0.8)
        assert "the user's own run" in said and other.poll() is None, (said, other.poll())
        open(ended, "w").close()
        out, err = user.communicate(timeout=30)
        assert user.returncode == 0 and out.strip() == "-j 2", (out, err)
        out, err = other.communicate(timeout=30)
        assert other.returncode == 0 and "ran" in out, (out, err)


def self_test_856():
    """(Stage 856) A ticket or a holder being written (empty) is not taken while its process lives; a dead one's is; a
    waiter whose ticket was taken puts it back and runs."""
    import tempfile
    assert pid_of("1797999.123456-4242") == 4242 and pid_of("0-1797999.1-77") == 77 and pid_of("315.json") == 315
    assert pid_of("x") == 0
    with tempfile.TemporaryDirectory() as d:
        s = Slots(d)
        qd, hd = os.path.join(d, "queue"), os.path.join(d, "holders")
        os.makedirs(qd, exist_ok=True)
        os.makedirs(hd, exist_ok=True)
        dead = subprocess.Popen([sys.executable, "-c", "pass"])
        dead.wait()
        for p in (os.path.join(qd, f"1.0-{os.getpid()}"), os.path.join(hd, f"{os.getpid()}.json"), os.path.join(qd, f"2.0-{dead.pid}"),
                  os.path.join(hd, f"{dead.pid}.json")):
            open(p, "w").close()  # (empty: being written, or its writer died)
        assert s.queue() == [] and s.holders() == []
        assert sorted(os.listdir(qd)) == [f"1.0-{os.getpid()}"], os.listdir(qd)
        assert sorted(os.listdir(hd)) == [f"{os.getpid()}.json"], os.listdir(hd)
    with tempfile.TemporaryDirectory() as d:
        # a waiter's ticket taken from under it (as a tool from before 856 did): it is put back, and the run runs
        env = dict(os.environ, SLOTS_DIR=d, LOCAL_SLOTS="2", SLOTS_QUICK="0", LOCAL="only", REASON="test", SLOTS_HELD="")
        env.pop("SLOTS_FIRST", None)
        me = [sys.executable, "-I", os.path.abspath(__file__), "run", "--slots", "2", "--kind", "test", "--name"]
        hold = subprocess.Popen(me + ["hold", "--", sys.executable, "-c", "import time; time.sleep(4)"], env=env)
        for _ in range(300):  # (Stage 1586: until it holds its slots, not a second and a half: a busy machine took longer)
            if [f for f in os.listdir(d) if f == "holders"] and [f for f in os.listdir(os.path.join(d, "holders")) if f.endswith(".json")]:
                break
            time.sleep(0.1)
        waiter = subprocess.Popen(me + ["waiter", "--", sys.executable, "-c", "print('ran')"], env=env, stdout=subprocess.PIPE,
                                  stderr=subprocess.PIPE, text=True)
        got = []
        for _ in range(300):
            got = [f for f in os.listdir(os.path.join(d, "queue")) if not f.endswith(".tmp")]
            if got:
                break
            time.sleep(0.1)
        assert got, "the waiter never queued"
        for f in got:
            os.unlink(os.path.join(d, "queue", f))
        out, err = waiter.communicate(timeout=40)
        hold.wait()
        assert waiter.returncode == 0 and "ran" in out, (waiter.returncode, out, err)


def self_test_1797():
    """A process of its own for our game, asleep and awake by its file: asleep, a GPU run starts beside it and the play hold has
    nothing; awake, none starts and the hold has its slots, let go within its loop once it sleeps. Woken, a run that times is
    ended and says so, on the GPU and on the slots; a picture's goes on to its end; and one beside a game asleep all along is kept."""
    import tempfile
    assert times("pass-times x (s)", "short") and times("carry-gpu (s)", "long") and times("pace-hold@fizz") and times("times-record")
    assert not times("screenshots (s)", "short") and not times("smell-e0 (s)", "long") and not times("study carry x") and not times("core")
    me = [sys.executable, "-I", os.path.abspath(__file__)]
    with tempfile.TemporaryDirectory() as d:
        game = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(120)"])
        slept, mark = os.path.join(d, "asleep", str(game.pid)), os.path.join(d, "mark")
        os.mkdir(os.path.dirname(slept))
        env = dict(os.environ, SLOTS_DIR=d, PLAYING=f"game:{game.pid}", PLAYING_ASLEEP=os.path.dirname(slept), PLAYING_FLAG=os.path.join(d, "none"),
                   PLAYING_GAMES=os.path.join(d, "none"), PLAYING_ASKED_S="0.05", SLOTS_GPU_POLL_S="0.05", SLOTS_PLAY_HOLD_POLL_S="0.1",
                   LOCAL_SLOTS="10", SLOTS_PLAYING="4", LOCAL="only", REASON="a test", MEMORY_TELL="0", MEMORY_FREE_FILE=os.path.join(d, "memory"))
        for k in ("GPU_HELD", "SLOTS_HELD", "SLOTS_USER", "SLOTS_GPU_CLASS"):
            env.pop(k, None)
        with open(env["MEMORY_FREE_FILE"], "w") as f:
            f.write("90")

        def asleep(yes):
            open(slept, "w").close() if yes else unlinked(slept)

        def until(what, most=30):
            t0 = time.time()
            while not what() and time.time() - t0 < most:
                time.sleep(0.02)
            return what()

        def begun(argv, seconds):
            """ARGV's run started beside the sleeping game, once its command goes."""
            unlinked(mark)
            asleep(True)
            step = f"import time; open({mark!r}, 'w').close(); time.sleep({seconds}); print('to its end')"
            p = subprocess.Popen([*me, *argv, "--", sys.executable, "-c", step], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            assert until(lambda: os.path.exists(mark)), "asleep: it starts"
            return p

        hold = None
        try:
            for argv in (["gpu", "--name", "pass-times x", "--quiet", "0"], ["run", "--slots", "1", "--kind", "test", "--name", "pace-hold"]):
                p = begun(argv, 60)
                asleep(False)
                out, err = p.communicate(timeout=60)
                assert p.returncode == playing.WOKE_RC and playing.WOKE in err and "to its end" not in out, (argv, p.returncode, out, err)
            p = begun(["gpu", "--name", "screenshots x"], 1)
            asleep(False)
            out, err = p.communicate(timeout=60)
            assert p.returncode == 0 and "to its end" in out and playing.WOKE not in err, (p.returncode, out, err)
            unlinked(mark)
            waits = subprocess.Popen([*me, "gpu", "--name", "screenshots y", "--", sys.executable, "-c", f"open({mark!r}, 'w').close()"], env=env,
                                     stderr=subprocess.PIPE, text=True)
            assert "a person plays" in waits.stderr.readline() and not os.path.exists(mark), "awake: no new run"
            asleep(True)
            waits.communicate(timeout=60)
            assert waits.returncode == 0 and os.path.exists(mark), "asleep: it goes on"
            out, err = begun(["gpu", "--name", "pass-times x"], 0.5).communicate(timeout=60)
            assert "to its end" in out and playing.WOKE not in err, "asleep to the end: kept"
            asleep(False)
            hold = subprocess.Popen([*me, "play-hold"], env=env)
            assert until(lambda: play_held(d) == 6), "awake: the hold has its six"
            asleep(True)
            assert until(lambda: play_held(d) == 0), "asleep: let go"
        finally:
            for x in (hold, game):
                if x is not None:
                    x.terminate()
                    x.wait()


def self_test_1963():
    """Every door (gpu, run --kind gpu, run --kind test, and each inside another) runs an application that asks for the front, as Godot
    does, and it gets no window, no front and no focus. Where the quiet Godot did not hold, this takes the focus for a third of a second."""
    if sys.platform != "darwin":
        return
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        godot = quiet_godot.probe(os.path.join(d, "bin"))
        env = dict(os.environ, SLOTS_DIR=os.path.join(d, "slots"), QUIET_GODOT_DIR=os.path.join(d, "quiet"), PLAYING="0", LOCAL="gpu",
                   SLOTS_GPU_POLL_S="0.02", PATH=os.path.dirname(godot) + os.pathsep + "/usr/bin:/bin")
        for k in ("GPU_HELD", "GPU_WINDOW", "GPU_AUDIO", "SLOTS_HELD", "GODOT_BIN", "QUIET_GODOT_REAL", "SLOTS_GPU_CLASS"):
            env.pop(k, None)
        me = [sys.executable, "-I", os.path.abspath(__file__)]
        doors = [["gpu", "--name", "x", "--"], ["run", "--slots", "1", "--kind", "gpu", "--name", "x", "--"],
                 ["run", "--slots", "1", "--kind", "test", "--name", "x", "--"]]
        doors.append([*doors[2], *me, *doors[1]])
        doors.append([*doors[0], *me, *doors[2]])
        for door in doors:
            # (which godot it is given, before one is run: a door left open takes no focus to be found)
            r = subprocess.run(me + door + ["sh", "-c", "command -v godot"], env=env, capture_output=True, text=True, timeout=60)
            assert os.path.realpath(r.stdout.strip()).startswith(os.path.realpath(env["QUIET_GODOT_DIR"]) + os.sep), (door, r.stdout, r.stderr[-500:])
            for cmd in (["sh", "-c", "exec godot --path x"], [godot, "--path", "x"]):
                r = subprocess.run(me + door + cmd, env=env, capture_output=True, text=True, timeout=60)
                assert r.returncode == 0 and "shown 0 active 0 key 0 " in r.stdout, (door, cmd, r.returncode, r.stdout, r.stderr[-500:])


def self_test_1590():
    """While a person plays the hold has six slots and the GPU's lock, which a copy from before 1586 finds taken; a run of
    this copy has its four; the user's GPU run goes at once; the game closed, all is let go."""
    import tempfile
    me = [sys.executable, "-I", os.path.abspath(__file__)]
    with tempfile.TemporaryDirectory() as d:
        flag = os.path.join(d, "playing")
        env = dict(os.environ, SLOTS_DIR=d, PLAYING="flag", PLAYING_FLAG=flag, PLAYING_ASKED_S="0.1", SLOTS_GPU_POLL_S="0.05",
                   SLOTS_PLAY_HOLD_POLL_S="0.1", LOCAL_SLOTS="10", SLOTS_PLAYING="4", LOCAL="only", REASON="a test", MEMORY_TELL="0",
                   MEMORY_FREE_FILE=os.path.join(d, "memory"))
        with open(os.path.join(d, "memory"), "w") as f:
            f.write("90")
        for k in ("GPU_HELD", "SLOTS_HELD", "SLOTS_USER"):
            env.pop(k, None)

        def free():
            n = 0
            for i in range(10):
                if (fd := locked(os.path.join(d, f"slot.{i}"))) is not None:
                    os.close(fd)
                    n += 1
            return n

        def gpu_free():
            if (fd := locked(os.path.join(d, "gpu.lock"))) is None:
                return False
            os.close(fd)
            return True

        def until(what, said):
            t0 = time.time()
            while not what():
                assert time.time() - t0 < 30, said
                time.sleep(0.03)
        held = [locked(os.path.join(d, f"slot.{i}")) for i in range(5, 10)]  # (runs that had begun, as the game opens)
        p = subprocess.Popen([*me, "play-hold"], env=env)
        try:
            until(lambda: os.path.exists(os.path.join(d, "play_hold.lock")), "it runs")
            open(flag, "w").close()
            until(lambda: play_held(d) == 5 and free() == 0 and not gpu_free(), "it takes what is free")
            for fd in held:
                os.close(fd)
            until(lambda: play_held(d) == 6 and free() == 4, "and the rest as it comes free, six in all")
            asked = lambda: subprocess.run([*me, "free"], env=env, capture_output=True, text=True, timeout=30)  # (Stage 1602)
            got = asked()
            assert got.returncode == 1 and got.stdout.startswith("no: a person plays"), got
            waits = subprocess.Popen([*me, "free", "--wait"], env=env, stdout=subprocess.PIPE, text=True)
            assert subprocess.run([*me, "play-hold"], env=env, timeout=30).returncode == 0, "a second one ends"
            cut = subprocess.run([*me, "run", "--slots", "5", "--kind", "build", "--name", "cut", "--", "echo", "-j", "5"], env=env,
                                 capture_output=True, text=True, timeout=60)
            assert cut.stdout.strip() == "-j 4", (cut, "its six are not counted against a run's four")
            got = subprocess.run([*me, "gpu", "--name", "the user's", "--", "echo", "ran"], env=dict(env, SLOTS_USER="1"),
                                 capture_output=True, text=True, timeout=60)
            assert got.stdout.strip() == "ran", got
            until(lambda: not gpu_free(), "the GPU held again after the user's own run")
            os.unlink(flag)
            until(lambda: free() == 10 and gpu_free() and play_held(d) == 0, "the game closed: all let go")
            assert waits.communicate(timeout=30)[0].strip() == "yes" and waits.returncode == 0, "it waited for the end"
            got = asked()
            assert p.poll() is None and (got.returncode, got.stdout.strip()) == (0, "yes"), "the hold lives on, holding nothing"
            open(flag, "w").close()
            until(lambda: free() == 4, "a second game")
        finally:
            p.terminate()
            p.wait(timeout=30)
        assert free() == 10 and gpu_free() and not Slots(d).holders(), "ended: all let go"


def self_test_1602():
    """A build begun on the slots a person's play leaves goes on wider once they stop: what it made is made once, each part is
    there at the end, and it holds what it uses; one that asked before it is not passed."""
    import shutil
    import tempfile
    if not shutil.which("ninja") or not shutil.which("cmake"):
        return
    me = [sys.executable, "-I", os.path.abspath(__file__)]
    for ahead in (False, True):
        with tempfile.TemporaryDirectory() as d:
            flag, tree = os.path.join(d, "playing"), os.path.join(d, "tree")
            os.mkdir(tree)
            parts = [f"p{i}.o" for i in range(12)]
            with open(os.path.join(tree, "build.ninja"), "w") as f:
                f.write("rule part\n  command = : -o $out ; echo $out >> made && sleep 0.5 && touch $out\n"
                        + "".join(f"build {p}: part\n" for p in parts))
            with open(os.path.join(tree, "CMakeCache.txt"), "w") as f:
                f.write(f"CMAKE_PROJECT_NAME:STATIC=t\nCMAKE_GENERATOR:INTERNAL=Ninja\nCMAKE_MAKE_PROGRAM:FILEPATH={shutil.which('ninja')}\n")
            open(flag, "w").close()
            env = dict(os.environ, SLOTS_DIR=d, PLAYING="flag", PLAYING_FLAG=flag, PLAYING_ASKED_S="0.1", LOCAL_SLOTS="10",
                       SLOTS_PLAYING="1", LOCAL="only", REASON="a test", MEMORY_TELL="0")
            for k in ("SLOTS_HELD", "SLOTS_USER", TREES_ENV):
                env.pop(k, None)
            Slots(d)
            p = subprocess.Popen([*me, "run", "--slots", "6", "--kind", "build", "--name", "b", "--build", tree, "--",
                                  "cmake", "--build", tree, "-j", "6"], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            t0 = time.time()
            while not os.path.exists(os.path.join(tree, "p0.o")) and p.poll() is None and time.time() - t0 < 30:
                time.sleep(0.03)
            if ahead:  # (one that asked before the build did, for more than play leaves)
                write_holder(os.path.join(d, "queue", f"0-{os.getpid()}.json"),
                             {"pid": os.getpid(), "name": "first", "slots": 10, "least": 10, "asked": t0 - 60})
            os.unlink(flag)
            out, err = p.communicate(timeout=60)
            assert p.returncode == 0, (out, err)
            made = open(os.path.join(tree, "made")).read().split()
            assert all(os.path.exists(os.path.join(tree, x)) for x in parts), (out, err)
            assert "starts on 1 (asked 5)" in err, err
            assert ("goes on with 5 slots (it had 1)" in err) == (not ahead), (ahead, err)
            assert len(made) <= len(parts) + (0 if ahead else 1), (made, "only what it stopped at is made again")
            assert Slots(d).free_files() == SLOTS, "all let go"


def self_test_1586():
    """While a person plays: no GPU run starts, the slots are fewer; a job's memory in the log, and one past its cap ended."""
    import tempfile
    me = [sys.executable, "-I", os.path.abspath(__file__)]
    with tempfile.TemporaryDirectory() as d:
        flag, mark = os.path.join(d, "playing"), os.path.join(d, "ran")
        env = dict(os.environ, SLOTS_DIR=d, PLAYING="flag", PLAYING_FLAG=flag, PLAYING_ASKED_S="0.1", SLOTS_GPU_POLL_S="0.05", LOCAL="")
        for k in ("GPU_HELD", "SLOTS_HELD", "SLOTS_USER"):
            env.pop(k, None)
        open(flag, "w").close()
        p = subprocess.Popen([*me, "gpu", "--name", "t", "--", "touch", mark], env=env, stderr=subprocess.PIPE, text=True)
        said = p.stderr.readline()  # (its first word is that it waits)
        assert "waiting: a person plays" in said, said
        time.sleep(0.5)
        assert p.poll() is None and not os.path.exists(mark), "a GPU run started beside a person's game"
        os.unlink(flag)
        assert p.wait(timeout=30) == 0 and os.path.exists(mark), "nor after it"
        p.stderr.close()
        # one that runs as a game opens is let finish
        p = subprocess.Popen([*me, "gpu", "--name", "t", "--", "sh", "-c", f"touch {flag}; sleep 0.5; exit 4"], env=env)
        assert p.wait(timeout=30) == 4
        rows = [json.loads(l) for l in open(os.path.join(d, "history.jsonl"))]
        assert [r["rc"] for r in rows] == [0, 4] and all("peak_gb" in r for r in rows), rows
        os.unlink(flag)
        # a job past its cap: ended, said in its log's line (MEMORY_TELL=0: a test's, not told to the ledger)
        grow = "import time; x = [bytearray(b'a1' * (1 << 20)) for _ in range(150)]; time.sleep(30)"
        got = subprocess.run([*me, "run", "--slots", "1", "--name", "grows", "--", sys.executable, "-c", grow], capture_output=True, text=True,
                             env=dict(env, SLOTS_MEMORY_MOST_GB="0.2", LOCAL_SLOTS="2", MEMORY_TELL="0"), timeout=90)
        row = json.loads(open(os.path.join(d, "history.jsonl")).read().splitlines()[-1])
        assert got.returncode == memory_cap.CAPPED and "memory cap" in got.stderr, got
        assert "memory cap" in row["memory"] and row["peak_gb"] >= 0.2 and row["rc"] == memory_cap.CAPPED, row
        # the machine short of memory: no run starts until it is not
        os.unlink(mark)
        free = os.path.join(d, "free")
        with open(free, "w") as g:
            g.write("12")
        p = subprocess.Popen([*me, "run", "--slots", "1", "--name", "t", "--", "touch", mark], env=dict(env, MEMORY_FREE_FILE=free),
                             stderr=subprocess.PIPE, text=True)
        said = p.stderr.readline()
        time.sleep(0.5)
        assert "12 % of this Mac's memory is free" in said and p.poll() is None and not os.path.exists(mark), said
        with open(free, "w") as g:
            g.write("60")
        assert p.wait(timeout=30) == 0 and os.path.exists(mark)
        p.stderr.close()
        # while a person plays: a run of five that names its jobs starts on four, though one that cannot be cut waits before it
        open(flag, "w").close()
        env5 = dict(env, LOCAL_SLOTS="10", SLOTS_QUICK="0", SLOTS_SHORT_PLACES="0", LOCAL="only", REASON="a test")
        wide = subprocess.Popen([*me, "run", "--slots", "5", "--name", "wide", "--", "true"], env=env5, stderr=subprocess.DEVNULL)
        t0 = time.time()
        while not Slots(d).queue() and time.time() - t0 < 30:
            time.sleep(0.05)
        cut = subprocess.run([*me, "run", "--slots", "5", "--kind", "build", "--name", "cut", "--", "echo", "-j", "5"], env=env5,
                             capture_output=True, text=True, timeout=60)
        assert cut.stdout.strip() == "-j 4" and wide.poll() is None, (cut, wide.poll())
        os.unlink(flag)
        assert wide.wait(timeout=60) == 0, "the game closed: it runs"
    # the slots: four of ten in all
    was, was_user, people = globals()["SLOTS"], USER, playing.people
    with tempfile.TemporaryDirectory() as d:
        try:
            globals().update(SLOTS=10, USER=False)
            playing.people = lambda: [(1, "a game")]
            one, two, three = Slots(d), Slots(d), Slots(d)
            assert one.free_count() == PLAY_SLOTS == 4 and one.try_take(3) == 3 and two.free_count() == 1
            assert two.try_take(5, 3) == 0 and two.try_take(2) == 0 and two.try_take(5, 1) == 1 and three.try_take(1) == 0
            one.release()
            assert three.try_take(6) == 0, "six slots beside another run"
            two.release()
            assert three.try_take(6) == 0 and three.try_take(5) == 0, "nor alone: four at most"
            assert one.try_take(6, 3) == 4 and two.free_count() == 0, "cut to the four"
            one.release()
            globals().update(USER=True)
            assert one.try_take(8) == 8, "the user's own run"
            one.release()
            globals().update(USER=False)
            playing.people = lambda: []
            assert one.free_count() == 10 and one.try_take(6) == 6 and two.try_take(4) == 4, "nobody plays: as before"
            one.release()
            two.release()
        finally:
            globals().update(SLOTS=was, USER=was_user)
            playing.people = people


def self_test_883():
    now = 10000.0
    h = [{"key": "k", "worktree": "w", "rc": 75, "refused": "x", "at": now - 60},
         {"key": "k", "worktree": "w", "rc": 75, "refused": "x", "at": now - 300},
         {"key": "k", "worktree": "w", "rc": 75, "refused": "x", "at": now - 900},  # (over ten minutes ago)
         {"key": "k", "worktree": "v", "rc": 75, "refused": "x", "at": now - 60},  # (another worktree's)
         {"key": "k", "worktree": "w", "rc": 0, "at": now - 30}]  # (one that ran)
    assert refused_again(h, "k", "w", now) == 2 and refused_again(h, "j", "w", now) == 0
    assert "never starts here" in plainly("t", 475.0, "test", 300.0, 0)  # (s720-alum's: refused at any wait)
    assert plainly("t", 475.0, "build", 300.0, 0) == ""  # (a build's length is a guess: its cache's hits)
    assert plainly("t", 100.0, "test", 300.0, 1) == ""
    assert "refused 3 times" in plainly("t", 100.0, "test", 300.0, 2)
    import io
    import contextlib
    err = io.StringIO()
    with contextlib.redirect_stderr(err):
        assert refuse("t", "would take", "make remote-check LTC='x'", plainly("t", 475.0, "test", 300.0, 0)) == 75
    assert "asking again does not help" in err.getvalue() and "make remote-check LTC='x'" in err.getvalue()
    assert "LOCAL=only" not in err.getvalue()


def self_test():
    # (Stage 861, docs/TDD_861_SLOTS_TEST_APART.md) the caller's ways of asking are not the tests': a train's recheck runs
    # its scripts with SLOTS_FIRST=1 (Stage 795), which let free_cores' test run take what was free (five rechecks failed
    # on it, 2026-12-22 to 23, 856's among them)
    for k in ("SLOTS_FIRST", "SLOTS_WAIT_MOST_S"):
        os.environ.pop(k, None)
    os.environ["PLAYING"] = "0"  # (Stage 1586: nor does who plays here, now, matter to them)
    self_test_1590()
    self_test_1963()
    self_test_1602()
    self_test_1797()
    self_test_1586()
    self_test_883()
    self_test_856()
    self_test_778()
    self_test_792()
    self_test_988()
    os.environ["SLOTS_SHARE"] = str(SLOTS)  # (Stage 778) the cases before it, with a run's whole width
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
    # (Stage 825) a failed test's run counts; a filtered key not seen: the binary's filtered runs
    h = [{"key": "lab_tests -tc=a*", "run_s": 4, "rc": 1}, {"key": "lab_tests -tc=b*", "run_s": 6, "rc": 0},
         {"key": "lab_tests", "run_s": 300, "rc": 0}]
    assert history_estimate(h, "lab_tests -tc=a*") == 4 and history_estimate(h, "lab_tests -tc=new*") == 5
    assert history_estimate(h, "lab_tests -x") is None
    assert short_run(2, 20) and not short_run(3, 20) and not short_run(1, 31) and not short_run(1, None)
    assert quick_run("test", 20, 1) == (QUICK > 0) and not quick_run("test", 20) and not quick_run("test", 40, 1)
    # the wait: none with enough free; else until enough holders end
    assert wait_estimate([], 4, 4, 0) == 0.0
    hs = [{"slots": 4, "started": 0, "estimate": 100}, {"slots": 4, "started": 0, "estimate": 300}]
    assert wait_estimate(hs, 2, 6, 50) == 50.0      # the first ends in 50 s: 6 free
    assert wait_estimate(hs, 0, 8, 50) == 250.0     # both: 250 s
    assert wait_estimate(hs, 0, 9, 50) == float("inf")
    over = [{"slots": 2, "started": 0, "estimate": 10}]
    assert wait_estimate(over, 0, 2, 100) == 25.0   # past its estimate: a quarter of what it ran
    # (Stage 283) estimates for runs without one: their key's past runs, else their kind's usual, else 60 s
    hist = [{"key": "gate", "kind": "gate", "run_s": 90, "rc": 0}, {"key": "x", "kind": "test", "run_s": 30, "rc": 0},
            {"key": "y", "kind": "test", "run_s": 50, "rc": 0}]
    assert typical(hist, "test") == 40 and typical(hist, "build") == 60.0
    filled = with_estimates([{"name": "gate", "kind": "gate"}, {"name": "z", "kind": "test"},
                             {"name": "w", "kind": "test", "estimate": 7}], hist)
    assert [r["estimate"] for r in filled] == [90, 40, 7], filled
    # a short run fills slots the runs ahead cannot use yet; a long one, or one without an estimate, does not
    assert backfills(30, 4, 2, [60, 200]) and not backfills(90, 4, 2, [60]) and not backfills(None, 4, 2, [60])
    assert not backfills(10, 1, 2, [60]) and backfills(10, 2, 2, [])
    assert "land 6 (about 40 s left)" in held_text([{"name": "land", "slots": 6, "started": 0, "estimate": 50}], [], 10)
    assert "(over its 5 s)" in held_text([{"name": "g", "slots": 2, "started": 0, "estimate": 5}], [], 10)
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
    free_cores_self_test()
    # (Stage 307) a run with its own bound (--most) and estimate: every slot held, a known long wait refused at once; a
    # wait of unknown length given up once it passes the bound less the run, with no grace
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, "queue"))
        os.makedirs(os.path.join(d, "holders"))
        env = dict(os.environ, SLOTS_DIR=d, SLOTS_QUICK="0")  # (Stage 825: no places beside)
        for k in ("SLOTS_HELD", "LOCAL", "SLOTS_WAIT_MOST_S"):
            env.pop(k, None)
        held = Slots(d)
        assert held.try_take(SLOTS)
        me = [sys.executable, "-I", os.path.abspath(__file__), "run", "--slots", "1", "--name", "t", "--estimate", "1"]
        t0 = time.time()
        r = subprocess.run(me + ["--most", "3", "--", "true"], env=env, capture_output=True)
        assert r.returncode == 75 and 1.5 < time.time() - t0 < 20, (r.returncode, time.time() - t0)
        json.dump({"pid": os.getpid(), "name": "big", "slots": SLOTS, "started": time.time(), "estimate": 100},
                  open(os.path.join(d, "holders", f"{os.getpid()}.json"), "w"))
        t0 = time.time()
        r = subprocess.run(me + ["--most", "50", "--", "true"], env=env, capture_output=True)
        assert r.returncode == 75 and time.time() - t0 < 5 and b"would take" in r.stderr + r.stdout, r
        held.release()
        os.unlink(os.path.join(d, "holders", f"{os.getpid()}.json"))
        assert subprocess.run(me + ["--most", "50", "--", "true"], env=env, capture_output=True).returncode == 0
        assert wait_now(1, d) == 0.0
        assert held.try_take(SLOTS)
        json.dump({"pid": os.getpid(), "name": "big", "slots": SLOTS, "started": time.time() - 10, "estimate": 100},
                  open(os.path.join(d, "holders", f"{os.getpid()}.json"), "w"))
        assert 85 < wait_now(1, d) <= 90, wait_now(1, d)   # the holder's 100 s, 10 of them run
        held.release()
        os.unlink(os.path.join(d, "holders", f"{os.getpid()}.json"))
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
    gpu_self_test()
    hold_self_test()
    # Godot outside a run's own processes: a process of its tree is not counted
    assert all(pid != os.getpid() for pid, _ in other_godots(os.getpid()))
    assert is_godot("godot --disable-vsync --path engines/godot -s tools/play.gd") and is_godot("/Applications/Godot.app/Contents/MacOS/Godot --path x")
    assert is_godot("Godot") and not is_godot("godot --headless --path engines/godot")
    # (Stage 272) a tool that names Godot or the project's folder in its line is not one
    assert not is_godot("python3 -I tools/pass_times.py --godot godot --project /x/engines/godot --play data/plays/cost.json")
    assert not is_godot("/opt/conda/bin/python3 -I /x/tools/slots.py gpu --name t -- perl -e alarm 9 /Applications/Godot.app/Contents/MacOS/Godot --path x")
    # (Stage 432) the objects held with no header: an object's alone, VALID or STALE; a deps entry with some, not
    deps = ("CMakeFiles/l.dir/a.cpp.o: #deps 0, deps mtime 1797081489174376550 (VALID)\n"
            "CMakeFiles/l.dir/b.cpp.o: #deps 12, deps mtime 1797081489175120011 (VALID)\n    ../b.cpp\n\n"
            "gen/ids.hpp: #deps 0, deps mtime 17 (VALID)\n"
            "/abs/c.cpp.o: #deps 0, deps mtime 9 (STALE)\n")
    assert no_deps(deps) == [("CMakeFiles/l.dir/a.cpp.o", 1797081489174376550), ("/abs/c.cpp.o", 9)], no_deps(deps)
    # one build a tree: held here, a second process cannot take it; a run whose parent holds it does not wait for it
    with tempfile.TemporaryDirectory() as d:
        tree = os.path.join(d, "build")
        os.makedirs(tree)
        fd = tree_lock(tree, "self-test", d)
        probe = ("import fcntl, os, sys\nfd = os.open(sys.argv[1], os.O_RDWR)\n"
                 "try:\n    fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB); print('taken')\n"
                 "except BlockingIOError:\n    print('held')\n")
        held = subprocess.run([sys.executable, "-I", "-c", probe, tree_lock_path(tree, d)], capture_output=True, text=True)
        assert held.stdout.strip() == "held" and not tree_free(tree, d), held
        assert read_json(tree_lock_path(tree, d) + ".who")["name"] == "self-test"
        saved = os.environ.get(TREES_ENV)
        os.environ[TREES_ENV] = tree_env(tree, {})[TREES_ENV]
        assert tree_lock(tree, "nested", d) is None  # (its parent's: taken again it would wait for itself)
        if saved is None:
            os.environ.pop(TREES_ENV)
        else:
            os.environ[TREES_ENV] = saved
        os.close(fd)
        free = subprocess.run([sys.executable, "-I", "-c", probe, tree_lock_path(tree, d)], capture_output=True, text=True)
        assert free.stdout.strip() == "taken" and tree_free(tree, d), free
        assert tree_env(tree, {TREES_ENV: "/x"})[TREES_ENV] == os.pathsep.join(["/x", os.path.realpath(tree)])
    # (Stage 723) away: a gate, or a run over AWAY_S, whose slots are not soon free; never a quick one, never held here
    assert goes_away("x", "", "gate", None, 30) and goes_away("x", "", "test", 61, 30)
    assert not goes_away("x", "", "test", 59, 30) and not goes_away("x", "", "test", None, 30)  # a quick check stays
    assert not goes_away("x", "", "gate", 200, AWAY_WAIT_S) and not goes_away("x", "", "gate", 200, 0)  # slots soon
    assert not goes_away(None, "", "gate", 200, 300) and not goes_away("", "", "gate", 200, 300)  # no way away
    assert not any(goes_away("x", l, "gate", 200, 300) for l in ("gpu", "only", "here"))
    self_test_away()
    print("slots: self-test ok")
    return 0


def self_test_away():
    """(Stage 723) A run with --away whose slots are full runs its away command, leaves the queue and holds no slot;
    LOCAL=here: it waits (here, given up past its bound as before)."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, SLOTS_DIR=d, LOCAL_SLOTS="2", SLOTS_QUICK="0", LOCAL="", SLOTS_HELD="")
        env.pop("SLOTS_HELD")
        for sub in ("queue", "holders"):
            os.makedirs(os.path.join(d, sub))
        holder = subprocess.Popen([sys.executable, "-I", __file__, "run", "--slots", "2", "--kind", "test", "--estimate",
                                   "120", "--name", "holder", "--", "sleep", "30"], env=env)
        try:
            for _ in range(100):  # until it holds both (of its two: this process counts its own SLOTS)
                if Slots(d).holders():
                    break
                time.sleep(0.1)
            assert Slots(d).holders()
            out = os.path.join(d, "went")
            done = subprocess.run([sys.executable, "-I", __file__, "run", "--slots", "2", "--kind", "gate", "--name",
                                   "g", "--away", f"echo away > {out}; exit 7", "--", "sh", "-c", "exit 0"],
                                  env=env, capture_output=True, text=True, timeout=60)
            assert done.returncode == 7 and open(out).read().strip() == "away", (done.returncode, done.stderr)
            assert "on GitHub's runners instead" in done.stderr and not Slots(d).queue()
            here = subprocess.run([sys.executable, "-I", __file__, "run", "--slots", "2", "--kind", "gate", "--name",
                                   "g", "--most", "3", "--away", f"echo away > {out}.2", "--", "sh", "-c", "exit 0"],
                                  env=dict(env, LOCAL="here"), capture_output=True, text=True, timeout=60)
            assert here.returncode == 75 and not os.path.exists(out + ".2"), (here.returncode, here.stderr)
        finally:
            holder.kill()
            holder.wait()


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    if argv[0] == "--self-test":
        names = sorted([ticket_name(1766500000.5, 9), ticket_name(1766500001.5, 8, train=True),
                        ticket_name(1766500002.5, 7, first=True), ticket_name(1766499999.5, 6)])
        assert [x.split("-")[-1] for x in names] == ["7", "8", "6", "9"], names  # (Stage 981) the user's, the train's, then by time
        names = sorted(names + [ticket_name(1766500009.5, 5, land=True), ticket_name(1766500003.5, 4, land=True)])
        assert [pid_of(x) for x in names] == [7, 8, 4, 5, 6, 9], names  # (Stage 1238) a land's between, the lands by time
        return self_test()
    if argv[0] == "run":
        return run(argv[1:])
    if argv[0] == "gpu":
        return gpu(argv[1:])
    if argv[0] == "free":
        return free(argv[1:])
    if argv[0] == "play-hold":
        return play_hold()
    if argv[0] == "status":
        return status()
    if argv[0] == "renew":
        return renew(argv[1:])
    if argv[0] == "holder":
        return holder_cmd(argv[1:])
    if argv[0] == "foreign":
        return foreign(argv[1:])
    if argv[0] == "report":
        return report(float(argv[1]) if len(argv) > 1 else 24.0)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
