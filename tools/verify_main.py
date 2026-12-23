#!/usr/bin/env python3
"""Main's full verification (Stage 118, docs/WORKFLOW.md, "Landing"; the user's rule, 2026-11-29): a land passes the
fast tier only; everything (the long tier, the sanitizers, every sample: `LEVEL=full ./gates.sh`) runs on main after,
when merges have stopped for a while, like a nightly; every entry run (the cache off), then the map of what each
entry reaches made again (`make impact-map`, tools/impact.py).

  verify_main.py merged SHA     # (make land) a merge to main: noted, and the verifier started if it is not running
  verify_main.py status         # the last verification, and what waits
  verify_main.py banner         # one line when the last verification failed (every make prints it), else nothing
  verify_main.py daemon         # (started by `merged`) the loop below
  verify_main.py refresh        # (Stage 210; the banner starts it) CI's verdicts on main, cached

(Stage 210) Main is verified on GitHub's runners (main.yml after a land, verify-main.yml once main is quiet, impact.yml
the map nightly; docs/WORKFLOW.md "CI"): the loop below no longer runs on this machine (2026-12-05: 81 minutes of the
map at every core while sessions waited on the CPU) unless VERIFY_LOCAL=1. `merged` notes the merge; the banner and
`status` read CI's newest verdict on main (cached, refreshed in the background past BANNER_S, 120 s; offline: nothing).

The loop (one daemon on the machine, a pid file):
- a verification starts QUIET (1800; Stage 189, 600 before) seconds after the last merge to main, (Stage 189) once the
  machine's load is under LOAD_MAX (its cores) or LOAD_WAIT (two hours) has passed waiting for it;
- a merge while one runs neither stops it nor starts another;
- when one ends, the next starts at once if main has been quiet for QUIET seconds and moved since what was verified,
  else once QUIET seconds have passed since the last merge;
- it idles out after a day with nothing to verify (the next merge starts it again).
It verifies in a worktree of its own (.claude/worktrees/verify-main, detached at the commit) and (Stage 123) takes a
ticket in the gates' queue like `make gates`, at the gates' priority (nice 10): beside another full gate, each took twice
as long. What changed is minutes (Stage 122), so a branch's `make gates` seldom waits long behind it.

(Stage 189) Off the cores a person waits on: 2026-12-04 it ran 9 hours of 24, 4-5 cores at a time, after 14 lands, at a
load of 42-48 on 12 cores (nice keeps no run off macOS's performance cores). So it starts once the machine is quiet (or
after two hours of waiting), its sanitizer run is in the scheduler's utility class (gates.sh, tools/qos.sh: it yields to
every interactive build and run), and under the sanitizers it leaves the entries over VERIFY_ASAN_MOST_S (600) seconds
there (column.2, controller.4, alum_lab.3 and .4: 13 to 33 minutes each, a run's critical path) to the week's uncached
run, which runs every entry.

(Stage 122) What changed, not everything again: the result cache at the full level (an entry whose inputs, by what it
reaches, passed a full verification is not run again: the same inputs give the same result), then the map of what each
entry reaches made again for the entries that ran (their reach may have moved). Once a week (VERIFY_UNCACHED_DAYS, 7)
everything runs, the cache off, and the whole map is made again: what a cache or a map could miss (a test that is not
deterministic, a reach the map lost) is caught there. 2026-11-30: uncached, on a third of the cores at nice 15, under
the day's load of 50 to 60, a verification had done 9 of 2,384 entries in two hours.

A failure is not reverted: it is made plain, the status file (~/Library/Caches/chem-game-v2/verify/status.json: the
commit, what failed, the log), a banner every make and gate prints, and a notification. An agent that sees it fixes
it on a branch and lands the fix; the next verification clears it. Verification is for catching what is subtle at
some point, not for being up to date.
"""
import hashlib
import json
import os
import re
import signal
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
QUIET = int(os.environ.get("VERIFY_QUIET_S", "1800"))
LOAD_MAX = float(os.environ.get("VERIFY_LOAD_MAX", str(os.cpu_count() or 4)))
LOAD_WAIT = int(os.environ.get("VERIFY_LOAD_WAIT_S", str(2 * 3600)))
ASAN_MOST_S = os.environ.get("VERIFY_ASAN_MOST_S", "600")
IDLE_OUT = int(os.environ.get("VERIFY_IDLE_OUT_S", str(24 * 3600)))
TIME_LIMIT = int(os.environ.get("VERIFY_TIME_LIMIT_S", str(6 * 3600)))  # (Stage 189: it yields, 4 h before)
POLL = int(os.environ.get("VERIFY_POLL_S", "30"))
UNCACHED_DAYS = float(os.environ.get("VERIFY_UNCACHED_DAYS", "7"))
LOCAL = os.environ.get("VERIFY_LOCAL", "0") == "1"   # (Stage 210) the loop on this machine, as before
BANNER_S = int(os.environ.get("VERIFY_BANNER_S", "120"))
CI_WORKFLOWS = (("main.yml", "main's gate after a land"), ("verify-main.yml", "main's sanitizers"),
                ("platforms.yml", "main on Windows, Linux and the web"),  # (Stage 893)
                ("samples.yml", "the sampled tests at every sample"),  # (Stage 995: once a day)
                ("smooth.yml", "what changes at once on the bench, SM1"))  # (Stage 545: once a day; tools/smooth_record.py)


def vdir():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    d = os.environ.get("VERIFY_DIR") or os.path.join(base, "chem-game-v2", "verify")
    os.makedirs(d, exist_ok=True)
    return d


def path(name):
    return os.path.join(vdir(), name)


def read(name, default=None):
    try:
        return json.load(open(path(name)))
    except (OSError, ValueError):
        return default


def write(name, value):
    tmp = path(name) + f".{os.getpid()}"
    with open(tmp, "w") as f:
        json.dump(value, f, indent=1, sort_keys=True)
    os.replace(tmp, path(name))


def git(*args, cwd=ROOT):
    return subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True).stdout.strip()


def primary():
    """The main checkout (the first worktree), where main is."""
    for line in git("worktree", "list", "--porcelain").splitlines():
        if line.startswith("worktree "):
            return line[9:]
    return ROOT


def alive(pid):
    try:
        os.kill(pid, 0)
        return True
    except (OSError, TypeError):
        return False


def daemon_pid():
    p = read("daemon.json", {})
    return p.get("pid") if alive(p.get("pid")) else None


def merged(sha):
    write("last_merge.json", {"sha": sha, "at": int(time.time())})
    if sys.platform == "darwin" and os.environ.get("MAIN_HOLDS", "1") != "0":  # (Stage 776) the land's holds, on main
        log = open(path("holds.log"), "a")
        subprocess.Popen([sys.executable, "-I", os.path.join(ROOT, "tools", "main_holds.py"), "run", sha], cwd=ROOT,
                         stdout=log, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, start_new_session=True)
    if not LOCAL:
        print("verify: main is verified on GitHub's runners (main.yml now, verify-main.yml once main is quiet): "
              "`tools/verify_main.py status`")
        return 0
    if daemon_pid():
        print(f"verify: noted the merge {sha[:9]}; the verifier runs when merges have stopped for {QUIET // 60} min")
        return 0
    log = open(path("daemon.log"), "a")
    subprocess.Popen([sys.executable, "-I", os.path.abspath(__file__), "daemon"], cwd=ROOT, stdout=log,
                     stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, start_new_session=True)
    print(f"verify: the verifier started; main is verified {QUIET // 60} min after the last merge")
    return 0


def failures_of(log_text):
    out = re.findall(r"^\s*\d+ - (\S+) \(Failed\)", log_text, re.M)
    out += [f"gate {g}" for g in re.findall(r"^(\w+)\s+\d+\s+FAIL$", log_text, re.M)]
    return sorted(set(out))


def ran_in(log_text):
    """(Stage 122) The release run's entries that ran, from the gates' log directory a verification's log names."""
    m = re.findall(r"logs: (\S+?)\)", log_text)
    try:
        text = open(os.path.join(m[-1], "ctest.log"), errors="replace").read() if m else ""
    except OSError:
        return None
    return sorted(set(re.findall(r"Test +#\d+: (\S+) \.", text)))


def notify(text):
    if sys.platform == "darwin":
        subprocess.run(["osascript", "-e", f'display notification "{text}" with title "chem-game-v2: main"'],
                       capture_output=True)


def verify(sha):
    """LEVEL=full ./gates.sh at SHA in the verifier's own worktree, a ticket in the gates' queue (Stage 123)."""
    tree = os.path.join(primary(), ".claude", "worktrees", "verify-main")
    if not os.path.isdir(tree):
        subprocess.run(["git", "worktree", "add", "--detach", tree, sha], cwd=primary(), capture_output=True)
    subprocess.run(["git", "checkout", "-q", "--detach", "--force", sha], cwd=tree, capture_output=True)
    write("running.json", {"sha": sha, "started": int(time.time()), "pid": os.getpid()})
    log = path("verify.log")
    t0 = time.time()
    # (Stage 122) what changed since a full verification passed it (the cache at the full level); every entry once a
    # week (the cache off). At the gates' priority, on every core: a third of them at nice 15 under the day's load ran
    # 9 entries in two hours (2026-11-30)
    uncached = time.time() - read("uncached.json", {}).get("at", 0) > UNCACHED_DAYS * 86400
    # (Stage 123) in the gates' queue (tools/gate_queue.sh, which nices it): beside a branch's `make gates` each took
    # twice as long (2026-11-30: two sanitizer runs on a load of 35)
    # (Stage 123) under the sanitizers, the cheapest entries that run every line the others run (the cover); the
    # week's uncached run, every entry
    env = dict(os.environ, LEVEL="full", GATE_CACHE="0" if uncached else "1", GATE_ASAN_COVER="0" if uncached else "1")
    # (Stage 189) under the sanitizers, no entry over ASAN_MOST_S seconds there but in the week's uncached run
    if not uncached and ASAN_MOST_S not in ("", "0"):
        env["ASAN_OWN_MOST_S"] = ASAN_MOST_S
    for k in ("GATE_QUEUE", "GATE_QUEUE_HELD"):
        env.pop(k, None)
    with open(log, "w") as f:
        print(f"verify: {sha[:9]}, " + ("every entry (the week's uncached run)" if uncached else "what changed since a "
              "full verification passed it"), file=f, flush=True)
        p = subprocess.Popen(["./gates.sh"], cwd=tree, env=env, stdout=f, stderr=subprocess.STDOUT,
                             start_new_session=True)
        try:
            rc = p.wait(timeout=TIME_LIMIT)
        except subprocess.TimeoutExpired:
            os.killpg(p.pid, signal.SIGTERM)
            p.wait()
            rc = -1
        # (Stage 131) the verdict as soon as the gates end: the map below is the next verification's, and took a
        # quarter of the wall (923 s of 3,148 at a6a1663) before a failure was said
        text = open(log, errors="replace").read()
        failed = failures_of(text) if rc != 0 else []
        result = {"sha": sha, "result": "ok" if rc == 0 else ("timeout" if rc == -1 else "FAIL"), "failed": failed,
                  "log": log, "ended": int(time.time()), "wall_s": int(time.time() - t0)}
        write("status.json", result)
        if rc != 0:
            notify(f"main's verification failed at {sha[:9]}: {', '.join(failed[:3]) or result['result']}")
        # (then what each entry reaches, mapped again on main: the result cache's keys, tools/impact.py; Stage 122: the
        # entries that ran, or every one after the uncached run)
        ran = None if uncached else ran_in(text)
        if rc == 0 and time.time() - t0 < TIME_LIMIT and ran != []:
            write("running.json", {"sha": sha, "started": int(t0), "pid": os.getpid(), "phase": "map"})
            m0 = time.time()
            # (Stage 126) and every entry whose map is old though its pass came from the cache: else the cover cannot
            # hold it until it runs again (2026-11-30: 278 such after a run stopped before its map)
            regex = [] if ran is None else [f"IMPACT_RE=^({'|'.join(re.escape(n) for n in ran)})$", "IMPACT_STALE=1"]
            m = subprocess.Popen(["nice", "-n", "10", "make", "-s", "impact-map"] + regex, cwd=tree, env=env, stdout=f,
                                 stderr=subprocess.STDOUT, start_new_session=True)
            try:
                m.wait(timeout=max(60, TIME_LIMIT - (time.time() - t0)))
            except subprocess.TimeoutExpired:
                os.killpg(m.pid, signal.SIGTERM)
                m.wait()
            result["map_s"] = int(time.time() - m0)
            write("status.json", result)
    if uncached and rc == 0:
        write("uncached.json", {"sha": sha, "at": int(time.time())})
    try:
        os.unlink(path("running.json"))
    except OSError:
        pass
    return result


def decide(now, last_merge_at, main_tip, verified, load=0.0):
    """What the loop does, between verifications (one runs at a time, so a merge during one waits for it to end):
    ("verify", 0) now, or ("wait", seconds): main verified already, or merged less than QUIET seconds ago, or (Stage 189)
    the machine busier than LOAD_MAX and not yet LOAD_WAIT seconds past the quiet."""
    if not main_tip or main_tip == verified:
        return ("wait", POLL)
    quiet_for = now - (last_merge_at or 0)
    if quiet_for < QUIET:
        return ("wait", min(POLL, QUIET - quiet_for + 1))
    if load > LOAD_MAX and quiet_for - QUIET < LOAD_WAIT:
        return ("wait", POLL)
    return ("verify", 0)


def load1():
    try:
        return os.getloadavg()[0]
    except OSError:
        return 0.0


def own_code(me):
    try:
        with open(me, "rb") as f:
            return hashlib.sha256(f.read()).hexdigest()
    except OSError:
        return None


def daemon():
    if not LOCAL:  # (Stage 210) a daemon started before: it stops when it runs this file again
        print("verify: main is verified on GitHub's runners now; the daemon stops (VERIFY_LOCAL=1: as before)", flush=True)
        return 0
    if daemon_pid() and daemon_pid() != os.getpid():
        return 0
    write("daemon.json", {"pid": os.getpid(), "started": int(time.time())})
    idle_since = time.time()
    me = os.path.abspath(__file__)
    code = own_code(me)
    while True:
        # (Stage 126) a land that changed this file is this daemon's next verification's: it runs itself again (the
        # same process, so the same pid), not the code it was started with (2026-11-30: Stage 123's cover landed and
        # the daemon started at Stage 122's land went on without it)
        if own_code(me) != code:
            print(f"verify: {me} changed; the daemon runs it again", flush=True)
            os.execv(sys.executable, [sys.executable, "-I", me, "daemon"])
        last = read("last_merge.json", {})
        main_tip = git("rev-parse", "main", cwd=primary())
        what, seconds = decide(time.time(), last.get("at"), main_tip, read("status.json", {}).get("sha"), load1())
        if what == "verify":
            verify(main_tip)
            idle_since = time.time()
            continue
        if time.time() - idle_since > IDLE_OUT:
            return 0
        time.sleep(seconds)


def self_test():
    """The user's rule, decided: 10 minutes after the last merge; at once after a verification if quiet and moved."""
    q = QUIET
    assert decide(1000, 1000 - q + 5, "b", "a")[0] == "wait"             # merged 595 s ago: waits
    assert decide(1000, 1000 - q, "b", "a") == ("verify", 0)             # 600 s quiet, moved: verifies
    assert decide(1000, 1000 - 2 * q, "a", "a")[0] == "wait"             # quiet, but main verified as it is: waits
    assert decide(10**6, None, "b", None) == ("verify", 0)                # never verified, no merge noted: verifies
    w = decide(1000, 1000 - 100, "b", "a")                               # merged 100 s ago: waits at most a poll
    assert w[0] == "wait" and 0 < w[1] <= POLL
    # (Stage 189) a busy machine: waits, up to LOAD_WAIT past the quiet; a quiet one, at once
    busy = LOAD_MAX + 1
    assert decide(1000, 1000 - q, "b", "a", busy) == ("wait", POLL)      # quiet just now, the load high: waits
    assert decide(1000, 1000 - q - LOAD_WAIT, "b", "a", busy) == ("verify", 0)  # waited LOAD_WAIT for it: verifies
    assert decide(1000, 1000 - q, "b", "a", LOAD_MAX - 1) == ("verify", 0)      # quiet and the load low: verifies
    assert decide(10**6, None, "b", None, busy) == ("verify", 0)          # no merge noted: long past the wait
    # (Stage 122) the entries a verification ran, from its gates' log directory
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        open(os.path.join(d, "ctest.log"), "w").write("  1/3 Test  #12: chem_tests.a.1 ......   Passed    1.0 sec\n"
                                                     "  2/3 Test #400: lab_tests.b.2 .......   Passed    2.0 sec\n")
        assert ran_in(f"total 9 ok   (wall; LEVEL=full, logs: {d})\n") == ["chem_tests.a.1", "lab_tests.b.2"]
        assert ran_in("no logs named") == []
    # (Stage 210) CI's verdicts: each workflow's newest finished run (a cancelled one says nothing); a failure is said
    runs = {"main.yml": [{"status": "completed", "conclusion": "failure", "headSha": "a" * 40, "url": "u1", "createdAt": "1"},
                         {"status": "completed", "conclusion": "success", "headSha": "b" * 40, "url": "u2", "createdAt": "2"},
                         {"status": "in_progress", "conclusion": None, "headSha": "c" * 40, "url": "u3", "createdAt": "3"}],
            "verify-main.yml": [{"status": "completed", "conclusion": "failure", "headSha": "d" * 40, "url": "u4", "createdAt": "1"},
                                {"status": "completed", "conclusion": "cancelled", "headSha": "e" * 40, "url": "u5", "createdAt": "2"}],
            "platforms.yml": [], "samples.yml": [], "smooth.yml": []}  # (Stage 545: not walked yet: nothing said)
    v = ci_verdicts(lambda wf: runs[wf])
    assert v["main.yml"]["url"] == "u2" and v["verify-main.yml"]["url"] == "u4", v
    assert [wf for wf, _ in failing(v)] == ["verify-main.yml"]
    assert failing(ci_verdicts(lambda wf: [])) == []
    print("verify_main: self-test ok")
    return 0


def status():
    if not LOCAL:
        refresh()
        verdicts = (read("ci_status.json", {}) or {}).get("verdicts", {})
        for wf, what in CI_WORKFLOWS:
            v = verdicts.get(wf)
            print(f"verify: {what} ({wf}): " + (f"{v['conclusion']} at {v['sha'][:9]}, {v['at']}; {v['url']}" if v else "none yet"))
        return 0
    done, running, last = read("status.json"), read("running.json"), read("last_merge.json", {})
    if done:
        print(f"verify: main at {done['sha'][:9]}: {done['result']}" + (f" ({', '.join(done['failed'])})" if done.get("failed") else "")
              + f", {time.strftime('%m-%d %H:%M', time.localtime(done['ended']))}, {done['wall_s']} s"
              + (f" (then its map, {done['map_s']} s)" if done.get("map_s") is not None else "") + f"; log {done['log']}")
    else:
        print("verify: nothing verified yet")
    if running and alive(running.get("pid")):
        print(f"verify: {'mapping what each entry reaches at' if running.get('phase') == 'map' else 'verifying'} "
              f"{running['sha'][:9]} since {time.strftime('%H:%M', time.localtime(running['started']))}")
    if last.get("at"):
        wait = max(0, QUIET - (time.time() - last["at"]))
        print(f"verify: last merge {last['sha'][:9]} at {time.strftime('%m-%d %H:%M', time.localtime(last['at']))}"
              + (f"; the next verification in {int(wait // 60)} min at the earliest" if wait else ""))
        if not wait and not (running and alive(running.get("pid"))) and load1() > LOAD_MAX:
            print(f"verify: waiting for the load ({load1():.0f}) to fall under {LOAD_MAX:.0f}, at most until "
                  + time.strftime('%H:%M', time.localtime(last["at"] + QUIET + LOAD_WAIT)))
    print("verify: the verifier " + ("is running" if daemon_pid() else "is not running (make land starts it)"))
    return 0


def ci_verdicts(runs_of):
    """(Stage 210) Each of main's verifying workflows' newest finished run: {workflow: {conclusion, sha, url, at}}.
    RUNS_OF(workflow): its newest runs on main (gh run list's JSON)."""
    out = {}
    for wf, _ in CI_WORKFLOWS:
        done = [r for r in runs_of(wf) if r.get("status") == "completed" and r.get("conclusion") not in ("cancelled", "skipped")]
        if done:
            r = max(done, key=lambda r: r.get("createdAt", ""))
            out[wf] = {"conclusion": r.get("conclusion"), "sha": r.get("headSha", ""), "url": r.get("url", ""),
                       "at": r.get("createdAt", "")}
    return out


def refresh():
    def runs_of(wf):
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import ci  # (Stage 626) through the shared reader
        try:
            return json.loads(ci.gh("run", "list", "--workflow", wf, "--branch", "main", "--limit", "20", "--json",
                                    "status,conclusion,headSha,url,createdAt"))
        except ci.Offline as e:
            raise OSError(str(e))
    try:
        write("ci_status.json", {"checked": int(time.time()), "verdicts": ci_verdicts(runs_of)})
    except (OSError, ValueError, subprocess.TimeoutExpired):
        write("ci_status.json", dict(read("ci_status.json", {}) or {}, checked=int(time.time())))
    return 0


def failing(verdicts):
    return [(wf, v) for wf, v in sorted(verdicts.items()) if v.get("conclusion") not in ("success", None)]


def banner():
    if not LOCAL:
        cached = read("ci_status.json", {}) or {}
        if time.time() - cached.get("checked", 0) > BANNER_S:
            write("ci_status.json", dict(cached, checked=int(time.time())))  # (one refresh at a time)
            subprocess.Popen([sys.executable, "-I", os.path.abspath(__file__), "refresh"], cwd=ROOT,
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, stdin=subprocess.DEVNULL,
                             start_new_session=True)
        for wf, v in failing(cached.get("verdicts", {})):
            print(f"!! main's verification failed at {v['sha'][:9]} ({dict(CI_WORKFLOWS).get(wf, wf)}: {v['url']}): "
                  "fix it on a branch and land the fix", file=sys.stderr)
        return 0
    done = read("status.json")
    if done and done.get("result") != "ok":
        print(f"!! main's verification failed at {done['sha'][:9]} ({', '.join(done.get('failed', [])[:4]) or done['result']}):"
              f" fix it on a branch and land the fix (log {done['log']}; tools/verify_main.py status)", file=sys.stderr)
    return 0


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    cmd = argv[0]
    if cmd == "merged" and len(argv) > 1:
        return merged(argv[1])
    if cmd == "daemon":
        return daemon()
    if cmd == "status":
        return status()
    if cmd == "banner":
        return banner()
    if cmd == "refresh":
        return refresh()
    if cmd == "--self-test":
        return self_test()
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
