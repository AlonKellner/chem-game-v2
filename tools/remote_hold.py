#!/usr/bin/env python3
"""Remote runs that wait on this Mac for the trains (Stage 682, docs/TDD_682_REMOTE_RUNS_GIVE_WAY.md).

GitHub gives this repository 40 Linux runners (GitHub Pro, Stage 722; 20 before) and knows no priority: a job starts about when it was asked. On 2026-12-21
remote runs held 47 % of them, the trains 19 %, and a train's job waited 17 minutes at the median. So a remote run of more
than one job is not pushed at once while a train's gate runs or waits and the remote runs have REMOTE_MOST jobs already: it
is held here, in turn, and pushed when they have room, when no train is left, or after HOLD_MOST_S.

A held run is a file (~/Library/Caches/chem-game-v2/remote/held/SHA.json) and its commit a ref of this repository
(refs/held/SHA): neither needs the session that asked. One process on the machine, the keeper, pushes them; it goes on when
the session ends and when the Mac wakes, and any `make` starts it again where it is gone (alive()).

(Stage 1884, docs/TDD_1884_GATES_BEFORE_WIDE_CHECKS.md) And while a branch's own gate waits for a runner: a wide check and a command (one job too) wait here,
GATES_MOST_S at most. A check by file or by case is pushed as before: a stage's ask wants it as much as its gate.

  remote_hold.py list            # what is held, and for what
  remote_hold.py keep            # the keeper (started by remote.py)
  remote_hold.py --self-test
"""
import fcntl
import json
import os
import subprocess
import sys
import time

if os.path.dirname(os.path.abspath(__file__)) not in sys.path:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ci  # noqa: E402
import commit_gate  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def runners_here():
    """(Stage 729) The runners GitHub gives at once, as the repository variable CI_RUNNERS says (read through the shared
    reader, cached); 20 where it is unset or GitHub does not answer."""
    import commit_gate
    if os.environ.get("CI_RUNNERS"):
        return commit_gate.runners_of(os.environ["CI_RUNNERS"])
    try:
        return commit_gate.runners_of(json.loads(ci.gh("api", f"repos/{ci.repo()}/actions/variables/CI_RUNNERS")).get("value"))
    except Exception:
        return 20


def remote_most():
    """The remote runs' jobs beside a train: the runners less a train's needs (commit_gate's: 14 of 20, 6 left; (Stage
    735) 26 of 40, 14 left)."""
    n = runners_here()
    return int(os.environ.get("REMOTE_MOST") or n - ((24 if n >= 40 else 12) + 2))


REMOTE_MOST = 6  # (of twenty runners; remote_most() says it for the runners there are, Stage 729)
# (Stage 755) 15 minutes, not 3 hours: on 12-22 twenty runs waited here 0 to 181 minutes (95 at the median) while four
# train lanes kept a train at the runners nearly all day, then went at 12:56 at once
HOLD_MOST_S = float(os.environ.get("REMOTE_HOLD_S", "900"))  # then in turn, whatever runs
RELEASE_MOST = int(os.environ.get("REMOTE_RELEASE_MOST", "16"))  # (Stage 755) jobs pushed in one look, a train or none
KEEP_POLL_S = 60
STAY = os.environ.get("REMOTE_KEEPER_STAY", "1")  # (Stage 763) 0: the keeper ends when nothing is held, as before
KEPT_S = 2 * 86400  # a file of a run gone on or dropped is kept this long (its wait reads it)


def folder():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    return os.environ.get("REMOTE_HELD_DIR") or os.path.join(base, "chem-game-v2", "remote", "held")


def path_of(sha):
    return os.path.join(folder(), sha + ".json")


def read(sha):
    try:
        return json.load(open(path_of(sha)))
    except (OSError, ValueError):
        return None


def write(e):
    os.makedirs(folder(), exist_ok=True)
    tmp = f"{path_of(e['sha'])}.{os.getpid()}.tmp"
    with open(tmp, "w") as f:
        json.dump(e, f, sort_keys=True, indent=1)
    os.replace(tmp, path_of(e["sha"]))


def entries():
    """Every held run's file, the first asked first."""
    try:
        got = [read(f[:-5]) for f in os.listdir(folder()) if f.endswith(".json")]
    except OSError:
        return []
    return sorted((e for e in got if e), key=lambda e: (e["made"], e["sha"]))


def held():
    return [e for e in entries() if e["state"] == "held"]


def jobs_asked(request, shards_most=8):
    """How many jobs REQUEST's shards are, as far as can be told before it is planned."""
    if request.get("shards"):
        return request["shards"]
    if request["kind"] == "check":
        few = any(request.get(k) for k in ("tc", "ltc", "lsf")) or 0 < request.get("entries_count", 0) <= 2
        return 1 if few else shards_most
    items = request.get("items")
    if not items:
        return 1
    return shards_most if isinstance(items, str) else min(len(items), shards_most)


def looked(api, noted):
    """What the runners do now: (the trains whose gate runs or waits, the jobs remote runs have, running or waiting). A run
    whose shards are not listed yet has the jobs NOTED ({its branch: jobs asked}) says."""
    trains, jobs, seen = [], 0, set()
    for status in ("in_progress", "queued"):
        for r in api(f"actions/workflows/preland.yml/runs?status={status}&per_page=20").get("workflow_runs", []):
            b = r.get("head_branch") or ""
            if b.startswith("land/train") and b not in trains:
                trains.append(b)
    if not trains:
        return [], 0
    for status in ("in_progress", "queued"):
        for r in api(f"actions/workflows/remote.yml/runs?status={status}&per_page=50").get("workflow_runs", []):
            if r["id"] in seen:
                continue
            seen.add(r["id"])
            js = api(f"actions/runs/{r['id']}/jobs?filter=latest&per_page=100").get("jobs", [])
            left = sum(1 for j in js if j.get("status") in ("in_progress", "queued"))
            if not any("shard" in (j.get("name") or "") for j in js):
                left = max(left, noted.get(r.get("head_branch"), 1))
            jobs += left
    return sorted(trains), jobs


TRAINS_MOST_S = 600.0  # (Stage 1379) held for a train's shards, at most


GATES_MOST_S = 900.0  # (Stage 1884) held for a branch's gate that waits, at most: then in turn, whatever waits


def gives_way(request, jobs):
    """(Stage 1884) Whether REQUEST, of JOBS jobs, is one that a branch's gate goes before: a wide check, or a command."""
    return jobs > 1 or request["kind"] != "check"


def behind_gates(waiting, now, gates):
    """(Stage 1884) (those of WAITING that may be looked at now, those that wait for a branch's gate, why): from the first one asked less than
    GATES_MOST_S ago on, where GATES of them wait for a runner. Asked before `turn`, which is as it was."""
    k = next((i for i, e in enumerate(waiting) if gates and now - e["made"] < GATES_MOST_S), len(waiting))
    return waiting[:k], waiting[k:], f"{gates} of the branches' gates wait for a runner ({GATES_MOST_S / 60:.0f} min at most, Stage 1884)"


def gates_now(api):
    """(Stage 1884) How many of the branches' gates wait for a runner; 0 where GitHub does not say (nothing waits for a guess)."""
    try:
        return commit_gate.gates_waiting(api)
    except (ci.Offline, RuntimeError, OSError, ValueError, KeyError):
        return 0


def turn(waiting, trains, jobs, now, most=REMOTE_MOST, wanted=0):
    """(how many of WAITING, in their order, go now; why the next does not). (Stage 1379) WANTED: a train's jobs wait for
    runners, or will as its build ends (commit_gate.trains_wanting): one asked less than TRAINS_MOST_S ago waits."""
    go, pushed = 0, 0
    for e in waiting:
        if wanted and now - e["made"] < TRAINS_MOST_S:
            return go, "a train's jobs wait for a runner, or will as its build ends (10 min at most, Stage 1379)"
        if trains and now - e["made"] < HOLD_MOST_S and jobs > 0 and jobs + e["jobs"] > most:
            return go, (f"{len(trains)} train{'s' if len(trains) > 1 else ''} at the runners ({', '.join(trains)}) and remote runs have "
                        f"{jobs} jobs already (at most {most} beside a train)")
        if go and pushed + e["jobs"] > RELEASE_MOST:
            # (Stage 755) never all at once: twenty runs pushed in a minute each planned one shard for their life
            return go, f"{pushed} jobs pushed this minute already (at most {RELEASE_MOST} a look): the next look"
        jobs += e["jobs"]
        pushed += e["jobs"]
        go += 1
    return go, ""


def git_dir():
    """The repository's own directory, there when the worktree that asked is gone."""
    return subprocess.run(["git", "-C", ROOT, "rev-parse", "--path-format=absolute", "--git-common-dir"], capture_output=True,
                          text=True).stdout.strip()


def push(e, repo_dir):
    """Held run E pushed: '' or what failed."""
    r = subprocess.run(["git", "--git-dir", repo_dir, "push", "-q", "origin", f"{e['sha']}:refs/heads/{e['ref']}"], capture_output=True,
                       text=True)
    return "" if r.returncode == 0 else (r.stderr.strip()[-300:] or "the push failed")


def unref(e, repo_dir):
    subprocess.run(["git", "--git-dir", repo_dir, "update-ref", "-d", f"refs/held/{e['sha']}"], capture_output=True)


def hold(entry, repo_dir=None):
    """ENTRY (ref, sha, what, made, jobs, worktree) held: its file and its commit's ref written."""
    repo_dir = repo_dir or git_dir()
    subprocess.run(["git", "--git-dir", repo_dir, "update-ref", f"refs/held/{entry['sha']}", entry["sha"]], check=True, capture_output=True)
    write({**entry, "state": "held", "why": "its turn not looked at yet"})


def drop(e, why, repo_dir=None):
    write({**e, "state": "dropped", "why": why})
    unref(e, repo_dir or git_dir())


def step(api, push_, now, unref_, say=print, noted=None):
    """One look: those whose turn it is pushed, each other's reason written. The seconds to the next look."""
    for e in entries():
        if e["state"] != "held" and now - e.get("left", e["made"]) > KEPT_S:
            os.unlink(path_of(e["sha"]))
    waiting = held()
    if not waiting:
        return 0
    try:
        trains, jobs = looked(api, noted or {e["ref"]: e["jobs"] for e in entries()})
        wanted = commit_gate.trains_wanting(api) if trains else 0
    except (ci.Offline, RuntimeError, OSError, ValueError, KeyError) as x:
        trains, jobs, wanted = ["GitHub not answering"], REMOTE_MOST, 0
        say(f"remote_hold: GitHub not asked ({str(x)[:120]})")
    waiting, behind, gates_why = behind_gates(waiting, now, gates_now(api))
    go, why = turn(waiting, trains, jobs, now, remote_most(), wanted)
    for e in waiting[:go]:
        if (read(e["sha"]) or {}).get("state") != "held":
            continue  # (dropped meanwhile)
        failed = push_(e)
        if failed and now - e["made"] < 2 * HOLD_MOST_S:
            write({**e, "why": f"its push failed, tried again: {failed}"})
            continue
        write({**e, "state": "dropped" if failed else "pushed", "left": now, "why": failed and f"lost: its push kept failing: {failed}"})
        unref_(e)
        say(f"remote_hold: {e['ref']} " + (f"lost ({failed})" if failed else f"pushed after {(now - e['made']) / 60:.0f} min"))
    for k, e in enumerate(waiting[go:]):
        write({**e, "why": why, "ahead": k})
    for k, e in enumerate(behind):
        write({**e, "why": gates_why, "ahead": len(waiting) - go + k})
    return KEEP_POLL_S if go == 0 else 2 * KEEP_POLL_S  # (a run just pushed is planned before it is counted)


def lock_path():
    return os.path.join(folder(), "keeper.lock")


def keep():
    """The keeper: one on the machine. (Stage 763) It stays up when nothing is held (a look a minute, nothing asked of
    GitHub then): while it holds the lock, a worktree on older tools never starts its own keeper with its older rules."""
    os.makedirs(folder(), exist_ok=True)
    lock = open(lock_path(), "a")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        return 0
    repo_dir, repo = git_dir(), ci.repo()
    os.chdir(folder())  # (the worktree that started it may go)
    api = lambda p: json.loads(ci.gh("api", f"repos/{repo}/{p}"))
    say = lambda line: print(f"{time.strftime('%m-%d %H:%M:%S')} {line}", flush=True)
    mine = own_text()
    while True:
        pause = step(api, lambda e: push(e, repo_dir), time.time(), lambda e: unref(e, repo_dir), say)
        if not pause and STAY != "1":
            return 0
        time.sleep(pause or KEEP_POLL_S)
        newer = newest()
        if newer and own_text(newer) != mine:
            # (Stage 755) the keeper is whichever worktree's make started it, its tools as old as that worktree's: on
            # 12-22 a keeper from tools before Stage 729 held runs beside trains to twenty runners' six jobs on forty
            say(f"remote_hold: the keeper goes on with main's {newer}")
            lock.close()
            os.execv(sys.executable, [sys.executable, "-I", newer, "keep"])


def own_text(path=None):
    """(Stage 755) A keeper's code, to tell whether main's is another."""
    try:
        with open(path or os.path.abspath(__file__)) as f:
            return f.read()
    except OSError:
        return ""


def newest():
    """(Stage 755) The main checkout's remote_hold.py (it follows main), or None."""
    common = git_dir()
    p = os.path.join(os.path.dirname(common), "tools", "remote_hold.py") if common.endswith("/.git") else ""
    return p if p and os.path.isfile(p) else None


def alive(start=True):
    """Whether a keeper runs; where none does, one is started (START): (Stage 763) whether or not a run is held, so
    the keeper on main's code is the one that runs when an older worktree holds a run."""
    if not held() and (STAY != "1" or os.environ.get("GITHUB_ACTIONS") or os.environ.get("CHEM_NO_KEEPER")):
        return True  # (Stage 763: never a keeper of its own on a runner, nor for a test)
    os.makedirs(folder(), exist_ok=True)
    with open(lock_path(), "a") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            fcntl.flock(lock, fcntl.LOCK_UN)
        except OSError:
            return True
    if start:
        with open(os.path.join(folder(), "keeper.log"), "a") as log:
            subprocess.Popen([sys.executable, "-I", newest() or os.path.abspath(__file__), "keep"], cwd=ROOT, stdout=log, stderr=log,
                             stdin=subprocess.DEVNULL, start_new_session=True)
    return False


def said(e, now=None):
    """Held run E in a line: how long, how many ahead, for what."""
    now = time.time() if now is None else now
    return (f"held on this Mac for {(now - e['made']) / 60:.0f} min, {e.get('ahead', 0)} ahead of it: {e['why']}; it goes at the latest at "
            f"{time.strftime('%H:%M', time.localtime(e['made'] + HOLD_MOST_S))}, in its turn")


def banner(worktree=None, say=print):
    """At every make in the worktree that asked: its run started, or was lost, said once."""
    worktree = worktree or os.path.basename(ROOT)
    for e in entries():
        if e.get("worktree") != worktree or e["state"] == "held" or e.get("told"):
            continue
        write({**e, "told": True})
        if e["state"] == "pushed":
            say(f"!! remote: {e['ref']} started at {time.strftime('%H:%M', time.localtime(e['left']))}, held {(e['left'] - e['made']) / 60:.0f} min "
                f"for the trains (`tools/remote.py wait {e['ref']}`)")
        elif "lost" in e["why"]:
            say(f"!! remote: {e['ref']} did not run: {e['why']}: ask it again")


def listed():
    alive()
    for e in held():
        print(f"{e['ref']} ({e['jobs']} jobs, {e.get('worktree', '?')}): {said(e)}\n    {e['what'][:150]}")
    if not held():
        print("remote_hold: nothing is held")
    return 0


def self_test():
    import tempfile
    os.environ["REMOTE_MOST"] = str(REMOTE_MOST)  # (Stage 729) twenty runners' arithmetic, whatever CI_RUNNERS says here
    e = lambda sha, made, jobs=4: {"sha": sha, "ref": f"run/stage-1/{sha}", "what": "w", "made": made, "jobs": jobs, "worktree": "stage-1"}
    # whose turn it is
    t = ["land/train"]
    a, b = e("a", 100), e("b", 200)
    assert turn([a, b], [], 30, 300) == (2, ""), "no train: every one goes"
    many = [e(str(k), 100, 8) for k in range(5)]
    assert turn(many, [], 0, 300)[0] == 2 and "16 jobs pushed" in turn(many, [], 0, 300)[1], "(Stage 755) not all at once"
    assert turn([e("big", 100, 18)], [], 0, 300)[0] == 1, "(Stage 755) one larger than a look's jobs goes alone"
    assert turn([a, b], t, 9, 300)[0] == 0 and "9 jobs" in turn([a, b], t, 9, 300)[1]
    assert turn([a, b], t, 2, 300)[0] == 1, "as many as fit beside the trains"
    assert turn([e("c", 100, 8)], t, 0, 300)[0] == 1, "a large one goes where no other remote run is"
    assert turn([a, b], t, 9, 150 + HOLD_MOST_S)[0] == 1, "held no longer than HOLD_MOST_S, in its turn"
    assert turn([a, b], t, 9, 300, most=26)[0] == 2, "(Stage 729) on forty runners, 26 beside a train"
    assert turn([a, b], t, 0, 300, wanted=1) == (0, "a train's jobs wait for a runner, or will as its build ends (10 min at most, Stage 1379)")
    assert turn([a, b], t, 0, 100 + TRAINS_MOST_S, wanted=1)[0] == 1, "(Stage 1379) ten minutes at most, each by its own time"
    assert behind_gates([a, b], 300, 2) == ([], [a, b], "2 of the branches' gates wait for a runner (15 min at most, Stage 1884)"), "a gate waits"
    assert behind_gates([a, b], 150 + GATES_MOST_S, 2)[:2] == ([a], [b]), "fifteen minutes at most, each by its own time"
    assert behind_gates([a, b], 300, 0)[:2] == ([a, b], []), "no gate waits: as before"
    assert [gives_way(r, n) for r, n in (({"kind": "check", "lsf": "a.cpp"}, 1), ({"kind": "check", "area": "lab"}, 8), ({"kind": "cmd"}, 1))] == [False, True, True]
    # how many jobs
    for request, want in [({"kind": "check", "tc": "x*"}, 1), ({"kind": "check", "area": "lab"}, 8), ({"kind": "check", "entries_count": 2}, 1),
                          ({"kind": "cmd"}, 1), ({"kind": "cmd", "items": ["a", "b"]}, 2), ({"kind": "cmd", "items": "@experiments"}, 8),
                          ({"kind": "cmd", "items": ["a", "b"], "shards": 5}, 5)]:
        assert jobs_asked(request) == want, request
    # what the runners do
    jobs = {1: [("plan", "completed"), ("shard-linux (0)", "in_progress"), ("shard-linux (1)", "queued")], 2: [("plan", "in_progress")]}

    def api(path, trains=("land/train",)):
        if "preland" in path:
            return {"workflow_runs": [{"id": 9, "head_branch": x} for x in (*trains, "land/stage-3")] if "queued" in path else []}
        if "stage.yml" in path:
            return {"workflow_runs": []}
        if "remote.yml" in path:
            return {"workflow_runs": [{"id": 1, "head_branch": "run/x/1"}, {"id": 2, "head_branch": "run/y/2"}]}
        return {"jobs": [{"name": n, "status": s} for n, s in jobs[int(path.split("/")[2])]]}
    assert looked(api, {"run/y/2": 8}) == (["land/train"], 10), looked(api, {"run/y/2": 8})
    assert looked(lambda p: api(p, ()), {}) == ([], 0)
    # the keeper's looks
    saved = os.environ.get("REMOTE_HELD_DIR")
    with tempfile.TemporaryDirectory() as d:
        os.environ["REMOTE_HELD_DIR"] = d
        try:
            for x in (a, b):
                write({**x, "state": "held", "why": "?"})
            pushed, gone = [], []
            go = lambda api_, now, fails="": step(api_, lambda x: pushed.append(x["sha"]) or fails, now, lambda x: gone.append(x["sha"]), lambda s: None)
            assert go(api, 300) == KEEP_POLL_S and not pushed and [read(x)["ahead"] for x in "ab"] == [0, 1]
            assert "10 jobs" not in said(read("a"), 300) and "3 jobs already" in said(read("a"), 300), said(read("a"), 300)

            def dead(path):
                raise ci.Offline("no answer")
            assert go(dead, 300) == KEEP_POLL_S and not pushed, "GitHub not answering: held"
            free = lambda p: api(p, ())
            assert go(free, 400, "no network") and read("a")["state"] == "held" and "tried again" in read("a")["why"] and not gone
            pushed.clear()
            assert go(free, 400) and pushed == ["a", "b"] == gone and read("a")["state"] == "pushed" and not held()
            assert go(free, 500) == 0
            write({**a, "state": "held", "why": "?"})
            go(free, a["made"] + 3 * HOLD_MOST_S, "no network")
            assert read("a")["state"] == "dropped" and "lost" in read("a")["why"], "a run that cannot be pushed is said lost"
            # (Stage 1884) a gate's job waits, no train about: held; the gate served, pushed
            stage_runs = [{"id": 3}]
            gate = lambda p: {"workflow_runs": stage_runs} if "stage.yml/runs?status=queued" in p else free(p)
            write({**b, "sha": "g", "state": "held", "why": "?"})
            pushed.clear()
            assert go(gate, b["made"] + 60) == KEEP_POLL_S and not pushed and "gates wait" in read("g")["why"]
            stage_runs.clear()
            go(gate, b["made"] + 120)
            assert pushed == ["g"]
            os.unlink(path_of("g"))
            lines = []
            banner("stage-1", lines.append)
            assert len(lines) == 2 and "lost" in lines[0] and "started" in lines[1], lines
            banner("stage-1", lines.append)
            assert len(lines) == 2, "said once"
            go(free, 10 * KEPT_S)
            assert entries() == []
        finally:
            os.environ.pop("REMOTE_HELD_DIR") if saved is None else os.environ.update(REMOTE_HELD_DIR=saved)
    print("remote_hold: self-test ok")
    return 0


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--self-test"]:
        ci.no_github()
        sys.exit(self_test())
    if a == ["keep"]:
        import memory_cap  # (Stage 1586)
        memory_cap.guard("remote_hold.py's keeper", again=[sys.executable, "-I", os.path.abspath(__file__), "keep"])
    if a in (["list"], ["keep"]):
        sys.exit(listed() if a == ["list"] else keep())
    print(__doc__)
    sys.exit(0 if a in (["--help"], ["-h"]) else 2)
