#!/usr/bin/env python3
"""(Stage 364) Whether a branch's push runs its commit gate, and on how many shards (stage.yml's `decide` job;
docs/TDD_364_GATES_YIELD.md).

    commit_gate.py decide SHA BEFORE      # prints go=true|false, shards=N, godot=true|false for $GITHUB_OUTPUT, why on stderr
    commit_gate.py ask [--no-wait]        # (Stage 477) this worktree's branch's gate asked on its pushed tip
    commit_gate.py --self-test

- **Nothing to gate** where main holds the commit already (make land's push of a landed branch).
- **A tree already gated:** where every commit since an earlier one changed documents alone (docs/, CHANGELOG.md;
  none at all: a sign-off), and that one's gate passed or is still running, there is nothing new to gate. A gate
  cancelled (or never run: a push skipped here) judged nothing: the one before it is looked at, back to LOOK_BACK
  commits. A gate that failed below gates this one. Before (Stage 275), only the push's own `before` was looked at
  and only a gate that had passed counted, and an empty commit (no files) ran a whole gate: 2026-12-07 to 09, 57
  such runs, 20 runner-hours (tools/dev_kpi.py's measure, Stage 361).
- **A train first:** while a train's gate (preland.yml on land/train*) runs or waits, a commit gate runs on
  YIELD_SHARDS shards at most, not SHARDS: the same work, longer, so the train meets free runners. GitHub's free Linux
  runners are about twenty at once; while the trains waited for runners on 2026-12-09, branch gates held 46 % of the
  busy ones (one gate: up to 12 shards, a build and the Godot job).
- **(Stage 408) One share for every run but a train's** (`share_now`; docs/TDD_408_TRAIN_FIRST.md): a yield a run
  left each run its own few shards, and three to five branch gates at once held 11 to 20 of the twenty runners while
  a train's shards waited (2026-12-09/10: a train's last shard started 14 to 34 minutes after its build). While a
  train runs or waits, a run off land/* takes what the others leave of RUNNERS less TRAIN_NEEDS: the Linux jobs every
  other run holds or waits for (a train's own aside) are counted when it plans, at least one shard; (Stage 501) three while what the others run, not what
  they hold back, is little. ci.py's
  parallel_of (every gate.yml run: branches, main, its verification, dispatch) and remote.py's parallel_now ask it.
- **(Stage 477) Asked, never on a push** (`ask`; docs/TDD_477_GATE_WHEN_ASKED.md): stage.yml runs on a dispatch alone.
  the conductor asks it of a queued tip no gate judges that would share a train (and holds the branch while it runs,
  Stage 447; Stage 489: one that rides alone boards at once, and one queued behind a train under way has it asked
  then), make play-ready of a tip ready to look at, make remote-check of one it is asked to wait for. A tip some gate
  judges already (its own, or one below it through documents alone: `judged`) asks nothing.
"""
import calendar
import contextlib
import io
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

VERDICT = "gate (commit) / verdict"
GATE_JOBS = "gate (commit) / "  # (Stage 447) the gate's jobs, the verdict's among them
BUILD_JOBS = ("build", "godot")  # (Stage 499) the gate's jobs whose failure is its verdict
DOCS = ("docs/",)
DOC_FILES = ("CHANGELOG.md",)
LOOK_BACK = 8
SHARDS = 12
YIELD_SHARDS = 4
def runners_of(value):
    """(Stage 729) GitHub's Linux runners at once, as the repository variable CI_RUNNERS says (the workflows pass it in
    the environment): 20 where it is unset or not a number. GitHub Pro's 40 (Stage 722) is set there once GitHub runs
    them (`gh variable set CI_RUNNERS --body 40`): on 2026-12-22 it still ran 20 at once with 30 waiting."""
    try:
        return max(20, min(500, int(str(value).strip())))
    except (TypeError, ValueError):
        return 20


RUNNERS = runners_of(os.environ.get("CI_RUNNERS"))  # (Stage 408) GitHub's Linux runners at once; (Stage 729) the variable's
SHARE_BESIDE = 3 if RUNNERS < 40 else 6  # (Stage 501, docs/TDD_501_SHARE_BY_RUNNING.md) a run's shards at once beside a train, while the
OTHERS_RUN = RUNNERS - 6  # others' jobs a runner runs leave them of this many (14 of 20; Stage 722: 34 of 40)
TRAIN_SHARDS = 24 if RUNNERS >= 40 else 12  # (Stage 735) preland.yml's linux-shards, by the same variable
TRAIN_NEEDS = TRAIN_SHARDS + 2  # a train's full gate at once: its shards, its build (a stacked train's) and the Godot job


def gh_api(repo):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import ci  # (Stage 626) through the shared reader (tools/ci.py gh)

    def api(path, fresh=False):
        try:
            return json.loads(ci.gh("api", f"repos/{repo}/{path}", fresh=fresh))
        except ci.Offline as e:
            raise RuntimeError(str(e)[:200])
    api.fresh = lambda path: api(path, fresh=True)  # (Stage 1477) never the shared reader's saved answer
    return api


def documents(files):
    return all(f.startswith(DOCS) or f in DOC_FILES for f in files)


def verdict_of(api, sha):
    """The commit gate's verdict on SHA: 'passed', 'running', 'failed' or None (none, or cancelled: it judged nothing)."""
    return verdict_url_of(api, sha)[0]


def run_number(check):
    """The workflow run a check's page is of (.../actions/runs/N/job/M), 0 where unknown."""
    m = re.search(r"/actions/runs/(\d+)", check.get("details_url") or check.get("html_url") or "")
    return int(m.group(1)) if m else 0


def verdict_url_of(api, sha):
    """(Stage 447) verdict_of's verdict and its check's page (its run's: .../actions/runs/N/job/M), or (None, None)."""
    runs = api(f"commits/{sha}/check-runs?per_page=100").get("check_runs", [])
    mine = [r for r in runs if (r.get("name") or "").endswith(VERDICT)]
    if not mine:
        # (Stage 499, docs/TDD_499_ONE_WAY_ABOARD.md) its build or its Godot job failed: its verdict can only be failed,
        # said now, not once its shards end (stage-474's: 54 minutes later). Of the newest run alone: one ended with no
        # verdict may lie beside the one asked after it
        ours = [r for r in runs if (r.get("name") or "").startswith(GATE_JOBS)]
        newest = max((run_number(r) for r in ours), default=0)
        for r in ours:
            if (run_number(r) == newest and r["name"][len(GATE_JOBS):].startswith(BUILD_JOBS)
                    and r.get("status") == "completed" and r.get("conclusion") in ("failure", "timed_out")):
                return "failed", r.get("details_url") or r.get("html_url")
        # (Stage 447) the verdict's job is made once the shards end: a gate under way is its other jobs (and stage.yml's
        # decide, before them), one of them not ended
        going = [r for r in runs if ((r.get("name") or "").startswith(GATE_JOBS) or r.get("name") == "decide")
                 and r.get("status") != "completed"]
        if going:
            return "running", going[0].get("details_url") or going[0].get("html_url")
        return None, None
    r = max(mine, key=lambda r: r.get("started_at") or "")
    url = r.get("details_url") or r.get("html_url")
    if r.get("status") != "completed":
        return "running", url
    return {"success": "passed", "failure": "failed", "timed_out": "failed"}.get(r.get("conclusion")), url


def judged(api, sha, look_back=LOOK_BACK):
    """(Stage 447, docs/TDD_447_RED_BOARDS_NOT.md) The commit gate's verdict that judges SHA's tree, for a train:
    SHA's own, else the nearest commit below it whose gate judged something (passed, running or failed), every commit
    since it documents alone (a sign-off: none at all). (verdict, the commit judged, its check's page); (None, None,
    None) where no gate judges it (code since a commit no gate judged, or none in LOOK_BACK)."""
    candidate, since = sha, False
    for _ in range(look_back + 1):
        v, url = verdict_url_of(api, candidate)
        if v == "failed" and since:
            # (Stage 751) documents changed since a failed gate: a document check may be what they fix (746's CHANGELOG
            # for changelog_form was refused its land): gated again. A sign-off alone over it stays failed
            return None, None, None
        if v is not None:
            return v, candidate, url
        parents = api(f"commits/{candidate}").get("parents", [])
        if not parents:
            return None, None, None
        parent = parents[0]["sha"]
        files = [f["filename"] for f in api(f"compare/{parent}...{sha}").get("files", [])]
        if not documents(files):
            return None, None, None
        since = bool(files)  # (Stage 751) documents changed between the parent and SHA
        candidate = parent
    return None, None, None


def gated_tree(api, sha, before):
    """(an earlier commit whose gate covers SHA's tree but its documents, or None; why)."""
    candidate = before if before and set(before) != {"0"} else None
    if candidate is None:
        parents = api(f"commits/{sha}").get("parents", [])
        candidate = parents[0]["sha"] if parents else None
    for _ in range(LOOK_BACK):
        if candidate is None:
            return None, "no earlier commit to look at"
        files = [f["filename"] for f in api(f"compare/{candidate}...{sha}").get("files", [])]
        if not documents(files):
            return None, f"code or data changed since {candidate[:9]}"
        v = verdict_of(api, candidate)
        if v in ("passed", "running"):
            return candidate, f"documents alone ({len(files)} files) since {candidate[:9]}, whose gate {v}"
        if v == "failed":
            return None, f"the gate failed on {candidate[:9]}: this one gates again"
        parents = api(f"commits/{candidate}").get("parents", [])
        candidate = parents[0]["sha"] if parents else None
    return None, f"no gate in the last {LOOK_BACK} commits"


def train_running(api):
    """Whether a train's gate runs or waits now (preland.yml on land/train*)."""
    for status in ("in_progress", "queued"):
        runs = api(f"actions/workflows/preland.yml/runs?status={status}&per_page=20").get("workflow_runs", [])
        if any((r.get("head_branch") or "").startswith("land/train") for r in runs):
            return True
    return False


HOLD_MOST_S = float(os.environ.get("CI_HOLD_MOST_S") or 600)  # (Stage 1013) a run's shards held back for trains, at most
HOLD_POLL_S = 60.0
# (Stage 1927, docs/TDD_1927_TRAINS_FIRST.md; the Judge's yes, 2027-01-02) a session's ask gave way 10 min, then asked beside a train that waited yet: a
# train's job waited 22 min for a runner in the median, and the train took 80
ASK_HOLD_S = float(os.environ.get("CI_ASK_HOLD_S") or 2700)
LONG_POLL_S = 180.0  # (Stage 1927) a hold of hours (main's walk and samples) looks less often: GitHub's allowance is shared


def trains_waiting(api):
    """(Stage 1013) How many Linux jobs of trains' gates (preland.yml on land/train*) wait for a runner now. A job is made
    once what it needs has ended, so one that is queued wants a runner and nothing else."""
    runs = api("actions/workflows/preland.yml/runs?per_page=30").get("workflow_runs", [])
    return sum(1 for r in runs if r.get("status") != "completed" and (r.get("head_branch") or "").startswith("land/train")
               for j in api(f"actions/runs/{r['id']}/jobs?filter=latest&per_page=100").get("jobs", [])
               if j.get("status") == "queued" and linux(j))


# (Stage 1379, docs/TDD_1379_BEFORE_THE_SHARDS.md; the inbox's yes, 2026-12-25 11:45) a train wants some eight runners at once as its
# build ends. trains_waiting sees them only then, and what was asked while it built had the runners: 13 jobs of branch gates and
# remote runs a train, 3 runners free, its last shard started 7 min later. A build this old counts as jobs that wait.
# CI_HOLD_BUILD=0: as before
HOLD_BUILD = os.environ.get("CI_HOLD_BUILD", "1")
BUILD_NEAR_S = float(os.environ.get("CI_BUILD_NEAR_S") or 300)


def trains_building(api, now=None):
    """(Stage 1379) How many trains' gates have a build that has run BUILD_NEAR_S and no shard's job made yet."""
    if HOLD_BUILD == "0":
        return 0
    now, n = time.time() if now is None else now, 0
    for r in api("actions/workflows/preland.yml/runs?per_page=30").get("workflow_runs", []):
        if r.get("status") == "completed" or not (r.get("head_branch") or "").startswith("land/train"):
            continue
        jobs = api(f"actions/runs/{r['id']}/jobs?filter=latest&per_page=100").get("jobs", [])
        if any("shard-" in (j.get("name") or "") for j in jobs):
            continue
        n += any("build-linux" in (j.get("name") or "") and j.get("status") == "in_progress" and j.get("started_at")
                 and now - calendar.timegm(time.strptime(j["started_at"], "%Y-%m-%dT%H:%M:%SZ")) >= BUILD_NEAR_S for j in jobs)
    return n


def trains_wanting(api):
    """(Stage 1379) Trains' jobs that wait for a runner, and builds whose shards will soon: what a session's asks and remote runs
    give way to. Main's own gate gives way to the first alone (trains_waiting)."""
    return trains_waiting(api) + trains_building(api)


def gates_waiting(api):
    """(Stage 1884) How many branches' own gates (stage.yml) wait for a runner with no job of theirs on one: GitHub calls such a run queued. One question."""
    return len(api("actions/workflows/stage.yml/runs?status=queued&per_page=30").get("workflow_runs", []))


def trains_first(api, n, waiting=None, sleep=time.sleep, clock=time.time, most=None, say=None):
    """(Stage 1013) A run off land/* about to start its N shards waits here while a train's job waits for a runner,
    HOLD_MOST_S at most: GitHub gives a free runner to whoever asked first, and knows no priority. This holds the one
    runner that asks, not N. One shard is not held (it would free nothing). The seconds held; GitHub's silence holds none.
    (Stage 1331) SAY: an ask held on a session's Mac, told there."""
    if n < 2:
        return 0.0
    most = HOLD_MOST_S if most is None else most
    poll = HOLD_POLL_S if most <= ASK_HOLD_S else LONG_POLL_S
    waiting = waiting or (lambda: trains_waiting(api))
    began, said = clock(), False
    while True:
        try:
            jobs = waiting()
        except Exception as e:
            print(f"ci: whether a train waits could not be asked ({str(e)[:120]}): not held", file=sys.stderr)
            break
        held = clock() - began
        if not jobs or held + poll > most:
            if said and say:
                say(f"waited {held / 60:.0f} min for the trains; asked now" + (" (they wait yet)" if jobs else ""))
            elif said:
                print(f"ci: {n} shards held {held / 60:.0f} min for the trains" + (f"; {jobs} of theirs wait yet" if jobs else ""),
                      file=sys.stderr)
            break
        if not said and say:
            say(f"a train's jobs wait for a runner, or will as its build ends, or {GATES_MOST} branches' gates run already: the gate is asked in its turn, in {most / 60:.0f} min at most. It "
                "waits here, on no runner and no slot of this Mac; run it in the background")
            said = True
        if not said:
            print(f"ci: {jobs} jobs of a train wait for a runner: {n} shards held, {most / 60:.0f} min at most", file=sys.stderr)
            said = True
        sleep(poll)
    return clock() - began


def linux(job):
    return any("ubuntu" in (label or "") for label in job.get("labels") or [])


def held_by_others(api, own_run=None):
    """(Stage 408) The Linux jobs that every run but a train's (land/train*) and OWN_RUN holds or waits for now:
    (their count, {workflow file: count}, (Stage 501) how many of them run: a shard its run's share keeps back is
    queued too)."""
    held, seen, running = {}, set(), 0
    for status in ("in_progress", "queued"):
        for r in api(f"actions/runs?status={status}&per_page=100").get("workflow_runs", []):
            if r.get("id") in seen or str(r.get("id")) == str(own_run or ""):
                continue
            seen.add(r.get("id"))
            if (r.get("head_branch") or "").startswith("land/train"):
                continue
            jobs = api(f"actions/runs/{r.get('id')}/jobs?filter=latest&per_page=100").get("jobs", [])
            n = sum(1 for j in jobs if j.get("status") in ("in_progress", "queued") and linux(j))
            running += sum(1 for j in jobs if j.get("status") == "in_progress" and linux(j))
            if n:
                w = (r.get("path") or r.get("name") or "?").split("/")[-1]
                held[w] = held.get(w, 0) + n
    return sum(held.values()), held, running


def share_now(n, api=None, own_run=None, most=None, train=None, held=None, least=1):
    """(Stage 408) How many of a run's N shards (off land/*) run at once: all of them with no train's gate running
    or waiting; with one (MOST at most), what the others (HELD(): (count, by workflow)) leave of RUNNERS less TRAIN_NEEDS,
    (Stage 501) or SHARE_BESIDE of them while the others' running jobs (HELD's third, else its count) leave it of
    OTHERS_RUN, at least one ((Stage 524) LEAST: main's sanitizers, three). (shards, why). GitHub's API refused: all
    of them, as before."""
    n = max(1, n)
    train = train or (lambda: train_running(api))
    held = held or (lambda: held_by_others(api, own_run))
    try:
        if not train():
            return n, "no train's gate runs"
        others, by, *more = held()
    except Exception as e:
        return n, f"the runners could not be counted ({str(e)[:120]}): every shard at once"
    free = RUNNERS - TRAIN_NEEDS - others
    # (Stage 501) the others' count holds the shards their own share keeps back, which want no runner, so nearly every
    # run beside a train was told one, and kept it to its end whatever the trains did after. What runs is counted
    # beside it: three shards while it is little, one when the runners are full
    running = more[0] if more else others
    k = max(1, min(n, max(free, min(SHARE_BESIDE, OTHERS_RUN - running), least), most or n))
    said = ", ".join(f"{w} {c}" for w, c in sorted(by.items(), key=lambda x: -x[1])) or "none"
    return k, (f"a train's gate runs or waits: {k} of {n} shards at once ({others} Linux jobs held by the others, {running} running: {said};"
               f" {RUNNERS} runners, the train's {TRAIN_NEEDS})")


ASK_SEEN_S = 180  # (Stage 477) a dispatched gate's run waited for, to be seen on its commit (a train holds it then)
ASK_POLL_S = 10


def dispatch_gh(branch):
    r = subprocess.run(["gh", "workflow", "run", "stage.yml", "--ref", branch], capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(r.stderr.strip()[:200] or "gh workflow run refused")


def origin_tip(branch):
    """(Stage 676) BRANCH's tip on origin as git ls-remote says it now, or None: the API's answer comes through the shared
    reader, which may give an older one (a branch pushed minutes before was refused its gate so, 2026-12-21)."""
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    try:
        out = subprocess.run(["git", "-C", root, "ls-remote", "origin", f"refs/heads/{branch}"], capture_output=True, text=True,
                             timeout=60).stdout.split()
    except (OSError, subprocess.TimeoutExpired):
        return None
    return out[0] if out else None


# (Stage 1988, docs/TDD_1988_EIGHT_GATES_AT_ONCE.md; the Judge, 2027-01-02) The branches' gates at the runners at once. A gate was held only
# while a train waited, so between two trains all went, and the next train stood behind them: 35 and 40 minutes on 2027-01-02, fifteen gates
# before it. Past this many the next waits on its Mac, first asked first. 0: as before
GATES_MOST = int(os.environ.get("CI_GATES_MOST") or 8)
ASKED_SHOWS_S = 60.0  # a gate just asked counts so long by its ticket: GitHub lists its run some seconds later


def gates_live(api):
    """(Stage 1988) How many branches' own gates have not ended."""
    return sum(r.get("status") != "completed" for r in api("actions/workflows/stage.yml/runs?per_page=50").get("workflow_runs", []))


class Turn:
    """(Stage 1988) An ask's place among those that wait on this Mac: a file named by when it came and its process. One whose process has
    ended is none."""

    def __init__(self, folder=None, now=time.time, pid=None):
        self.folder = folder or os.path.join(os.path.expanduser("~/Library/Caches/chem-game-v2"), "gate_turns")
        self.now, self.pid = now, pid or os.getpid()
        self.name = f"{now():017.6f}-{self.pid}"
        os.makedirs(self.folder, exist_ok=True)
        open(os.path.join(self.folder, self.name), "w").close()

    def ahead(self, alive=None):
        """Those that came before and wait yet, and those asked in the last minute."""
        n = 0
        for f in sorted(os.listdir(self.folder)):
            path = os.path.join(self.folder, f)
            try:
                if f.endswith(".asked"):
                    if self.now() - os.path.getmtime(path) < ASKED_SHOWS_S:
                        n += 1
                    else:
                        os.remove(path)
                elif f < self.name:
                    if (alive or _alive)(int(f.split("-")[1])):
                        n += 1
                    else:
                        os.remove(path)
            except (OSError, ValueError, IndexError):
                pass
        return n

    def over(self, asked=True):
        path = os.path.join(self.folder, self.name)
        try:
            if asked:
                os.utime(path, (self.now(), self.now()))
                os.replace(path, path + ".asked")
            else:
                os.remove(path)
        except OSError:
            pass


def _alive(pid):
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    except OSError:
        pass
    return True


def gates_over(api, turn, most=None):
    """(Stage 1988) By how many the gates at the runners and the asks before TURN pass what is let go at once; 0: its turn."""
    most = GATES_MOST if most is None else most
    return 0 if most <= 0 else max(0, gates_live(api) + turn.ahead() - most + 1)


UNHELD = " (at once: not held for the trains, Stage 1331)"  # the conductor's asks, and a session's --no-wait


def yield_here(api, sha, say, waiting=None, sleep=time.sleep, clock=time.time, most=None):
    """(Stage 1331; the inbox's yes, 2026-12-25) A session's ask of SHA's gate waits on this Mac while a train's jobs wait
    for a runner, ASK_HOLD_S at most (Stage 1927; ten minutes before): Stage 1013's hold, which slept inside the gate's own build job (from 02:30 to 06:30
    that day 62 such holds took 521 runner-minutes). No runner and no slot of this Mac is held. A gate that judges SHA
    already is not waited for. The seconds waited."""
    try:
        if judged(api, sha)[0] is not None:
            return 0.0
    except (RuntimeError, OSError, ValueError, KeyError):
        return 0.0  # (the ask itself says what GitHub answers)
    if waiting:
        return trains_first(api, 2, waiting, sleep, clock, ASK_HOLD_S if most is None else most, say)
    turn = Turn()
    try:  # (Stage 1379; Stage 1988: and in its turn)
        return trains_first(api, 2, lambda: trains_wanting(api) or gates_over(api, turn), sleep, clock, ASK_HOLD_S if most is None else most, say)
    finally:
        turn.over()


def under_way(api, sha):
    """(Stage 1477) The page of a gate of SHA's that waits or runs, asked of GitHub itself just before another would be
    dispatched: the shared reader may serve an answer up to ten minutes old, and a session's ask waits as long for the
    trains, so one asked meanwhile was not seen (stage-1367's 8eb737a85, 2026-12-25: gated twice). None: none, or not known."""
    try:
        runs = getattr(api, "fresh", api)(f"actions/runs?head_sha={sha}&per_page=30").get("workflow_runs", [])
    except (RuntimeError, OSError, ValueError, KeyError):
        return None  # (the saved answer, read above, stands)
    going = [r for r in runs if (r.get("path") or "").endswith("/stage.yml") and r.get("status") != "completed"]
    return going[0].get("html_url") or "" if going else None


def ask(api, branch, sha, dispatch=None, wait=True, sleep=time.sleep, most=ASK_SEEN_S, tip=origin_tip):
    """(Stage 477) SHA's own gate (stage.yml) asked on BRANCH, whose pushed head SHA must be. (verdict, commit judged,
    url, said): a gate that judges SHA already is said and nothing asked; else one is dispatched and, WAIT, waited
    for until it is seen on SHA ('running'), MOST seconds at most ('asked': dispatched, not seen yet). (None, ...)
    where the branch's head is not SHA (push first) or GitHub refused."""
    dispatch = dispatch or dispatch_gh
    try:
        v, judged_sha, url = judged(api, sha)
        if v is not None:
            return v, judged_sha, url, f"its gate {v} on {judged_sha[:9]}: nothing asked"
        head = tip(branch) or (api(f"branches/{branch}").get("commit") or {}).get("sha")  # (Stage 676: git's word first)
        if head != sha:
            return None, None, None, f"origin/{branch} is at {(head or 'nothing')[:9]}, not {sha[:9]}: push it, then ask"
        going = under_way(api, sha)
        if going is not None:
            return "running", sha, going, f"its gate running on {sha[:9]}: nothing asked"
        dispatch(branch)
    except (RuntimeError, OSError, ValueError, KeyError) as e:
        return None, None, None, f"not asked: GitHub refused ({str(e)[:120]})"
    end = time.time() + most
    while wait:
        try:
            v, url = verdict_url_of(api, sha)
        except RuntimeError:
            v, url = None, None
        if v is not None:
            return v, sha, url, f"its gate asked on {sha[:9]}: {v} {url or ''}".rstrip()
        if time.time() >= end:
            break
        sleep(ASK_POLL_S)
    return "asked", sha, None, f"its gate asked on {sha[:9]}" + (UNHELD if not wait else f" (not seen on it in {most:.0f} s)")


def quick_faults(api, sha, root, say, checks=None):
    """(Stage 1477, tools/quick_checks.py) Whether SHA's gate is not to be asked: a check that needs no build fails on
    its merge with main, said with its words and its mend; one that cannot run here is said and stops nothing. Nothing is
    run where a gate judges SHA already; QUICK_CHECKS=0 leaves them to the gate."""
    if os.environ.get("QUICK_CHECKS") == "0":
        return False
    try:
        if judged(api, sha)[0] is not None:
            return False
    except (RuntimeError, OSError, ValueError, KeyError):
        pass  # (the checks ask nothing of GitHub)
    if checks is None:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import quick_checks  # (imported here: stage.yml's `decide` checks this file out alone)
        got = quick_checks.at(sha, root)
        checks = lambda: quick_checks.said(got, quick_checks.mains(got, root)) if got is not None else (False, ["quick checks: no checkout made: left to the gate"])
    fails, lines = checks()
    for line in lines:
        say(line)
    if fails:
        say(f"not asked: the gate of {sha[:9]}, merged with main, would fail too. Mend what is yours, commit, push, ask again "
            f"(python3 -I tools/quick_checks.py --at HEAD runs these alone; QUICK_CHECKS=0 asks all the same)")
    return fails


def ask_here(wait=True, say=print, branch=None, sha=None):
    """(Stage 477) `ask` for this worktree's branch at HEAD (Stage 723: or BRANCH at SHA, a gate/ ref's): 0 asked or
    judged already, 2 not pushed or not clean (said), or (Stage 1477) a quick check fails on it, 3 GitHub refused."""
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    git = lambda *a: subprocess.run(["git", "-C", root, *a], capture_output=True, text=True).stdout.strip()
    branch, sha = branch or git("rev-parse", "--abbrev-ref", "HEAD"), sha or git("rev-parse", "HEAD")
    if branch in ("main", "HEAD") or branch.startswith("land/"):
        say(f"gate: {branch} has no branch gate")
        return 2
    repo = os.environ.get("GITHUB_REPOSITORY") or git("config", "--get", "remote.origin.url")
    repo = repo.rstrip("/").removesuffix(".git").split("github.com")[-1].lstrip(":/")
    api = gh_api(repo)
    if quick_faults(api, sha, root, lambda line: say(f"gate: {branch}: {line}")):
        return 2
    if wait:  # (Stage 505) the flame fields its builds would solve, solved once and shared first
        # (imported here: stage.yml's `decide` checks this file out alone)
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import flame_fields
        flame_fields.share_here(solve_too=True, say=lambda line: say(f"gate: {branch}: {line}"))
    if wait and os.environ.get("REMOTE_PRIORITY") != "1":  # (Stage 1927) a mend of main's red waits for no train
        yield_here(api, sha, lambda line: (say(f"gate: {branch}: {line}"), sys.stdout.flush()))
    v, judged_sha, url, said = ask(api, branch, sha, wait=wait)
    say(f"gate: {branch}: {said}")
    return 3 if v is None and said.startswith("not asked") else (2 if v is None else 0)


# (Stage 870) what the Godot suite tests of its own: a branch's gate runs the suite only where the branch changes one of
# them; a train's gate runs it for every other (of 152 branch gates failed from 2026-12-20 to 23, one failed there alone)
GODOT_OWN = ("engines/", "native/hosts/godot/", "native/capi/", "native/CMakeLists.txt", "run_tests_parallel.sh",
             ".github/actions/", ".github/workflows/gate.yml")
FILES_SHOWN = 300  # GitHub's compare names so many files at most


def godot_own(api, sha):
    """Whether SHA's branch changes what the Godot suite tests of its own; so too where its files are not all known."""
    try:
        files = api(f"compare/main...{sha}").get("files")
    except RuntimeError:
        return True
    if files is None or len(files) >= FILES_SHOWN:
        return True
    names = [n for f in files for n in (f.get("filename"), f.get("previous_filename")) if n]
    return any(n.startswith(GODOT_OWN) for n in names)


def decide(api, sha, before):
    """(go, shards, why)."""
    try:
        status = api(f"compare/main...{sha}").get("status")
    except RuntimeError:
        status = "unknown"
    if status in ("behind", "identical"):
        return False, 0, f"main holds {sha[:9]} already: nothing to gate"
    try:
        covered, why = gated_tree(api, sha, before)
    except RuntimeError as e:  # (GitHub's API: gate, as before)
        covered, why = None, f"not known ({e}): gated"
    if covered:
        return False, 0, why
    try:
        train = train_running(api)
    except RuntimeError:
        train = False
    if train:
        return True, YIELD_SHARDS, f"{why}; a train's gate runs: {YIELD_SHARDS} shards at most, the train first"
    return True, SHARDS, why


def self_test():
    global RUNNERS, SHARE_BESIDE, OTHERS_RUN, TRAIN_NEEDS
    live = (RUNNERS, SHARE_BESIDE, OTHERS_RUN, TRAIN_NEEDS)
    # (Stage 722) the arithmetic held on the twenty runners it was written for; the live counts after
    RUNNERS, SHARE_BESIDE, OTHERS_RUN, TRAIN_NEEDS = 20, 3, 14, 14
    try:
        bad = self_test_shares()
    finally:
        RUNNERS, SHARE_BESIDE, OTHERS_RUN, TRAIN_NEEDS = live
    RUNNERS = runners_of("40")  # (Stage 729) forty where the variable says so
    SHARE_BESIDE, OTHERS_RUN, TRAIN_NEEDS = 6, RUNNERS - 6, 26
    try:
        if share_now(12, train=lambda: True, held=lambda: (0, {}, 0))[0] != 12:
            bad.append("(Stage 722) on 40 runners a run beside an idle train's gate is not given its 12 shards")
        if share_now(12, train=lambda: True, held=lambda: (40, {"stage.yml": 40}, 20))[0] != 6:
            bad.append("(Stage 722) on 40 runners, others holding 40 (20 running): not SHARE_BESIDE's 6")
    finally:
        RUNNERS, SHARE_BESIDE, OTHERS_RUN, TRAIN_NEEDS = live
    # (Stage 870) the Godot suite on a branch's own gate: only where the branch changes what it tests, or that is not known
    def compared(files):
        return lambda path: {"files": files if files is None else [{"filename": f} for f in files]}

    def down(path):
        raise RuntimeError("HTTP 502")
    own = [godot_own(compared(f), "d") for f in (
        ["native/core/src/sim.cpp", "data/pace.json", "tools/ci.py"], ["docs/x.md", "engines/godot/main.gd"],
        ["native/capi/include/chem_api.h"], [], None, ["docs/x.md"] * FILES_SHOWN)] + [godot_own(down, "d")]
    if own != [False, True, True, False, True, True, True]:
        bad.append(f"(Stage 870) godot_own: {own}")
    moved = lambda path: {"files": [{"filename": "docs/a.gd", "previous_filename": "engines/godot/a.gd"}]}
    if not godot_own(moved, "d"):
        bad.append("(Stage 870) godot_own: a file moved out of engines/ not seen")
    if [runners_of(v) for v in (None, "", "x", "40", "7", "9999")] != [20, 20, 20, 40, 20, 500]:
        bad.append("(Stage 729) runners_of: 20 unset or not a number, 20 to 500")
    if bad:
        print("commit_gate --self-test: " + "; ".join(bad))
        return 1
    print("commit_gate --self-test: ok")
    return 0


def self_test_1013():
    """(Stage 1013) Shards held while a train's job waits for a runner, no longer than the bound, and never on silence."""
    bad = []
    u, mac = ["ubuntu-24.04"], ["macos-26"]
    runs = [{"id": 1, "status": "in_progress", "head_branch": "land/train"}, {"id": 2, "status": "queued", "head_branch": "land/train-tools"},
            {"id": 3, "status": "completed", "head_branch": "land/train2"}, {"id": 4, "status": "queued", "head_branch": "land/stage-9"}]
    jobs = {1: [(u, "queued"), (u, "in_progress"), (mac, "queued")], 2: [(u, "queued")], 3: [(u, "queued")], 4: [(u, "queued")]}

    def api(path):
        if path.startswith("actions/workflows/"):
            return {"workflow_runs": runs}
        return {"jobs": [{"labels": l, "status": s} for l, s in jobs[int(path.split("/")[2])]]}
    if trains_waiting(api) != 2:
        bad.append(f"trains_waiting: {trains_waiting(api)}, wanted 2")

    # (Stage 1379) a train whose build has run five minutes, its shards not made; a young build, one with shards, one not a train's
    at = lambda s: time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(s))
    build = lambda s, status="in_progress": {"name": "gate (full) / build-linux", "status": status, "started_at": at(s), "labels": u}
    shard = {"name": "gate (full) / shard-linux (0)", "status": "queued", "labels": u}
    for name, branch, js, want in [("near its end", "land/train2", [build(1000)], 1), ("young", "land/train2", [build(1400)], 0),
                                   ("its shards made", "land/train2", [build(1000, "completed"), shard], 0),
                                   ("not started", "land/train2", [{**build(1000, "queued"), "started_at": None}], 0),
                                   ("a branch's", "land/stage-9", [build(1000)], 0)]:
        got = trains_building(lambda p: {"workflow_runs": [{"id": 1, "status": "in_progress", "head_branch": branch}]}
                              if p.startswith("actions/workflows/") else {"jobs": js}, 1500.0)
        if got != want:
            bad.append(f"trains_building, {name}: {got}, wanted {want}")

    def held(n, answers, most=600):
        now, left = [0.0], list(answers)

        def waiting():
            a = left.pop(0) if len(left) > 1 else left[0]
            if a is None:
                raise RuntimeError("no token")
            return a
        with contextlib.redirect_stderr(io.StringIO()):
            return trains_first(None, n, waiting, lambda s: now.__setitem__(0, now[0] + s), lambda: now[0], most)
    for name, n, answers, want, *most in [("none waits", 4, [0], 0), ("two minutes", 4, [3, 1, 0], 120), ("to the bound", 4, [3], 600),
                                          ("one shard", 1, [3], 0), ("GitHub silent", 4, [None], 0), ("silent later", 4, [3, None], 60),
                                          ("main's walk, to its bound", 13, [3], 18000, 18000), ("main's walk, a train done", 13, [3, 0], 180, 18000)]:  # (Stage 1927)
        got = held(n, answers, *most)
        if got != want:
            bad.append(f"trains_first, {name}: {got} s, wanted {want}")
    # (Stage 1927) a session's ask, its own bound: past ten minutes, and it has an end
    global judged
    live = judged
    try:
        now = [0.0]
        judged = lambda api, sha: (None, sha, "")
        got = yield_here(None, "s", lambda line: None, lambda: 3, lambda s: now.__setitem__(0, now[0] + s), lambda: now[0])
        if got != ASK_HOLD_S or not HOLD_MOST_S < got <= 2700:
            bad.append(f"yield_here, its own bound: {got} s")
    finally:
        judged = live
    # (Stage 1988) eight gates at once; the asks past them in the order they came, a dead one's place not kept, one just asked counted
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        now, runs = [1000.0], [7]
        api = lambda path: {"workflow_runs": [{"status": "queued"}] * (runs[0] - 2) + [{"status": "in_progress"}] * 2 + [{"status": "completed"}] * 9}
        turns = []
        for pid in (11, 12, 13):
            now[0] += 1
            turns.append(Turn(d, lambda: now[0], pid))
        lives = lambda pid: pid != 12
        over = lambda k: max(0, gates_live(api) + turns[k].ahead(lives) - 8 + 1)
        got = [over(0), over(1), over(2)]  # (7 run: the first's turn; 12's process has ended: its file goes as the third looks)
        turns[0].over()
        got += [over(2)]  # (the first asked, its run not listed yet)
        now[0] += 61
        got += [over(2)]  # (never listed: it holds nobody)
        runs[0] = 8
        got += [over(2), gates_over(api, turns[2], 0)]
        if got != [0, 1, 1, 1, 0, 1, 0] or [f for f in os.listdir(d) if "-13" not in f]:
            bad.append(f"gates_over: {got}, {os.listdir(d)}")
    # (Stage 1331) a session's ask: told what is waited for and how long; one a gate judges already is not waited for
    live = judged
    try:
        for name, verdict, answers, want, lines in [("a train waits", None, [3, 1, 0], 120, 2), ("none waits", None, [0], 0, 0),
                                                    ("to the bound", None, [3], 600, 2), ("judged already", "running", [3], 0, 0)]:
            now, left, told = [0.0], list(answers), []
            judged = lambda api, sha: (verdict, sha, "")
            got = yield_here(None, "s", told.append, lambda: left.pop(0) if len(left) > 1 else left[0],
                             lambda s: now.__setitem__(0, now[0] + s), lambda: now[0], 600)
            if got != want or len(told) != lines or (lines and ("10 min at most" not in told[0] or f"waited {want / 60:.0f} min" not in told[1])):
                bad.append(f"yield_here, {name}: {got} s, {told}")
    finally:
        judged = live
    return bad


def self_test_shares():
    bad = self_test_1013()

    def fake(commits, files, verdicts, trains=()):
        def api(path):
            if path.startswith("compare/main..."):
                return {"status": "ahead"}
            if path.startswith("compare/"):
                base = path[len("compare/"):].split("...")[0]
                return {"files": [{"filename": f} for f in files[base]]}
            if path.startswith("commits/") and path.endswith("check-runs?per_page=100"):
                v = verdicts.get(path.split("/")[1])
                if isinstance(v, list):  # (Stage 447) the gate's jobs as they are
                    return {"check_runs": v}
                return {"check_runs": [] if v is None else [
                    {"name": "gate (commit) / verdict", "started_at": "t", **v}]}
            if path.startswith("commits/"):
                p = commits.get(path.split("/")[1])
                return {"parents": [{"sha": p}] if p else []}
            if path.startswith("actions/workflows/preland.yml/runs"):
                st = path.split("status=")[1].split("&")[0]
                return {"workflow_runs": [{"head_branch": b} for b, s in trains if s == st]}
            raise AssertionError(path)
        return api
    commits = {"d": "c", "c": "b", "b": "a", "a": None}
    passed, failed = {"status": "completed", "conclusion": "success"}, {"status": "completed", "conclusion": "failure"}
    cancelled, running = {"status": "completed", "conclusion": "cancelled"}, {"status": "in_progress"}
    cases = [
        # (name, files from each base to d, verdicts, trains, expect go, expect shards)
        ("a sign-off over a passed gate", {"c": []}, {"c": passed}, (), False, 0),
        ("documents over a running gate", {"c": ["docs/TDD_1.md", "CHANGELOG.md"]}, {"c": running}, (), False, 0),
        ("documents over a cancelled gate, a passed one before", {"c": ["docs/x.md"], "b": ["docs/x.md"]},
         {"c": cancelled, "b": passed}, (), False, 0),
        ("documents over a failed gate", {"c": ["docs/x.md"]}, {"c": failed}, (), True, 12),
        ("code", {"c": ["native/x.cpp"]}, {"c": passed}, (), True, 12),
        ("documents, then code before them", {"c": ["docs/x.md"], "b": ["docs/x.md", "data/a.json"]},
         {"b": passed}, (), True, 12),
        ("code while a train waits", {"c": ["tools/x.py"]}, {}, [("land/train", "queued")], True, 4),
        ("code while a branch's pre-land runs (no train)", {"c": ["tools/x.py"]}, {}, [("land/stage-9", "in_progress")],
         True, 12),
    ]
    for name, files, verdicts, trains, go, shards in cases:
        got = decide(fake(commits, files, verdicts, trains), "d", "c")
        if got[:2] != (go, shards):
            bad.append(f"{name}: {got}")
    got = decide(fake(commits, {"c": []}, {"c": passed}), "d", "0" * 40)  # (a new branch: its parent looked at)
    if got[0]:
        bad.append(f"a new branch's sign-off: {got}")
    behind = lambda path: {"status": "behind"} if path.startswith("compare/main...") else {}
    if decide(behind, "d", "c")[0]:
        bad.append("a commit main holds: gated")

    def down(path):
        raise RuntimeError("503")
    if decide(down, "d", "c")[:2] != (True, 12):
        bad.append("GitHub's API down: not gated as before")
    # (Stage 447) the verdict that judges a tip: its own, or one below it through documents alone
    page = {"details_url": "https://github.com/o/r/actions/runs/77/job/1"}
    for name, files, verdicts, want in [
            ("the tip's own", {}, {"d": {**failed, **page}}, ("failed", "d")),
            ("a sign-off over a failed gate", {"c": []}, {"c": {**failed, **page}}, ("failed", "c")),
            ("(Stage 751) documents over a failed gate: gated again", {"c": ["CHANGELOG.md"]}, {"c": {**failed, **page}}, (None, None)),
            ("documents over a running one", {"c": ["docs/x.md"]}, {"c": {**running, **page}}, ("running", "c")),
            ("documents over a cancelled one, a passed one before", {"c": ["docs/x.md"], "b": ["docs/x.md"]},
             {"c": {**cancelled, **page}, "b": {**passed, **page}}, ("passed", "b")),
            ("code since a commit no gate judged", {"c": ["tools/x.py"]}, {"b": passed}, (None, None))]:
        got = judged(fake(commits, files, verdicts), "d")
        if got[:2] != want:
            bad.append(f"judged: {name}: {got}")
    shards_going = [{"name": "decide", "status": "completed", "conclusion": "success"},
                    {"name": "gate (commit) / build-linux", "status": "completed", "conclusion": "success"},
                    {"name": "gate (commit) / shard-linux (0)", "status": "in_progress", **page}]
    # (Stage 499) its Godot job failed, its shards going: failed now; a shard failed: not yet; an older run's, ended with
    # no verdict, beside a newer one under way: the newer's
    godot = {"name": "gate (commit) / godot", "status": "completed", "conclusion": "failure", **page}
    godot_red = shards_going + [godot]
    shard_red = shards_going + [{**godot, "name": "gate (commit) / shard-linux (1)"}]
    godot_lost = shards_going + [{**godot, "conclusion": "cancelled"}]
    older_red = [godot, {"name": "gate (commit) / build-linux", "status": "in_progress",
                         "details_url": "https://github.com/o/r/actions/runs/78/job/1"}]
    deciding = [{"name": "decide", "status": "in_progress", **page}]
    nothing = [{"name": "decide", "status": "completed", "conclusion": "success"}]
    for name, files, verdicts, want in [
            ("a gate under way, its verdict's job not made", {}, {"d": shards_going}, ("running", "d")),
            ("its Godot job failed, its shards going", {}, {"d": godot_red}, ("failed", "d")),
            ("a shard failed, the others going", {}, {"d": shard_red}, ("running", "d")),
            ("its Godot job cancelled", {}, {"d": godot_lost}, ("running", "d")),
            ("an older run's build failed, a newer run going", {}, {"d": older_red}, ("running", "d")),
            ("stage.yml deciding", {}, {"d": deciding}, ("running", "d")),
            ("decided nothing to gate, documents over a passed one", {"c": ["docs/x.md"]}, {"d": nothing, "c": passed},
             ("passed", "c"))]:
        got = judged(fake(commits, files, verdicts), "d")
        if got[:2] != want:
            bad.append(f"judged: {name}: {got}")
    if judged(fake(commits, {"c": []}, {"c": {**failed, **page}}), "d")[2] != page["details_url"]:
        bad.append("judged: the check's page not given")
    # (Stage 408) one share for every run but a train's
    for n, train_on, others, most, want in [(12, False, 30, None, 12), (12, True, 0, None, 6), (12, True, 4, None, 3),
                                            (12, True, 11, None, 3), (12, True, 12, None, 2), (12, True, 13, None, 1),
                                            (12, True, 30, None, 1), (2, True, 4, None, 2), (4, True, 0, None, 4), (10, True, 0, 3, 3),
                                            (0, True, 0, None, 1), (10, False, 0, 3, 10)]:
        got = share_now(n, train=lambda: train_on, held=lambda: (others, {"stage.yml": others}), most=most)[0]
        if got != want:
            bad.append(f"share_now({n}, train {train_on}, others {others}, most {most}): {got}, wanted {want}")
    for others, running, want in [(16, 5, 3), (16, 12, 2), (40, 14, 1), (3, 3, 3), (0, 0, 6)]:  # (Stage 501) what runs, not what waits
        got = share_now(12, train=lambda: True, held=lambda: (others, {"stage.yml": others}, running))[0]
        if got != want:
            bad.append(f"share_now(12, others {others}, {running} running): {got}, wanted {want}")
    if share_now(8, train=lambda: True, held=lambda: (_ for _ in ()).throw(RuntimeError("no token")))[0] != 8:
        bad.append("share_now: runners not counted, not every shard")

    def runs_api(path):
        if path.startswith("actions/runs?status=in_progress"):
            return {"workflow_runs": [{"id": 1, "head_branch": "land/train", "path": ".github/workflows/preland.yml"},
                                      {"id": 2, "head_branch": "stage-9", "path": ".github/workflows/stage.yml"},
                                      {"id": 3, "head_branch": "main", "path": ".github/workflows/verify-main.yml"},
                                      {"id": 4, "head_branch": "stage-8", "path": ".github/workflows/stage.yml"}]}
        if path.startswith("actions/runs?status=queued"):
            return {"workflow_runs": [{"id": 2, "head_branch": "stage-9", "path": ".github/workflows/stage.yml"},
                                      {"id": 5, "head_branch": "run/x", "path": ".github/workflows/remote.yml"}]}
        u, q, d, mac = ["ubuntu-24.04"], "queued", "completed", ["macos-26"]
        jobs = {1: [(u, q)] * 9, 2: [(u, "in_progress"), (u, q), (u, d)], 3: [(u, "in_progress")] * 4 + [(mac, q)],
                4: [(u, "in_progress")], 5: [(u, q)] * 2}[int(path.split("/")[2])]
        return {"jobs": [{"labels": l, "status": st} for l, st in jobs]}
    got = held_by_others(runs_api, own_run=4)
    if got != (8, {"stage.yml": 2, "verify-main.yml": 4, "remote.yml": 2}, 5):
        bad.append(f"held_by_others: {got}")
    # (Stage 477) asked: nothing where a gate judges the tip, nothing unpushed, else dispatched and seen
    for name, verdicts, head, want, dispatched in [
            ("judged already", {"d": passed}, "d", "passed", []),
            ("not pushed", {}, "c", None, []),
            ("pushed since the API's answer", {}, "c", "asked", ["stage-9"]),
            ("moved since", {}, "d", None, []),  # (the API's old head matches, origin has gone on: no run on another commit)
            ("git not reached", {}, "d", "asked", ["stage-9"]),
            ("asked and seen", {}, "d", "running", ["stage-9"]),
            ("asked, not seen", {}, "d", "asked", ["stage-9"])]:
        sent = []
        seen = {"n": 0}

        def api(path, verdicts=verdicts, head=head, name=name):
            if path.startswith("branches/"):
                return {"commit": {"sha": head}}
            if path.startswith("actions/runs?head_sha="):
                return {"workflow_runs": []}
            if path.endswith("check-runs?per_page=100") and sent and name == "asked and seen":
                seen["n"] += 1
                return {"check_runs": [{"name": "decide", "status": "queued"}]} if seen["n"] > 1 else {"check_runs": []}
            return fake(commits, {"c": ["native/x.cpp"]}, verdicts)(path)
        got = ask(api, "stage-9", "d", dispatch=sent.append, sleep=lambda s: None,
                  most=0 if name.endswith(("not seen", "answer", "reached")) else 60,
                  tip=lambda b, name=name, head=head: {"git not reached": None, "moved since": "e"}.get(name, "d" if "since" in name else head))
        if got[0] != want or sent != dispatched:
            bad.append(f"ask: {name}: {got}, dispatched {sent}")
    # (Stage 1477) a gate asked since the saved answer was made: GitHub's own answer finds it, waiting or running
    run = lambda status, path=".github/workflows/stage.yml": {"path": path, "status": status, "html_url": "u"}
    for name, runs, want, dispatched in [
            ("one waits", [run("queued")], "running", []), ("one runs, one ended", [run("completed"), run("in_progress")], "running", []),
            ("one ended", [run("completed")], "asked", ["stage-9"]), ("not known", None, "asked", ["stage-9"]),
            ("another workflow's", [run("queued", ".github/workflows/remote.yml")], "asked", ["stage-9"])]:
        sent, old = [], fake(commits, {"c": ["native/x.cpp"]}, {})

        def fresh(path, runs=runs):
            if runs is None:
                raise RuntimeError("backoff")
            return {"workflow_runs": runs}
        api = lambda path, old=old: old(path)
        api.fresh = fresh
        got = ask(api, "stage-9", "d", dispatch=sent.append, sleep=lambda s: None, most=0, tip=lambda b: "d")
        if got[0] != want or sent != dispatched:
            bad.append(f"ask, {name}: {got}, dispatched {sent}")
    # (Stage 1477) the quick checks before a gate is asked: a fault stops the ask and is said; none where it is judged or
    # where QUICK_CHECKS=0
    fault, fine = (True, ["credits_drift fails: row 7 is stale"]), (False, ["none of 9 fails"])
    was = os.environ.pop("QUICK_CHECKS", None)
    for name, verdicts, found, off, want in [
            ("a fault", {}, fault, False, True), ("none", {}, fine, False, False),
            ("judged already", {"d": passed}, fault, False, False), ("switched off", {}, fault, True, False)]:
        told = []
        if off:
            os.environ["QUICK_CHECKS"] = "0"
        got = quick_faults(fake(commits, {"c": ["native/x.cpp"]}, verdicts), "d", "/", told.append, lambda: found)
        os.environ.pop("QUICK_CHECKS", None)
        if got != want or want != any("row 7 is stale" in t for t in told):
            bad.append(f"quick_faults, {name}: {got}, {told}")
    if was is not None:
        os.environ["QUICK_CHECKS"] = was
    # (Stage 505) stage.yml's `decide` checks this file out alone: it runs with no other of tools/ beside it (a tool
    # imported at its top failed every branch's gate in its first job)
    with tempfile.TemporaryDirectory() as t:
        alone = shutil.copy(os.path.abspath(__file__), t)
        r = subprocess.run([sys.executable, "-I", alone], capture_output=True, text=True)  # (no argument: its usage, 2)
        if r.returncode != 2 or r.stderr:
            bad.append(f"alone, as stage.yml checks it out: exit {r.returncode}: {r.stderr.strip()[-200:]}")
    return bad


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--self-test"]:
        sys.exit(self_test())
    if a[:1] == ["ask"] and set(a[1:]) <= {"--no-wait"}:
        sys.exit(ask_here(wait="--no-wait" not in a))
    if len(a) == 3 and a[0] == "decide":
        api = gh_api(os.environ["GITHUB_REPOSITORY"])
        go, shards, why = decide(api, a[1], a[2])
        print(why, file=sys.stderr)
        print(f"go={'true' if go else 'false'}")
        print(f"shards={shards or SHARDS}")
        print(f"godot={'true' if go and godot_own(api, a[1]) else 'false'}")
        sys.exit(0)
    print(__doc__)
    sys.exit(2)
