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
  ci.py trains-first N [SECONDS]
      (Stage 1013; smooth.yml, before its N walks) returns once no job of a train's gate waits for a runner, 10 minutes (or SECONDS) at
      most; main's gate holds so by itself (commit_gate.trains_first); a session's asks wait on its Mac (Stage 1331)
  ci.py early-results SHA TREE DIR
      (Stage 1010; gate.yml on land/train-moved*, before the plan) a train's tip its records moved, pushed at once:
      its early run's finished shards' results (results-TREE-full-linux-K) into DIR, merged into this run's state
  ci.py branch-states REF TREE LEVEL DIR
      (Stage 305; gate.yml on a stage's branch or its pre-land) the branch's newest runs' gate states (the artifact
      gate-state-TREE-LEVEL; a pre-land's land/stage-N also its stage-N's commit gate's) joined to this run's: the
      cache keeps a branch's small state an hour at most (GitHub's 10 GB, ccache's saves), an artifact a week
      (Stage 903) at the commit level the game's newest trains' states too
  ci.py objects-take REF SHA TREE DIR
      (Stage 543; setup-linux, every Linux build of TREE) the objects the builds most like this one used (the newest
      trains', the branch's own, a train's branches') put into the compiler cache DIR
  ci.py objects-pack REF TREE DIR OUT
      (Stage 543) what this build used of DIR since objects-take, as a tar: the artifact's name on stdout (name=...)
  ci.py compare
      (Stage 192, shadow) every pre-land's local verdict beside CI's on the same merge (tools/land.py pushes it to
      land/<branch>), and main's verification beside CI's: the log ~/Library/Caches/chem-game-v2/land/ci_shadow.jsonl
      brought up to date, its table printed; a disagreement is what Stage 193's switch waits on

  ci.py backstop-owed
      (Stage 893; verify-main.yml) true where no daily backstop of main's verification ended by itself lately: this run is one
  ci.py cancel-landed SHA
      (Stage 857; main.yml) the branch gates still waiting or running on a commit SHA (main) holds, cancelled
  ci.py waits SINCE [UNTIL]
      (Stage 682) how long the jobs asked in between waited for a runner (UTC, 2026-12-21T09:00Z), the trains' apart
  ci.py usage [--since DATE] [--json FILE]
      (Stage 275) what CI spent since DATE (default: two days ago): each workflow's runs and runner-minutes (its jobs'
      own minutes, a macOS job's apart), and the minutes spent on what nothing used: a run cancelled, a pre-land
      superseded (a newer one on its branch before it landed, or its branch never landed); per land. Finished runs'
      jobs kept in ~/Library/Caches/chem-game-v2/ci_usage/ (read once)

  ci.py left RUN
      (Stage 1458) the tests a gate's change reaches that it did not run: over its time limit, or left out by the cover
  ci.py failures RUN
      (Stage 337) what a gate's run failed on, as JSON: each tree's failed entries (its shards' results), and whether
      every failure is an entry's (only_tests) or what else failed (why); a finished run's kept in ci_failures/
  ci.py known [SHA]
      (Stage 337) main's known failures, as JSON: the entries the newest finished run of main's gate and of its
      sanitizers (main.yml, verify-main.yml) up to SHA (origin/main) failed, each with the run it first failed in, the
      commit that last passed it and the stages landed between (the train lands past them: tools/train.py)

  ci.py cost RUN
      (Stage 348) what a gate's run cost: its wall minutes and those it waited for runners on its longest path, its
      runner-minutes by part, its shards' tests and setting up, the slowest (a finished run's kept in ci_usage/)
  ci.py costs [--since DATE]
      (Stage 348) every train's run since DATE (default: two days ago) so, their medians, and what other shard counts
      would have come to

  ci.py kit-key TREE
      (Stage 384; gate.yml's build) what a tree's build is made of, as one key: git's trees of every path the build
      reads (all but KIT_FREE: tools/, docs/, the prose, .github/ but the build's own) and the runner's image
  ci.py kit-reuse TREE KEY DIR
      (Stage 384) the newest kit a run built of that key (its artifact kit-key-TREE-KEY) into DIR/kit.tgz: run=<id>,
      exit 0; none, exit 1. A tooling change gated (a train of the tooling lane, a branch's commit gate) builds nothing

  ci.py reads [MINUTES]
      (Stage 626) who on this machine asked GitHub how much in the last MINUTES (60): every question goes through one
      shared reader (gh() here): reads answered from a cache all sessions share (CI_READS_TTL_S, 20 s), GitHub's rate
      limit a backoff they all keep, the conductor's questions first (~/Library/Caches/chem-game-v2/ci_reads/)
  ci.py gh ARGS...
      (Stage 626) `gh ARGS` through the shared reader: a session's own questions to GitHub (a watch, a loop) ask here

Everything through `gh` (GitHub's command line, logged in): offline, each says so and exits 3.
"""
import calendar
import datetime
import fcntl
import glob
import hashlib
import json
import os
import re
import statistics
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def shards(plan_path, tree=None, ref=None, train=None, others=None):
    """The plan's shards with work, as the build's outputs; (Stage 391) with TREE and REF, how many run at once
    (TRAIN, OTHERS: parallel_of's, for tests)."""
    plan = json.load(open(plan_path))
    held = [i for i, s in enumerate(plan["shards"]) if s]
    out = f"shards={json.dumps(held)}\nempty={'true' if not held else 'false'}"
    if tree is not None:
        k = parallel_of(tree, ref or '', len(held), train, others)
        out += f"\nparallel={min(k, SANITIZER_MOST) if tree == 'asan' else k}"
    return out


# (Stage 391) main's sanitizer gates (verify-main's, every six hours since Stage 469, and the daily backstop) run this
# many shards at a time while a land train's gate runs or waits: an hour a shard, ten of them, they held the runners a train's shards waited for (TDD 391: 12-10 01:31, ten of verify-main's and four of main's of the
# seventeen running; 110 of the 369 minutes 63 trains' shards waited, six or more sanitizer shards running)
SANITIZER_YIELD = 3
# (Stage 1659, docs/TDD_1659_SANITIZERS_IN_24.md) and never more at once than this, however many parts they are dealt to
SANITIZER_MOST = 16
# (Stage 934, docs/TDD_934_MAIN_WITHIN_THE_HOUR.md) main's gate after a land never fewer than this: it alone surely runs
# the long entries a train leaves out, and GitHub holds it to the share it was told when its build ended. Told one (12-23
# 06:57), its 12 shards ran one after the other, two and a half hours, every later land's run waiting behind it
MAIN_LEAST = 4
# (Stage 942, docs/TDD_942_NO_GATE_IN_SINGLE_FILE.md) nor, on forty runners, any gate fewer than this (a remote run's
# REMOTE_LEAST, Stage 755): a branch's whose build ended at a busy moment ran its four one by one beside idle runners
GATE_LEAST = 3
# (Stage 642, docs/TDD_642_SANITIZERS_DUE.md) main's sanitizers finish at least this often: three shards at a time,
# an hour each, took a run 4.5 hours on 2026-12-20, and the run waiting behind it started only then (none finished in
# five). A run on main takes as many shards at once as end it within this of the last run that finished, by that
# run's own shard hours; every one where it is late already
SANITIZER_EVERY_S = float(os.environ.get("CI_SANITIZER_EVERY_S") or 4 * 3600)
SANITIZER_SHARD_S = 3600.0  # a shard's length when no finished run says
VERIFY_SHARD = "asan (full) / shard-linux"
# (Stage 524, docs/TDD_524_SANITIZERS_THREE.md) and never fewer: GitHub holds a run to the share its plan was told, and
# ten shards of 23 to 72 minutes one at a time took 7.4 hours (12-15 14:11: 13 other jobs running at that moment), main's
# failure told that late and the next check kept waiting behind it


def parallel_of(tree, ref, n, train=None, held=None, due=None):
    """How many of a gate's N shards run at once. Off a land branch, while a train's gate runs or waits (TRAIN() true):
    (Stage 408) what every other run leaves of the runners (commit_gate.share_now; HELD() the others' Linux jobs), the
    sanitizers' tree SANITIZER_YIELD (Stage 391: at most; Stage 524: at least); else every one. A train or runners that
    cannot be asked yield nothing. (Stage 934) Main's gate MAIN_LEAST at least. (Stage 642) Main's sanitizers no fewer than end them within SANITIZER_EVERY_S of
    the last that finished (DUE(): (seconds since, a shard's seconds) or None; sanitizer_share)."""
    n = max(1, n)
    if ref.startswith("refs/heads/land/"):
        return n
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import commit_gate
    api = None
    if train is None or held is None or (due is None and tree == "asan" and ref == "refs/heads/main"):
        try:
            api = commit_gate.gh_api(os.environ.get("GITHUB_REPOSITORY") or repo())
        except Exception as e:
            print(f"ci: whether a train runs could not be asked ({str(e)[:120]}): every shard at once", file=sys.stderr)
            return n
    main_gate = tree == "core" and ref == "refs/heads/main"
    if api is not None and ref == "refs/heads/main":
        commit_gate.trains_first(api, n)  # (Stage 1013)
    elif api is not None:  # (Stage 1331) a branch's gate never sleeps on a runner: a session's ask waited on its Mac
        print("ci: not held here for the trains: a session's ask waits on the Mac first, the conductor's does not wait (Stage 1331)", file=sys.stderr)
    k, why = commit_gate.share_now(n, api, own_run=os.environ.get("GITHUB_RUN_ID"),
                                   most=SANITIZER_YIELD if tree == "asan" else None, train=train, held=held,
                                   least=SANITIZER_YIELD if tree == "asan" else MAIN_LEAST if main_gate
                                   else GATE_LEAST if commit_gate.RUNNERS >= 40 else 1)
    print(f"ci: {why}", file=sys.stderr)
    if tree == "asan" and ref == "refs/heads/main" and k < n:
        try:
            last = due() if due is not None else sanitizer_due(api)
        except Exception as e:
            last, why = None, f"when main's sanitizers last finished could not be asked ({str(e)[:120]})"
        if last is not None:
            k2, why = sanitizer_share(n, k, *last)
        elif due is not None:
            k2, why = k, "main's sanitizers never finished that is seen: the share as it is"
        else:
            k2 = k
        print(f"ci: {why}", file=sys.stderr)
        k = max(k, k2)
    return k


def sanitizer_share(n, least, since_s, shard_s, every=None):
    """(Stage 642) The fewest of N shards at once, LEAST at least, that end a run within EVERY (SANITIZER_EVERY_S) of
    the last that finished SINCE_S ago, its shards SHARD_S each, in waves; all N where none does. (k, why)"""
    every = SANITIZER_EVERY_S if every is None else every
    shard_s = shard_s or SANITIZER_SHARD_S
    for k in range(max(1, least), n + 1):
        if since_s + -(-n // k) * shard_s <= every:
            return k, (f"main's sanitizers last finished {since_s / 3600:.1f} h ago, a shard {shard_s / 60:.0f} min: "
                       f"{k} of {n} at once end this run within {every / 3600:g} h of it")
    return n, (f"main's sanitizers last finished {since_s / 3600:.1f} h ago, a shard {shard_s / 60:.0f} min: "
               f"every one of {n} at once (due by {every / 3600:g} h)")


def sanitizer_due(api, now=None, runs_most=10):
    """(Stage 642) (seconds since main's sanitizers last finished, the mean of that run's shards' seconds), from
    verify-main's newest runs whose `asan (full) / verdict` passed or failed (a run that skipped them, a cancelled one:
    passed over). (Stage 853) RUNS_MOST of those that ended by themselves are looked in: the ones cancelled while they
    waited behind a run count for none (2026-12-22: 33 of them in a row hid that none had finished for 13 hours, and
    three shards were given). Cancelled ones alone: later than any time; none at all: None."""
    now = time.time() if now is None else now
    runs = api("actions/workflows/verify-main.yml/runs?status=completed&per_page=100").get("workflow_runs", [])
    for r in [r for r in runs if r.get("conclusion") in ("success", "failure")][:runs_most]:
        jobs = api(f"actions/runs/{r['id']}/jobs?per_page=100").get("jobs", [])
        verdict = next((j for j in jobs if j.get("name") == VERIFY_VERDICT and j.get("conclusion") in ("success", "failure")
                        and j.get("completed_at")), None)
        if verdict is None:
            continue
        spans = [stamp(j["completed_at"]) - stamp(j["started_at"]) for j in jobs
                 if (j.get("name") or "").startswith(VERIFY_SHARD) and j.get("conclusion") in ("success", "failure")
                 and j.get("started_at") and j.get("completed_at")]
        return now - stamp(verdict["completed_at"]), (sum(spans) / len(spans) if spans else None)
    return (float("inf"), None) if any(r.get("conclusion") == "cancelled" for r in runs) else None


# (Stage 893) verify-main's daily backstop is owed where none that ended by itself began within this: one that waits behind
# the sanitizers is replaced by a newer request (12-22 01:17's), and the run that took its place was no backstop
BACKSTOP_EVERY_S = 30 * 3600.0
BACKSTOP_JOB = "macos smoke / macos"  # (the job the backstop alone runs)


def backstop_owed(api, now=None):
    """Whether no backstop of verify-main's that passed or failed began within BACKSTOP_EVERY_S."""
    now = time.time() if now is None else now
    runs = api("actions/workflows/verify-main.yml/runs?status=completed&per_page=100").get("workflow_runs", [])
    for r in runs:
        if r.get("conclusion") not in ("success", "failure") or now - stamp(r["created_at"]) >= BACKSTOP_EVERY_S:
            continue
        jobs = api(f"actions/runs/{r['id']}/jobs?per_page=100").get("jobs", [])
        if any(j.get("name") == BACKSTOP_JOB and j.get("conclusion") in ("success", "failure") for j in jobs):
            return False
    return True


def stamp(iso):
    """GitHub's time (2026-12-20T19:14:16Z) in seconds."""
    return calendar.timegm(time.strptime(iso[:19], "%Y-%m-%dT%H:%M:%S"))


class Offline(Exception):
    pass


# (Stage 626, docs/TDD_626_ONE_CI_READER.md) every question to GitHub from this machine goes through gh() below: a
# read (gh api GET, run list, run view) is answered from one cache all sessions share while it is younger than
# CI_READS_TTL_S; GitHub's rate limit (a 403 or 429 that names it) sets a backoff all sessions keep (60 s, doubled
# to 15 minutes); near the limit (CI_READS_SOFT reads asked in the last minute) and in a backoff, a caller that is
# not the conductor is answered from the cache (however old in a backoff; no older than CI_READS_OLD_S near the limit,
# and never where it asked afresh: Stage 676), or waits, and the conductor is always asked first.
# Every question is logged (ci.py reads: who asked how much)
READS_TTL_S = float(os.environ.get("CI_READS_TTL_S", "20"))
READS_OLD_S = float(os.environ.get("CI_READS_OLD_S", "600"))  # (Stage 676) over the soft limit alone, no answer older serves
READS_SOFT = int(os.environ.get("CI_READS_SOFT", "60"))  # questions a minute from this machine before the rest wait
# (Stage 676: 30 before, met by the waits of fifteen remote runs alone, with 4,870 of the hour's 5,000 left; 60 a minute
# is 3,600 an hour, the rest the conductor's)
# (Stage 1383, docs/TDD_1383_ONE_LIMIT_ONE_WAIT.md; Watch, 2026-12-25 11:47) A wait doubles where GitHub still refuses once it is
# over, not where the conductor, which asks on in it, meets the same limit again: it met one five times in 73 s, and every session
# waited 15 min while GitHub had 4,200 questions left for the hour. An answer in a wait leaves the first wait of it at most.
BACKOFF_FIRST_S, BACKOFF_MOST_S = 60.0, 900.0
READS_KEEP_S = 7200.0  # the log and the answers kept two hours
PRIORITY = os.environ.get("CI_PRIORITY") == "1"  # the conductor's (tools/train.py conduct sets it)
_gh_run = None  # tests: a stand-in for GitHub (args -> (code, stdout, stderr))


def reads_dir():
    """The shared reader's folder (CI_READS_DIR), or None where it is off (CI_READS=0, and on GitHub's runners)."""
    if os.environ.get("CI_READS") == "0" or (os.environ.get("GITHUB_ACTIONS") and not os.environ.get("CI_READS_DIR")):
        return None
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    d = os.environ.get("CI_READS_DIR") or os.path.join(base, "chem-game-v2", "ci_reads")
    os.makedirs(d, exist_ok=True)
    return d


def is_read(args):
    """A question that changes nothing on GitHub (and so may be answered from the cache)."""
    if not args:
        return False
    if args[0] == "api":
        return not any(a in ("-X", "--method", "-f", "-F", "--field", "--raw-field", "--input") or
                       a.startswith(("-X", "--method=")) for a in args[1:])
    return tuple(args[:2]) in (("run", "list"), ("run", "view"), ("repo", "view"))


def rate_limited(err):
    return bool(re.search(r"rate limit|HTTP 429|abuse detection", err or "", re.I))


def who_asks():
    return ("conductor " if PRIORITY else "") + os.path.basename(sys.argv[0] if sys.argv and sys.argv[0] else "python")


def _reads_log(d, kind, args, now):
    line = json.dumps({"t": round(now, 1), "who": who_asks(), "kind": kind, "pid": os.getpid(),
                       "what": " ".join(args)[:160]})
    path = os.path.join(d, "reads.jsonl")
    try:
        with open(path, "a") as f:
            f.write(line + "\n")
        if os.path.getsize(path) > 4 << 20:  # kept to the last two hours
            keep = [l for l in open(path) if json.loads(l).get("t", 0) > now - READS_KEEP_S]
            with open(path + ".tmp", "w") as f:
                f.writelines(keep)
            os.replace(path + ".tmp", path)
            for name in os.listdir(d):
                if name.endswith((".answer", ".answer.lock")) and os.path.getmtime(os.path.join(d, name)) < now - READS_KEEP_S:
                    os.remove(os.path.join(d, name))
    except (OSError, ValueError):
        pass


def _asked_lately(d, now, within=60.0):
    """GitHub questions this machine asked in the last minute (the log's tail)."""
    try:
        with open(os.path.join(d, "reads.jsonl"), "rb") as f:
            f.seek(0, 2)
            f.seek(max(0, f.tell() - 65536))
            tail = f.read().decode(errors="replace").splitlines()[1:]
    except OSError:
        return 0
    n = 0
    for line in tail:
        try:
            e = json.loads(line)
        except ValueError:
            continue
        n += e.get("kind") in ("asked", "limited") and e.get("t", 0) > now - within
    return n


def _backoff(d):
    try:
        return json.load(open(os.path.join(d, "backoff.json")))
    except (OSError, ValueError):
        return {}


def _set_backoff(d, value):
    path = os.path.join(d, "backoff.json")
    try:
        with open(path + f".{os.getpid()}", "w") as f:
            json.dump(value, f)
        os.replace(path + f".{os.getpid()}", path)
    except OSError:
        pass


def no_github():
    """(Stage 626) A self-test asks GitHub nothing (it, and every tool it starts): each question is refused as offline.
    Train's self-test asked for run 5 of the repository on every run."""
    os.environ["CI_NO_GITHUB"] = "1"
    if not os.environ.get("CI_READS_DIR"):
        import tempfile
        os.environ["CI_READS_DIR"] = tempfile.mkdtemp(prefix="ci_reads.")  # nor the machine's shared reader


def _ask(args):
    if _gh_run:
        return _gh_run(args)
    if os.environ.get("CI_NO_GITHUB") == "1":
        raise Offline("a self-test: GitHub not asked (CI_NO_GITHUB)")
    try:
        done = subprocess.run(["gh", *args], cwd=ROOT, capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise Offline(str(e))
    return done.returncode, done.stdout, done.stderr


def gh(*args, fresh=False, now=time.time, sleep=time.sleep):
    """GitHub's answer to `gh ARGS` (Offline when there is none), through the shared reader (Stage 626). FRESH: a read
    asked of GitHub whatever the cache holds (a mutation always is); (Stage 676) never answered from it, in a backoff
    neither: Offline then."""
    args = list(args)
    d = reads_dir()
    read = is_read(args)
    key = None
    if d and read:
        key = os.path.join(d, hashlib.sha1("\0".join(args).encode()).hexdigest() + ".answer")
    lock = None
    try:
        if key:
            lock = open(key + ".lock", "a")
            fcntl.flock(lock, fcntl.LOCK_EX)  # one session asks; the others wait for its answer
        cached = None
        if key:
            try:
                cached = json.load(open(key))
            except (OSError, ValueError):
                cached = None
            if cached and not fresh and now() - cached["at"] < READS_TTL_S:
                _reads_log(d, "cached", args, now())
                return cached["out"]
        if d and not PRIORITY:
            waited = 0.0
            while True:
                t = now()
                off = _backoff(d).get("until", 0) > t
                busy = _asked_lately(d, t) >= READS_SOFT
                if not (off or busy):
                    break
                # an older answer serves while GitHub is spared; (Stage 676) over the soft limit alone, neither a fresh read
                # nor one ten minutes old: it waits its turn and is asked (a branch pushed minutes before was read at
                # its old tip, however long ago that was, and refused its gate)
                if cached and not fresh and (off or t - cached["at"] <= READS_OLD_S):
                    _reads_log(d, "stale", args, t)
                    return cached["out"]
                if off:
                    _reads_log(d, "refused", args, t)
                    raise Offline(f"GitHub's rate limit: every session waits until "
                                  f"{time.strftime('%H:%M:%S', time.localtime(_backoff(d)['until']))} (ci.py reads)")
                if waited >= 30:
                    break
                sleep(2)
                waited += 2
        code, out, err = _ask(args)
        t = now()
        if code != 0:
            if d and rate_limited(err):
                was = _backoff(d)
                if was.get("until", 0) > t:  # (Stage 1383) the same limit, met again by the conductor in its wait
                    step = was.get("step", BACKOFF_FIRST_S)
                else:
                    step = min(BACKOFF_MOST_S, max(BACKOFF_FIRST_S, 2 * was.get("step", 0))
                               if was.get("until", 0) > t - BACKOFF_MOST_S else BACKOFF_FIRST_S)
                _set_backoff(d, {"until": t + step, "step": step, "at": t, "who": who_asks()})
                _reads_log(d, "limited", args, t)
                if cached and not fresh:
                    return cached["out"]
            elif d:
                _reads_log(d, "asked", args, t)
            raise Offline(err.strip() or f"gh {' '.join(args)}: {code}")
        if d:
            _reads_log(d, "asked", args, t)
            was = _backoff(d)
            if was.get("until", 0) and was["until"] <= t:
                _set_backoff(d, {})
            elif was.get("until", 0) > t + BACKOFF_FIRST_S:  # (Stage 1383) GitHub answers again: the first wait at most is left
                _set_backoff(d, {**was, "until": t + BACKOFF_FIRST_S})
        if key:
            try:
                with open(key + f".{os.getpid()}", "w") as f:
                    json.dump({"at": t, "out": out}, f)
                os.replace(key + f".{os.getpid()}", key)
            except OSError:
                pass
        return out
    finally:
        if lock:
            lock.close()


def reads(minutes=60, now=None):
    """(Stage 626) who on this machine asked GitHub how much in the last MINUTES: questions asked, answered from the
    cache, served old while GitHub was spared, refused in a backoff, and the rate limit's answers."""
    d = reads_dir()
    now = time.time() if now is None else now
    if not d:
        print("ci: the shared reader is off here")
        return 0
    rows = {}
    try:
        lines = open(os.path.join(d, "reads.jsonl")).read().splitlines()
    except OSError:
        lines = []
    for line in lines:
        try:
            e = json.loads(line)
        except ValueError:
            continue
        if e.get("t", 0) < now - minutes * 60:
            continue
        r = rows.setdefault(e.get("who", "?"), {})
        r[e.get("kind")] = r.get(e.get("kind"), 0) + 1
    kinds = ("asked", "cached", "stale", "refused", "limited")
    print(f"ci reads, the last {minutes} minutes (per minute asked of GitHub: "
          f"{sum(r.get('asked', 0) + r.get('limited', 0) for r in rows.values()) / minutes:.1f})")
    print("  " + f"{'who':28}" + "".join(f"{k:>9}" for k in kinds))
    for who, r in sorted(rows.items(), key=lambda kv: -kv[1].get("asked", 0)):
        print("  " + f"{who[:28]:28}" + "".join(f"{r.get(k, 0):9}" for k in kinds))
    b = _backoff(d)
    if b.get("until", 0) > now:
        print(f"  backing off until {time.strftime('%H:%M:%S', time.localtime(b['until']))} (GitHub's rate limit)")
    return 0


_repo = []


def repo():
    """The repository's owner/name: from GITHUB_REPOSITORY or origin's address, asked of GitHub only when neither
    says (Stage 626: one question less on every read)."""
    if not _repo:
        name = os.environ.get("GITHUB_REPOSITORY", "")
        if not name:
            url = subprocess.run(["git", "remote", "get-url", "origin"], cwd=ROOT, capture_output=True,
                                 text=True).stdout.strip()
            name = repo_of_url(url)
        _repo.append(name or json.loads(gh("repo", "view", "--json", "nameWithOwner"))["nameWithOwner"])
    return _repo[0]


def repo_of_url(url):
    m = re.match(r"^(?:https://github\.com/|git@github\.com:|ssh://git@github\.com/)([^/]+/[^/]+?)(?:\.git)?/?$", url)
    return m.group(1) if m else ""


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


JOBS_KEPT = 2  # (Stage 486) the kept files' form: <id>.v2.json, {"v": 2, "jobs": [...]}, beside the older <id>.json
# (the cache is every worktree's: a tree not merged with main yet reads and writes the older one as before)


def ran(job):
    """(Stage 486, docs/TDD_486_JOBS_A_RUNNER_RAN.md) Whether a job ran on a runner. A job waiting in a concurrency
    group (main's gate behind the one before it, a remote run behind its worktree's) and replaced there is completed
    'cancelled' with a start and an end, but no runner and no step: it cost nothing. 2026-12-11 to 14 such jobs were
    35.9 of 488 runner-hours counted, most of what was called main's and remote's waste."""
    return bool(job.get("runner_id") or job.get("runner_name") or job.get("steps"))


def jobs_of(run):
    """A run's jobs as (name, minutes, mac, conclusion): a finished run's read once and kept. (Stage 388) A cancelled
    run's kept before its jobs' conclusions were (three fields) is read again: what of it was cancelled is its waste.
    (Stage 486) Only jobs a runner ran (`ran`), kept in a file of their own (JOBS_KEPT)."""
    path = os.path.join(usage_dir(), f"{run['id']}.v{JOBS_KEPT}.json")
    try:
        kept = json.load(open(path))
        if isinstance(kept, dict) and kept.get("v") == JOBS_KEPT:
            return [tuple(j) for j in kept["jobs"]]
    except (OSError, ValueError):
        pass
    jobs, page = [], 1
    while True:
        got = json.loads(gh("api", f"repos/{repo()}/actions/runs/{run['id']}/jobs?per_page=100&page={page}&filter=all"))
        for j in got.get("jobs", []):
            if j.get("started_at") and j.get("completed_at") and ran(j):
                m = max(0.0, minutes_between(j["started_at"], j["completed_at"]))
                jobs.append((j["name"], m, any("macos" in l for l in j.get("labels", [])), j.get("conclusion") or ""))
        if len(got.get("jobs", [])) < 100:
            break
        page += 1
    if run.get("status") == "completed":
        os.makedirs(usage_dir(), exist_ok=True)
        json.dump({"v": JOBS_KEPT, "jobs": jobs}, open(path, "w"))
    return jobs


# (Stage 393) the job whose conclusion is verify-main's verdict on main (a run of decide alone judges nothing)
VERIFY_VERDICT = "asan (full) / verdict"
LONG_VERDICT = "long (full) / verdict"  # (Stage 472) verify-main's run of tools/ci/main_only.txt's long entries


def cancel_landed(sha, runs=None, inside=None, cancel=None):
    """(Stage 857) The branch gates (stage.yml) that wait or run on a commit SHA (main) holds, cancelled: main's own gate
    runs the same tests after the land. A branch pushed since is on a commit main does not hold, and goes on; so does one
    whose commit is not known here. RUNS() the unfinished runs; INSIDE(commit); CANCEL(id). The branches cancelled."""
    if runs is None:
        def runs():
            return [r for state in ("queued", "in_progress", "pending") for r in json.loads(gh(
                "api", f"repos/{repo()}/actions/workflows/stage.yml/runs?status={state}&per_page=100")).get("workflow_runs", [])]
    inside = inside or (lambda c: subprocess.run(["git", "merge-base", "--is-ancestor", c, sha], cwd=ROOT,
                                                 capture_output=True).returncode == 0)
    cancel = cancel or (lambda id_: gh("run", "cancel", str(id_), "-R", repo()))
    gone = []
    for r in {r["id"]: r for r in runs()}.values():
        branch, head = r.get("head_branch") or "", r.get("head_sha") or ""
        if not re.fullmatch(r"stage-\d+\w*", branch) or not head or not inside(head):
            continue
        try:
            cancel(r["id"])
        except Exception as e:  # ended meanwhile
            print(f"ci: {branch}'s gate {r['id']} not cancelled ({str(e)[:120]})", file=sys.stderr)
            continue
        print(f"ci: {branch} landed: its gate {r['id']} cancelled (main's own runs the same tests)", file=sys.stderr)
        gone.append(branch)
    return gone


def cancel_replaced(branch, tip, asked, runs=None, cancel=None):
    """(Stage 1330) BRANCH's unfinished gates (stage.yml) on the commits ASKED, the conductor's own asking, but TIP's:
    cancelled. RUNS() the branch's newest runs; CANCEL(id). The commits whose gates were."""
    runs = runs or (lambda: json.loads(gh(
        "api", f"repos/{repo()}/actions/workflows/stage.yml/runs?branch={branch}&per_page=20")).get("workflow_runs", []))
    cancel = cancel or (lambda id_: gh("run", "cancel", str(id_), "-R", repo()))
    gone = []
    for r in runs():
        head = r.get("head_sha") or ""
        if r.get("status") == "completed" or r.get("head_branch") != branch or head == tip or head not in asked:
            continue
        try:
            cancel(r["id"])
        except Exception as e:  # ended meanwhile
            print(f"ci: {branch}'s gate {r['id']} not cancelled ({str(e)[:120]})", file=sys.stderr)
            continue
        gone.append(head)
    return gone


CACHE_KEPT_S = 3600  # (Stage 1007) an older cache stays this long beside its successor: a job may be reading it


def caches_spent(caches, now):
    """(Stage 1007) Of main's compiler CACHES (GitHub's rows) those a newer one of the same kind replaced CACHE_KEPT_S ago
    or more: a restore takes a kind's newest, so they are read no more. GitHub keeps 10 GB a repository and drops what was
    read longest ago: 3.2 GB of these were kept on 2026-12-23, and Windows', read every six hours, was not."""
    kinds = {}
    for c in caches:
        m = re.fullmatch(r"(ccache(?:-[a-z]+)+)-[0-9a-f].*", c.get("key") or "")
        if m and c.get("ref") == "refs/heads/main":
            kinds.setdefault(m.group(1), []).append(c)
    out = []
    for rows in kinds.values():
        rows.sort(key=lambda c: c["created_at"], reverse=True)
        made = iso_s(rows[0]["created_at"][:19] + "Z")  # (a cache's time has fractions)
        out += rows[1:] if now - made >= CACHE_KEPT_S else rows[2:]
    return out


def caches_trim(now=None, caches=None, delete=None):
    """(Stage 1007) caches_spent's, deleted (main.yml, after a land)."""
    if caches is None:
        caches = json.loads(gh("api", f"repos/{repo()}/actions/caches?per_page=100&key=ccache-&ref=refs/heads/main")).get("actions_caches", [])
    delete = delete or (lambda id_: gh("api", "-X", "DELETE", f"repos/{repo()}/actions/caches/{id_}"))
    gone = []
    for c in caches_spent(caches, now or time.time()):
        try:
            delete(c["id"])
            gone.append(c["key"])
        except Exception as e:  # (gone meanwhile)
            print(f"ci: cache {c['key']} not deleted ({str(e)[:120]})", file=sys.stderr)
    print(f"ci: caches-trim: {len(gone)} replaced by a newer: {', '.join(gone) or 'none'}")
    return gone


def self_test_1007():
    """(Stage 1007) The older caches of a kind go once the newest has stood an hour; kinds apart, main's alone."""
    row = lambda id_, key, at, ref="refs/heads/main": {"id": id_, "key": key, "created_at": f"2026-12-23T{at}:52.644405Z", "ref": ref}
    rows = [row(1, "ccache-linux-20261223-3", "12:00"), row(2, "ccache-linux-20261223-4", "16:20"),
            row(3, "ccache-ext-linux-20261223-4", "16:34"), row(4, "ccache-windows-51371895609-1", "17:25"),
            row(5, "ccache-windows-51300000000-1", "09:44"), row(6, "ccache-windows-51200000000-1", "03:44"),
            row(7, "ccache-linux-20261223-2", "08:00", "refs/heads/x"), row(8, "gate-state-core-full-1-1", "01:00")]
    now = iso_s("2026-12-23T18:00:00Z")
    # (Windows' newest is 35 min old: the one before it is kept yet, the third not)
    assert sorted(c["id"] for c in caches_spent(rows, now)) == [1, 6], caches_spent(rows, now)
    import contextlib
    import io
    asked = []
    with contextlib.redirect_stdout(io.StringIO()):
        assert caches_trim(now, rows, asked.append) == ["ccache-linux-20261223-3", "ccache-windows-51200000000-1"] and asked == [1, 6]


def main_red(runs=None, jobs=None):
    """(Stage 393) Whether main is red by verify-main: its newest run that judged main (its verdict job passed or
    failed; a run of `decide` alone, a cancelled one, judge nothing) failed. (red, run's id or None)."""
    if runs is None:
        runs = json.loads(gh("api", f"repos/{repo()}/actions/workflows/verify-main.yml/runs?branch=main&status=completed"
                                    "&per_page=30")).get("workflow_runs", [])
    # (the jobs read here, not jobs_of's: runs it kept before Stage 388 have no conclusions)
    jobs = jobs or (lambda run: [(j["name"], 0.0, False, j.get("conclusion") or "") for j in json.loads(gh(
        "api", f"repos/{repo()}/actions/runs/{run['id']}/jobs?per_page=100")).get("jobs", [])])
    for run in sorted(runs, key=lambda r: r.get("created_at") or "", reverse=True):
        judged = [j[3] for j in jobs(run) if j[0] in (VERIFY_VERDICT, LONG_VERDICT) and len(j) > 3
                  and j[3] in ("success", "failure")]
        if judged:  # (Stage 472) red where either judged it so: the sanitizers', or the long entries'
            return "failure" in judged, run["id"]
    return False, None


VERIFY_EVERY_S = 2 * 3600


def recheck_due(run, runs, now):
    """(Stage 787) Whether a land on a red main starts verify-main: none of its RUNS goes or waits, and RUN, which judged
    main red, began VERIFY_EVERY_S ago or more. Every land started one: 48 runs and 3,500 runner-minutes on 2026-12-22."""
    if any(r.get("status") != "completed" for r in runs):
        return False
    began = next((r.get("created_at") for r in runs if r.get("id") == run), None)
    return began is None or now - iso_s(began) >= VERIFY_EVERY_S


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
            if branch.startswith("train"):  # (Stage 361: land/train2 too, a train stacked on another, Stage 309)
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


def wasted_of(kind, jobs):
    """(Stage 388) Of a run of KIND (classify's), the runner-minutes its result bought nothing with, by its JOBS
    (jobs_of's). A cancelled run's are its cancelled jobs' alone: main's gate after a land, whose waiting sanitizers'
    job a newer land replaced (a concurrency group keeps one waiting), had run its release gate to the end, and that
    was used (11.6 runner-hours counted as waste in 14 hours, 2026-12-10). A job without its conclusion: all of it."""
    if kind == "used" or kind == "open":
        return 0.0
    if kind == "cancelled":
        return sum(j[1] for j in jobs if len(j) < 4 or j[3] in ("cancelled", ""))
    return sum(j[1] for j in jobs)


def on_main_of(ref="origin/main", held=None):
    """(Stage 298) ON_MAIN for classify: a commit main's history holds (the train's runs' commits land as main).
    (Stage 421) HELD {a train's tip (9 digits): the commit it landed as}: a train whose verdict held on a main the
    tooling lane moved (train.py's remade_on) lands as another commit, its run used all the same (held_verdicts)."""
    def ancestor(sha):
        return bool(sha) and subprocess.run(["git", "merge-base", "--is-ancestor", sha, ref], cwd=ROOT,
                                            capture_output=True).returncode == 0

    def on_main(sha):
        return ancestor(sha) or bool(sha and (held or {}).get(sha[:9]) and ancestor(held[sha[:9]]))
    return on_main


HELD = re.compile(r"train: the train ([0-9a-f]{9})'s verdict holds on main's [0-9a-f]+ as ([0-9a-f]{9})")


def held_verdicts(lines=None):
    """(Stage 421) The train log's verdicts that held on a moved main: {the train's tip: the commit it landed as}."""
    if lines is None:
        base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
            os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
        land = os.environ.get("LAND_STATE_DIR") or os.path.join(base, "chem-game-v2", "land")
        try:
            lines = open(os.path.join(land, "train.log"), errors="replace").read().splitlines()
        except OSError:
            lines = []
    return {m.group(1): m.group(2) for m in map(HELD.search, lines) if m}


def usage(since, json_out=None):
    runs = [r for r in runs_since(since) if r.get("status") == "completed"]
    lands = lands_since(since)
    use = classify(runs, lands, on_main_of(held=held_verdicts()))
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
            row[use[r["id"]]] += m if use[r["id"]] == "open" else wasted_of(use[r["id"]], jobs)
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


def waited(jobs, since, until):
    """(Stage 682) JOBS ((who, created, started or None), epochs) by who: {who: [the minutes each waited for a runner]}, those asked
    from SINCE to UNTIL; one still waiting has waited until UNTIL at least."""
    out = {}
    for who, created, started in jobs:
        if since <= created < until:
            out.setdefault(who, []).append(max(0.0, ((started or until) - created) / 60))
    return out


def waits(since, until=None):
    """(Stage 682) How long the jobs asked between SINCE and UNTIL (YYYY-MM-DDTHH:MMZ, UTC) waited for a runner, the trains'
    apart: what the hold of remote runs (tools/remote_hold.py) is judged by."""
    at = lambda t: datetime.datetime.fromisoformat(t.replace("Z", "+00:00")).timestamp()
    a, b = at(since), at(until) if until else time.time()
    jobs, minutes = [], {}
    for run in runs_since(since[:10]):
        if at(run["created_at"]) >= b or run.get("updated_at") and at(run["updated_at"]) < a:
            continue
        who = "trains" if (run.get("head_branch") or "").startswith("land/train") else run["name"]
        for j in json.loads(gh("api", f"repos/{repo()}/actions/runs/{run['id']}/jobs?per_page=100"))["jobs"]:
            if j.get("conclusion") == "skipped" or (j.get("status") == "completed" and not ran(j)):
                continue
            going = j.get("status") != "queued" and j.get("started_at")
            jobs.append((who, at(j["created_at"]), at(j["started_at"]) if going else None))
            if going:
                end = at(j["completed_at"]) if j.get("completed_at") else b
                minutes[who] = minutes.get(who, 0.0) + max(0.0, min(end, b) - max(at(j["started_at"]), a)) / 60
    print(f"{'who':14} {'jobs':>5} {'median':>7} {'p90':>6} {'most':>6}   runner-minutes ({(b - a) / 60 * 20:.0f} of twenty runners)")
    for who, w in sorted(waited(jobs, a, b).items(), key=lambda kv: -minutes.get(kv[0], 0)):
        w.sort()
        print(f"{who:14} {len(w):5d} {statistics.median(w):6.1f}m {w[int(len(w) * .9)]:5.0f}m {w[-1]:5.0f}m   {minutes.get(who, 0):.0f}")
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


JOB_KEYS = {"name", "needs", "if", "runs-on", "permissions", "environment", "concurrency", "outputs", "env", "defaults", "steps",
            "timeout-minutes", "strategy", "continue-on-error", "container", "services", "uses", "with", "secrets"}


def workflow_faults(flows):
    """(Stage 815) What GitHub would refuse in FLOWS {path: (the YAML read, its text)} that parses all the same: a job's key
    it has none of, a job that neither runs on a runner nor calls a workflow, an input read and not declared, and one given
    to a workflow of ours that does not declare it. [said]."""
    declared, out = {}, []
    for f, (y, _) in flows.items():
        on = y.get("on", y.get("true"))  # (YAML 1.1 reads the key `on` as true)
        on = on if isinstance(on, dict) else {}
        declared[f] = {k for kind in ("workflow_call", "workflow_dispatch") for k in ((on.get(kind) or {}).get("inputs") or {})}
    for f, (y, text) in flows.items():
        if "jobs" not in y:
            continue  # (an action)
        out += [f"{f}: inputs.{i} is not declared" for i in sorted(set(re.findall(r"\binputs\.([A-Za-z_][\w-]*)", "\n".join(
            re.findall(r"\$\{\{.*?\}\}", text)))) - declared[f])]
        for name, job in y["jobs"].items():
            out += [f"{f}: {name}: no job has '{k}'" for k in sorted(set(job) - JOB_KEYS)]
            if "runs-on" not in job and "uses" not in job:
                out.append(f"{f}: {name}: no runs-on")
            callee = str(job.get("uses", "")).removeprefix("./")
            if callee in declared:
                out += [f"{f}: {name}: {callee} has no input '{k}'" for k in sorted(set(job.get("with") or {}) - declared[callee])]
    return out


def self_test_1010():
    """(Stage 1010) A moved tip's run takes its early run's finished shards: the run on its train's ref under it, not one
    on another tip, and nothing off a moved ref."""
    import contextlib, io, tempfile
    api = {"branch=land/train-2&": {"workflow_runs": [{"id": 7, "head_sha": "other"}, {"id": 5, "head_sha": "early"}]},
           "compare/other...tip": {"behind_by": 3, "ahead_by": 2}, "compare/early...tip": {"behind_by": 0, "ahead_by": 1},
           "runs/5/artifacts": {"artifacts": [{"name": "results-core-full-linux-0"}, {"name": "results-core-full-linux-3"},
                                              {"name": "results-asan-full-linux-1"}, {"name": "gate-state-core-full"},
                                              {"name": "results-core-full-linux-9", "expired": True}]}}
    look = lambda path: next(v for k, v in api.items() if k in path)
    merged = []

    def fetch(run, name, d):
        os.makedirs(d, exist_ok=True)
        open(os.path.join(d, name[-1] + ".json"), "w").write("{}")
    with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
        got = early_results("tip", "core", d, "refs/heads/land/train-moved-2", look, fetch, merged.extend)
        assert got == [(5, ["results-core-full-linux-0", "results-core-full-linux-3"])], got
        assert sorted(os.path.basename(f) for f in merged) == ["0.json", "3.json"], merged
        assert early_results("tip", "core", d, "refs/heads/land/train-2", look, fetch, merged.extend) == []
    assert "land/train-moved" in TRAIN_REFS and "land/train-moved-2" in GAME_REFS
    assert objects_who("land/train-moved2") == "train"


def self_test():
    self_test_682()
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
                    srun(5, "land/stage-8", "success", "2026-12-06T11:00:00Z", "m2"),
                    srun(6, "land/train2", "success", "2026-12-06T11:10:00Z", "landed2"),
                    srun(7, "land/train2", "success", "2026-12-06T11:20:00Z", "stacked")], {},
                   lambda sha: sha in ("landed", "landed2"))
    assert use == {1: "used", 2: "superseded", 3: "used", 4: "superseded", 5: "open", 6: "used", 7: "superseded"}, use
    self_test_421()
    # (Stage 285) a train's stages from its merges since main, and each one's pre-land state joined
    assert train_stages(["Merge Stage 282: x (GAME_SPEC 0.1.0)", "Stage 282: GAME_SPEC 0.1.0", "Stage 289: main merged",
                         "Merge Stage 289: y", "Merge Stage 282: again"]) == [282, 289]
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        api = {"commits?sha=main": [], "compare": {"commits": [{"commit": {"message": "Merge Stage 7: a"}}, {"commit": {"message": "Merge Stage 8: b"}}]},
               "land/stage-7": {"workflow_runs": [{"id": 70}]}, "land/stage-8": {"workflow_runs": []},
               "branch=land/train&": {"workflow_runs": [{"id": 90, "created_at": "2026-12-08T10:00:00Z"},
                                                        {"id": 91, "created_at": "2026-12-08T08:00:00Z"}]},
               # (Stage 309) a stacked train's run, between the two
               "branch=land/train2&": {"workflow_runs": [{"id": 95, "created_at": "2026-12-08T09:00:00Z"}]},
               "branch=land/train-tools": {}, "branch=land/train-2": {}, "branch=land/train-moved": {},  # (Stage 375) the tooling lane's trains: none here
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
            got = train_states("t", "release", d, lookup, fetch, joined.append, timed=timed.append, own_ref="")
        assert got == ([7, 8], [(7, 70), ("train", 90), ("train", 95)]), got
        assert joined == [[os.path.join(d, str(n), "gate_cache.json") for n in (70, "times-77", 90, 95)]], joined
        assert timed == [[os.path.join(d, "times-77", "gate_cache.json")]], timed
    with tempfile.TemporaryDirectory() as d:  # (Stage 298) a pre-land: no stages of its own, the newest trains' states
        api = {"commits?sha=main": [], "compare": {"commits": [{"commit": {"message": "Stage 9: main merged"}}]},
               "branch=land/train&": {"workflow_runs": [{"id": 92}]}, "branch=land/train2&": {}, "branch=land/train-tools": {}, "branch=land/train-2": {}, "branch=land/train-moved": {}}
        joined = []
        with contextlib.redirect_stdout(io.StringIO()):
            got = train_states("p", "release", d, lambda path: next(v for k, v in api.items() if k in path), fetch,
                               joined.append, timed=lambda files: None, own_ref="")
        assert got == ([], [("train", 92)]) and joined == [[os.path.join(d, "92", "gate_cache.json")]], (got, joined)
    with tempfile.TemporaryDirectory() as d:  # (Stage 394) a cancelled train's kept state, the newest, taken too
        api = {"commits?sha=main": [], "compare": {"commits": [{"commit": {"message": "Stage 9: main merged"}}]},
               "branch=land/train&status=cancelled": {"workflow_runs": [{"id": 93, "created_at": "2026-12-08T12:00:00Z"}]},
               "branch=land/train&": {"workflow_runs": [{"id": 92, "created_at": "2026-12-08T10:00:00Z"}]},
               "branch=land/train2&": {}, "branch=land/train-tools": {}, "branch=land/train-2": {}, "branch=land/train-moved": {}}
        joined = []
        with contextlib.redirect_stdout(io.StringIO()):
            got = train_states("p", "release", d, lambda path: next(v for k, v in api.items() if k in path), fetch,
                               joined.append, timed=lambda files: None, own_ref="")
        assert got == ([], [("train", 93), ("train", 92)]), got
    with tempfile.TemporaryDirectory() as d:  # (Stage 467) main's full gate, nothing gated on what landed: the newest
        # six trains' states (a carried train's among them, its tip not main's), its ref's own
        trains = [{"id": 170 + k, "created_at": f"2026-12-14T1{k}:00:00Z"} for k in reversed(range(8))]  # (newest first)
        api = {"commits?sha=main": [], "compare": {"commits": []}, "branch=land/train&status=success": {"workflow_runs": trains},
               "branch=land/train&status=cancelled": {}, "branch=land/train2&": {}, "branch=land/train-tools": {}, "branch=land/train-2": {}, "branch=land/train-moved": {}}
        with contextlib.redirect_stdout(io.StringIO()):
            got = train_states("m", "release", d, lambda path: next(v for k, v in api.items() if k in path), fetch,
                               lambda files: None, recent=recent_trains("refs/heads/main"), timed=lambda files: None,
                               own_ref="")
        assert got == ([], [("train", 170 + k) for k in (7, 6, 5, 4, 3, 2)]), got
        assert recent_trains("refs/heads/land/train") == RECENT_TRAINS == 2 and recent_trains("refs/heads/main") == 6
    with tempfile.TemporaryDirectory() as d:  # (Stage 630) its own ref's run before, failed or cancelled, taken too
        api = {"commits?sha=main": [], "compare": {"commits": [{"commit": {"message": "Merge Stage 9: a"}}]},
               "branch=land/stage-9&": {"workflow_runs": []},
               "branch=land/train2&status=completed": {"workflow_runs": [{"id": 300}, {"id": 296, "conclusion": "failure"}]},
               "branch=land/train&": {"workflow_runs": [{"id": 92, "created_at": "2026-12-08T10:00:00Z"}]},
               "branch=land/train2&": {}, "branch=land/train-tools": {}, "branch=land/train-2": {}, "branch=land/train-moved": {}, "branch=stage-9&": {}}
        joined = []
        with contextlib.redirect_stdout(io.StringIO()):
            got = train_states("p", "release", d, lambda path: next(v for k, v in api.items() if k in path), fetch,
                               joined.append, timed=lambda files: None, own_ref="refs/heads/land/train2", here="300")
        assert got == ([9], [("train", 92), ("before", 296)]), got                  # this run (300) not its own before
    with tempfile.TemporaryDirectory() as d:
        with contextlib.redirect_stdout(io.StringIO()):
            got = train_states("p", "release", d, lambda path: next(v for k, v in api.items() if k in path), fetch,
                               joined.append, timed=lambda files: None, own_ref="refs/heads/stage-9", here="300")
        assert got == ([9], [("train", 92)]), got                                    # not a train's ref: none
    with tempfile.TemporaryDirectory() as d:  # (Stage 846) the stages newest on main: their own gates' passes joined, one aboard once
        msg = lambda *m: [{"commit": {"message": x}} for x in m]
        api = {"commits?sha=main": msg("Merge Stage 20: a", "Stage 20: a commit", "Merge Stage 7: aboard too", "Merge Stage 21: b", "Merge Stage 22: c",
                                       "Merge Stage 23: d", "Merge Stage 24: too old"), "compare": {"commits": msg("Merge Stage 7: a")},
               "branch=land/stage-7&": {}, "branch=stage-7&": {"workflow_runs": [{"id": 77, "conclusion": "success"}]},
               **{f"branch=stage-{n}&": {"workflow_runs": [{"id": 77, "conclusion": "success"}] if n == 20 else []} for n in (20, 21, 22, 23)},
               "branch=land/train&": {}, "branch=land/train2&": {}, "branch=land/train-tools": {}, "branch=land/train-2": {}, "branch=land/train-moved": {}}
        asked, joined = [], []

        def look(path):
            asked.append(path)
            return next(v for k, v in api.items() if k in path)
        with contextlib.redirect_stdout(io.StringIO()):
            got = train_states("p", "release", d, look, lambda run, name, out: (os.makedirs(out, exist_ok=True), open(os.path.join(out, "gate_cache.json"), "w").write("{}")),
                               joined.append, timed=lambda files: None, own_ref="")
        assert got == ([7], []) and len(joined[0]) == 2, (got, joined)
        assert [p.split("branch=stage-")[1].split("&")[0] for p in asked if "branch=stage-" in p] == ["7", "20", "21", "22", "23"], asked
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
    self_test_903()
    self_test_337()
    self_test_348()
    self_test_384()
    self_test_391()
    self_test_893()
    self_test_857()
    self_test_1007()
    self_test_642()
    self_test_393()
    self_test_486()
    self_test_543()
    self_test_996()
    self_test_626()
    self_test_1010()
    self_test_1397()
    self_test_1397_scheduled()
    print("ci: self-test ok")
    return 0


def self_test_626():
    """(Stage 626) the shared reader: a read asked once within its time-to-live, a mutation every time, GitHub's
    rate limit a backoff every caller but the conductor keeps (an old answer serving), the log's census."""
    global _gh_run, PRIORITY
    import contextlib
    import io
    import tempfile
    saved = (_gh_run, PRIORITY, os.environ.get("CI_READS_DIR"), os.environ.get("CI_READS"))
    asked, answers, clock = [], [], [1000.0]
    _gh_run = lambda args: (asked.append(args), answers.pop(0) if answers else (0, "a", ""))[1]
    now = lambda: clock[0]
    try:
        with tempfile.TemporaryDirectory() as d:
            os.environ["CI_READS_DIR"] = d
            os.environ.pop("CI_READS", None)
            PRIORITY = False
            q = ("api", "repos/o/r/actions/runs?head_sha=1")
            assert gh(*q, now=now) == "a" and gh(*q, now=now) == "a" and len(asked) == 1   # the second from the cache
            clock[0] += READS_TTL_S + 1
            assert gh(*q, now=now) == "a" and len(asked) == 2                               # past its time to live: asked
            assert gh(*q, fresh=True, now=now) == "a" and len(asked) == 3                   # fresh: asked
            for m in (("run", "cancel", "5"), ("api", "-X", "POST", "repos/o/r/x"), ("workflow", "run", "w.yml")):
                gh(*m, now=now)
                gh(*m, now=now)
            assert len(asked) == 9                                                           # a mutation every time
            assert is_read(["run", "view", "5", "--log-failed"]) and not is_read(["run", "download", "5"])
            # GitHub's rate limit: the old answer serves, and a backoff all keep
            clock[0] += READS_TTL_S + 1
            answers.append((1, "", "HTTP 403: API rate limit exceeded for user ID 1"))
            assert gh(*q, now=now) == "a" and len(asked) == 10
            b = _backoff(d)
            assert b["until"] == clock[0] + BACKOFF_FIRST_S and b["step"] == BACKOFF_FIRST_S, b
            assert gh(*q, now=now) == "a" and len(asked) == 10          # in the backoff: the old answer, GitHub spared
            try:
                gh("api", "repos/o/r/never-asked", now=now)
                assert False, "a read with no answer in a backoff is refused"
            except Offline as e:
                assert "rate limit" in str(e) and len(asked) == 10
            # (Stage 676) over the soft limit with no backoff: a young answer serves, a fresh read and an old one are asked
            with tempfile.TemporaryDirectory() as d2:
                os.environ["CI_READS_DIR"] = d2
                n = len(asked)
                assert gh(*q, now=now) == "a" and len(asked) == n + 1
                for _ in range(int(READS_SOFT)):
                    _reads_log(d2, "asked", ["api", "x"], clock[0] + READS_TTL_S)
                clock[0] += READS_TTL_S + 1
                assert gh(*q, now=now, sleep=lambda s: None) == "a" and len(asked) == n + 1
                assert gh(*q, fresh=True, now=now, sleep=lambda s: None) == "a" and len(asked) == n + 2
                clock[0] += READS_OLD_S + 1
                for _ in range(int(READS_SOFT)):
                    _reads_log(d2, "asked", ["api", "x"], clock[0])
                assert gh(*q, now=now, sleep=lambda s: None) == "a" and len(asked) == n + 3
                del asked[n:]
                clock[0] = b["at"]
                os.environ["CI_READS_DIR"] = d
            try:                                                          # (Stage 676) a fresh read in it: never an old answer
                gh(*q, fresh=True, now=now)
                assert False, "a fresh read in a backoff is refused"
            except Offline:
                assert len(asked) == 10
            PRIORITY = True                                               # the conductor is asked first
            assert gh("api", "repos/o/r/conductor", now=now) == "a" and len(asked) == 11
            PRIORITY = False
            answers.append((1, "", "HTTP 429: too many requests"))
            clock[0] += 1
            try:
                gh("api", "repos/o/r/limited-again", fresh=True, now=now, sleep=lambda s: None)
            except Offline:
                pass
            assert len(asked) == 11                                       # still backing off: not asked
            PRIORITY = True
            try:
                gh("api", "repos/o/r/limited-again", now=now)
                assert False
            except Offline:
                pass
            assert _backoff(d)["step"] == BACKOFF_FIRST_S                  # (Stage 1383) the same limit within it: not doubled
            assert _backoff(d)["until"] == clock[0] + BACKOFF_FIRST_S      # ... and waited out from here
            for _ in range(3):
                clock[0] += BACKOFF_FIRST_S + 1                            # refused once a wait was over: each doubled
                answers.append((1, "", "HTTP 429: too many requests"))
                try:
                    gh("api", "repos/o/r/limited-again", now=now)
                    assert False
                except Offline:
                    pass
                step = _backoff(d)["step"]
                clock[0] += step - BACKOFF_FIRST_S
            assert step == 8 * BACKOFF_FIRST_S, step
            clock[0] -= step - 2 * BACKOFF_FIRST_S                         # well inside the last: an answer, and a minute is left
            assert gh("api", "repos/o/r/conductor2", now=now) == "a"
            assert _backoff(d)["until"] == clock[0] + BACKOFF_FIRST_S and _backoff(d)["step"] == step, _backoff(d)
            PRIORITY = False
            clock[0] += BACKOFF_FIRST_S + 1
            assert gh("api", "repos/o/r/after", now=now) == "a"           # the backoff over: asked, and cleared
            assert _backoff(d) == {}
            # another failure is no backoff
            answers.append((1, "", "HTTP 404: Not Found"))
            try:
                gh("api", "repos/o/r/missing", now=now)
                assert False
            except Offline as e:
                assert "404" in str(e) and _backoff(d) == {}
            # near the limit: a caller that is not the conductor waits (then asks), served old where it can
            clock[0] += 120
            for i in range(READS_SOFT):
                _reads_log(d, "asked", ["api", f"x{i}"], clock[0])
            slept = []
            n = len(asked)
            gh("api", "repos/o/r/busy", now=now, sleep=slept.append)
            assert len(slept) == 15 and len(asked) == n + 1, slept     # 30 s at most, then asked
            clock[0] += READS_TTL_S + 1
            for i in range(READS_SOFT):
                _reads_log(d, "asked", ["api", f"y{i}"], clock[0])
            slept.clear()
            assert gh("api", "repos/o/r/busy", now=now, sleep=slept.append) == "a" and not slept and len(asked) == n + 1
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                reads(60, now=clock[0])
            assert "cached" in out.getvalue() and "refused" in out.getvalue(), out.getvalue()
            # off on GitHub's runners, and by CI_READS=0: asked every time
            os.environ["CI_READS"] = "0"
            assert reads_dir() is None
            n = len(asked)
            gh(*q, now=now)
            gh(*q, now=now)
            assert len(asked) == n + 2
        assert repo_of_url("https://github.com/AlonKellner/chem-game-v2.git") == "AlonKellner/chem-game-v2"
        assert repo_of_url("git@github.com:o/r.git") == "o/r" and repo_of_url("https://example.com/o/r") == ""
    finally:
        _gh_run, PRIORITY = saved[0], saved[1]
        for k, v in (("CI_READS_DIR", saved[2]), ("CI_READS", saved[3])):
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v


def self_test_421():
    """(Stage 421) A train whose verdict held on a moved main landed as another commit: its run used, not superseded."""
    held = held_verdicts(["12-12 10:29:57 train: the train 9d6355258's verdict holds on main's e7ecf153a as 73e28e6bc "
                          "(main moved by the tooling lane's 5 files alone, none the train's)",
                          "12-12 10:29:57 train: the train 73e28e6bc on main's e7ecf153a: stage-407"])
    assert held == {"9d6355258": "73e28e6bc"}, held
    head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    on_main = on_main_of("HEAD", {"9d6355258": head[:9]})
    assert on_main(head) and on_main("9d6355258" + "0" * 31) and not on_main("1" * 40), "on_main with held"
    run = {"name": "preland", "head_branch": "land/train", "conclusion": "success", "created_at": "2026-12-12T10:18:00Z",
           "id": 1, "head_sha": "9d6355258" + "0" * 31}
    assert classify([run], {}, on_main) == {1: "used"} and classify([run], {}, on_main_of("HEAD")) == {1: "superseded"}


def self_test_348():
    """(Stage 348) A run's cost from its jobs: the wait on its longest path, its parts, its shards; the report."""
    import tempfile
    def at(m, s=0):
        return f"2026-12-09T02:{m:02d}:{s:02d}Z"

    def job(name, created, started, completed, run=None, conclusion="success"):
        steps = [{"name": "run", "started_at": at(*run[0]), "completed_at": at(*run[1])}] if run else []
        return {"name": name, "created_at": at(*created), "started_at": at(*started), "completed_at": at(*completed),
                "conclusion": conclusion, "steps": steps}
    run = {"id": 1, "created_at": at(0), "updated_at": at(40), "head_sha": "a" * 40, "conclusion": "success"}
    jobs = [job("gate (full) / build-linux", (0,), (2,), (20,)),                     # 2 min waited
            job("gate (full) / godot", (1,), (1,), (15,)),                            # (beside: not on the path)
            job("gate (full) / shard-linux (0)", (20,), (30,), (39,), ((30, 30), (38, 30))),  # 10 waited
            job("gate (full) / shard-linux (1)", (20,), (21,), (27,), ((21, 30), (26, 30))),
            job("gate (full) / impact", (0,), (0,), (0,), conclusion="skipped"),
            job("gate (full) / verdict", (39,), (39,), (40,))]
    c = run_cost(run, jobs)
    assert c["wall_min"] == 40 and c["waited_min"] == 12, c                         # build's 2 and shard 0's 10
    assert c["path"] == ["gate (full) / build-linux", "gate (full) / shard-linux (0)", "gate (full) / verdict"], c
    assert c["by_kind"] == {"build": 18, "godot": 14, "shard": 15, "verdict": 1}, c
    sh = c["shards"]
    assert sh["n"] == 2 and sh["tests_min"] == 13 and sh["max_min"] == 8 and sh["slowest"] == 0, sh
    assert sh["setup_min"] == 1 and sh["waited_max_min"] == 10, sh
    said = cost_said(c)
    assert said.startswith("40 min, 12 of them waiting for runners; 48 runner-minutes: 2 shards 15") and "(0) 8.0" in said and "6.5 min a shard" in said, said
    lines = costs_report([c, dict(c, wall_min=30, waited_min=2)])
    assert lines[2].startswith("2 trains: 35 min each") and "14 min in all" in lines[2] and "the build 18 min" in lines[2], lines
    assert "past the median one 1.5 min" in lines[2], lines
    rows = shard_counts([c], counts=[1, 2, 4])
    # (tests 13 min, the slowest 8 of a mean 6.5: as uneven split anew; a minute to set up each shard)
    assert rows == [(1, 17.0, 14.0), (2, 9.0, 15.0), (4, 5.0, 17.0)], rows
    assert run_cost(run, [])["wall_min"] == 0.0 and job_kind_of("main / asan-shard (2)") == "shard"
    # the run read once and kept while finished; its jobs' pages
    with tempfile.TemporaryDirectory() as d:
        saved = globals()["repo"], globals()["usage_dir"]
        globals()["usage_dir"] = lambda: d
        globals()["repo"] = lambda: "o/r"  # (no gh asked: a runner has none logged in)
        try:
            api = {"/runs/1/jobs": {"jobs": jobs}, "/runs/1": dict(run, status="completed")}
            asked = []

            def lookup(path):
                asked.append(path)
                return next(v for k, v in api.items() if k in path)
            assert run_cost_of(1, lookup)["waited_min"] == 12 and run_cost_of(1, lookup)["wall_min"] == 40
            assert len(asked) == 2, asked
        finally:
            globals()["repo"], globals()["usage_dir"] = saved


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
        assert not got["infra"], (jobs, got)  # (an entry failed: never the runner's alone)
        assert "left" not in got, got
    # (Stage 1458) what the gate left out, from the one shard's results that say it
    api = {"runs/9/jobs": {"jobs": [job("g / shard-linux (0)", "success"), job("g / shard-linux (1)", "success")]},
           "runs/9": {"head_sha": "h", "status": "completed"}}
    got = run_failures(9, lambda p: next(v for k_, v in api.items() if p.split("?")[0].endswith(k_)),
                       fetcher([{"kind": "build-core", "ran": ["a"], "ok": ["a"], "left": {"limit": ["l"], "cover": ["z", "y"]}},
                                {"kind": "build-core", "ran": ["b"], "ok": ["b"]}]), cache=False)
    assert got["left"] == {"limit": ["l"], "cover": ["y", "z"]} and got["only_tests"] and got["unended"] == 0, got
    # (Stage 1950) gate 53285725696: failed, asked again under its number, passed: what was kept of the first attempt is not the second's
    import tempfile as tf
    with tf.TemporaryDirectory() as d:
        was, asked = globals()["failures_dir"], []
        globals()["failures_dir"] = lambda: d
        try:
            info = {"head_sha": "h", "status": "completed", "conclusion": "failure", "run_attempt": 1}
            api = {"runs/9/jobs": {"jobs": [job("g / build-linux", "failure", ["self-tests"])]}, "runs/9": info}

            def asked_of(p):
                asked.append(p)
                return next(v for k_, v in api.items() if p.split("?")[0].endswith(k_))
            first = run_failures(9, asked_of, fetcher([]))
            n = len(asked)
            assert first["conclusion"] == "failure" and run_failures(9, asked_of, fetcher([])) == first and len(asked) == n + 1, asked
            info.update(conclusion="success", run_attempt=2)
            api["runs/9/jobs"] = {"jobs": [job("g / shard-linux (0)", "success")]}
            second = run_failures(9, asked_of, fetcher([{"kind": "build-core", "ran": ["a"], "ok": ["a"], "left": {"limit": ["l"]}}]))
            assert second["conclusion"] == "success" and second["left"] == {"limit": ["l"]} and second["attempt"] == 2, second
            n = len(asked)
            assert run_failures(9, asked_of, fetcher([])) == second and len(asked) == n, "one that passed is not asked of GitHub again"

            def offline(_):
                raise Offline("down")
            info.update(conclusion="failure", run_attempt=3)
            os.remove(os.path.join(d, "9.json"))
            third = run_failures(9, asked_of, fetcher([]))
            assert run_failures(9, offline, fetcher([])) == third, "GitHub not answering: what was kept"
        finally:
            globals()["failures_dir"] = was
    # (Stage 1659) verify-main's run 52086438507: four shards out of time, one failure main knows: not a run of known failures alone
    api["runs/9/jobs"] = {"jobs": [job("g / shard-linux (0)", "failure", ["run"]), job("g / shard-linux (1)", "failure", ["run"])]}
    got = run_failures(9, lambda p: next(v for k_, v in api.items() if p.split("?")[0].endswith(k_)),
                       fetcher([{"kind": "build-asan", "ran": ["a"], "ok": [], "unended": ["c", "d"]},
                                {"kind": "build-asan", "ran": ["b"], "ok": ["b"], "unended": ["e"]}]), cache=False)
    assert got["unended"] == 3 and not got["only_tests"] and got["entries"] == {"asan": ["a"]} and "3 entries never ended" in got["why"][0], got
    # (Stage 1395) 5757f3040's run, 2026-12-25 14:07: three compile jobs refused by GitHub's rate limit, which the run goes on
    # without: nothing failed; and beside a shard's failed entries they are no failure of their own
    refused = [job(f"g / compile ({k})", "failure", ["Run python3 -I tools/split_build.py due"]) for k in (1, 2, 3)]
    for more, entries in (([job("g / shard-linux (0)", "success"), job("g / shard-linux (1)", "success")], {}),
                          ([job("g / shard-linux (0)", "failure", ["run"]), job("g / shard-linux (1)", "success")], {"core": ["b"]})):
        api = {"runs/9/jobs": {"jobs": refused + more}, "runs/9": {"head_sha": "h", "status": "completed"}}
        got = run_failures(9, lambda p: next(v for k_, v in api.items() if p.split("?")[0].endswith(k_)),
                           fetcher(shard_results if entries else [{"kind": "build-core", "ran": ["a"], "ok": ["a"]}] * 2), cache=False)
        assert got["why"] == [] and {t: v for t, v in got["entries"].items() if v} == entries and not got["infra"], got
    gate = os.path.join(ROOT, ".github", "workflows", "gate.yml")
    if os.path.exists(gate):  # (a checkout of tools/ alone has none)
        jobs_ = re.split(r"(?m)^  (?=[a-z][a-z-]*:$)", open(gate).read().split("\njobs:\n", 1)[1])
        assert {j.split(":", 1)[0] for j in jobs_ if re.search(r"(?m)^    continue-on-error: true$", j)} == MAY_FAIL
    # (Stage 415) a shard that failed making its runner ready (12-10: apt's mirror, exit 100) is the runner's; a build's
    # failure, a failed entry or a shard lost after its setup is not
    ok_results = [{"kind": "build-core", "ran": ["a"], "ok": ["a"]}]
    setup_failed = job("g / shard-linux (1)", "failure", ["Run ./.github/actions/setup-linux"])
    for jobs, results, infra in (
            ([job("g / shard-linux (0)", "success"), setup_failed,
              job("g / verdict", "failure", ["merge", "verdict"])], ok_results, True),
            ([job("g / shard-linux (0)", "success"), job("g / shard-linux (1)", "failure", ["Set up job"]),
              job("g / verdict", "failure", ["verdict"])], ok_results, True),
            ([job("g / build-linux", "failure", ["build"]), job("g / verdict", "failure", ["verdict"])], [], False),
            ([job("g / shard-linux (0)", "failure", ["run"]), setup_failed], shard_results[:1], False),
            ([job("g / shard-linux (0)", "success"), job("g / shard-linux (1)", "failure", ["the kit unpacked"])],
             ok_results, False),
            ([job("g / shard-linux (0)", "success"), setup_failed,
              job("g / shard-linux (2)", "failure", ["run"])], ok_results, False),  # (one lost its results past setup)
            ([job("g / shard-linux (0)", "success")], ok_results, False),  # (nothing failed: not a failure at all)
            # (Stage 596) 2026-12-18's run 50376051039: GitHub's network: the Godot job's download and every shard's
            # checkout failed, the rest cancelled by the train's end of the run (Stage 499), no shard left results
            ([job("g / build-linux", "success"), job("g / godot", "failure", ["Godot"]),
              job("g / shard-linux (0)", "failure", ["Run actions/checkout@v4"]),
              job("g / shard-linux (1)", "failure", ["Run actions/checkout@v4"]),
              job("g / shard-linux (2)", "cancelled", ["run"]), job("g / shard-linux (3)", "cancelled", []),
              job("g / kept", "failure", ["Run actions/checkout@v4"]), job("g / verdict", "cancelled", [])], [], True),
            ([job("g / build-linux", "failure", ["Set up job"]), job("g / verdict", "cancelled", [])], [], True),
            ([job("g / godot", "failure", ["Godot"]), job("g / build-linux", "failure", ["build"])], [], False),
            ([job("g / shard-linux (0)", "cancelled", ["run"]), job("g / verdict", "cancelled", [])], [], False),
            ([job("g / shard-linux (0)", "failure", ["Run actions/checkout@v4"]),
              job("g / shard-linux (1)", "cancelled", ["run"])], shard_results[:1], False)):  # (an entry failed)
        api = {"runs/9/jobs": {"jobs": jobs}, "runs/9": {"head_sha": "h", "status": "completed"}}
        got = run_failures(9, lambda p: next(v for k_, v in api.items() if p.split("?")[0].endswith(k_)),
                           fetcher(results), cache=False)
        assert got["infra"] == infra, (jobs, got)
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
    # (Stage 1596) lay.10, 2026-12-26: main failed it in the ordinary run and under the sanitizer: known in each
    both_fail = {"/main.yml": ("core", "2026-12-26T14:00:00Z"), "verify-main.yml": ("asan", "2026-12-26T12:28:33Z")}
    of = lambda p: next(w for w in both_fail if w in p) if "runs?" in p and "remote" not in p else None
    got = known_failures("m5", lookup=lambda p: {"workflow_runs": [{"id": of(p), "head_sha": "m5", "conclusion": "failure", "created_at": both_fail[of(p)][1]}] if of(p) else []},
                         failures=lambda run: {"entries": {both_fail[run][0]: ["lay.10"]}, "ran": {both_fail[run][0]: ["lay.10"]}},
                         ancestor=lambda a, b: True, log=lambda a, b: "", first_parent=lambda sha: set())
    assert got["lay.10"]["trees"] == ["asan", "core"] and got["lay.10"]["since_at"] == "2026-12-26T12:28:33Z", got
    # (Stage 849) 33 cancelled in a row over the failed one (verify-main.yml, 2026-12-22) hide nothing: pages as GitHub's
    lost = [{"id": 100 + i, "head_sha": "m5", "conclusion": "cancelled", "created_at": f"2026-12-09T{i % 24:02d}:00:00Z"} for i in range(33)]
    paged = lambda p: {"workflow_runs": (lost + runs["main.yml"] if "/main.yml" in p else [])[:int(re.search(r"per_page=(\d+)", p).group(1))]}
    got = known_failures("m5", lookup=paged, failures=lambda run: fails[run], ancestor=lambda a, b: True, log=lambda a, b: "",
                         first_parent=lambda sha: set())
    assert list(got) == ["r.8"] and got["r.8"]["since"] == "m3", got
    # (Stage 667) a remote run on main's own tip (its commit main's, .remote/ alone added) that failed an entry: known;
    # a branch's run is not, nor one at main's commit with more than the request; a newer run that passed it clears it
    rruns = [{"id": 31, "head_sha": "q3", "conclusion": "success", "created_at": "2026-12-08T21:00:00Z", "head_branch": "run/HEAD/q3"},
             {"id": 30, "head_sha": "q2", "conclusion": "failure", "created_at": "2026-12-08T20:00:00Z", "head_branch": "run/HEAD/q2"},
             {"id": 29, "head_sha": "b1", "conclusion": "failure", "created_at": "2026-12-08T19:30:00Z", "head_branch": "run/stage-9/b1"},
             {"id": 28, "head_sha": "q1", "conclusion": "failure", "created_at": "2026-12-08T19:00:00Z", "head_branch": "run/HEAD/q1"}]
    commits = {"q3": {"parents": [{"sha": "m5"}], "files": [{"filename": ".remote/request.json"}]},
               "q2": {"parents": [{"sha": "m5"}], "files": [{"filename": ".remote/request.json"}]},
               "b1": {"parents": [{"sha": "s9"}], "files": [{"filename": ".remote/request.json"}]},
               "q1": {"parents": [{"sha": "m4"}], "files": [{"filename": ".remote/request.json"}, {"filename": "tools/x.py"}]}}
    rfails = {31: {"entries": {}, "ran": {"core": ["c.2"]}},
              30: {"entries": {"core": ["carry_record", "c.2"]}, "ran": {"core": ["carry_record", "c.2"]}},
              29: {"entries": {"core": ["b.1"]}, "ran": {"core": ["b.1"]}},
              28: {"entries": {"core": ["d.1"]}, "ran": {"core": ["d.1"]}}}
    look = lambda p: commits[p.rsplit("/", 1)[1]] if "/commits/" in p else {"workflow_runs": rruns}
    got = remote_known("m5", "o/r", look, lambda run: rfails[run], first_parent=lambda sha: {"m5", "m4", "m3"})
    assert list(got) == ["carry_record"] and got["carry_record"]["run"] == 30 and got["carry_record"]["since"] == "m5", got
    assert got["carry_record"]["workflow"] == "remote.yml" and got["carry_record"]["stages"] == [], got
    # (Stage 678) not read is not "none": what was known before stands, and it is said
    def down(p):
        if "remote.yml" in p:
            raise OSError("limit")
        return {"workflow_runs": []}
    said_down = []
    kept_known = {"carry_record": {"workflow": "remote.yml", "since_at": "x"}, "old.1": {"workflow": "main.yml", "since_at": "x"}}
    assert remote_known("m5", "o/r", down, None, first_parent=lambda sha: set()) is None
    assert list(known_failures("m5", lookup=down, failures=lambda run: {}, say=said_down.append, before=lambda: kept_known)) == ["carry_record"]
    assert "carry_record" in said_down[0], said_down
    # (Stage 699) a remote run's failure cleared by main's newest verification past it that ran and passed it; kept where
    # that run is older than the remote run's commit, or did not run it
    def both(p):
        if "/commits/" in p:
            return commits[p.rsplit("/", 1)[1]]
        if "remote.yml" in p:
            return {"workflow_runs": rruns}
        return {"workflow_runs": [{"id": 40, "head_sha": "m6", "conclusion": "failure", "created_at": "2026-12-09T01:00:00Z"}]
                if "verify-main" in p else []}
    after = {**rfails, 40: {"entries": {"asan": ["g.1"]}, "ran": {"asan": ["carry_record", "g.1"]}}}
    later = lambda a, b: (a, b) in {("m5", "m6"), ("m6", "m6")} or a == b
    got = known_failures("m6", lookup=both, failures=lambda run: after[run], ancestor=later, first_parent=lambda sha: {"m6", "m5", "m4"})
    assert sorted(got) == ["g.1"], got
    after[40] = {"entries": {"asan": ["g.1"]}, "ran": {"asan": ["g.1"]}}
    got = known_failures("m6", lookup=both, failures=lambda run: after[run], ancestor=later, first_parent=lambda sha: {"m6", "m5", "m4"})
    assert sorted(got) == ["carry_record", "g.1"], got
    # (Stage 678) a run's commit read from this machine's git, as GitHub gives it; none that is not here
    head = git_out("rev-parse", "HEAD").strip()
    assert [p["sha"] for p in commit_here(head)["parents"]] == git_out("rev-parse", "HEAD^@").split() and commit_here("0" * 40) is None


def train_stages(messages):
    """(Stage 285) The stages a train carries, from its commits' messages since main: "Merge Stage N: ...", in order."""
    out = []
    for m in messages:
        hit = re.match(r"Merge Stage (\d+):", m or "")
        if hit and int(hit.group(1)) not in out:
            out.append(int(hit.group(1)))
    return out


LANDED_MOST = 4  # (Stage 846) the newest stages on main whose own gates' passes a land's gate starts from
RECENT_TRAINS = 2  # (Stage 298) the newest passed trains whose states a land's gate starts from
# (Stage 467) main's full gate where no run passed on what landed (a train's verdict carried over a tooling land): the
# newest six, as it waits in its queue behind main's run before it (2 hours, 2026-12-14) while other trains run
RECENT_MAIN = 6


def recent_trains(ref):
    """(Stage 467) How many of the newest trains' states a full gate on REF starts from."""
    return RECENT_MAIN if ref == "refs/heads/main" else RECENT_TRAINS


# (Stage 1010) a game train's tip its records moved, pushed at once beside its early run (tools/train.py moved_ref)
MOVED_REFS = ("land/train-moved", "land/train-moved2", "land/train-moved-2", "land/train-moved-22")  # (Stage 1347) ...-22: stacked in the second lane
TRAIN_REFS = ("land/train", "land/train2", "land/train-tools", "land/train-tools2", "land/train-2", "land/train-tools-2",
              "land/train-22", "land/train-tools-22") + MOVED_REFS  # (Stage 309) a train, and one stacked on it; (Stage 375) the tooling lane's; (Stage 743) the second lanes'


# (Stage 1397, docs/TDD_1397_FEWER_REQUESTS.md) GitHub answers the runners' token 1,000 requests an hour, the repository's
# whole; on 2026-12-25 at 14:05 they were used up and every gate failed. A train's plan asked for each train ref's newest
# runs twice, by status, and for each stage's: some 30 questions, a branch's gate 16. One page of a workflow's newest runs
# answers them; what it does not is asked as before. CI_ONE_PAGE=0: each asked alone
ONE_PAGE = 100


def newest_runs(lookup, r, workflow, query=""):
    """(Stage 1397) WORKFLOW's ONE_PAGE newest runs in one question; None where it is not had (each is then asked alone)."""
    if os.environ.get("CI_ONE_PAGE") == "0":
        return None
    try:
        got = lookup(f"repos/{r}/actions/workflows/{workflow}/runs?{query}per_page={ONE_PAGE}").get("workflow_runs")
    except Exception:
        return None
    return got or None


def trains_ran(page, refs, n):
    """(Stage 1397) PAGE's N newest runs of REFS that passed or were cancelled, newest first, or None where it holds fewer: a
    ref's older runs may be past it. What N each of every ref and status, joined and cut to N, are."""
    if page is None:
        return None
    runs = [w for w in page if w.get("id") and w.get("head_branch") in refs and w.get("conclusion") in ("success", "cancelled")]
    runs.sort(key=lambda w: w.get("created_at", ""), reverse=True)
    return runs[:n] if len(runs) >= n else None


def self_test_1397():
    """(Stage 1397) One page gives the runs the questions a ref and a status gave, over pages drawn at random; too few of them,
    or no page: None. A train's plan then asks two pages and what a stage not on them needs."""
    import random
    draw = random.Random(1397)
    refs, others = ("land/train", "land/train2"), ("land/train-tools", "land/stage-4")
    for _ in range(200):
        runs = [{"id": i, "head_branch": draw.choice(refs + others), "conclusion": draw.choice(["success", "failure", "cancelled", None]),
                 "created_at": f"2026-12-25T{i // 60:02d}:{i % 60:02d}:00Z"} for i in range(1, draw.randint(2, 40))][::-1]
        n = draw.randint(1, 6)
        alone = [w for ref in refs for c in ("success", "cancelled")
                 for w in [x for x in runs if x["head_branch"] == ref and x["conclusion"] == c][:n]]
        alone = sorted(alone, key=lambda w: w["created_at"], reverse=True)[:n]
        assert trains_ran(runs, refs, n) == (alone if len(alone) == n else None), (runs, n)
    assert trains_ran(None, refs, 1) is None

    def refuse(path):
        raise Offline("rate limit")
    assert newest_runs(refuse, "o/r", "x.yml") is None and newest_runs(lambda p: {}, "o/r", "x.yml") is None
    asked, had = [], []
    trains = [{"id": 50 - i, "head_branch": "land/train", "conclusion": "success", "created_at": f"2026-12-25T0{9 - i}:00:00Z"} for i in range(4)]

    def look(path):
        asked.append(path.split("/", 3)[3])
        if "compare/main" in path:
            return {"commits": [{"commit": {"message": f"Merge Stage {n}: x"}} for n in (7, 8, 9)]}
        if "commits?sha=main" in path:
            return []
        if "stage.yml/runs?status=completed&per_page=100" in path:
            return {"workflow_runs": [{"id": 70 + n, "head_branch": f"stage-{n}", "conclusion": "success"} for n in (7, 8)]}
        if "stage.yml/runs?branch=stage-9&" in path:
            return {"workflow_runs": [{"id": 79, "conclusion": "success"}]}
        if "preland.yml/runs?per_page=100" in path:
            return {"workflow_runs": trains}
        raise AssertionError(path)

    def fetch(run, name, d):
        os.makedirs(d, exist_ok=True)
        with open(os.path.join(d, "gate_cache.json"), "w") as f:
            f.write("{}")
        had.append(run)
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        got = train_states("t", "core", d, look, fetch, lambda files: None, recent=2, timed=lambda files: None, own_ref="")
        assert got == ([7, 8, 9], [("train", 50), ("train", 49)]) and had == [77, 78, 79, 50, 49] and len(asked) == 5, (got, had, asked)
        asked.clear()
        got = branch_states("stage-7", "core", "commit", d, lambda p: {} if "/runs?branch=stage-7&" in p else look(p), fetch, lambda files: None)
        assert got == [("a train", 50), ("a train", 49), ("a train", 48), ("a train", 47)] and len(asked) == 1, (got, asked)


def self_test_1397_scheduled():
    """(Stage 1397) GitHub refusing every request (gh prints the error's JSON, exit 1): the first step of each scheduled run,
    as its workflow has it, ends well, says go=true and writes only name=value lines."""
    import tempfile
    values = {"github.event_name": "schedule", "github.event.schedule": "0 0 * * *", "github.repository": "o/r", "github.sha": "a" * 40}
    with tempfile.TemporaryDirectory() as d:
        with open(os.path.join(d, "gh"), "w") as f:
            f.write("""#!/bin/sh
printf '{\n  "message": "API rate limit exceeded for installation."\n}\n'
exit 1
""")
        os.chmod(os.path.join(d, "gh"), 0o755)
        for name in ("platforms", "samples", "smooth", "impact"):
            text = open(os.path.join(ROOT, ".github", "workflows", name + ".yml")).read()
            step = re.search(r"      - id: d\n(?:        (?!run:).*\n)*        run: \|\n((?:          .*\n|\n)+)", text)
            assert step, f"{name}.yml: its first step not found"
            script = re.sub(r"\$\{\{ (.*?) \}\}", lambda m: values.get(m[1], "false"), step[1])
            out = os.path.join(d, name)
            got = subprocess.run(["bash", "-e", "-c", script], capture_output=True, text=True, cwd=d, timeout=60, env={
                **os.environ, "PATH": d + os.pathsep + os.environ["PATH"], "GITHUB_OUTPUT": out, "GITHUB_SHA": "a" * 40})
            lines = open(out).read().splitlines() if os.path.exists(out) else []
            assert got.returncode == 0 and "go=true" in lines and all(re.match(r"\w+=", x) for x in lines), (name, lines, got)


def train_states(sha, tree, outdir, lookup=None, fetch=None, join=None, recent=RECENT_TRAINS, timed=None, own_ref=None,
                 here=None):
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
    page = newest_runs(lookup, r, "preland.yml")  # (Stage 1397)
    for n in stages:
        runs = {"workflow_runs": [w for w in page if w.get("head_branch") == f"land/stage-{n}" and w.get("conclusion") == "success"]
                } if page else lookup(f"repos/{r}/actions/workflows/preland.yml/runs?branch=land/stage-{n}&status=success&per_page=1")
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
    # (Stage 846, docs/TDD_846_LANDED_PASSES.md) and the newest stages on main's: one landed alone is on no train, and
    # what its gate passed on main as it is now was run again by every train after it, until main's own gate ended
    try:
        on_main = train_stages([c.get("commit", {}).get("message", "") for c in lookup(f"repos/{r}/commits?sha=main&per_page=60")])
    except Offline as e:
        on_main = []
        print(f"ci: train-states: main's newest stages not read ({e})", flush=True)
    landed = [n for n in on_main if n not in stages][:LANDED_MOST]
    times = []
    gates = newest_runs(lookup, r, "stage.yml", "status=completed&") if stages or landed else None  # (Stage 1397)
    for n in stages + landed:
        own_gates = [w for w in gates or [] if w.get("head_branch") == f"stage-{n}" and w.get("conclusion") in ("success", "failure")]
        try:
            runs = {"workflow_runs": own_gates} if own_gates else lookup(f"repos/{r}/actions/workflows/stage.yml/runs?branch=stage-{n}&status=completed&per_page=3")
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
                if n in landed:
                    print(f"ci: train-states: Stage {n}, on main: its own gate's passes too (run {w['id']})", flush=True)
                break
    if times:
        timed(times)
    # (Stage 787) and its passes: a runner runs an entry alike at either level (GATE_ANY_LEVEL), so what a branch's own
    # gate passed on what the train reaches is passed. The train ran each again: some 40 minutes of runners a branch
    files += times
    # (Stage 309) a stacked train's runs (land/train2) as well: the newest RECENT of both
    # (Stage 394) and a cancelled train's (gate.yml's `kept`: what its finished shards passed)
    runs = trains_ran(page, TRAIN_REFS, recent) or []
    for ref in TRAIN_REFS if not runs else ():
        for status in ("success", "cancelled"):
            got = lookup(f"repos/{r}/actions/workflows/preland.yml/runs?branch={ref}&status={status}&per_page={recent}")
            runs += [w for w in (got.get("workflow_runs") or [])[:recent] if w.get("id")]
    runs = list({w["id"]: w for w in runs}.values())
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
    # (Stage 630) the run before this one on its own ref, whatever its verdict: a train whose tip its records made
    # again moved (tools/train.py records_only) kept its early run to its end, and its passes stand for every entry whose
    # inputs the records did not move (their keys: the map's reads, the `reads:` labels; an entry of neither, keyed by
    # its binary and all the data, runs again). 2026-12-20: 605's train ran 3,239 entries again, 25 kept
    own_ref = os.environ.get("GITHUB_REF", "") if own_ref is None else own_ref
    if own_ref.startswith("refs/heads/land/train"):
        name = own_ref[len("refs/heads/"):]
        try:
            got = lookup(f"repos/{r}/actions/workflows/preland.yml/runs?branch={name}&status=completed&per_page=3")
        except Offline as e:
            got = {}
            print(f"ci: train-states: {name}'s run before not read ({e})", flush=True)
        here = str(os.environ.get("GITHUB_RUN_ID", "") if here is None else here)
        taken = {run for _, run in found}
        for w in got.get("workflow_runs") or []:
            if not w.get("id") or str(w["id"]) == here or w["id"] in taken:
                continue
            d = os.path.join(outdir, str(w["id"]))
            try:
                fetch(w["id"], f"gate-state-{tree}-full", d)
            except Offline as e:
                print(f"ci: train-states: {name}'s run before ({w['id']}) has no state ({e})", flush=True)
                break
            path = os.path.join(d, "gate_cache.json")
            if os.path.exists(path):
                found.append(("before", w["id"]))
                files.append(path)
            break
    print(f"ci: train-states: {len(stages)} stages, {len(found)} states: "
          + ", ".join(f"Stage {n} (run {run})" if n not in ("train", "before") else
                      (f"a train (run {run})" if n == "train" else f"its ref's run before (run {run})") for n, run in found),
          flush=True)
    if files:
        join(files)
    return stages, found


# (Stage 903, docs/TDD_903_TRAINS_PASSES.md) the trains whose passes a branch's gate starts from: the newest of the game's
# lanes (a tooling train runs next to nothing, and its state holds none of what the game's passed)
GAME_REFS = ("land/train", "land/train2", "land/train-2", "land/train-22") + MOVED_REFS  # (Stage 1010) the moved tips' too
BRANCH_TRAINS = 4
BRANCH_RUNS = 3  # (Stage 305) a branch's newest finished runs looked in for its gate state


EARLY_BACK = 4  # (Stage 1010) the records' commits a moved tip is at most past its early run's


def early_results(sha, tree, outdir, ref=None, lookup=None, fetch=None, merge=None):
    """(Stage 1010) A tip its records moved (REF a moved ref, MOVED_REFS): its early run (on its train's own ref, on an
    ancestor of SHA at most EARLY_BACK commits back), and what that run's shards have finished by now
    (results-TREE-full-linux-K, each uploaded at its shard's end) merged into this run's state as the verdict merges
    them (gate_cache merge-state), so the plan leaves what they passed: [(run, [artifact])]. A shard that ends after the
    plan saves nothing. A pass is of its key: an entry whose inputs the records moved runs again."""
    ref = os.environ.get("GITHUB_REF", "") if ref is None else ref
    name = ref[len("refs/heads/"):] if ref.startswith("refs/heads/") else ref
    if name not in MOVED_REFS:
        return []
    base = name.replace("land/train-moved", "land/train", 1)
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda path: json.loads(gh("api", path)))
    fetch = fetch or (lambda run, n, d: gh("run", "download", str(run), "-R", r, "-n", n, "-D", d))

    def merge_default(files):
        sys.path.insert(0, os.path.join(ROOT, "tools"))
        import gate_cache
        return gate_cache.merge_state(files)
    merge = merge or merge_default
    try:
        runs = lookup(f"repos/{r}/actions/workflows/preland.yml/runs?branch={base}&per_page=3").get("workflow_runs") or []
    except Offline as e:
        print(f"ci: early-results: {base}'s runs not read ({e})", flush=True)
        return []
    for w in runs:
        head = w.get("head_sha")
        if not head or not w.get("id") or head == sha:
            continue
        try:
            cmp = lookup(f"repos/{r}/compare/{head}...{sha}")
        except Offline:
            continue
        if cmp.get("behind_by") != 0 or not 0 < int(cmp.get("ahead_by") or 0) <= EARLY_BACK:
            continue
        try:
            arts = lookup(f"repos/{r}/actions/runs/{w['id']}/artifacts?per_page=100").get("artifacts") or []
        except Offline as e:
            print(f"ci: early-results: run {w['id']}'s artifacts not read ({e})", flush=True)
            return []
        names = sorted(a["name"] for a in arts if str(a.get("name", "")).startswith(f"results-{tree}-full-linux-")
                       and not a.get("expired"))
        files = []
        for n in names:
            d = os.path.join(outdir, n)
            try:
                fetch(w["id"], n, d)
            except Offline as e:
                print(f"ci: early-results: {n} not had ({e})", flush=True)
                continue
            files += sorted(os.path.join(d, f) for f in os.listdir(d) if f.endswith(".json")) if os.path.isdir(d) else []
        if files:
            merge(files)  # (its 1 where an entry failed: a failure is the early run's, not this one's)
        print(f"ci: early-results: the early run {w['id']} on {head[:9]}: {len(names)} shards finished, "
              f"{len(files)} results merged", flush=True)
        return [(w["id"], names)]
    print(f"ci: early-results: no early run on {base} under {sha[:9]}", flush=True)
    return []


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
    # (Stage 903) what landed since main's gate last saved its state was run again by every branch gated on it: the trains
    # that carried it passed it at the same inputs. A pass is of its key: a train that never landed gives none wrong
    if level == "commit":
        ran = trains_ran(newest_runs(lookup, r, "preland.yml"), GAME_REFS, BRANCH_TRAINS)  # (Stage 1397)
        runs = {w["id"]: w.get("created_at", "") for w in ran or []}
        for train in GAME_REFS if not ran else ():
            for status in ("success", "cancelled"):
                try:
                    got = lookup(f"repos/{r}/actions/workflows/preland.yml/runs?branch={train}&status={status}&per_page={BRANCH_TRAINS}")
                except Offline as e:
                    print(f"ci: branch-states: {train}'s runs not read ({e})", flush=True)
                    continue
                runs.update({w["id"]: w.get("created_at", "") for w in got.get("workflow_runs") or [] if w.get("id")})
        for run in sorted(runs, key=runs.get, reverse=True)[:BRANCH_TRAINS]:
            d = os.path.join(outdir, str(run))
            try:
                fetch(run, f"gate-state-{tree}-full", d)
            except Offline:
                continue  # (one cancelled before a shard ended keeps no state)
            if os.path.exists(os.path.join(d, "gate_cache.json")):
                found.append(("a train", run))
                files.append(os.path.join(d, "gate_cache.json"))
    print(f"ci: branch-states: {len(found)} states: " + ", ".join(f"{b} (run {run})" for b, run in found), flush=True)
    if files:
        join(files)
    return found


# ------------------------------------------------------------------------------------------------ (Stage 337) failures

# a gate run whose only failures are ctest entries' fails in these jobs' steps alone (gate.yml): a shard's ctest run,
# the verdict's merge of the shards' results and the verdict itself; any other (a build, the Godot suite, goldens
# unchanged, a shard's own set-up) is not an entry's
QUICK_STEP = "the quick checks first"  # (Stage 938, gate.yml)
ENTRY_STEPS = {"build-linux": {QUICK_STEP}, "shard-linux": {"run"}, "verdict": {"merge", "verdict"}}
# (Stage 1395, docs/TDD_1395_JOBS_THAT_MAY_FAIL.md; Watch, 2026-12-25 14:08) gate.yml's jobs that may fail (continue-on-error on the
# job: the run and its verdict go on without them): no failure of a run. The self-test holds them to gate.yml
MAY_FAIL = {"compile"}
# (Stage 415) a job's steps that make a runner ready, before anything of the tree runs: a failure there (a mirror's
# empty index, a runner lost at its start) is the runner's, never the branch's (run_failures' "infra")
# (Stage 596) "Godot" is the Godot job's download of Godot (gate.yml): a runner made ready, as a checkout is
SETUP_STEPS = re.compile(r"^(Set up job|Godot|Run \./\.github/actions/(setup-linux|merge-main)|"
                         r"Run actions/(checkout|cache/restore|download-artifact|setup-[a-z]+)@v\d+)$")
KNOWN_WORKFLOWS = ("main.yml", "verify-main.yml")  # main's verification: its gate after a land, its sanitizers
KNOWN_RUNS = 15  # how far back main's runs are read to find where an entry first failed


# (Stage 384) what a tree's build does not read: a change to these alone builds the same binaries. CMake reads native/,
# data/ and bench/ (parts.json, pace.json); the Makefile and gate.yml give its flags; setup-linux its compiler; gen-cache
# its flame fields. Every other top-level path (a new one too) is the build's.
KIT_FREE_TOP = {"tools", "docs", ".github", "CHANGELOG.md", "CLAUDE.md", "GAME_SPEC.md", "README.md", ".gitattributes",
                ".gitignore", "gates.sh", "run_tests_parallel.sh",
                ".remote"}  # (Stage 789) a remote run's request: its run takes the branch gate's kit
KIT_GITHUB = (".github/actions/setup-linux", ".github/actions/gen-cache", ".github/workflows/gate.yml")
KIT_RUNS = 20  # the newest markers of a key looked at (a kit and its marker are kept 3 days, as long as each other)


def kit_key(tree, rev="HEAD", image=None, tree_of=None):
    """(Stage 384) TREE's build at REV as one key: the image (CHEM_CI_IMAGE) and git's object of every path the build
    reads. TREE_OF(rev, path) -> the object's id or "" (tests)."""
    import hashlib
    tree_of = tree_of or (lambda r, p: subprocess.run(["git", "-C", ROOT, "rev-parse", "-q", "--verify", f"{r}:{p}"],
                                                      capture_output=True, text=True).stdout.strip())
    top = tree_of(rev, "")
    names = subprocess.run(["git", "-C", ROOT, "ls-tree", "--name-only", rev], capture_output=True, text=True,
                           check=True).stdout.split() if top != "-" else []
    paths = sorted([n for n in names if n not in KIT_FREE_TOP]) + list(KIT_GITHUB)
    h = hashlib.sha1(f"{tree}\n{image if image is not None else os.environ.get('CHEM_CI_IMAGE', '')}\n".encode())
    for p in paths:
        h.update(f"{p} {tree_of(rev, p)}\n".encode())
    return h.hexdigest()[:20]


def kit_reuse(tree, key, outdir, lookup=None, fetch=None, own=None):
    """(Stage 384) The newest run's kit of TREE built of KEY (its marker artifact kit-key-TREE-KEY; the kit
    kit-TREE-<level> beside it) into OUTDIR/kit.tgz. Returns the run, or None. LOOKUP(path) -> GitHub's JSON,
    FETCH(run, name, dir) as branch_states'; OWN this run."""
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda path: json.loads(gh("api", path)))

    def fetch_default(run, name, d):
        try:
            done = subprocess.run(["gh", "run", "download", str(run), "-R", r, "-n", name, "-D", d], cwd=ROOT,
                                  capture_output=True, text=True, timeout=600)
        except (OSError, subprocess.TimeoutExpired) as e:
            raise Offline(str(e))
        if done.returncode != 0:
            raise Offline(done.stderr.strip() or "gh run download")
    fetch = fetch or fetch_default
    own = str(own if own is not None else os.environ.get("GITHUB_RUN_ID", ""))
    marks = lookup(f"repos/{r}/actions/artifacts?name=kit-key-{tree}-{key}&per_page={KIT_RUNS}").get("artifacts") or []
    runs = []
    for a in sorted(marks, key=lambda a: a.get("created_at") or "", reverse=True):
        run = (a.get("workflow_run") or {}).get("id")
        if run and not a.get("expired") and str(run) != own and run not in runs:
            runs.append(run)
    for run in runs:
        kits = [a.get("name") for a in lookup(f"repos/{r}/actions/runs/{run}/artifacts").get("artifacts", [])
                if not a.get("expired") and re.fullmatch(rf"kit-{re.escape(tree)}-\w+", a.get("name") or "")]
        if not kits:
            continue
        try:
            fetch(run, kits[0], outdir)
        except Offline as e:
            print(f"ci: kit-reuse: run {run}'s {kits[0]} not had ({e})", flush=True)
            continue
        if os.path.exists(os.path.join(outdir, "kit.tgz")):
            print(f"ci: kit-reuse: {tree} of {key}: run {run}'s {kits[0]}", flush=True)
            return run
    print(f"ci: kit-reuse: {tree} of {key}: none built ({len(runs)} runs marked)", flush=True)
    return None


# ------------------------------------------------------------------------------------------------ (Stage 543) objects

# docs/TDD_543_OBJECTS_SHARED.md. GitHub's cache gives a run its own branch's saves and main's alone, and main's
# compiler cache is saved once in four hours: after a land that changed a header of the kernel, every build of every
# branch compiled its 400 objects again until the next save, though the land's own train had them. An artifact is read
# from any branch: each build leaves the objects it used (some 190 MB), and takes those of the builds most like it.
OBJECT_TRAINS = 2   # the newest trains' (main's own builds among them): what main is now, and a train on its way
OBJECT_OWN = 2      # the branch's own newest: a remote run's holds one target's, its gate's every one
OBJECTS_SINCE = "objects.since"  # beside the cache: when this build's use of it began


def objects_who(ref):
    """Whose objects a build of REF leaves: "train" (a train's, main's), or the branch's, whichever ref it was gated
    or run by (land/stage-N, run/stage-N/SHA)."""
    if ref == "main" or ref in TRAIN_REFS:
        return "train"
    parts = [p for p in ref.split("/") if p]
    name = parts[1] if len(parts) > 1 and parts[0] in ("land", "run") else "-".join(parts)
    return re.sub(r"[^A-Za-z0-9._-]", "-", name) or "branch"


def objects_wanted(ref, tree, stages=()):
    """[(artifact name, how many)] a build of REF takes: the trains', its own branch's, a train's STAGES' newest."""
    who = objects_who(ref)
    out = [(f"objects-{tree}-train", OBJECT_TRAINS)]
    if who != "train":
        out.append((f"objects-{tree}-{who}", OBJECT_OWN))
    return out + [(f"objects-{tree}-stage-{n}", 1) for n in stages]


OBJECT_LOOKED = 30  # (Stage 996) the trains' newest builds the nearest are chosen of


def sources_weight(files):
    """(Stage 996) What compiling anew for FILES may cost, as a number: a header, or the species' lists every source of
    them is made from, as twenty sources."""
    return sum(20 if f.endswith((".hpp", ".h", ".inc")) or f in ("data/species.json", "data/reactions.json") else 1
               for f, _ in files if f.startswith("native/") or f.endswith(".json"))


def nearest_builds(mine, trees, most):
    """(Stage 996) Of TREES ([(run, {(file, blob)} or None)], the newest first) the MOST a build of the files MINE takes the
    objects of: the one most like it, then each time the one that holds most of what those taken do not; the newer of two
    alike. The two newest were taken: on 2026-12-23 a train built for 25 minutes beside its own twin's objects, two files
    apart, a tooling train's newer by minutes."""
    known, taken, left = [(k, run, t) for k, (run, t) in enumerate(trees) if t], [], set(mine)
    while known and len(taken) < most:
        best = min(known, key=lambda c: (sources_weight(left - c[2]), sources_weight(mine ^ c[2]), c[0]))
        known.remove(best)
        taken.append(best[1])
        left -= best[2]
    return taken + [run for run, t in trees if run not in taken][:most - len(taken)]


def trees_of(shas, url=None):
    """(Stage 996) {sha: {(file, blob)}} of native/ and data/ at each of SHAS, their file lists alone fetched (no contents)
    into a repository of its own, thrown away; one that cannot be had is left out."""
    import tempfile
    url = url or f"https://github.com/{os.environ.get('GITHUB_REPOSITORY') or repo()}"
    out = {}
    with tempfile.TemporaryDirectory() as d:
        def git(*args):
            return subprocess.run(["git", "-C", d, *args], capture_output=True, text=True, timeout=60,
                                  env=dict(os.environ, GIT_TERMINAL_PROMPT="0"))
        try:
            git("init", "-q", "--bare", ".")
            get = ("fetch", "-q", "--depth=1", "--filter=blob:none", url)
            if git(*get, *shas).returncode != 0:  # (one gone refuses them all)
                for sha in shas:
                    git(*get, sha)
            for sha in shas:
                got = git("ls-tree", "-r", sha, "native", "data")
                if got.returncode == 0:
                    out[sha] = {(line.split("\t", 1)[1], line.split()[2]) for line in got.stdout.splitlines()}
        except (OSError, subprocess.TimeoutExpired) as e:
            print(f"ci: objects-take: the builds' files not read ({str(e)[:120]})", flush=True)
    return out


def tree_here():
    """(Stage 996) {(file, blob)} of native/ and data/ as checked out (a branch's merge with main too: the index)."""
    got = subprocess.run(["git", "ls-files", "-s", "native", "data"], cwd=ROOT, capture_output=True, text=True)
    return {(line.split("\t", 1)[1], line.split()[1]) for line in got.stdout.splitlines()}


def objects_picked(ref, sha, tree, lookup, own, trees=None, here=None):
    """The builds whose objects a build of REF at SHA takes: ([(artifact name, run)], {run: its commit}), those most
    like what is checked out first (Stage 996)."""
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    stages = []
    if ref in TRAIN_REFS:
        try:
            commits = lookup(f"repos/{r}/compare/main...{sha}").get("commits", [])
            stages = train_stages([c.get("commit", {}).get("message", "") for c in commits])
        except Offline as e:
            print(f"ci: objects-take: the train's stages not read ({e})", flush=True)
    picked, of = [], {}
    for name, most in objects_wanted(ref, tree, stages):
        try:
            had = lookup(f"repos/{r}/actions/artifacts?name={name}&per_page={OBJECT_LOOKED}").get("artifacts") or []
        except Offline as e:
            print(f"ci: objects-take: {name}: not asked ({e})", flush=True)
            continue
        runs, at = [], {}
        for a in sorted(had, key=lambda a: a.get("created_at") or "", reverse=True):
            w = a.get("workflow_run") or {}
            if a.get("expired") or not w.get("id") or str(w["id"]) == own or w["id"] in runs:
                continue
            if w.get("head_repository_id") != w.get("repository_id"):  # (a fork's run: none of ours)
                continue
            runs.append(w["id"])
            at[w["id"]] = w.get("head_sha") or ""
        if len(runs) > most and all(at.values()):  # (Stage 996)
            files = (trees or trees_of)([at[run] for run in runs])
            runs = nearest_builds((here or tree_here)(), [(run, files.get(at[run])) for run in runs], most)
        picked += [(name, run) for run in runs[:most]]
        of.update({run: at[run] for run in runs[:most]})
    return picked, of


def objects_take(ref, sha, tree, cache, lookup=None, fetch=None, own=None, now=time.time, trees=None, here=None):
    """The wanted builds' objects put into the compiler cache CACHE: [(name, run)]. An object is keyed by all it is
    compiled of, so another build's is right or not used. Whatever cannot be had is left: the build compiles it."""
    import tarfile
    import tempfile
    from concurrent.futures import ThreadPoolExecutor
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda path: json.loads(gh("api", path)))

    def fetch_default(run, name, d):
        try:
            done = subprocess.run(["gh", "run", "download", str(run), "-R", r, "-n", name, "-D", d], cwd=ROOT,
                                  capture_output=True, text=True, timeout=120)
        except (OSError, subprocess.TimeoutExpired) as e:
            raise Offline(str(e))
        if done.returncode != 0:
            raise Offline(done.stderr.strip() or "gh run download")
    fetch = fetch or fetch_default
    own = str(own if own is not None else os.environ.get("GITHUB_RUN_ID", ""))
    os.makedirs(cache, exist_ok=True)
    picked, _ = objects_picked(ref, sha, tree, lookup, own, trees, here)
    taken = []
    with tempfile.TemporaryDirectory() as tmp:
        def get(one):
            d = os.path.join(tmp, f"{one[0]}-{one[1]}")
            try:
                fetch(one[1], one[0], d)
            except Offline as e:
                print(f"ci: objects-take: {one[0]} of run {one[1]} not had ({str(e)[:120]})", flush=True)
                return None
            return os.path.join(d, "objects.tar")
        with ThreadPoolExecutor(4) as ex:
            tars = list(ex.map(get, picked))
        for one, path in reversed(list(zip(picked, tars))):  # (the newest last, over the older)
            if not path or not os.path.exists(path):
                continue
            try:
                with tarfile.open(path) as t:
                    t.extractall(cache, filter="data")
                taken.insert(0, one)
            except (tarfile.TarError, OSError) as e:
                print(f"ci: objects-take: {one[0]} of run {one[1]} not read ({e})", flush=True)
    with open(os.path.join(cache, OBJECTS_SINCE), "w") as f:
        f.write(f"{now():.3f}\n")
    print(f"ci: objects-take: {len(taken)} builds' objects: " + ", ".join(f"{n} (run {run})" for n, run in taken), flush=True)
    return taken


def objects_pack(ref, tree, cache, out):
    """What this build used of CACHE (its compiler cache touches an object it stores or hits) as the tar OUT: the
    artifact's name, or None where nothing says since when."""
    import tarfile
    try:
        since = float(open(os.path.join(cache, OBJECTS_SINCE)).read())
    except (OSError, ValueError):
        return None
    n = 0
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with tarfile.open(out, "w") as t:
        for d, dirs, files in os.walk(cache):
            if d == cache:
                dirs[:] = sorted(x for x in dirs if re.fullmatch(r"[0-9a-f]", x))  # (its objects; not chem-gen's fields)
                continue
            for f in sorted(files):
                path = os.path.join(d, f)
                if f == "stats" or ".lock" in f or ".tmp" in f or os.path.getmtime(path) < since - 1:
                    continue
                t.add(path, os.path.relpath(path, cache), recursive=False)
                n += 1
    print(f"ci: objects-pack: {n} files, {os.path.getsize(out) / 1e6:.0f} MB", file=sys.stderr, flush=True)
    return f"objects-{tree}-{objects_who(ref)}" if n else None


def self_test_543():
    """(Stage 543) Whose objects a build takes, and that what it used, and that alone, is what it leaves."""
    import tarfile
    import tempfile
    for ref, who in (("main", "train"), ("land/train", "train"), ("land/train-tools2", "train"), ("stage-12", "stage-12"),
                     ("land/stage-12", "stage-12"), ("run/stage-12/abc", "stage-12"), ("fix/a b", "fix-a-b")):
        assert objects_who(ref) == who, (ref, objects_who(ref))
    assert objects_wanted("run/stage-12/abc", "asan") == [("objects-asan-train", 2), ("objects-asan-stage-12", 2)]
    assert objects_wanted("land/train", "core", [7, 9]) == [("objects-core-train", 2), ("objects-core-stage-7", 1),
                                                            ("objects-core-stage-9", 1)]
    saved = os.environ.get("GITHUB_REPOSITORY")
    os.environ["GITHUB_REPOSITORY"] = "o/r"
    mark = lambda run, at, **k: dict({"created_at": at, "workflow_run": {"id": run, "repository_id": 1,
                                                                        "head_repository_id": k.pop("repo", 1)}}, **k)
    try:
        with tempfile.TemporaryDirectory() as tmp:
            cache = os.path.join(tmp, "cache")

            def put(where, name, text, at):
                path = os.path.join(where, name)
                os.makedirs(os.path.dirname(path), exist_ok=True)
                open(path, "w").write(text)
                os.utime(path, (at, at))
            api = {"compare/main...s": {"commits": [{"commit": {"message": "Merge Stage 7: x"}}]},
                   "artifacts?name=objects-core-train&per_page=30": {"artifacts": [
                       mark(1, "1"), mark(2, "2"), mark(3, "3"), mark(4, "4", expired=True), mark(5, "5", repo=2), mark(9, "9")]},
                   "artifacts?name=objects-core-stage-7&per_page=30": {"artifacts": [mark(6, "1")]}}

            def lookup(path):
                return next(v for k, v in api.items() if path.endswith(k))

            def fetch(run, name, d):
                if run == 2:
                    raise Offline("gone")
                put(tmp, f"src{run}/a/{run}R", f"of {run}", 1000)
                os.makedirs(d)
                with tarfile.open(os.path.join(d, "objects.tar"), "w") as t:
                    t.add(os.path.join(tmp, f"src{run}", "a"), "a")
            got = objects_take("land/train", "s", "core", cache, lookup, fetch, own=9, now=lambda: 5000.0)
            # (the two newest of ours that are there, the train's stage's; the one not had left; this run's own not)
            assert got == [("objects-core-train", 3), ("objects-core-stage-7", 6)], got
            assert sorted(os.listdir(os.path.join(cache, "a"))) == ["3R", "6R"]
            put(cache, "b/1/new", "stored", 5010)            # this build's
            os.utime(os.path.join(cache, "a", "6R"), (5020, 5020))  # taken, and hit
            put(cache, "c/stats", "n", 5020)
            put(cache, "c/x.lock", "", 5020)
            put(cache, "chem-gen/flame", "field", 5020)      # (kept by a cache of its own)
            out = os.path.join(tmp, "ci", "objects.tar")
            assert objects_pack("stage-7", "core", cache, out) == "objects-core-stage-7"
            with tarfile.open(out) as t:
                assert sorted(t.getnames()) == ["a/6R", "b/1/new"], t.getnames()
            os.unlink(os.path.join(cache, OBJECTS_SINCE))
            assert objects_pack("stage-7", "core", cache, out) is None

            def silent(path):
                raise Offline("rate limit")
            assert objects_take("stage-8", "s", "core", cache, silent, fetch, own=9) == []  # (GitHub silent: none)
    finally:
        if saved is None:
            os.environ.pop("GITHUB_REPOSITORY")
        else:
            os.environ["GITHUB_REPOSITORY"] = saved


def self_test_996():
    """(Stage 996) The builds nearest to what is built give their objects, not the newest; files read by commit."""
    import tempfile
    f = lambda **k: {(n.replace("__", "/").replace("_", "."), v) for n, v in k.items()}
    mine = f(native__a_cpp="1", native__b_cpp="1", native__h_hpp="1", data__x_json="1")
    other = f(native__a_cpp="1", native__b_cpp="1", native__h_hpp="2", data__x_json="1")   # (a header apart)
    near = f(native__a_cpp="2", native__b_cpp="1", native__h_hpp="1", data__x_json="1")    # (a source apart)
    far = f(native__a_cpp="1", native__b_cpp="9", native__h_hpp="3", data__x_json="9")
    assert nearest_builds(mine, [(3, other), (2, far), (1, near)], 1) == [1]
    # the second the one with what the first has not (a.cpp), the newer of two that have it as well as each other
    assert nearest_builds(mine, [(5, far), (4, other), (3, other), (1, near)], 2) == [1, 4]
    assert nearest_builds(mine, [(5, far), (4, mine), (3, mine)], 1) == [4]
    assert nearest_builds(mine, [(5, None), (4, None), (3, near)], 2) == [3, 5]  # (not read: the newest)
    assert nearest_builds(mine, [(5, None), (4, None), (3, None)], 2) == [5, 4]
    with tempfile.TemporaryDirectory() as d:
        git = lambda *a: subprocess.run(["git", "-C", d, "-c", "user.name=t", "-c", "user.email=t@t", *a], capture_output=True,
                                        text=True, check=True).stdout.strip()
        git("init", "-q", ".")
        git("config", "uploadpack.allowAnySHA1InWant", "true")
        shas = []
        for text in ("one", "two"):
            for p in ("native/a.cpp", "data/x.json", "docs/n.md"):
                os.makedirs(os.path.join(d, os.path.dirname(p)), exist_ok=True)
                open(os.path.join(d, p), "w").write(text if p != "data/x.json" else "same")
            git("add", "-A")
            git("commit", "-qm", text)
            shas.append(git("rev-parse", "HEAD"))
        got = trees_of([shas[0], "0" * 40, shas[1]], url="file://" + d)
        assert sorted(got) == sorted(shas), got  # (one that is gone leaves the others)
        assert {n for n, _ in got[shas[0]] ^ got[shas[1]]} == {"native/a.cpp"}, got
    assert any(n == "native/CMakeLists.txt" for n, _ in tree_here())


def self_test_682():
    """(Stage 682) A job's wait: from when it was asked until it started, or until now; one asked outside the time left out."""
    jobs = [("trains", 100, 160), ("trains", 110, None), ("remote", 50, 60), ("remote", 100, 100)]
    assert waited(jobs, 100, 400) == {"trains": [1.0, 290 / 60], "remote": [0.0]}, waited(jobs, 100, 400)


def self_test_486():
    """(Stage 486) A job no runner ran (waited in a concurrency group, replaced) counts no minutes; a file kept in the
    older form is read again."""
    import shutil
    import tempfile
    global gh, usage_dir, repo
    saved = gh, usage_dir, repo
    d = tempfile.mkdtemp()
    asked = []
    jobs = {"jobs": [
        {"name": "main (full) / build-linux", "started_at": "2026-12-14T17:38:42Z", "completed_at": "2026-12-14T18:43:17Z",
         "conclusion": "cancelled", "runner_name": None, "runner_id": None, "steps": [], "labels": ["ubuntu-24.04"]},
        {"name": "landed", "started_at": "2026-12-14T17:38:33Z", "completed_at": "2026-12-14T17:39:33Z",
         "conclusion": "success", "runner_name": "GitHub Actions 1", "runner_id": 1, "steps": [{}], "labels": []},
        {"name": "shard", "started_at": "2026-12-14T17:40:00Z", "completed_at": "2026-12-14T17:50:00Z",
         "conclusion": "cancelled", "runner_name": "GitHub Actions 2", "runner_id": 2, "steps": [{}], "labels": []}]}
    try:
        gh = lambda *a: asked.append(a) or json.dumps(jobs)
        usage_dir = lambda: d
        repo = lambda: "o/r"
        json.dump([["x", 99.0, False, "cancelled"]], open(os.path.join(d, "7.json"), "w"))  # the older form, not read
        run = {"id": 7, "status": "completed", "conclusion": "cancelled"}
        got = jobs_of(run)
        assert [(n, round(m)) for n, m, _, _ in got] == [("landed", 1), ("shard", 10)], got
        assert len(asked) == 1 and jobs_of(run) == got and len(asked) == 1  # kept in the new form: not asked again
        assert wasted_of("cancelled", got) == 10.0, wasted_of("cancelled", got)
    finally:
        gh, usage_dir, repo = saved
        shutil.rmtree(d, ignore_errors=True)


def self_test_393():
    """(Stage 393) Main is red by verify-main's newest run that judged it; decide-only and cancelled runs judge nothing."""
    runs = [{"id": 1, "created_at": "2026-12-10T01:00:00Z"}, {"id": 2, "created_at": "2026-12-10T03:00:00Z"},
            {"id": 3, "created_at": "2026-12-10T05:00:00Z"}]
    jobs = {1: [("decide", 0.2, False, "success"), (VERIFY_VERDICT, 1.0, False, "success")],
            2: [("decide", 0.2, False, "success"), (VERIFY_VERDICT, 1.0, False, "failure")],
            3: [("decide", 0.2, False, "success")]}  # (main quiet or verified already: decide alone)
    assert main_red(runs, lambda r: jobs[r["id"]]) == (True, 2)
    jobs[3] = [("decide", 0.2, False, "success"), (VERIFY_VERDICT, 0.0, False, "cancelled")]
    assert main_red(runs, lambda r: jobs[r["id"]]) == (True, 2)
    jobs[3] = [("decide", 0.2, False, "success"), (VERIFY_VERDICT, 1.0, False, "success")]
    assert main_red(runs, lambda r: jobs[r["id"]]) == (False, 3)
    assert main_red([], lambda r: []) == (False, None)
    # (Stage 787) the commit tier at the full level: the commit gate's limits, the full level's passes; full as it was
    env = lambda level, tier: dict(l.split("=", 1) for l in subprocess.run(
        ["bash", "-c", f". tools/ci/gate_env.sh core {level}; env"], cwd=ROOT, capture_output=True, text=True, check=True,
        env={"PATH": os.environ["PATH"], "GATE_TIER": tier}).stdout.splitlines() if "=" in l)
    fast, full, commit = env("full", "commit"), env("full", ""), env("commit", "")
    assert (fast["LIMITS"], fast["GATE_REACHED_MOST_S"], fast["GATE_LEVEL"]) == (commit["LIMITS"], commit["GATE_REACHED_MOST_S"], "merge"), fast
    assert full["LIMITS"] == "" and "GATE_REACHED_MOST_S" not in full and full["GATE_LEVEL"] == "merge", full
    # (Stage 787) every workflow parses: GitHub runs nothing of one that does not, and a train would wait on it for hours (a
    # ": " unquoted in preland.yml, met before it landed). By ruby's parser, on the runners and on macOS; without one, unsaid
    import shutil
    if shutil.which("ruby"):
        files = sorted(glob.glob(os.path.join(ROOT, ".github", "**", "*.yml"), recursive=True))
        parsed = subprocess.run(["ruby", "-ryaml", "-e", "ARGV.each { |f| begin; YAML.load(File.read(f)); rescue Psych::SyntaxError => e; "
                                 "puts \"#{f}: #{e.message}\"; end }"] + files, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C.UTF-8", RUBYOPT="-Ku"))
        assert files and parsed.returncode == 0 and not parsed.stdout.strip(), parsed.stdout + parsed.stderr
        # (Stage 815) and is a workflow GitHub takes: an input put inside a job parsed as YAML, and GitHub refused the gate
        read = subprocess.run(["ruby", "-ryaml", "-rjson", "-e", "puts JSON.generate(ARGV.map { |f| [f, YAML.load(File.read(f))] }.to_h)"] + files,
                              capture_output=True, text=True, env=dict(os.environ, LC_ALL="C.UTF-8", RUBYOPT="-Ku"))
        flows = {os.path.relpath(f, ROOT): (y, open(f, encoding="utf-8").read()) for f, y in json.loads(read.stdout).items()}
        assert not workflow_faults(flows), workflow_faults(flows)
        bad = {".github/workflows/a.yml": ({"true": {"workflow_call": {"inputs": {"x": {}}}}, "jobs": {"j": {"steps": [], "message": {}}}}, "${{ inputs.y }}"),
               ".github/workflows/b.yml": ({"true": {"push": None}, "jobs": {"k": {"uses": "./.github/workflows/a.yml", "with": {"z": 1}}}}, "")}
        assert len(workflow_faults(bad)) == 4, workflow_faults(bad)  # (no runs-on, a key no job has, an input undeclared, one not a's)
    # (Stage 787) a red main's recheck: two hours after the run that judged it began, and none going
    at = iso_s("2026-12-10T03:00:00Z")
    done = [dict(r, status="completed") for r in runs]
    assert not recheck_due(2, done, at + VERIFY_EVERY_S - 1) and recheck_due(2, done, at + VERIFY_EVERY_S)
    assert not recheck_due(2, done + [{"id": 9, "status": "pending"}], at + 9 * 3600)
    # (Stage 472) the long entries' verdict judges main too: red where it failed beside a passing sanitizers' one
    jobs[4] = [("decide", 0.2, False, "success"), (VERIFY_VERDICT, 1.0, False, "success"), (LONG_VERDICT, 1.0, False, "failure")]
    runs4 = runs + [{"id": 4, "created_at": "9999"}]
    assert main_red(runs4, lambda r: jobs[r["id"]]) == (True, 4)
    jobs[4] = [("decide", 0.2, False, "success"), (LONG_VERDICT, 1.0, False, "success")]
    assert main_red(runs4, lambda r: jobs[r["id"]]) == (False, 4)


def self_test_391():
    """(Stage 391) The sanitizers' shards yield to a train; a train's, a release tree's, a few shards' never."""
    import contextlib
    import io
    import tempfile
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import commit_gate
    kept = commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS
    # (Stage 722) its numbers are twenty runners': pinned to them (commit_gate's own self-test holds the forty's)
    commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS = 20, 3, 14, 14
    try:
        self_test_391_shares()
    finally:
        commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS = kept


def self_test_391_shares():
    import contextlib
    import io
    import tempfile
    with contextlib.redirect_stderr(io.StringIO()):
        none = lambda: (0, {})
        assert parallel_of("asan", "refs/heads/main", 10, lambda: True, none) == SANITIZER_YIELD
        assert parallel_of("asan", "refs/heads/main", 10, lambda: False, none) == 10
        # (Stage 524) the runners full: the sanitizers three all the same
        full = lambda: (20, {"stage.yml": 20}, 20)
        assert parallel_of("asan", "refs/heads/main", 10, lambda: True, full) == SANITIZER_YIELD
        assert parallel_of("asan", "refs/heads/main", 2, lambda: True, full) == 2
        # (Stage 934) nor main's gate one after the other; a branch's is
        assert parallel_of("core", "refs/heads/main", 12, lambda: True, full) == MAIN_LEAST
        assert parallel_of("core", "refs/heads/main", 2, lambda: True, full) == 2
        assert parallel_of("core", "refs/heads/stage-9", 10, lambda: True, full) == 1
        # (Stage 942) on forty runners, all of them taken, a branch's gate has three all the same; its two, where it has two
        import commit_gate
        twenty = commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS
        commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS = 40, 6, 34, 26
        try:
            taken = lambda: (60, {"stage.yml": 60}, 40)
            assert parallel_of("core", "refs/heads/stage-9", 4, lambda: True, taken) == GATE_LEAST
            assert parallel_of("core", "refs/heads/stage-9", 2, lambda: True, taken) == 2
            assert parallel_of("core", "refs/heads/main", 12, lambda: True, taken) == MAIN_LEAST
        finally:
            commit_gate.RUNNERS, commit_gate.SHARE_BESIDE, commit_gate.OTHERS_RUN, commit_gate.TRAIN_NEEDS = twenty
        # (Stage 408) every tree yields off land/*: what the others leave of the runners
        assert parallel_of("core", "refs/heads/main", 12, lambda: True, none) == 6
        assert parallel_of("core", "refs/heads/stage-9", 4, lambda: True, lambda: (3, {"stage.yml": 3})) == 3
        assert parallel_of("core", "refs/heads/stage-9", 4, lambda: True, lambda: (9, {"stage.yml": 9})) == 3  # (Stage 501)
        assert parallel_of("core", "refs/heads/stage-9", 12, lambda: False, lambda: (9, {})) == 12
        assert parallel_of("asan", "refs/heads/land/train", 10, lambda: True, none) == 10
        assert parallel_of("asan", "refs/heads/main", 2, lambda: True, none) == 2 and parallel_of("asan", "", 0, lambda: True, none) == 1

        # (Stage 1659) main's sanitizers in 24 parts, 16 at once at most; every other tree's as many as it is given
        with tempfile.TemporaryDirectory() as d:
            many = os.path.join(d, "plan.json")
            json.dump({"shards": [["x"]] * 24}, open(many, "w"))
            assert shards(many, "asan", "refs/heads/land/train").endswith(f"parallel={SANITIZER_MOST}") and SANITIZER_MOST == 16
            assert shards(many, "core", "refs/heads/land/train").endswith("parallel=24")

        # (Stage 938) the quick checks stop a gate where one failed that is not main's own, or they left nothing
        with tempfile.TemporaryDirectory() as d:
            q = os.path.join(d, "linux-first.json")

            def stops(ok, known=lambda: {}):
                json.dump({"kind": "build-core", "ran": ["a", "b"], "ok": ok}, open(q, "w"))
                with contextlib.redirect_stdout(io.StringIO()):
                    return quick_failed(q, known)
            assert not stops(["a", "b"]) and stops(["a"]) and not stops(["a"], lambda: {"b": {}}) and stops([], lambda: {"b": {}})
            with contextlib.redirect_stdout(io.StringIO()):
                assert quick_failed(q + ".none")

        # (Stage 410) a branch's known failures: its newest gate's verdict, skipped and cancelled runs passed over
        def fake_runs(runs, jobs):
            def lookup(path):
                if "main.yml" in path or "preland.yml" in path:
                    return {"workflow_runs": []}  # (Stage 1963)
                if "/runs?branch=" in path:
                    return {"workflow_runs": [{"id": i, "conclusion": c, "head_sha": f"{i}" * 9} for i, c in runs]}
                return {"jobs": [{"name": "gate (commit) / verdict", "conclusion": c} for c in jobs[int(path.split("/runs/")[1].split("/")[0])]]}
            return lookup
        fails = {9: {"entries": {"core": ["b.2", "a.1"]}, "only_tests": True, "why": []},
                 8: {"entries": {"core": ["a.1"]}, "only_tests": False, "why": ["shard (3): setup-linux"]},
                 7: {"entries": {}, "only_tests": True, "why": []}}
        look = fake_runs([(10, "success"), (11, "cancelled"), (9, "failure")], {10: ["skipped"], 9: ["failure"]})
        assert branch_failures("stage-1", lookup=look, failures=fails.get, own=12)[0] == ["a.1", "b.2"]
        look = fake_runs([(9, "failure")], {9: ["failure"]})
        assert branch_failures("stage-1", lookup=look, failures=fails.get, own=9)[0] == []  # (its own run)
        look = fake_runs([(10, "success"), (9, "failure")], {10: ["success"], 9: ["failure"]})
        assert branch_failures("stage-1", lookup=look, failures=fails.get, own=12)[0] == []  # (passed since)
        for bad in (8, 7):  # (a runner's setup; no entry)
            look = fake_runs([(bad, "failure")], {bad: ["failure"]})
            assert branch_failures("stage-1", lookup=look, failures=fails.get, own=12)[0] == [], bad
        many = {9: {"entries": {"core": [f"e.{i:02d}" for i in range(40)]}, "only_tests": True, "why": []}}
        look = fake_runs([(9, "failure")], {9: ["failure"]})
        assert len(branch_failures("stage-1", lookup=look, failures=many.get, own=12)[0]) == BRANCH_FAILURES_MOST
        # (Stage 762) main's known failures are main's: left out, and said; main's unread, every one runs
        look = fake_runs([(10, "success"), (11, "cancelled"), (9, "failure")], {10: ["skipped"], 9: ["failure"]})
        got, said = branch_failures("stage-1", lookup=look, failures=fails.get, own=12, known=lambda: {"a.1": {}, "z.9": {}})
        assert got == ["b.2"] and "1 of them main's known failures, left to main (a.1)" in said, (got, said)
        got, said = branch_failures("stage-1", lookup=look, failures=fails.get, own=12, known=lambda: {"a.1": {}, "b.2": {}})
        assert got == [] and "2 of them" in said

        # (Stage 1963) 2027-01-02, stage-1945: main's run under way had failed the entry, and the train that is main's tip had landed with it
        def busy(under_way, trains):
            def lookup(path):
                if "main.yml" in path:
                    assert "status=in_progress" in path and "branch=main" in path, path
                    return {"workflow_runs": [{"id": i, "conclusion": None} for i in under_way]}
                if "preland.yml" in path:
                    assert "head_sha=m5&" in path, path
                    return {"workflow_runs": [{"id": i, "conclusion": c} for i, c in trains]}
                return look(path)
            return lookup
        main_ = {20: {"entries": {"core": ["a.1"]}}, 21: {"entries": {"core": ["b.2"]}}, 22: {"entries": {}}}
        fails_ = lambda run: {**fails, **main_}[run]
        for ways, want in ((([20], []), ["b.2"]), (([], [(20, "failure")]), ["b.2"]), (([20], [(21, "failure")]), []), (([22], [(21, "success")]), ["a.1", "b.2"]),
                           (([], [(21, "cancelled")]), ["a.1", "b.2"])):
            got, said = branch_failures("stage-1", lookup=look, failures=fails.get, own=12, known=dict, already=lambda: main_fails_already(busy(*ways), fails_, lambda: "m5"))
            assert got == want and ("left to main" in said) == (len(want) < 2), (ways, got, said)

        def unread(path):
            raise Offline("no network")
        assert main_fails_already(unread, fails_, lambda: "m5") == set()

        def offline():
            raise Offline("no network")
        assert branch_failures("stage-1", lookup=look, failures=fails.get, own=12, known=offline)[0] == ["a.1", "b.2"]

        def refused():
            raise RuntimeError("no token")
        assert parallel_of("asan", "refs/heads/main", 10, refused, none) == 10
        assert parallel_of("core", "refs/heads/main", 10, lambda: True, refused) == 10  # (Stage 408) the runners not counted
        with tempfile.TemporaryDirectory() as d:
            plan = os.path.join(d, "plan.json")
            json.dump({"shards": [["a"], [], ["b"], ["c"], ["d"]]}, open(plan, "w"))
            assert shards(plan) == "shards=[0, 2, 3, 4]\nempty=false", shards(plan)
            got = shards(plan, "asan", "refs/heads/main", lambda: True, none)
            assert got.endswith("\nparallel=3"), got
            assert shards(plan, "core", "refs/heads/main", lambda: True, none).endswith("\nparallel=4")


def self_test_903():
    """(Stage 903) A branch's commit gate starts from the game's newest trains too, a tooling lane's never; a state not
    kept is passed over; no other level's gate does."""
    import contextlib
    import io
    import tempfile
    at = {"land/train": [(1, "01"), (4, "04")], "land/train2": [(3, "03")], "land/train-2": [(2, "02"), (5, "05"), (6, "06")]}
    asked = []

    def api(path):
        asked.append(path)
        if "/artifacts" in path:
            return {"artifacts": [{"name": "gate-state-core-commit"}]}
        ref = re.search(r"branch=([^&]+)", path)[1]
        if ref == "stage-9":
            return {"workflow_runs": [{"id": 90}]}
        return {"workflow_runs": [{"id": i, "created_at": t} for i, t in at.get(ref, [])] if "status=success" in path else []}

    def fetch(run, name, out):
        if run == 5:
            raise Offline("no artifact")
        assert name == ("gate-state-core-commit" if run == 90 else "gate-state-core-full"), (run, name)
        os.makedirs(out)
        open(os.path.join(out, "gate_cache.json"), "w").write("{}")
    for level, want in (("commit", [90, 6, 4, 3]), ("full", [])):
        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
            joined = []
            got = branch_states("stage-9", "core", level, d, api, fetch, joined.append, own=1)
            assert [run for _, run in got] == want, (level, got)
            assert not want or len(joined[0]) == len(want), joined
    assert not any("train-tools" in p for p in asked), asked


def self_test_893():
    """(Stage 893) The backstop owed: none, one cancelled, one without its job, one too old; not where one ended."""
    now = stamp("2026-12-23T07:00:00Z")
    ran = {"jobs": [{"name": BACKSTOP_JOB, "conclusion": "failure"}]}
    skipped = {"jobs": [{"name": "macos smoke", "conclusion": "skipped"}]}

    def api(runs, jobs):
        return lambda p: {"workflow_runs": runs} if "workflows" in p else jobs[int(p.split("/")[2])]
    at = lambda i, c, t: {"id": i, "conclusion": c, "created_at": t}
    assert backstop_owed(api([], {}), now)
    assert backstop_owed(api([at(1, "cancelled", "2026-12-22T01:17:00Z"), at(2, "failure", "2026-12-22T07:04:00Z")], {2: skipped}), now)
    assert backstop_owed(api([at(3, "success", "2026-12-21T01:21:00Z")], {3: ran}), now)
    assert not backstop_owed(api([at(2, "failure", "2026-12-23T06:04:00Z"), at(4, "failure", "2026-12-23T01:16:00Z")],
                                 {2: skipped, 4: ran}), now)


def self_test_857():
    """(Stage 857) A landed commit's gate is cancelled; a newer push's, another workflow branch's and a finished one's not."""
    runs = [{"id": 1, "head_branch": "stage-7", "head_sha": "in"}, {"id": 2, "head_branch": "stage-7", "head_sha": "newer"},
            {"id": 3, "head_branch": "stage-8", "head_sha": "in"}, {"id": 3, "head_branch": "stage-8", "head_sha": "in"},
            {"id": 4, "head_branch": "land/train", "head_sha": "in"}, {"id": 5, "head_branch": "stage-9", "head_sha": "in"},
            {"id": 6, "head_branch": "stage-10", "head_sha": None}]
    asked = []

    def cancel(id_):
        if id_ == 5:
            raise RuntimeError("Cannot cancel a workflow run that is completed")
        asked.append(id_)
    assert cancel_landed("m", runs=lambda: runs, inside=lambda c: c == "in", cancel=cancel) == ["stage-7", "stage-8"]
    assert asked == [1, 3]
    # (Stage 1330) a branch queued at a newer tip: its unfinished gates the conductor asked on older ones, and no others
    row = lambda i, head, status="queued", b="stage-7": {"id": i, "head_branch": b, "head_sha": head, "status": status}
    runs, asked[:] = [row(1, "old"), row(2, "new", "in_progress"), row(3, "older", "in_progress"), row(4, "sessions"),
                      row(6, "old", "completed"), row(7, "old", b="stage-8"), row(5, "ended")], []
    assert cancel_replaced("stage-7", "new", {"old", "older", "new", "ended"}, runs=lambda: runs, cancel=cancel) == ["old", "older"]
    assert asked == [1, 3], asked


def self_test_642():
    """(Stage 642) Main's sanitizers take as many shards at once as end them within SANITIZER_EVERY_S of the last that
    finished; every one where they are late."""
    import contextlib
    import io
    h = 3600.0
    # 2026-12-20: a run starting 0.35 h after the last finished, shards an hour: three at once end it 4.35 h after
    # (past 4), four 3.35 h after; late already: every one; short shards: the yield alone does it
    assert sanitizer_share(10, 3, 0.35 * h, h, 4 * h)[0] == 4
    assert sanitizer_share(10, 3, 0.35 * h, h, 3 * h)[0] == 5
    assert sanitizer_share(10, 3, 5 * h, h, 4 * h)[0] == 10 and "every one" in sanitizer_share(10, 3, 5 * h, h, 4 * h)[1]
    assert sanitizer_share(10, 3, 0.2 * h, 0.5 * h, 4 * h)[0] == 3
    assert sanitizer_share(10, 3, 0.0, None, 4 * h)[0] == 3 and sanitizer_share(10, 3, 60.0, None, 4 * h)[0] == 4  # (no shard measured: an hour)
    with contextlib.redirect_stderr(io.StringIO()):
        none = lambda: (0, {})
        assert parallel_of("asan", "refs/heads/main", 10, lambda: True, none, lambda: (0.35 * h, h)) == 4
        assert parallel_of("asan", "refs/heads/main", 10, lambda: True, none, lambda: (9 * h, h)) == 10
        assert parallel_of("asan", "refs/heads/main", 10, lambda: True, none, lambda: None) == SANITIZER_YIELD
        # a train's land/* and a branch's sanitizers: as before
        assert parallel_of("asan", "refs/heads/stage-9", 10, lambda: True, none, lambda: (9 * h, h)) == SANITIZER_YIELD

        def broken():
            raise RuntimeError("offline")
        assert parallel_of("asan", "refs/heads/main", 10, lambda: True, none, broken) == SANITIZER_YIELD
    # when they last finished: the newest run whose verdict passed or failed (one that skipped them, or cancelled,
    # passed over), its shards' mean
    t0 = stamp("2026-12-20T19:14:16Z")
    assert t0 - stamp("2026-12-20T13:14:16Z") == 6 * h
    runs = {"workflow_runs": [{"id": 3, "conclusion": "cancelled"}, {"id": 2, "conclusion": "success"},
                              {"id": 1, "conclusion": "failure"}]}
    jobs = {2: {"jobs": [{"name": "decide", "conclusion": "success", "started_at": "2026-12-20T18:00:00Z",
                          "completed_at": "2026-12-20T18:00:10Z"}]},
            1: {"jobs": [{"name": VERIFY_VERDICT, "conclusion": "failure", "started_at": "2026-12-20T19:13:00Z",
                          "completed_at": "2026-12-20T19:14:16Z"},
                         {"name": VERIFY_SHARD + " (0)", "conclusion": "success", "started_at": "2026-12-20T15:00:00Z",
                          "completed_at": "2026-12-20T16:00:00Z"},
                         {"name": VERIFY_SHARD + " (7)", "conclusion": "failure", "started_at": "2026-12-20T16:00:00Z",
                          "completed_at": "2026-12-20T16:30:00Z"},
                         {"name": VERIFY_SHARD + " (8)", "conclusion": "cancelled", "started_at": "2026-12-20T16:00:00Z",
                          "completed_at": "2026-12-20T19:00:00Z"}]}}

    def api(path):
        if path.startswith("actions/workflows/verify-main.yml/runs"):
            return runs
        return jobs[int(path.split("/")[2])]
    assert sanitizer_due(api, now=t0 + h) == (h, 0.75 * h)
    assert sanitizer_due(lambda p: {"workflow_runs": []} if "workflows" in p else {"jobs": []}, now=t0) is None
    # (Stage 853) thirty-three cancelled while they waited hide neither the run that finished nor that none did
    runs["workflow_runs"] = [{"id": 100 + k, "conclusion": "cancelled"} for k in range(33)] + runs["workflow_runs"]
    assert sanitizer_due(api, now=t0 + 13 * h) == (13 * h, 0.75 * h)
    late = lambda: sanitizer_due(api, now=t0 + 13 * h)
    assert parallel_of("asan", "refs/heads/main", 10, train=lambda: True, held=lambda: (34, {}), due=late) == 10
    runs["workflow_runs"] = runs["workflow_runs"][:33]
    assert sanitizer_due(api, now=t0) == (float("inf"), None) and sanitizer_share(10, 3, float("inf"), None)[0] == 10


def self_test_384():
    """(Stage 384) A kit's key moves with what the build reads, not with tools/ or docs/; the newest marked run's kit."""
    import contextlib
    import io
    import tempfile
    objs = {"": "t", "native": "n1", "data": "d1", "Makefile": "m1", ".github/workflows/gate.yml": "g1",
            ".github/actions/setup-linux": "s1", ".github/actions/gen-cache": "c1"}
    key = lambda o, image="img", tree="core": kit_key(tree, "HEAD", image, lambda r, p: o.get(p, ""))
    k = key(objs)
    assert k == key(dict(objs)) and len(k) == 20
    for path in ("native", "data", "Makefile", ".github/workflows/gate.yml", ".github/actions/setup-linux"):
        assert key(dict(objs, **{path: "x"})) != k, path                  # what the build reads moves it
    assert key(objs, image="img2") != k and key(objs, tree="asan") != k  # another image, another tree
    assert key(dict(objs, tools="x", docs="y")) == k                     # (tools/, docs/: not in the key at all)
    with tempfile.TemporaryDirectory() as d:
        api = {"artifacts?name=kit-key-core-K": {"artifacts": [
                   {"workflow_run": {"id": 7}, "created_at": "2026-12-09T10:00:00Z"},
                   {"workflow_run": {"id": 9}, "created_at": "2026-12-09T12:00:00Z"},
                   {"workflow_run": {"id": 8}, "created_at": "2026-12-09T11:00:00Z", "expired": True},
                   {"workflow_run": {"id": 5}, "created_at": "2026-12-09T13:00:00Z"}]},
               "runs/9/artifacts": {"artifacts": [{"name": "gate-state-core-full"}]},
               "runs/7/artifacts": {"artifacts": [{"name": "kit-core-commit"}, {"name": "kit-asan-full"}]}}
        got = []

        def kfetch(run, name, out):
            got.append((run, name))
            os.makedirs(out, exist_ok=True)
            open(os.path.join(out, "kit.tgz"), "w").write("k")
        look = lambda path: next(v for k_, v in api.items() if k_ in path)
        with contextlib.redirect_stdout(io.StringIO()):
            run = kit_reuse("core", "K", d, look, kfetch, own=5)
        assert run == 7 and got == [(7, "kit-core-commit")], (run, got)  # own run, expired and kitless passed over
        with contextlib.redirect_stdout(io.StringIO()):
            assert kit_reuse("core", "none", d, lambda path: {"artifacts": []}, kfetch, own=5) is None


def failures_dir():
    return os.path.join(os.path.dirname(usage_dir()), "ci_failures")


def job_kind(name):
    """A gate job's own name (a called workflow's job is "<caller> / <job>"), its index dropped: shard-linux, verdict."""
    return re.sub(r"\s*\(\d+\)$", "", name.rsplit(" / ", 1)[-1])


BRANCH_FAILURES_MOST = 30  # (Stage 410) a branch's known failures run first: this many at most


def main_tip_sha(lookup=None):
    """(Stage 762) Main's tip: origin/main where this checkout has it, else GitHub's (a runner's checkout of a merge)."""
    try:
        got = git_out("rev-parse", "--verify", "-q", "origin/main").strip()
        if got:
            return got
    except (OSError, subprocess.CalledProcessError, RuntimeError):
        pass
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    return ((lookup or (lambda p: json.loads(gh("api", p))))(f"repos/{r}/commits/main") or {}).get("sha", "")


def mains_own(known=None):
    """(Stage 762) The entries main's verifications fail now (ci.known_failures on main's tip), a set; empty where that
    cannot be read (a branch's failures then run as before)."""
    try:
        return set((known or (lambda: known_failures(main_tip_sha())))() or {})
    except (Offline, OSError, ValueError, KeyError, RuntimeError, subprocess.CalledProcessError):
        return set()


def main_fails_already(lookup, failures, tip=None):
    """(Stage 1963) The entries main fails by what no finished run of its own says yet: those a run of main's still under way has
    failed, and those the train that became main's tip had failed as it landed (forgiven: main's, by a run's word or by the Judge's).
    Main's run took over an hour and a half on 2027-01-02, and until its end lab_tests.gestures_2.1 stopped branches as their own."""
    r, got = os.environ.get("GITHUB_REPOSITORY") or repo(), set()
    asked = [lambda: f"repos/{r}/actions/workflows/main.yml/runs?branch=main&status=in_progress&per_page=5",
             lambda: f"repos/{r}/actions/workflows/preland.yml/runs?head_sha={(tip or main_tip_sha)()}&per_page=5"]
    for path in asked:
        try:
            for w in lookup(path()).get("workflow_runs") or []:
                if w.get("conclusion") in (None, "", "failure"):
                    got |= {n for v in (failures(w["id"]).get("entries") or {}).values() for n in v}
        except (Offline, OSError, ValueError, KeyError, RuntimeError, subprocess.CalledProcessError):
            pass  # (not read: they run first, as before)
    return got


def quick_failed(path, known=None):
    """(Stage 938) Whether the quick checks' results at PATH stop a branch's gate before its shards: an entry failed that
    main's own verifications do not fail now, or none were left. What failed is said."""
    try:
        failed = {n for v in results_failed([json.load(open(path))])[0].values() for n in v}
    except (OSError, ValueError):
        print("ci: the quick checks left no results")
        return True
    mains = mains_own(known) & failed if failed else set()
    for n in sorted(failed):
        print(f"!! failed: {n}" + (" (main's own: the shards run)" if n in mains else ""))
    return bool(failed - mains)


def branch_failures(branch, tree="core", lookup=None, failures=None, own=None, known=None, already=None):
    """(Stage 410, docs/TDD_410_KNOWN_FIRST.md) The entries BRANCH's newest commit gate failed on, to run first in its
    next: its newest finished stage.yml run that gave a verdict (a push skipped or cancelled gave none: the one before
    it is looked at). [] where that verdict passed, or failed on more than entries (a runner's setup, a build, a shard
    that left no results). On 2026-12-09/10, 22 of 33 branch gates that failed on entries failed again on an entry the
    branch's gate before had failed on: 19 runner-hours a day of shards whose verdict was known in minutes."""
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda path: json.loads(gh("api", path)))
    failures = failures or run_failures
    own = str(own if own is not None else os.environ.get("GITHUB_RUN_ID", ""))
    runs = lookup(f"repos/{r}/actions/workflows/stage.yml/runs?branch={branch}&status=completed&per_page=10")
    for w in runs.get("workflow_runs") or []:
        if str(w.get("id")) == own or w.get("conclusion") in ("cancelled", "skipped"):
            continue
        jobs = lookup(f"repos/{r}/actions/runs/{w.get('id')}/jobs?filter=latest&per_page=100").get("jobs", [])
        if not any((j.get("name") or "").endswith("verdict") and j.get("conclusion") in ("success", "failure")
                   for j in jobs):
            continue  # (no gate: nothing new, or documents alone)
        if w.get("conclusion") != "failure":
            return [], f"its gate on {(w.get('head_sha') or '')[:9]} passed"
        d = failures(w.get("id"))
        got = (d.get("entries") or {}).get(tree, [])
        if not d.get("only_tests") or not got:
            return [], f"its gate on {(w.get('head_sha') or '')[:9]} failed on more than entries ({'; '.join(d.get('why') or [])[:120]})"
        # (Stage 762) an entry main's own verifications fail now is main's, not the branch's: not run first here, where its
        # failure would fail the branch's gate in its build job, a failure the train cannot forgive as main's (run_failures
        # sees no entry there: lab_tests.ghost.1 held the chemsim chain on 2026-12-22). A shard that runs it fails on an
        # entry, which the train forgives as main's (forgiven); main's verification runs it as ever
        # (Stage 1963) and one main is seen to fail before a run of its own has ended
        mains = mains_own(known) & set(got)
        if set(got) - mains:
            mains |= (already or (lambda: main_fails_already(lookup, failures)))() & set(got)
        said = f"its gate on {(w.get('head_sha') or '')[:9]} failed on {len(got)} entries (run {w.get('id')})" + (
            f"; {len(mains)} of them main's known failures, left to main ({', '.join(sorted(mains)[:4])})" if mains else "")
        return sorted(set(got) - mains)[:BRANCH_FAILURES_MOST], said
    return [], "no gate of the branch's to look at"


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
    every failure an entry's (ENTRY_STEPS; every shard that ran left its results), "why": what else failed, "unended": how many entries
    never ended (Stage 1659), "sha", "created_at", "conclusion"}. LOOKUP(path) the API's JSON, FETCH(run, pattern, dir) artifacts downloaded (tests give
    their own). A finished run's kept in ~/Library/Caches/chem-game-v2/ci_failures/."""
    path = os.path.join(failures_dir(), f"{run}.json")
    kept = None
    if cache:
        try:
            kept = json.load(open(path))
        except (OSError, ValueError):
            pass
    if kept and kept.get("conclusion") == "success":
        return kept
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda p: json.loads(gh("api", p)))
    fetch = fetch or (lambda run_, pattern, d: gh("run", "download", str(run_), "-R", r, "-p", pattern, "-D", d))
    try:
        info = lookup(f"repos/{r}/actions/runs/{run}")
    except Offline:
        if kept:
            return kept
        raise
    if kept and int(info.get("run_attempt") or 1) == kept.get("attempt", 1):
        return kept  # (Stage 1950) a run that did not pass may be asked again under its own number: what was kept is its attempt's alone
    jobs = lookup(f"repos/{r}/actions/runs/{run}/jobs?filter=latest&per_page=100").get("jobs", [])
    why, shards, setup, ready, other = [], 0, 0, 0, 0
    for j in jobs:
        kind = job_kind(j.get("name", ""))
        if kind == "shard-linux" and j.get("conclusion") in ("success", "failure"):
            shards += 1
        if j.get("conclusion") not in ("failure", "timed_out", "cancelled") or kind in MAY_FAIL:
            continue
        steps = {s.get("name") for s in j.get("steps", []) if s.get("conclusion") in ("failure", "timed_out", "cancelled")}
        if j.get("conclusion") != "failure" or kind not in ENTRY_STEPS or not steps <= ENTRY_STEPS[kind]:
            why.append(f"{j.get('name')}: {j.get('conclusion')}" + (f" ({', '.join(sorted(s for s in steps if s))})" if steps else ""))
            # (Stage 415) failed making its runner ready (a shard so left no results: counted against those missing);
            # (Stage 596) any job so, not a shard's alone (2026-12-18: GitHub's network, every checkout and the Godot
            # job's download), and a job cancelled (by a failure beside it, or by the train's end of the run, Stage
            # 499) counts against nothing: a run some job of which failed making its runner ready is the runners'
            if j.get("conclusion") == "cancelled":
                pass
            elif steps and all(SETUP_STEPS.match(s or "") for s in steps):
                setup += kind == "shard-linux"
                ready += 1
            else:
                other += 1
    import tempfile
    results, quick = [], 0
    with tempfile.TemporaryDirectory() as d:
        try:
            # (Stage 667) a remote run's results are in its out-* artifacts (results-*.json beside its logs)
            fetch(run, "out-*" if str(info.get("path", "")).endswith("remote.yml") else "results-*", d)
        except Offline as e:
            if "no valid artifacts" not in str(e) and "no artifact" not in str(e).lower():
                raise
        for root, _, files in os.walk(d):
            for f in files:
                if f.endswith(".json") and (f.startswith("results-") or not str(info.get("path", "")).endswith("remote.yml")):
                    try:
                        results.append(json.load(open(os.path.join(root, f))))
                        quick += f == "linux-first.json"  # (Stage 938: the build job's, no shard's)
                    except (OSError, ValueError):
                        pass
    missing = max(0, shards - (len(results) - quick))
    if missing:
        why.append(f"{missing} of {shards} shards left no results")
    unended = [len(r_["unended"]) for r_ in results if r_.get("unended")]
    if unended:  # (Stage 1659) not a run that failed on its entries alone: what never ended is known by nobody, and forgiven by none
        why.append(f"{sum(unended)} entries never ended ({len(unended)} shards out of time)")
    entries, ran = results_failed(results)
    flaky = sorted({n for r_ in results for n in r_.get("flaky", [])})  # (Stage 346) passed when run once more
    # (Stage 415) the run failed on its runners alone: no entry failed, and every job that failed did so making its
    # runner ready (a train runs those jobs once more and waits for them: TDD 415)
    infra = bool(why) and not any(entries.values()) and other == 0 and setup >= missing and ready > 0
    left = {}  # (Stage 1458) reached and not run: by a limit, by the cover
    for r_ in results:
        for k, names in (r_.get("left") or {}).items():
            left[k] = sorted(set(left.get(k, [])) | set(names))
    out = {"entries": entries, "ran": ran, **({"left": left} if left else {}), "unended": sum(unended), "flaky": flaky, "only_tests": not why, "infra": infra, "why": why,
           "sha": info.get("head_sha", ""),
           "created_at": info.get("created_at", ""), "conclusion": info.get("conclusion"), "attempt": int(info.get("run_attempt") or 1)}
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


NEWEST_JUDGED = None


def run_kinds(info):
    """(Stage 1596) The kinds of run a known failure's row INFO holds for ("core", "asan"): [] for one that holds in any."""
    return list(info.get("trees") or ([info["tree"]] if info.get("tree") else []))


def known_failures(main_sha, lookup=None, failures=None, ancestor=None, log=None, depth=KNOWN_RUNS, first_parent=None, before=None, say=None):
    """(Stage 337) Main's known failures: the entries the newest finished run of each of main's verifications
    (KNOWN_WORKFLOWS) on main up to MAIN_SHA failed, {entry: {"workflow", "tree", "run", "since" (the first of its
    runs in a row to fail it, read back until one passed it), "since_at", "passed" (that run's commit, or ""),
    "stages" (landed between the two: among them, the stage that broke it)}}. FAILURES(run) run_failures'. (Stage 667)
    With them, what a remote run on main's own tip failed (remote_known)."""
    r = os.environ.get("GITHUB_REPOSITORY") or repo()
    lookup = lookup or (lambda p: json.loads(gh("api", p)))
    failures = failures or (lambda run: run_failures(run, lookup=None))
    ancestor = ancestor or (lambda a, b: subprocess.run(["git", "-C", ROOT, "merge-base", "--is-ancestor", a, b],
                                                       capture_output=True).returncode == 0)
    global NEWEST_JUDGED
    known, newest_runs = {}, []
    for wf in KNOWN_WORKFLOWS:
        # (Stage 849) 100 read and DEPTH of those that finished kept: 33 cancelled in a row (2026-12-22) hid ghost.1
        got = lookup(f"repos/{r}/actions/workflows/{wf}/runs?branch=main&status=completed&per_page=100")
        runs = [w for w in got.get("workflow_runs", []) if w.get("conclusion") in ("success", "failure")
                and w.get("head_sha") and ancestor(w["head_sha"], main_sha)]
        runs.sort(key=lambda w: w.get("created_at", ""), reverse=True)
        runs = runs[:depth]
        if runs:
            newest_runs.append(runs[0])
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
                info = {"workflow": wf, "tree": tree, "run": runs[0]["id"], "run_sha": runs[0]["head_sha"],
                        "since": since["head_sha"],
                        "since_at": since.get("created_at", ""), "passed": passed,
                        "stages": landed_stages(passed, since["head_sha"], log)}
                # (Stage 1596) each kind of run that fails it, "trees": one alone was kept, and hid the other's
                trees = sorted({tree, *run_kinds(known.get(n, {}))})
                if n not in known or info["since_at"] < known[n]["since_at"]:
                    known[n] = info
                known[n]["trees"] = trees
    # (Stage 1360) when main's newest judged run began (the earliest, of its workflows): what it cleared was mended by then
    NEWEST_JUDGED = min((w.get("created_at", "") for w in newest_runs), default="") or None
    shown = remote_known(main_sha, r, lookup, failures, first_parent)
    if shown is None:  # (Stage 678) not read: what they last showed stands, a day at most (forgiven's own bound)
        shown = {n: i for n, i in ((before or known_before)() or {}).items() if i.get("workflow") == "remote.yml"}
        (say or (lambda t: print(t, file=sys.stderr, flush=True)))(f"the remote runs on main's tip not read: kept as known before: {', '.join(sorted(shown)) or 'none'}")
    # (Stage 699; the inbox, request 183) a remote run's failure cleared where the newest of main's own verifications,
    # on a main at or past the commit it failed on, ran the entry and passed it: carry_record stayed an alarm from a
    # remote run of the evening before, though main's verification passed it after Stage 671
    read = {}
    for n, info in list(shown.items()):
        for w in newest_runs:
            if not (info.get("run_sha") and ancestor(info["run_sha"], w["head_sha"])):
                continue
            f = read.setdefault(w["id"], failures(w["id"]))
            if any(n in v for v in f.get("ran", {}).values()) and not any(n in v for v in f.get("entries", {}).values()):
                shown.pop(n)
                break
    for n, info in shown.items():
        known.setdefault(n, info)
    return known


def known_before():
    """(Stage 678) Main's known failures as the conductor last kept them (tools/alarms.py note_known)."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import alarms
    return alarms.load(alarms.known_path(), {}).get("known") or {}


# (Stage 667) the remote runs read for those on main's own tip. (Stage 678) A page of them, a day's or so: of the newest
# thirty (four hours of a busy day) the one that showed carry_record would have left the list while main still failed it
REMOTE_RUNS = 100
REMOTE_ASKED = 30  # (Stage 678) of them, the commits asked of GitHub at most: those of this machine's git cost nothing


def commit_here(sha):
    """(Stage 678) A commit as GitHub's API gives it ({"parents", "files"}), from this machine's git; None where it is not
    here (a runner; another machine's run)."""
    r = subprocess.run(["git", "-C", ROOT, "show", "--no-renames", "--format=%P", "--name-only", sha, "--"], capture_output=True, text=True)
    if r.returncode != 0 or not r.stdout.strip():
        return None
    first, *files = r.stdout.splitlines()
    return {"parents": [{"sha": p} for p in first.split()], "files": [{"filename": f} for f in files if f]}


def remote_known(main_sha, r, lookup, failures, first_parent=None, depth=REMOTE_RUNS):
    """(Stage 667, the inbox: carry_record, 2026-12-21) The entries a remote run (remote.yml, `make remote-check`) on
    main's own tip failed: its commit main's first-parent commit with `.remote/` alone added, and no newer such run
    that ran the entry passed it. Main's verification runs an entry only where its key moved, and an entry whose key
    misses what it reads (carry_record's, before Stage 668) ran nowhere on main: a train that met it could not land,
    while a session had shown main's tip fails it. {entry: info as known_failures', "workflow" remote.yml}."""
    line = first_parent(main_sha) if first_parent else set(
        git_out("rev-list", "--first-parent", "-n", "400", main_sha).split())
    try:
        got = lookup(f"repos/{r}/actions/workflows/remote.yml/runs?status=completed&per_page={depth}")
    except Exception:  # (offline, GitHub's limit: not read, which is not "none")
        return None
    runs = sorted((w for w in got.get("workflow_runs", []) if w.get("conclusion") in ("success", "failure")
                   and str(w.get("head_branch", "")).startswith("run/") and w.get("head_sha")),
                  key=lambda w: w.get("created_at", ""), reverse=True)
    known, seen, asked = {}, set(), 0
    for w in runs:
        c = commit_here(w["head_sha"])
        if c is None:
            asked += 1
            if asked > REMOTE_ASKED:
                break
            try:
                c = lookup(f"repos/{r}/commits/{w['head_sha']}")
            except Exception:
                continue
        parents = [p.get("sha", "") for p in c.get("parents", [])]
        files = [f.get("filename", "") for f in c.get("files", [])]
        if len(parents) != 1 or parents[0] not in line or not files or not all(f.startswith(".remote/") for f in files):
            continue  # (a branch's run, or main's with more than the request: not main's own tip)
        f = failures(w["id"])
        for tree, names in f.get("ran", {}).items():
            for n in names:
                if n in seen:
                    continue  # (a newer run on main's line had it: its verdict stands)
                seen.add(n)
                if n in f.get("entries", {}).get(tree, []):
                    known[n] = {"workflow": "remote.yml", "tree": tree, "run": w["id"], "run_sha": parents[0],
                                "since": parents[0], "since_at": w.get("created_at", ""), "passed": "", "stages": []}
    return known


# ------------------------------------------------------------------------------------------------ (Stage 348) a run's cost

def iso_s(t):
    return calendar.timegm(time.strptime(t, "%Y-%m-%dT%H:%M:%SZ"))


def run_jobs(run_id, lookup=None):
    """A run's jobs as the API gives them (its latest attempt's), steps and all."""
    lookup = lookup or (lambda path: json.loads(gh("api", path)))
    jobs, page = [], 1
    while True:
        got = lookup(f"repos/{repo()}/actions/runs/{run_id}/jobs?per_page=100&page={page}&filter=latest")
        jobs += got.get("jobs", [])
        if len(got.get("jobs", [])) < 100 or page >= 10:
            return jobs
        page += 1


def job_kind_of(name):
    """A job's part of a gate: build, shard, godot, verdict or its own name ("gate (full) / shard-linux (3)": shard)."""
    leaf = name.rsplit(" / ", 1)[-1]
    for kind in ("shard", "build", "godot", "verdict"):
        if leaf.startswith(kind) or f"-{kind}" in leaf.split(" ")[0]:
            return kind
    return leaf.split(" ")[0]


def median(xs):
    xs = sorted(xs)
    n = len(xs)
    return 0.0 if not n else xs[n // 2] if n % 2 else (xs[n // 2 - 1] + xs[n // 2]) / 2


def run_cost(run, jobs):
    """(Stage 348) What a gate's run cost, from its jobs' times: its wall minutes (its creation to its last job's end),
    the minutes of them it waited for runners on its longest path (from the job that ended last back through the job
    whose end let each start: each one's creation to its start), its runner-minutes by part, and its shards: each one's
    tests (its step "run") and its setting up (the rest of its job), the slowest, the median, and their waits. RUN:
    the run's dict (id, name, created_at, updated_at, head_sha); JOBS: run_jobs's."""
    done = [j for j in jobs if j.get("started_at") and j.get("completed_at") and j.get("conclusion") != "skipped"]
    t0 = iso_s(run["created_at"])
    if not done:
        return {"run": run["id"], "sha": run.get("head_sha", ""), "wall_min": 0.0, "waited_min": 0.0,
                "runner_min": 0.0, "by_kind": {}, "shards": {}, "path": []}
    c, s, k = ({id(j): iso_s(j[f]) for j in done} for f in ("created_at", "started_at", "completed_at"))
    last = max(done, key=lambda j: k[id(j)])
    waited, path, j, first = 0.0, [], last, last
    while j is not None:
        waited += max(0, s[id(j)] - c[id(j)])
        path.append(j["name"])
        first = j
        before = [i for i in done if i is not j and k[id(i)] <= c[id(j)] + 2]
        j = max(before, key=lambda i: k[id(i)]) if before else None
    waited += max(0, c[id(first)] - t0)  # (the run's own wait for its first job)
    by_kind = {}
    for j in done:
        kind = job_kind_of(j["name"])
        by_kind[kind] = round(by_kind.get(kind, 0.0) + (k[id(j)] - s[id(j)]) / 60, 2)
    shards = []
    for j in done:
        if job_kind_of(j["name"]) != "shard":
            continue
        run_s = sum(iso_s(st["completed_at"]) - iso_s(st["started_at"]) for st in j.get("steps", [])
                    if st.get("name") == "run" and st.get("started_at") and st.get("completed_at"))
        m = re.search(r"\((\d+)\)", j["name"])
        shards.append({"index": int(m.group(1)) if m else -1, "tests_min": round(run_s / 60, 2),
                       "setup_min": round((k[id(j)] - s[id(j)] - run_s) / 60, 2),
                       "waited_min": round(max(0, s[id(j)] - c[id(j)]) / 60, 2)})
    sh = {}
    if shards:
        tests = sorted(x["tests_min"] for x in shards)
        slowest = max(shards, key=lambda x: x["tests_min"])
        sh = {"n": len(shards), "tests_min": round(sum(tests), 2), "median_min": round(median(tests), 2),
              "max_min": slowest["tests_min"], "slowest": slowest["index"],
              "setup_min": round(median(x["setup_min"] for x in shards), 2),
              "waited_max_min": max(x["waited_min"] for x in shards),
              "waited_min": round(sum(x["waited_min"] for x in shards), 2)}
    return {"run": run["id"], "sha": run.get("head_sha", ""), "at": run.get("created_at", ""),
            "conclusion": run.get("conclusion") or "",
            "wall_min": round((k[id(last)] - t0) / 60, 2), "waited_min": round(waited / 60, 2),
            "runner_min": round(sum(by_kind.values()), 2), "by_kind": by_kind, "shards": sh, "path": path[::-1]}


def cost_said(cost):
    """A run's cost as one line."""
    sh, kinds = cost.get("shards") or {}, cost.get("by_kind") or {}
    parts = [f"{kind} {m:.0f}" for kind, m in sorted(kinds.items(), key=lambda kv: -kv[1]) if kind != "shard"]
    if sh:
        parts.insert(0, f"{sh['n']} shards {kinds.get('shard', 0):.0f} (tests {sh['median_min']:.1f} min a shard, "
                        f"the slowest ({sh['slowest']}) {sh['max_min']:.1f}; {sh['setup_min']:.1f} to set each up)")
    return (f"{cost['wall_min']:.0f} min, {cost['waited_min']:.0f} of them waiting for runners; "
            f"{cost['runner_min']:.0f} runner-minutes: " + ", ".join(parts))


def run_cost_of(run_id, lookup=None, cache=True):
    """(Stage 348) run_cost of a run by its id: a finished run's kept in ci_usage/cost-<id>.json."""
    path = os.path.join(usage_dir(), f"cost-{run_id}.json")
    if cache:
        try:
            return json.load(open(path))
        except (OSError, ValueError):
            pass
    lookup = lookup or (lambda p: json.loads(gh("api", p)))
    run = lookup(f"repos/{repo()}/actions/runs/{run_id}")
    cost = run_cost(run, run_jobs(run_id, lookup))
    if cache and run.get("status") == "completed":
        os.makedirs(usage_dir(), exist_ok=True)
        json.dump(cost, open(path, "w"))
    return cost


def train_runs(since, lookup=None):
    """The trains' gate runs (the pre-land workflow on land/train*) finished since SINCE (YYYY-MM-DD), oldest first."""
    lookup = lookup or (lambda p: json.loads(gh("api", p)))
    out, page = [], 1
    while page <= 10:
        got = lookup(f"repos/{repo()}/actions/workflows/preland.yml/runs?status=completed&per_page=100&page={page}"
                     f"&created=>={since}")
        runs = got.get("workflow_runs", [])
        out += [r for r in runs if (r.get("head_branch") or "").startswith("land/train")
                and r.get("conclusion") in ("success", "failure")]
        if len(runs) < 100:
            break
        page += 1
    return sorted(out, key=lambda r: r.get("created_at", ""))


def shard_counts(costs, counts=None):
    """(Stage 348) What the trains' shards would have come to with other counts, from their own: each count's median
    shard phase (setting up and the slowest shard's tests: the tests split evenly, as unevenly as they were) and its
    runner-minutes a train (the tests, and a setting up a shard). Queues are not in it: fewer jobs wait less, as the
    costs' waits say. [(count, phase minutes, runner-minutes)]."""
    rows = [c["shards"] for c in costs if c.get("shards")]
    if not rows:
        return []
    n = int(median(r["n"] for r in rows))
    counts = counts or sorted({max(1, n // 2), max(1, (2 * n) // 3), n, n + n // 3})
    out = []
    for k in counts:
        phase, runner = [], []
        for r in rows:
            mean = r["tests_min"] / max(1, r["n"])
            spread = r["max_min"] / mean if mean > 0 else 1.0
            phase.append(r["setup_min"] + spread * r["tests_min"] / k)
            runner.append(r["tests_min"] + k * r["setup_min"])
        out.append((k, round(median(phase), 1), round(median(runner), 1)))
    return out


def costs_report(costs):
    """(Stage 348) The trains' costs: a line each, then their medians and what other shard counts would have come to."""
    lines = []
    for c in costs:
        lines.append(f"{c.get('at', '')[5:16].replace('T', ' ')} {str(c.get('sha', ''))[:9]} "
                     f"{'ok  ' if c.get('conclusion') == 'success' else 'FAIL'} {cost_said(c)}")
    if costs:
        med = median
        wall, waited = med([c["wall_min"] for c in costs]), [c["waited_min"] for c in costs]
        runner = med([c["runner_min"] for c in costs])
        build = med([(c.get("by_kind") or {}).get("build", 0.0) for c in costs])
        slow = [c["shards"]["max_min"] - c["shards"]["median_min"] for c in costs if c.get("shards")]
        lines.append(f"{len(costs)} trains: {wall:.0f} min each (the median), {med(waited):.0f} of them waiting for "
                     f"runners ({sum(waited):.0f} min in all, {100 * sum(waited) / max(1, sum(c['wall_min'] for c in costs)):.0f} %); "
                     f"{runner:.0f} runner-minutes a train; the build {build:.0f} min"
                     + (f"; the slowest shard past the median one {med(slow):.1f} min (at most {max(slow):.1f})"
                        if slow else ""))
        for k, phase, run_m in shard_counts(costs):
            lines.append(f"  with {k:2d} shards: their phase {phase:.1f} min, {run_m:.0f} runner-minutes a train "
                         "(waits aside)")
    return lines


def costs(since, lookup=None):
    got = [run_cost_of(r["id"], lookup) for r in train_runs(since, lookup)]
    for line in costs_report(got):
        print(line)
    return 0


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
        no_github()
        return self_test()
    try:
        if argv[0] == "landed" and len(argv) == 2:
            print(f"run={landed(argv[1])}")
            return 0
        if argv[0] == "train-states" and len(argv) == 4:
            train_states(*argv[1:], recent=recent_trains(os.environ.get("GITHUB_REF", "")))
            return 0
        if argv[0] == "early-results" and len(argv) == 4:  # (Stage 1010)
            early_results(*argv[1:])
            return 0
        if argv[0] == "branch-states" and len(argv) == 5:
            branch_states(*argv[1:])
            return 0
        if argv[0] == "quick-failed" and len(argv) == 2:
            return 1 if quick_failed(argv[1]) else 0
        if argv[0] == "branch-failures" and len(argv) in (2, 3):
            # (Stage 410) a ctest regex of the entries the branch's last gate failed on (nothing: none), why on stderr
            got, why = branch_failures(*argv[1:])
            print(f"ci: {argv[1]}'s last gate: {why}", file=sys.stderr)
            if got:
                print("^(" + "|".join(re.escape(n) for n in got) + ")$")
            return 0
        if argv[0] == "kit-key" and len(argv) == 2:
            print(kit_key(argv[1]))
            return 0
        if argv[0] == "kit-reuse" and len(argv) == 4:
            run = kit_reuse(*argv[1:])
            print(f"run={run or ''}")
            return 0 if run else 1
        if argv[0] == "objects-take" and len(argv) == 5:
            objects_take(*argv[1:])
            return 0
        if argv[0] == "objects-pack" and len(argv) == 5:
            name = objects_pack(*argv[1:])
            print(f"name={name or ''}")
            return 0 if name else 1
        if argv[:1] == ["trains-first"] and len(argv) in (2, 3):  # (Stage 1013; Stage 1927: the seconds at most)
            sys.path.insert(0, os.path.join(ROOT, "tools"))
            import commit_gate
            commit_gate.trains_first(commit_gate.gh_api(repo()), int(argv[1]), most=float(argv[2]) if len(argv) > 2 else None)
            return 0
        if argv == ["backstop-owed"]:
            print("true" if backstop_owed(lambda p: json.loads(gh("api", f"repos/{repo()}/{p}"))) else "false")
            return 0
        if argv[0] == "cancel-landed" and len(argv) == 2:
            cancel_landed(argv[1])
            return 0
        if argv[0] == "caches-trim" and len(argv) == 1:
            caches_trim()
            return 0
        if argv[0] == "main-red" and len(argv) == 1:
            red, run = main_red()
            if red and not recheck_due(run, json.loads(gh("api", f"repos/{repo()}/actions/workflows/verify-main.yml/runs?"
                                                                 "branch=main&per_page=30")).get("workflow_runs", []), time.time()):
                print(f"ci: main is red by run {run}; one goes, or it began under {VERIFY_EVERY_S // 3600} h ago: none started",
                      file=sys.stderr)
                red = False
            print(f"red={'true' if red else 'false'}\nrun={run or ''}")
            return 0
        if argv[0] == "compare" and len(argv) == 1:
            return compare()
        if argv[0] == "shards" and len(argv) in (2, 4):
            print(shards(*argv[1:]))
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
        if argv[0] == "waits" and len(argv) in (2, 3):
            return waits(*argv[1:])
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
        if argv[0] == "left" and len(argv) == 2:  # (Stage 1458)
            got = run_failures(run_id_of(argv[1]) or argv[1]).get("left") or {}
            for k in ("limit", "cover"):
                print(f"{k}: {len(got.get(k, []))}")
                for n in got.get(k, []):
                    print(f"  {n}")
            return 0
        if argv[0] == "failures" and len(argv) == 2:
            print(json.dumps(run_failures(argv[1]), indent=1))
            return 0
        if argv[0] == "known" and len(argv) in (1, 2):
            print(json.dumps(known_failures(argv[1] if len(argv) == 2 else git_out("rev-parse", "origin/main")), indent=1))
            return 0
        if argv[0] == "cost" and len(argv) == 2:
            for line in costs_report([run_cost_of(run_id_of(argv[1]) or argv[1])]):
                print(line)
            return 0
        if argv[0] == "costs" and len(argv) in (1, 3) and (len(argv) == 1 or argv[1] == "--since"):
            return costs(argv[2] if len(argv) == 3 else time.strftime("%Y-%m-%d", time.gmtime(time.time() - 2 * 86400)))
        if argv[0] == "gh" and len(argv) > 1:
            sys.stdout.write(gh(*argv[1:]))
            return 0
        if argv[0] == "reads" and len(argv) in (1, 2):
            return reads(int(argv[1]) if len(argv) == 2 else 60)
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
