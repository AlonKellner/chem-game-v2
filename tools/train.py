#!/usr/bin/env python3
"""The land queue and its train (Stage 276, docs/WORKFLOW.md "Landing"): every signed-off stage lands with the others
ready beside it, after one full gate on GitHub's runners for them all.

  train.py enqueue BRANCH TIP WORKTREE   # (tools/land.py land) a signed-off branch in the queue, in its order
  train.py conduct                       # the conductor: trains made and landed until the queue is empty (one at a time
                                         #   on the machine: conductor.lock; tools/land.py land starts it)
  train.py queue                         # the queue, the train on its way and each branch's last outcome
  train.py priority BRANCH N             # (Stage 371) a queued branch's priority (make land-priority B= P=): the
                                         #   highest queued make a train of their own, before the rest
  train.py banner                        # (Stage 277) at every make: this worktree's branch's outcome, if it has one
  train.py --self-test

The queue (~/Library/Caches/chem-game-v2/land/queue.json, under queue.lock) holds each branch's tip as signed off, in
the order of the sign-offs. The conductor takes every branch queued, and on a scratch worktree (.claude/worktrees/
train) makes the train: for each in order, main's tip so far merged into it ("Stage N: main merged"), its version
(CHANGELOG.md's heading, GAME_SPEC.md's Version line: "Stage N: GAME_SPEC x.y.z"), and its merge ("Merge Stage N:
..."): the history a land made one at a time. A branch that conflicts, or whose sessions' records the merge marks for
re-recording, leaves the queue with what to do (its outcome). Then the fast tier on the train's tip (the local
commit gate, as a pre-land's) and CI's full gate on it (pushed to land/train; preland.yml), side by side (Stage 306:
a local failure cancels CI's run): one run for every branch in it. A tip whose tree a passed run has already met (a pre-land's merge, the version's lines apart) is not
run again.

Passed: main, and every branch at its merge, pushed at once (--atomic, main leased at the tip it was made on), the
main checkout brought to it; each branch's outcome "landed". (Stage 337) A gate that failed only on main's known
failures (tools/ci.py known: what main's own verification fails, for a day from its first failing it) has passed.
Failed on entries new to main, a train of two or more: they run here on its merges, bisected, and the branch whose
merge first fails them leaves the queue with them, the rest made a train again at once. Else: the train halved (the user's choice, 2026-12-07:
fewer runs, a slower recovery, against every prefix at once): its first half alone made and gated; passed, it lands
and the rest wait for the next train; failed, halved again; a train of one that fails (its failed jobs run once
more first: a runner's failure is not the branch's) leaves the queue with CI's address. Main moved meanwhile (a land
by LAND_TRAIN=0): the train made again on it.

Each branch's outcome is in its state (tools/land.py's <branch>.json: "train": queued, on its way, landed, conflict,
records, failed, version, stopped), which `make land` waits on and prints. The conductor's log: land/train.log.
(Stage 318) No branch stops the train: a CHANGELOG refused once versioned leaves that branch out ("version"); an
error the conductor meets twice running on one train ends that train's branches' waits ("stopped"). A queue with no
conductor is started again by any waiter, and said at every make in every worktree until one runs.
"""
import fcntl
import glob
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import land as L  # noqa: E402  (its git, states, versions, CI verdicts)
import ci  # noqa: E402  ((Stage 337) a run's failures, main's known ones)

ROOT = L.ROOT
# (Stage 1123, docs/TDD_1123_TESTS_BESIDE.md) a stage's self-test written beside the code it tests, marked @beside, and
# run by --self-test from this list: no stage adds a line to the self-test's list of calls, nor its function above the
# last one's. On 12-24 each of seven tooling stages added both at the same two lines (before self_test_1067 and after
# its call), so each land left the others conflicting with main: 1089-1108 merged main in again three times in five
# hours, a self-test (4 to 10 minutes at the Mac's load) and a queue's turn each. BESIDE: those, in the order defined
BESIDE = []


def beside(test):
    """(Stage 1123) TEST run by --self-test, with the others marked so."""
    BESIDE.append(test)
    return test


@beside
def self_test_1123():
    """(Stage 1123) A test marked @beside is in BESIDE, once, in the order defined."""
    assert BESIDE[0] is self_test_1123 and BESIDE.count(self_test_1123) == 1


WAIT_S = float(os.environ.get("LAND_CI_WAIT_S", "5400"))
# (Stage 632) a train's run still queued or running at WAIT_S: waited for while its jobs keep finishing (one finished in
# the last CI_STALL_S), up to CI_HARD_S from its push; past either, its branches queued again as they were, never failed
CI_STALL_S = float(os.environ.get("LAND_CI_STALL_S", "1800"))
CI_HARD_S = float(os.environ.get("LAND_CI_HARD_S", "14400"))
JOBS_LOOK_S = float(os.environ.get("LAND_JOBS_LOOK_S", "300"))
FORGIVE_TRIES = 3  # (Stage 632) a failed run whose failures could not be read: read again at the next polls first
UNREAD = set()  # (Stage 632) the tips whose failed run's failures the last ci_forgiven could not read
VERSION_FILES = ("CHANGELOG.md", "GAME_SPEC.md")
# (Stage 395) The documents each stage adds its lines to, merged by .gitattributes' `added` driver (tools/merge_added.py:
# both sides' added lines kept, an edit of one line by both a conflict) and read by no gate's entry: a file of these
# both main and a train changed leaves the train's verdict as it was (carried_over). On 12-10 09:10 a game train
# (383, 369) passed CI and was gated again, 37 minutes and 108 runner-minutes more, over docs/ARCHITECTURE.md alone,
# which the tooling lane's land (384, 385) had added its lines to meanwhile.
ADDED_FILES = ("docs/ARCHITECTURE.md", "docs/roadmap/REQUIREMENTS.md")


def queue_path():
    return os.path.join(L.cache_dir(), "queue.json")


class Queue:
    """queue.json under queue.lock: [{branch, tip, worktree, stage, at}], in the order of the sign-offs."""

    def __enter__(self):
        self.lock = open(queue_path() + ".lock", "w")
        fcntl.flock(self.lock, fcntl.LOCK_EX)
        try:
            self.items = json.load(open(queue_path()))
        except (OSError, ValueError):
            self.items = []
        self.before = [(it["branch"], it.get("tip")) for it in self.items]
        return self

    def __exit__(self, *exc):
        tmp = queue_path() + f".{os.getpid()}"
        with open(tmp, "w") as f:
            json.dump(self.items, f, indent=1)
        os.replace(tmp, queue_path())
        after = [(it["branch"], it.get("tip")) for it in self.items]
        if after != self.before:
            note_write(self.before, after)
        self.lock.close()


def note_write(before, after):
    """(Stage 285) Every change of the queue, who made it and what it was, in queue.log (a week kept): Stage 278 once
    left the queue while on its way, and nothing said who took it out."""
    path = os.path.join(L.cache_dir(), "queue.log")
    try:
        if os.path.getmtime(path) < time.time() - 7 * 86400:
            os.replace(path, path + ".old")
    except OSError:
        pass
    with open(path, "a") as f:
        f.write(json.dumps({"at": int(time.time()), "pid": os.getpid(), "argv": sys.argv[1:], "cwd": os.getcwd(),
                            "before": [b for b, _ in before], "after": [f"{b}@{(t or '')[:9]}" for b, t in after]})
                + "\n")


def enqueued(items, entry):
    """ITEMS with ENTRY in its place: a branch queued again keeps its place, at its new tip (and, Stage 371, its
    priority, unless ENTRY gives one). (Stage 1239) A "with" or "carries" ENTRY gives empty (a land without WITH=, CARRIES=)
    takes the one before away; one it does not give at all (its sign-off, queueing it) is kept."""
    for i, it in enumerate(items):
        if it["branch"] == entry["branch"]:
            now = {**it, **{k: v for k, v in entry.items() if k != "at" and not (k == "priority" and v is None)}}
            return items[:i] + [{k: v for k, v in now.items() if v or k not in ("with", "carries")}] + items[i + 1:]
    return items + [{k: v for k, v in entry.items() if not (k == "priority" and v is None) and (v or k not in ("with", "carries"))}]


def take_names(b, tip, names, queue=None):
    """(Stage 1567) B's entry at TIP, queued by its sign-off, takes the NAMES of its land (land.land_names: those given
    alone): whether it is there and one was new. Its place, tip and the rest stay."""
    with (queue or Queue)() as q:
        for i, it in enumerate(q.items):
            if it["branch"] == b and it["tip"] == tip:
                q.items = q.items[:i] + [{**it, **names}] + q.items[i + 1:]
                return q.items[i] != it
    return False


# (Stage 1239, docs/TDD_1239_TIED_NO_MORE.md; Watch, 2026-12-24 18:05) make land on a branch again without WITH= is what the
# conductor's own line asks for where its top is not queued, and it changed nothing: 1177 stayed tied to 890 from 17:33 on
@beside
def self_test_1239():
    """(Stage 1239) A branch queued with a top, then again without one: tied no more, its place and priority kept; queued again
    by its sign-off, which says nothing of a top: tied as before."""
    e = {"branch": "stage-1", "tip": "a", "at": 1, "priority": 1, "with": "stage-9", "carries": ["7"]}
    q = enqueued([], e)
    assert q == [e] and enqueued([], {**e, "with": "", "carries": []}) == [{"branch": "stage-1", "tip": "a", "at": 1, "priority": 1}]
    by_land = enqueued(q, {"branch": "stage-1", "tip": "b", "at": 5, "priority": None, "with": "", "carries": []})
    assert by_land == [{"branch": "stage-1", "tip": "b", "at": 1, "priority": 1}], by_land
    signed = enqueued(q, {"branch": "stage-1", "tip": "b", "at": 5, "priority": None})
    assert signed == [{**e, "tip": "b"}], signed
    assert enqueued(q, {"branch": "stage-1", "tip": "b", "at": 5, "with": "stage-8"})[0]["with"] == "stage-8"

    # (Stage 1567) queued by its sign-off, then landed with names: they reach that entry, and nothing else moves
    class Held:
        items = [{"branch": "stage-2", "tip": "z"}, {"branch": "stage-1", "tip": "a", "at": 1, "signoff": {"request": 5}}]

        def __enter__(self):
            return Held

        def __exit__(self, *a):
            return False
    assert take_names("stage-1", "a", {"carries": ["7"], "priority": 1}, Held) and Held.items == [
        {"branch": "stage-2", "tip": "z"}, {"branch": "stage-1", "tip": "a", "at": 1, "signoff": {"request": 5}, "carries": ["7"], "priority": 1}]
    assert not take_names("stage-1", "a", {"priority": 1}, Held), "said already: nothing new"
    assert not take_names("stage-1", "b", {"priority": 2}, Held) and not take_names("stage-3", "a", {"priority": 2}, Held)
    assert Held.items[1]["priority"] == 1


# (Stage 371) Priorities, the user's (2026-12-09: "some PRs are more important than other and should go first on
# the train queue"): an entry's "priority" (0 where none), set at `make land PRIORITY=n` or after (`make land-priority
# B=stage-N P=n`). The conductor takes the highest priority queued alone, in the queue's order, as a train of its own
# (and the train it stacks while one is gated): a stage that speeds every other's lands before them, and a riskier
# one's failure does not hold it. The rest wait; a train under way is never changed.
# (Stage 767) A branch queued this long rides the priority trains: on 12-22 the tooling lane made priority-1 trains from
# 15:11 on while Year1's 707, queued at 10:40, its gate passed, waited behind them (none starves). LAND_AGE_P1_H=0: never
AGE_P1_H = float(os.environ.get("LAND_AGE_P1_H", "2"))


def priority_of(entry, now=None):
    try:
        p = int(entry.get("priority") or 0)
    except (TypeError, ValueError):
        p = 0
    try:
        at = float(entry.get("at") or 0)
    except (TypeError, ValueError):
        at = 0
    if p < 1 and AGE_P1_H > 0 and at and (now or time.time()) - at > AGE_P1_H * 3600:
        return 1
    return p


# (Stage 774, docs/TDD_774_BIGGER_TRAINS.md; the inbox for the user, 2026-12-22: merge CI runs, fewer parallel ones)
# On 12-22, 57 of 79 trains carried one branch: priority 1 rode apart, and the second lanes took one each, so every
# land paid a full gate's setup and run of its own (99 runner-minutes a train) on 40 shared runners. Now a train takes
# every boarded branch, the highest priority first, up to LAND_TRAIN_MOST; a failure is searched for its culprit as
# before. LAND_BATCH=0: the highest priority alone, as before.
BATCH = os.environ.get("LAND_BATCH", "1")
# (Stage 826, docs/TDD_826_TRAINS_OF_TEN.md; the inbox, 2026-12-22 21:55: 32 queued, about 5 h to drain at 6 a train)
TRAIN_MOST = max(1, int(os.environ.get("LAND_TRAIN_MOST") or 10))


# (Stage 796, docs/TDD_796_BASES_INHERIT.md; the inbox, 2026-12-22 19:10) A branch made on stages not landed (Stage 687)
# waits for them; where they are queued behind it, it held a high place while they waited at the back (734 4th on 717
# and 718, 22nd and 23rd: 5 of 26 queued so at 19:10). Its bases take its place and priority now, each just before it,
# so the chain boards together. LAND_INHERIT=0: the queue's order alone.
INHERIT = os.environ.get("LAND_INHERIT", "1")
UNDER_OF = {}


def under_of(e):
    """(Stage 796) The stages queued branch E is made on, not its own (its Unreleased entries'), cached a tip."""
    tip = e.get("tip")
    if not tip:
        return set()
    if tip not in UNDER_OF:
        try:
            UNDER_OF[tip] = {str(n) for n in stages_in(tip, UNRELEASED)} - {str(e.get("stage") or L.stage_of(e["branch"]))}
        except Exception:  # (a tip not to be read: none)
            UNDER_OF[tip] = set()
    return UNDER_OF[tip]


def inherited(items, under=None):
    """(Stage 796) Each branch's rank (-priority, place) with its dependents' given to it: a base takes the highest
    priority and the earliest place of the branches made on it, a half place before each."""
    under = under or (under_of if INHERIT == "1" else (lambda e: set()))
    stage = {e["branch"]: str(e.get("stage") or L.stage_of(e["branch"]) or "") for e in items}
    by_stage = {v: b for b, v in stage.items() if v}
    rank = {e["branch"]: (-priority_of(e), float(i)) for i, e in enumerate(items)}
    for _ in range(len(items)):  # (to a fixed point: a base of a base too)
        moved = False
        for e in items:
            for n in under(e):
                b = by_stage.get(n)
                if b is None or b == e["branch"]:
                    continue
                want = (min(rank[b][0], rank[e["branch"]][0]), min(rank[b][1], rank[e["branch"]][1] - 0.5))
                if want < rank[b]:
                    rank[b], moved = want, True
        if not moved:
            break
    return rank


def lane(items):
    """(Stage 371) ITEMS' entries of the highest priority among them, in their order: the next train's. (Stage 774)
    With BATCH: every one, the highest priority first (the queue's order within one), up to TRAIN_MOST."""
    if not items:
        return []
    if BATCH == "1":
        rank = inherited(items)
        return sorted(items, key=lambda e: rank[e["branch"]])[:TRAIN_MOST]
    top = max(priority_of(e) for e in items)
    return [e for e in items if priority_of(e) == top]


def prioritised(b, n):
    """(Stage 371) Queued branch B's priority set to N: its place in the queue, or None where it is not queued."""
    with Queue() as q:
        names = [it["branch"] for it in q.items]
        if b not in names:
            return None
        q.items = [{**it, "priority": int(n)} if it["branch"] == b else it for it in q.items]
        return names.index(b) + 1


# (Stage 375) Lanes, the user's (2026-12-09: "when anything changes about the train mechanism - it shouldn't run the
# full CI of shaders and invariants ... they should be able to get on another train type"): a branch whose change is
# the tooling's alone (TOOLS_LANE: the dev cycle's tools, CI, documents; in native/CMakeLists.txt only a tool's
# self-test registered) rides the tooling lane: trains of their own, made and gated beside the game's (land/train-tools,
# CI alone: the entries it reaches, by the impact map). A game train's verdict holds over a tooling train's land where
# their files are apart (carried_over); a tooling train is gated again over a game train's.
KINDS = ("game", "tools")
# (Stage 743, docs/TDD_743_PARALLEL_LANES.md; Flow's design C (a), the user's yes 2026-12-22) Each kind has LAND_LANES
# lanes (2): while its first lane's train runs, a second lane takes the oldest boarding branch alone, made on main and
# gated beside it (land/train-2, land/train-tools-2: CI's 12-shard gate). Whichever passes first lands; the other's
# verdict carries over that land as any lane's does (carried_over), else it is made again on the new main and gated
# again. A second lane stacks no train on its own (Stage 1347: but on its remade set, `second_stacks`); a branch is one lane's at a time (claim). 91 of the last 120 trains
# rode alone: the second train beside is what each waited for.
# (Stage 774) one lane a kind: a second lane's train split the 40 runners for one branch; its branches board the first's
# (Stage 848, docs/TDD_848_TWO_GAME_LANES.md; the inbox for the user, 2026-12-22 23:50: productive efficiency first; the
# commit tier's first game train, f76fcb28d, took 93 runner-minutes for 10 stages, against 188 for 3 and 240 for 6 in
# full) two lanes a kind again: the second game lane takes a train of the branches apart from the first's (765's
# test), up to LAND_TRAIN_MOST, where it took one. LAND_LANES=1: one lane a kind, as 774
LAND_LANES = max(1, int(os.environ.get("LAND_LANES") or 2))
SECOND_BATCH = os.environ.get("LAND_SECOND_BATCH", "1")  # (Stage 848) 0: the second lane's oldest alone, as 743
LANES = KINDS + tuple(f"{k}-{n}" for n in range(2, LAND_LANES + 1) for k in KINDS)
# (Stage 1392, docs/TDD_1392_ONE_GAME_LANE.md; the inbox's yes, 2026-12-25 13:45) one game lane: no second game train is made on
# main beside the first. Two made so void each other: of the 39 under way when the other lane's landed first, from 12-24
# 00:00 to 12-25 13:35, none landed (149 stage rides, 1384 minutes; failures cost 129). The first lane stacks its next train
# on its own (Stage 309), which lands over it. Each carries TRAIN_MOST at most. The tooling lanes stay two, their verdicts
# holding over each other's lands (Stage 656). LAND_GAME_LANES=2: as before
GAME_LANES = max(1, int(os.environ.get("LAND_GAME_LANES") or 1))


def lane_off(which):
    """(Stage 1392) Whether lane WHICH takes no train: a game lane past GAME_LANES."""
    return kind_of(which) == "game" and "-" in which and int(which.split("-")[1]) > GAME_LANES


def kind_of(which):
    """(Stage 743) A lane's kind: "game" or "tools" ("game-2" a second game lane)."""
    return which.split("-")[0]


CLAIMED = {}  # (Stage 743) branch -> the lane whose train (or stacked train) carries it, while it runs
CLAIM_LOCK = threading.Lock()


def claim(which, branches):
    """(Stage 743) Those of BRANCHES no other lane carries, taken for lane WHICH."""
    with CLAIM_LOCK:
        got = [b for b in branches if CLAIMED.get(b, which) == which]
        for b in got:
            CLAIMED[b] = which
        return got


def unclaim(which):
    with CLAIM_LOCK:
        for b in [b for b, w in CLAIMED.items() if w == which]:
            del CLAIMED[b]


def claimed_elsewhere(which):
    with CLAIM_LOCK:
        return {b for b, w in CLAIMED.items() if w != which}


class PushLock:
    """(Stage 375) One push of main at a time, over the lanes' threads; (Stage 506) and over two conductors: one that
    ends with its train and the one that took over. Held again by the thread that holds it (push.lock let go last)."""

    def __init__(self):
        self.threads, self.depth, self.file = threading.RLock(), 0, None

    def __enter__(self):
        self.threads.acquire()
        if self.depth == 0:
            try:
                self.file = open(os.path.join(L.cache_dir(), "push.lock"), "w")
                fcntl.flock(self.file, fcntl.LOCK_EX)
            except BaseException:
                self.threads.release()
                raise
        self.depth += 1

    def __exit__(self, *exc):
        self.depth -= 1
        if self.depth == 0:
            self.file.close()
        self.threads.release()


PUSH_LOCK = PushLock()


def lane_path(which):
    return os.path.join(L.cache_dir(), f"lane-{which}.lock")


def lane_taken(which, branches):
    """(Stage 506) Lane WHICH held for a train of BRANCHES (written in it): the open lock, its holder's until closed;
    None where another conductor's train runs on it. The lane's scratch trees and refs are its holder's alone."""
    f = open(lane_path(which), "a+")
    try:
        fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        f.close()
        return None
    f.truncate(0)
    f.write(json.dumps(branches))
    f.flush()
    return f


HELD = {}  # (Stage 906) lane -> its lane lock's open file (lane_taken's), while its round runs


def lane_noted(which, branches, held=None):
    """(Stage 906; Gate, 2026-12-23: stage-893 on a stacked tools train and a tools-2 train at once, merged twice) A
    stacked train's BRANCHES written into lane WHICH's lock beside the train's below, so a conductor that takes over
    (lane_elsewhere) leaves them to it."""
    f = held or HELD.get(which)
    if f is None:
        return
    f.seek(0)
    try:
        had = json.loads(f.read() or "[]")
    except ValueError:
        had = []
    f.seek(0)
    f.truncate(0)
    f.write(json.dumps(list(dict.fromkeys(list(had) + list(branches)))))
    f.flush()


def lane_elsewhere(which):
    """(Stage 506) The branches of another conductor's train on lane WHICH; None where none runs on it."""
    try:
        f = open(lane_path(which))
    except OSError:
        return None
    with f:
        try:
            fcntl.flock(f, fcntl.LOCK_SH | fcntl.LOCK_NB)
            return None
        except OSError:
            try:
                return json.loads(f.read() or "[]")
            except ValueError:
                return []
TOOLS_LANE_DIRS = ("tools/", ".github/", "docs/", ".claude/")  # (Stage 749: the sessions' hooks and settings)
TOOLS_LANE_FILES = ("Makefile", "gates.sh", "CHANGELOG.md", "GAME_SPEC.md", "CLAUDE.md", "README.md", ".gitignore",
                    ".gitattributes")
SELF_TEST_CMAKE = "native/CMakeLists.txt"
SELF_TEST_LINE = re.compile(r"\s*(#.*|add_test\(NAME \w+_self_test COMMAND Python3::Interpreter -I \$\{CHEM_REPO_ROOT\}/tools/"
                            r"\S+\.py( [^()]*)?\)|set_property\(TEST \w+_self_test [^()]*\))?\s*")


def tooling_path(f):
    """(Stage 375) A path the tooling lane may change."""
    return f.startswith(TOOLS_LANE_DIRS) or f in TOOLS_LANE_FILES


def cmake_self_tests_only(diff_text):
    """(Stage 375) Whether a unified diff of native/CMakeLists.txt adds or removes only tools' self-tests (their
    add_test and set_property lines), comments and blank lines."""
    for line in diff_text.splitlines():
        if line.startswith(("+++", "---")) or not line.startswith(("+", "-")):
            continue
        if not SELF_TEST_LINE.fullmatch(line[1:]):
            return False
    return True


def lane_of_change(files, cmake_diff=lambda: ""):
    """(Stage 375) The lane of a change to FILES: "tools" where each is a tooling path (native/CMakeLists.txt where
    CMAKE_DIFF() adds only tools' self-tests), else "game". No files at all: "tools"."""
    for f in files:
        if tooling_path(f):
            continue
        if f == SELF_TEST_CMAKE and cmake_self_tests_only(cmake_diff()):
            continue
        return "game"
    return "tools"


def changed(a, b, three_dot=False):
    """(Stage 375) The files that differ from A to B (THREE_DOT: from their merge base)."""
    return [f for f in L.out("diff", "--name-only", f"{a}...{b}" if three_dot else f"{a}..{b}").split() if f]


def lane_between(a, b, three_dot=False):
    """(Stage 375) The lane of the change from A to B."""
    spec = f"{a}...{b}" if three_dot else f"{a}..{b}"
    return lane_of_change(changed(a, b, three_dot), lambda: L.out("diff", spec, "--", SELF_TEST_CMAKE))


LANE_OF = {}  # (Stage 375) a tip's lane on a main ((main, tip) -> lane): asked again only where either moved


def lane_of_entry(e, main=None):
    """(Stage 375) A queued branch's lane: its change from its merge base with main (LAND_LANE=game: every branch the
    game's, as before Stage 375)."""
    if os.environ.get("LAND_LANE", "") == "game":
        return "game"
    if e.get("lane") in KINDS:  # (given at make land: LANE=game)
        return e["lane"]
    main = main or main_now()
    key = (main, e.get("tip", ""))
    if key not in LANE_OF:
        spec = f"{main}...{key[1]}"
        r = L.git("diff", "--name-only", spec, check=False) if main and key[1] else None
        if r is None or r.returncode != 0:  # (no main here, or a tip that is not a commit: the game's, as before)
            LANE_OF[key] = "game"
        else:
            LANE_OF[key] = lane_of_change(r.stdout.split(), lambda: L.git("diff", spec, "--", SELF_TEST_CMAKE,
                                                                          check=False).stdout)
    return LANE_OF[key]


def in_lane(items, which, lane_of=None):
    """(Stage 375) ITEMS' entries of lane WHICH, in their order."""
    lane_of = lane_of or lane_of_entry
    return [e for e in items if lane_of(e) == kind_of(which)]  # (Stage 743: a second lane takes its kind's)


def taken_out(b, who, why, riding=None):
    """(Stage 987; Chem, 2026-12-23 15:55: 827 queued on one answer of the inbox, to wait on a later one, and no command
    took it out) Queued branch B out of the queue, said in the log and its state ("stopped", train_hint WHY): the text
    said, or None where it is not queued. RIDING (the branches of the trains being made, lane_elsewhere's): one there
    stays in its train, which leaves it out only by its own verdict; it is out of the queue for any after it."""
    riding = {x for w in LANES for x in (lane_elsewhere(w) or [])} if riding is None else set(riding)
    with Queue() as q:
        if b not in [it["branch"] for it in q.items]:
            # (Stage 1224; the inbox, q1162: stage-1053, put out by a conflict and carried to main by 1202, alarmed hourly
            # and no command withdrew it) one left out of the queue (a conflict, a failure): withdrawn, its alarm ended
            if not withdrawable(L.load_state(b)):
                return None
            outcome(b, "withdrawn", train_hint=f"withdrawn by {who}: {why}; queued again by its land")
            said = f"{b}: out of the queue, withdrawn by {who}: {why}"
            log(said)
            return said
        q.items = dequeued(q.items, {b})
    outcome(b, "stopped", train_hint=f"{OUT_HINT}{who}: {why}; queued again by its land")
    said = f"{b}: taken out of the queue by {who}: {why}" + (
        " (it rides a train being made now: that train still carries it)" if b in riding else "")
    log(said)
    return said


# (Stage 1035, docs/TDD_1035_TAKEN_OUT_IS_NOT_LANDED.md; Watch, 2026-12-23 18:41: Sep took 909 out for a known fault,
# and its train 03f463834, 909 alone, ran on and would have landed it had CI passed) a branch taken out of the queue
# while its train is under way is not landed by it: the train ends before its push to main, its other branches made a
# train again without it, and a train all of whose branches were taken out stops waiting for CI (its run cancelled).
# LAND_OUT_LEAVES=0: the train carries it to its verdict, as Stage 987 had it.
LAND_OUT_LEAVES = os.environ.get("LAND_OUT_LEAVES", "1")
OUT_HINT = "taken out of the queue by "


def carried_out(names, state_of=None):
    """(Stage 1035) Of NAMES (a train's branches), those taken out of the queue since they boarded (taken_out's state:
    "stopped", its hint; boarding wrote "on its way" over any before)."""
    if LAND_OUT_LEAVES == "0":
        return []
    state_of = state_of or L.load_state
    got = []
    for b in names:
        s = state_of(b) or {}
        if s.get("train") == "stopped" and str(s.get("train_hint") or "").startswith(OUT_HINT):
            got.append(b)
    return got


def withdrawable(state):
    """(Stage 1224) A branch's state left out of the queue by a train's outcome (FINAL but landed): one make land-out
    withdraws."""
    return state.get("train") in FINAL and state.get("train") != "landed"


@beside
def self_test_1224():
    """(Stage 1224) make land-out on a branch the train put out (a conflict) withdraws it: its state "withdrawn", which
    raises no alarm; on one landed, or never queued, nothing."""
    import tempfile
    import alarms
    saved = os.environ.get("LAND_STATE_DIR")
    os.environ["LAND_STATE_DIR"] = tempfile.mkdtemp(prefix="land-1224.")
    try:
        t0 = time.time()
        L.save_state("stage-9001", {"train": "conflict", "train_at": int(t0 - 5 * 3600), "train_hint": "merge main in"})
        L.save_state("stage-9002", {"train": "landed", "train_at": int(t0 - 5 * 3600)})
        assert [o[1] for o in alarms.out_alarms({"stage-9001": L.load_state("stage-9001")}, set(), t0, {})] == [["stage-9001"]]
        said = taken_out("stage-9001", "Speed", "carried by 1202", riding=[])
        assert said and "withdrawn by Speed: carried by 1202" in said, said
        s = L.load_state("stage-9001")
        assert s["train"] == "withdrawn" and "carried by 1202" in s["train_hint"], s
        assert alarms.out_alarms({"stage-9001": s}, set(), t0 + 3600, {}) == [], "withdrawn: no alarm"
        assert taken_out("stage-9002", "Speed", "x", riding=[]) is None, "landed: not withdrawn"
        assert taken_out("stage-9003", "Speed", "x", riding=[]) is None, "never queued: nothing"
    finally:
        if saved is None:
            os.environ.pop("LAND_STATE_DIR", None)
        else:
            os.environ["LAND_STATE_DIR"] = saved


def dequeued(items, branches):
    return [it for it in items if it["branch"] not in branches]


def dequeued_at(items, entries):
    """(Stage 1273) (ITEMS without ENTRIES at the tips they boarded with, the branches queued since at another tip: those
    stay, with their state). On 2026-12-24 at 22:26 a train that had left out 693, 1228 and 1232 at 21:51 ended, and dropped
    them by name, though each had been mended and queued again meanwhile."""
    tips = {e["branch"]: e["tip"] for e in entries}
    newer = {it["branch"] for it in items if it["branch"] in tips and it["tip"] != tips[it["branch"]]}
    return [it for it in items if it["branch"] not in tips or it["branch"] in newer], newer


def on_one_left(e, left, under=None, holds=None):
    """(Stage 1273) The branch of LEFT [(entry, why, what)] that E is made on, at a tip E does not hold whole; or None. E
    would land that stage's older half under its own name: 701 rode on 2026-12-24 with 693 as it had been the day before,
    after 693 itself was left out. One that holds the left tip whole goes on (Stage 1060)."""
    holds = holds or (lambda top, base: L.git("merge-base", "--is-ancestor", base, top, check=False).returncode == 0)
    for x, _, _ in left:
        try:
            if made_on(x, e, under) and not holds(e["tip"], x["tip"]):
                return x["branch"]
        except (OSError, ValueError, KeyError, RuntimeError, subprocess.CalledProcessError) as err:
            log(f"{e['branch']}: whether it is made on {x['branch']} not read ({type(err).__name__}: {str(err)[:80]})")
    return None


@beside
def self_test_1273():
    """(Stage 1273) A branch left out is dropped at the tip it boarded with alone; one made on a branch left out waits."""
    e = lambda n, tip: {"branch": f"stage-{n}", "stage": n, "tip": tip}
    items = [e(693, "new"), e(1228, "old"), e(5, "a")]
    assert dequeued_at(items, [e(693, "old"), e(1228, "old"), e(7, "x")]) == ([items[0], items[2]], {"stage-693"})
    under = lambda o: {"stage-701": {"693", "701"}, "stage-9": {"9"}}[o["branch"]]
    left = [(e(1228, "t"), "conflict", []), (e(693, "new"), "version", [])]
    assert on_one_left(e(701, "x"), left, under, lambda top, base: False) == "stage-693"
    assert on_one_left(e(701, "x"), left, under, lambda top, base: True) is None, "held whole: carried"
    assert on_one_left(e(9, "x"), left, under, lambda top, base: False) is None and on_one_left(e(701, "x"), [], under) is None


def queued_again(items, carried):
    """(Stage 355) The branches a train carried that were queued again at another tip while it ran: {branch: tip}."""
    now = {it["branch"]: it["tip"] for it in items}
    return {e["branch"]: now[e["branch"]] for e, _ in carried if e["branch"] in now and now[e["branch"]] != e["tip"]}


# (Stage 1078; Watch, 2026-12-23 22:02) a train's failure takes a branch out only at the tip that rode: 1074 rode
# 99eb60a96 at ac61dee1e, failed there by its own fault, was mended and queued again at d570f7d45 (21:59:22); at 22:00:35
# the old train's verdict ("failed alone: out of the queue") took the new tip out with it. One queued again since is
# said and left in, as the ledger does (Stage 1058). LAND_FAILED_TIP=0: out whatever its tip, as before
FAILED_TIP = os.environ.get("LAND_FAILED_TIP", "1")


def failed_out(e, why):
    """(Stage 1078) E (a branch a failed train carried) out of the queue where it is queued at the tip that rode: True.
    Queued again at another tip meanwhile (mended): left in, said, False."""
    with Queue() as q:
        again = queued_again(q.items, [(e, None)]) if FAILED_TIP == "1" else {}
        if not again:
            q.items = dequeued(q.items, {e["branch"]})
            return True
    log(f"{e['branch']}: {why} at {str(e.get('tip') or '')[:9]}; queued again at {again[e['branch']][:9]} meanwhile: "
        "left in, its new tip waits for its train (Stage 1078)")
    return False


# (Stage 318) a train's outcomes for a branch that end its wait: 'version' (its CHANGELOG refused once versioned),
# 'stopped' (the conductor stopped on its train twice running)
FINAL = ("landed", "conflict", "records", "failed", "version", "stopped")


def held_since(b, held, now=None):
    """(Stage 1003) When B was first held for HELD: its state's train_held_at where it was held for the same before (a
    conductor's restart says it again, and the alarm of a base not queued counts from the first), else now."""
    s = L.load_state(b)
    return s.get("train_held_at") or int(now or time.time()) if s.get("train_held") == held else int(now or time.time())


def outcome(b, train, **more):
    L.save_state(b, {**L.load_state(b), "train": train, "train_at": int(time.time()), **more})


def log(text):
    print(f"{time.strftime('%m-%d %H:%M:%S')} train: {text}", flush=True)


def enqueue(b, tip, worktree, priority=None, lane_given=None, red=False, behind=(), signoff=None, with_top=None,
            carries=None):
    """B queued at TIP; (Stage 371) PRIORITY; (Stage 375) LANE_GIVEN, a lane given (make land LANE=game), else its
    change's; (Stage 447) RED, queued past its own gate's failure (make land LAND_RED=1); (Stage 859) BEHIND, the
    branches queued ahead it conflicts with: held until none of them is queued."""
    with Queue() as q:
        q.items = enqueued(q.items, {"branch": b, "tip": tip, "worktree": worktree, "stage": L.stage_of(b),
                                     "at": int(time.time()), "tip_at": int(time.time()), "priority": priority, "red": bool(red),
                                     "behind": sorted(behind), **({"lane": lane_given} if lane_given else {}),
                                     **({"signoff": signoff} if signoff else {}),  # (Stage 1018) queued by it
                                     **({"with": with_top} if with_top is not None else {}),  # (Stage 1038) boards beside it alone
                                     **({"carries": list(carries)} if carries is not None else {})})  # (Stage 1142) named
        place = [it["branch"] for it in q.items].index(b) + 1
    outcome(b, "queued", train_tip=tip, train_partly=None,
            train_behind=sorted(behind) or None)  # (Stage 859: land-status says whom it waits behind)
    return place


# (Stage 859, docs/TDD_859_HELD_BEHIND.md; Watch, 2026-12-23) A branch that would conflict with a branch queued ahead is
# queued held behind it, not refused: six signed stages (731, 740, 785, 812, 832, 849) were refused tonight and waited
# out of the queue unseen. Once none of those is queued it boards, merged with main as any branch: where the drivers
# settle the conflict (two add_test lines at one place), it lands; where not, it leaves with "conflict", as before
def held_behind(entry, queued):
    """(Stage 859) Whether ENTRY waits behind a branch still in QUEUED (names)."""
    return any(x in queued for x in entry.get("behind") or ())


# (Stage 967; Watch and the Inbox, 2026-12-23 12:16) "behind" was worked out once, at the queuing: 827 stayed behind 800
# from 09:17 (DATA_SOURCES.md and ROADMAP.md, which merge by `added` since Stage 947) though the two merged cleanly by
# 12:13, and 675, 692, 880, 914 (behind 827) and 924, 939 (on it) waited up to 3 hours. Each pair is merged again (onto
# main, as the train merges them; once a tip pair and main) and a branch it no longer conflicts with is dropped.
BEHIND_SEEN = {}  # (tip, the other's tip, main) -> the files in conflict


# (Stage 1043; Watch, 2026-12-23 19:18: 827, its gate passed, priority 1, was queued behind 880, whose old tip its new
# one conflicts with, and 880 is made on 827 (Stage 687 holds it until 827 lands): each waited for the other, unsaid,
# found only in queue.json) a branch is never behind one made on it, however far (its Unreleased entries hold this
# one's): dropped each round. And a branch held behind another is said, once a tip, as the other holds are (the log, and
# land-status by its train_held). LAND_BEHIND_ON=0: kept behind, as before
BEHIND_ON = os.environ.get("LAND_BEHIND_ON", "1")
# (Stage 1057; Watch, 2026-12-23 19:57: 780, queued at 14:57 behind 880, and 880, taken out at 19:21 and queued again at
# 19:57 behind 780: each held the other; 911 behind 880 alone, held for nothing new) a branch is behind only one queued
# AHEAD of it (its "at" earlier); a "behind" on a branch queued after it, having left the queue and come back, dropped
# each round. Two branches cannot each be ahead of the other: no cycle. LAND_BEHIND_AHEAD=0: kept, as before
BEHIND_AHEAD = os.environ.get("LAND_BEHIND_AHEAD", "1")
BEHIND_SAID = {}


def made_on(e, o, under=None):
    """(Stage 1043) Whether queued branch O is made on branch E's stage (E's stage among O's Unreleased entries)."""
    stage = str(e.get("stage") or L.stage_of(e["branch"]) or "")
    return bool(stage) and stage in (under or under_of)(o)


def behind_said(items, queued, load=None):
    """(Stage 1043) Each of ITEMS held behind a branch still in QUEUED: said once a tip and those it waits behind, in
    the log ("!!") and its state's train_held (land-status). Returns those held."""
    held = []
    for e in items:
        ahead = [x for x in e.get("behind") or () if x in queued]
        if not ahead:
            continue
        held.append(e)
        key = (e.get("tip"), tuple(ahead))
        if BEHIND_SAID.get(e["branch"]) == key:
            continue
        BEHIND_SAID[e["branch"]] = key
        files = sorted({f for (t, _, _), fs in BEHIND_SEEN.items() if t == e.get("tip") for f in fs})
        why = f"behind {', '.join(ahead)}, which it conflicts with" + (f" in {', '.join(files[:4])}" if files else "")
        log(f"!! {e['branch']}: {why}: held until " + ("it leaves" if len(ahead) == 1 else "they leave") + " the queue")
        try:
            outcome(e["branch"], "queued", train_held=why, train_held_at=held_since(e["branch"], why))
        except Exception:  # (said in the log at least)
            pass
    return held


def behind_looked_at(items, main, conflicts=None, under=None):
    """(Stage 967) ITEMS with each "behind" merged again: a branch still queued that it now merges cleanly with dropped
    (queue.json too, and said); one still conflicting, or not queued, kept as it is. (Stage 1043) One made on this
    branch dropped too: it waits for this one, never this one for it."""
    conflicts = conflicts or (lambda tip, other: L.queue_conflicts(tip, main, [other])[1])
    tips = {e["branch"]: e for e in items}
    cleared, on, later = {}, set(), set()
    for e in items:
        for x in e.get("behind") or ():
            o = tips.get(x)
            if not o:
                continue
            if BEHIND_AHEAD == "1" and float(o.get("at") or 0) > float(e.get("at") or 0):
                # (Stage 1057) queued after this one (left the queue and came back): never ahead of it
                cleared.setdefault(e["branch"], []).append(x)
                later.add((e["branch"], x))
                continue
            if BEHIND_ON == "1":
                try:
                    if made_on(e, o, under):
                        cleared.setdefault(e["branch"], []).append(x)
                        on.add((e["branch"], x))
                        continue
                except Exception:  # (not read: looked at by its merge)
                    pass
            k = (e["tip"], o["tip"], main)
            if k not in BEHIND_SEEN:
                try:
                    BEHIND_SEEN[k] = [f for _, fs in conflicts(e["tip"], o) for f in fs]
                except Exception as err:  # (not looked at: kept)
                    log(f"{e['branch']}: its merge with {x} not looked at again ({type(err).__name__})")
                    BEHIND_SEEN[k] = ["(not looked at)"]
            if not BEHIND_SEEN[k]:
                cleared.setdefault(e["branch"], []).append(x)
    if not cleared:
        return items
    with Queue() as q:
        for it in q.items:
            gone = cleared.get(it["branch"])
            if gone:
                it["behind"] = [x for x in it.get("behind") or () if x not in gone]
    for b, gone in cleared.items():
        mine = [x for x in gone if (b, x) in on]
        if mine:
            log(f"{b}: {', '.join(mine)} made on it: never behind it (Stage 1043)")
        after = [x for x in gone if (b, x) in later]
        if after:
            log(f"{b}: {', '.join(after)} queued after it: never behind it (Stage 1057)")
        mine = mine + after
        if len(mine) < len(gone):
            log(f"{b}: merges cleanly with {', '.join(x for x in gone if x not in mine)} now: no longer behind it (Stage 967)")
        outcome(b, "queued", train_behind=[x for x in tips[b].get("behind") or () if x not in gone] or None)
    return [dict(e, behind=[x for x in e.get("behind") or () if x not in cleared[e["branch"]]]) if e["branch"] in cleared
            else e for e in items]


# (Stage 447, docs/TDD_447_RED_BOARDS_NOT.md) A branch's own gate (stage.yml's commit gate, on the branch merged with
# main) judges it before a train does: the last four trains that failed (2026-12-12: Stages 411, 382, 426, 427) each
# carried a branch whose own gate had failed before it was queued, and found the same failure again at a train's cost
# (some 105 runner-minutes, the trains stacked on it, the branch out of the queue). A branch whose own gate failed
# boards no train: `make land` says so and queues nothing (LAND_RED=1: queued all the same), and the conductor takes
# one whose gate fails while queued out of the queue. One whose gate still runs waits for it, OWN_GATE_WAIT_S at most
# from its queuing at that tip; a failure every entry of which is main's known one (Stage 337) is not the branch's.
# GitHub not answering: held until it does, an hour at most (Stage 499; LAND_OWN_GATE=0: never asked). (Stage 477, docs/TDD_477_GATE_WHEN_ASKED.md)
# A push runs no gate: a tip that no gate judges has its gate asked (make land, else here, once a tip) and is held for
# it as for one running; OWN_GATE_WAIT_S from 45 to 90 minutes (a commit gate's wall time, 2026-12-12 to 14: p50 31,
# p90 59, the longest 86).
LAND_OWN_GATE = os.environ.get("LAND_OWN_GATE", "1")
OWN_GATE_WAIT_S = float(os.environ.get("LAND_OWN_GATE_WAIT_S", "5400"))
OWN_GATE_ASKED_S = 300.0  # (Stage 477) an asked gate not yet seen on its tip: held this long, then boarded
OWN_GATE_ASKED = {}  # (Stage 477) tip -> when its gate was asked here
OWN_GATE_ASK_S = 60.0  # a tip's verdict asked again no sooner (the conductor polls every few seconds)
OWN_GATE_SILENT = {}  # (Stage 499) tip -> when GitHub first did not answer for its gate, cleared once it does
OWN_GATE_SILENT_S = 3600.0  # held for GitHub's answer this long at most (its limit on questions is by the hour)
NOT_ANSWERING = "GitHub not answering"
OWN_GATE = {}  # tip -> (asked at, (verdict, commit judged, url, note))


# (Stage 757) A branch whose own gate failed on golden records alone (verify_golden.*) boards, verdict 'records': Pack's
# 693 and 675 merged main and their gates failed on the same eight records, which the train makes again on its tip;
# 693 was out of the queue for three hours. LAND_RECORDS_BOARD=0: out of the queue, as before
RECORDS_BOARD = os.environ.get("LAND_RECORDS_BOARD", "1")
# (Stage 1036; Watch, 2026-12-23 18:58: 998 boarded on 'records', its gate failed on quota, vacuum and vapour, and no
# merge marked them: the train's CI would fail on them, then make them, then CI again, a round for eight stages) the
# experiments a 'records' verdict named, by the tip judged: marked at the branch's merge, made on the train's tip before
# its CI, as a merge's both-sides records are. LAND_RECORDS_BOARD_MARK=0: left to CI, as before
RECORDS_BOARD_MARK = os.environ.get("LAND_RECORDS_BOARD_MARK", "1")
RECORDS_OF = {}  # tip -> the experiments its own gate's 'records' verdict named
# (Stage 1056; Flow's measure of 2026-12-23: 827 was left out of a train on golden records, queued again at the same tip,
# and failed the same ones in the next train, 49 minutes of the second game lane) a branch a train leaves out on golden
# records alone keeps their ids for its tip (its state's train_records); queued again at that tip, they are marked at its
# merge and made on the train's tip before CI, as Stage 1036's are. LAND_RECORDS_LEFT_KEEP=0: not kept
RECORDS_LEFT_KEEP = os.environ.get("LAND_RECORDS_LEFT_KEEP", "1")


# (Stage 1092; Watch, 2026-12-24 00:15) pace_points counts with the golden records: a branch that merged main where both
# sides changed alum or solubility keeps its golden files and takes main's data/pace.json for them, marked for the train
# to make again (merge_records, Stage 1008), and `check_pace.py --points` fails its gate until then. Of tonight's 35 own
# gates that failed, pace_points was in 10, alone in 4 (675, 802-b, 648, 693): each out of the queue for work the train
# does anyway. Boarded, its parted experiments are marked and made on the train's tip, parts and all (records_remade),
# and its full gate checks them with pace_points. LAND_RECORDS_PACE=0: golden records alone board, as before
RECORDS_PACE = os.environ.get("LAND_RECORDS_PACE", "1")
PACE_POINTS = "pace_points"


def parted_ids(tip, show=None):
    """(Stage 1092) The experiments TIP's bench/verify/parts.json plays in parts (more than one): [] where unread."""
    show = show or (lambda rev, f: L.git("show", f"{rev}:{f}", check=False).stdout)
    try:
        return sorted(i for i, n in json.loads(show(tip, "bench/verify/parts.json") or "{}").items() if n > 1)
    except (ValueError, AttributeError, TypeError):
        return []


def records_failed(entries, tip, show=None):
    """(Stage 757) The experiments of ENTRIES (a gate's failures) where every one is a golden record's check: their
    ids, else []. (Stage 1092) pace_points among them too: the parted experiments with them (made again, parts and
    all), where TIP's parts can be read."""
    pace = RECORDS_PACE != "0" and PACE_POINTS in entries
    golden = [n for n in entries if n != PACE_POINTS] if pace else list(entries)
    ids = moved_ids(golden) if golden else []
    if golden and not ids:
        return []
    if not pace:
        return ids
    parted = parted_ids(tip, show)
    return list(dict.fromkeys(ids + parted)) if parted else []


# (Stage 1103; Watch, 2026-12-24 02:05) 1026's own gate failed on verify_golden.metal_unknown alone, its steps over their
# ceilings ("!! most_steps 96, the record's 67 and a 10% margin"; 70 against 17 at 100x's cap), and boarded on 'records'
# (Stage 757): the train makes the golden record again but not data/pace.json's ceilings, which a slower pace needs the
# user's word to raise, so its full gate would fail on it, and the train with it. A gate that would board on 'records'
# has its failed shards' logs read (a few a night: about 100 KB each) for check_pace's ceiling line; one there stays
# 'failed'. Logs not read (GitHub silent): 'records', as before. LAND_RECORDS_CEILING=0: not read, as before
RECORDS_CEILING = os.environ.get("LAND_RECORDS_CEILING", "1")
CEILING = re.compile(r"!! .*the record's .*\bmargin\b")


# (Stage 1149, docs/TDD_1149_SESSIONS_BOARD.md; Watch, 2026-12-24 09:00) an own gate red on the sessions' digests alone
# (chemsim_run, chem_tool_tables_in_play, pressure_session: "the session differs from bench/sessions/pressure.jsonl at
# command 2", after 944 moved main's at 06:54; branches that had not touched the session, or made it before their last
# merge of main) boards on 'records', alone or with golden records: its merge is marked as a both-sides change of the
# sessions is (Stage 277), played on the train's build and re-recorded where every measured result is main's or the
# branch's or within its instrument's resolution of one; else left out on 'records' and listed, as now. No limit moves:
# a digest says only that numbers are not bit for bit the same; the train's full gate checks the sessions again. About
# four gates and three hours of waiting on 12-24. LAND_SESSIONS_BOARD=0: out of the queue, as before
SESSIONS_BOARD = os.environ.get("LAND_SESSIONS_BOARD", "1")
SESSION_ENTRY = re.compile(r"^(pressure_session|chem_tool_tables_in_play|chemsim_run|session_record)$"
                           r"|^lab_tests\.(record|table_set|tables|demo_record)\.")  # (RECORD_ENTRIES' sessions rows)
SESSIONS_OF = set()  # the tips whose own gate's 'records' verdict was the sessions' digests


def sessions_split(entries):
    """(Stage 1149) ENTRIES less the sessions' digests' checks, and whether any was among them."""
    if SESSIONS_BOARD == "0":
        return list(entries), False
    rest = [n for n in entries if not SESSION_ENTRY.search(n)]
    return rest, len(rest) < len(entries)


def records_or_sessions(entries, tip, show=None):
    """(Stage 1149) Whether ENTRIES are the records the train makes again: golden records (records_failed), the sessions'
    digests, or both."""
    rest, sess = sessions_split(entries)
    if not sess:
        return bool(records_failed(entries, tip, show))
    return not rest or bool(records_failed(rest, tip, show))


@beside
def self_test_1149():
    """(Stage 1149) The sessions' digests alone, or with golden records, are records the train makes; with any other
    test, not; off: not."""
    show = lambda rev, f: "{}"
    sess = ["chemsim_run", "chem_tool_tables_in_play", "pressure_session"]
    assert records_or_sessions(sess, "T", show)
    assert records_or_sessions(sess + ["lab_tests.demo_record.3"], "T", show)
    assert records_or_sessions(sess + ["verify_golden.kc"], "T", show)
    assert not records_or_sessions(sess + ["lab_tests.pour.2"], "T", show), "another test: failed"
    assert not records_or_sessions(["lab_tests.pour.2"], "T", show)
    assert sessions_split(sess + ["verify_golden.kc"]) == (["verify_golden.kc"], True)
    global SESSIONS_BOARD
    saved, SESSIONS_BOARD = SESSIONS_BOARD, "0"
    try:
        assert not records_or_sessions(sess, "T", show)
    finally:
        SESSIONS_BOARD = saved


def ceilings_hit(url, jobs=None, log_of=None):
    """(Stage 1103) Whether a failed shard of run URL said a pace ceiling (check_pace.py's '!! most_steps 96, the
    record's 67 and a 10% margin'): None where its logs could not be read."""
    run = run_of(url or "")
    if not run or RECORDS_CEILING == "0":
        return False
    r = os.environ.get("GITHUB_REPOSITORY") or ci.repo()
    try:
        if jobs is None:
            jobs = json.loads(ci.gh("api", f"repos/{r}/actions/runs/{run}/jobs?filter=latest&per_page=100")).get("jobs", [])
        log_of = log_of or (lambda j: ci.gh("api", "--allow-escape-sequences", f"repos/{r}/actions/jobs/{j}/logs"))
        for j in jobs:
            if j.get("conclusion") == "failure" and ci.job_kind(j.get("name", "")) == "shard-linux":
                if any(CEILING.search(line) for line in (log_of(j["id"]) or "").splitlines()):
                    return True
    except (ci.Offline, OSError, ValueError, KeyError, RuntimeError, TypeError):
        return None
    return False


def own_gate(tip, api=None, now=None, failures=None, known=None, ceilings=None, mended=None):
    """(Stage 447) TIP's own gate: (verdict, the commit judged, its page, note) with verdict 'passed', 'running',
    'failed', 'main' (failed on main's known failures alone: not the branch's) or None (no gate judges it, GitHub not
    answering, or not asked)."""
    now = time.time() if now is None else now
    if LAND_OWN_GATE == "0" or DRY:
        return None, None, None, "not asked"
    got = OWN_GATE.get(tip)
    if got and api is None and (got[1][0] == "passed" or now - got[0] < OWN_GATE_ASK_S):
        return got[1]  # (Stage 499: passed is kept: the API's hourly limit is every session's)
    try:
        import commit_gate
        ask = api or commit_gate.gh_api(os.environ.get("GITHUB_REPOSITORY") or ci.repo())
        v, judged_sha, url = commit_gate.judged(ask, tip)
    except (RuntimeError, OSError, ValueError, KeyError, ci.Offline) as e:
        v, judged_sha, url = None, None, None
        # (Stage 499) a commit GitHub does not know is an answer, not a silence (boarding: a silence is waited out)
        unknown = re.search(r"HTTP (404|422)", str(e))
        out = (None, None, None, f"{'no such commit on GitHub' if unknown else NOT_ANSWERING} ({str(e)[:80]})")
        OWN_GATE[tip] = (now, out)
        return out
    note = ""
    if v == "failed":
        try:
            got_f = (failures or ci.run_failures)(run_of(url or ""))
            entries = {n for vs in got_f.get("entries", {}).values() for n in vs}
            note = ", ".join(sorted(entries)[:6]) + (f" and {len(entries) - 6} more" if len(entries) > 6 else "")
            now_known = known if known is not None else main_known()
            if forgiven(got_f.get("entries", {}), got_f.get("only_tests"), now_known):
                v = "main"
            elif forgiven(got_f.get("entries", {}), got_f.get("only_tests"),
                          known_then_too((mended or mended_since)(ask, run_of(url or "")), now_known or {})):
                v = "main"  # (Stage 1360) main's when that gate ran, mended since: the train's gate judges the merged build
            elif RECORDS_BOARD != "0" and got_f.get("only_tests") and records_or_sessions(sorted(entries), tip):
                # (Stage 757) golden records alone: the train makes them again on its tip (Stage 618's records_moved),
                # and its full gate checks them; a reading beyond its resolution is listed for the user (Stage 597)
                if (ceilings or ceilings_hit)(url):  # (Stage 1103) a pace ceiling: no record the train can make
                    note += " (over a pace ceiling: needs the user's word, not a record made again)"
                else:
                    v = "records"
                    rest, sess = sessions_split(sorted(entries))  # (Stage 1149) the sessions' digests: re-recorded
                    RECORDS_OF[tip] = records_failed(rest, tip) if rest else []  # (Stage 1036)
                    if sess:
                        SESSIONS_OF.add(tip)
        except (ci.Offline, OSError, ValueError, KeyError, RuntimeError):
            pass
    out = (v, judged_sha, url, note)
    OWN_GATE[tip] = (now, out)
    return out


# (Stage 807, docs/TDD_807_GATES_CAPPED.md; Gate, 2026-12-22 20:46: branch gates held 22 runners, the trains 12) at most
# GATES_MOST branch gates asked and not yet judged at once, and while a train runs only the first GATES_AHEAD queued
# behind it (by priority) asked: the trains first on the runners. One not asked for the cap is held, not boarded gateless
GATES_MOST = int(os.environ.get("LAND_GATES_MOST", "6"))
GATES_AHEAD = int(os.environ.get("LAND_GATES_AHEAD", "12"))
CAPPED = "capped"


def queued_tips():
    """(Stage 1325) The tips the queue holds now."""
    with Queue() as q:
        return {e.get("tip") for e in q.items}


def gates_in_flight(gate=None, now=None, tips=None):
    """(Stage 807) The tips whose own gate this conductor asked, within OWN_GATE_WAIT_S, not yet judged. (Stage 1325)
    Of those the queue holds still (TIPS): a branch out of it, or queued at a newer tip, waits for that gate no more."""
    gate = gate or own_gate
    now = time.time() if now is None else now
    asked = [t for t, at in list(OWN_GATE_ASKED.items()) if now - at < OWN_GATE_WAIT_S]
    tips = (queued_tips() if tips is None else tips) if asked else ()
    return [t for t in asked if t in tips and gate(t)[0] in (None, "running")]


CAPPED_NOW = set()  # (Stage 1325) the tips held for the cap, their gates not asked: said so, not as running


# (Stage 1927, docs/TDD_1927_TRAINS_FIRST.md; the Judge's yes, 2027-01-02) a gate is not asked while a train's job waits for a runner: GitHub gives a
# free runner to whoever asked first. Held GIVE_WAY_S at most, kept on disk over a new conductor, so that a stuck train never stops every gate. An
# entry of priority 1 is not held. LAND_GIVE_WAY_S=0: as before
GIVE_WAY_S = float(os.environ.get("LAND_GIVE_WAY_S", "5400"))
GIVING_WAY = set()  # the tips held so now
TRAINS_WANT = [0.0, 0]  # when GitHub was asked, and what it said: one question a minute, not one an entry


def held_path():
    return os.path.join(L.cache_dir(), "train.gates_held.json")


def trains_want(now):
    if now - TRAINS_WANT[0] >= 60:
        import commit_gate
        try:
            n = commit_gate.trains_wanting(commit_gate.gh_api(os.environ.get("GITHUB_REPOSITORY") or ci.repo()))
        except (RuntimeError, OSError, ValueError, KeyError, ci.Offline):
            n = 0  # (GitHub silent holds nothing)
        TRAINS_WANT[:] = [now, n]
    return TRAINS_WANT[1]


def first_rank(b):
    """Whether B's entry has priority 1."""
    with Queue() as q:
        return any(e["branch"] == b and str(e.get("priority")) == "1" for e in q.items)


def gives_way(b, tip, now, want=None, first=None, path=None, asked=None):
    """(Stage 1927) Whether TIP's gate waits for the trains' jobs to have their runners. One asked already (ASKED: on disk) does not."""
    GIVING_WAY.discard(tip)
    path = path or held_path()
    if GIVE_WAY_S <= 0 or tip in asked_on_disk(asked, now) or not (want or trains_want)(now) or (first or first_rank)(b):
        return False
    try:
        held = json.load(open(path))
    except (OSError, ValueError):
        held = {}
    if tip not in held:
        held = {t: at for t, at in held.items() if now - at < 86400}
        held[tip] = now
        tmp = f"{path}.{os.getpid()}"
        with open(tmp, "w") as f:
            json.dump(held, f)
        os.replace(tmp, path)
    if now - held[tip] >= GIVE_WAY_S:
        return False
    GIVING_WAY.add(tip)
    return True


def capped_ask(b, tip, gate=None, ask=None, now=None, tips=None, way=None):
    """(Stage 807) ask_gate, unless GATES_MOST gates run already, or (Stage 1927) a train's jobs wait for a runner: then CAPPED (true: its entry
    held for it)."""
    CAPPED_NOW.discard(tip)
    way = way or (gives_way if ask is None else lambda *a: False)
    if tip not in OWN_GATE_ASKED and LAND_OWN_GATE != "0" and not DRY and way(b, tip, time.time() if now is None else now):
        CAPPED_NOW.add(tip)
        return CAPPED
    if tip not in OWN_GATE_ASKED and GATES_MOST > 0 and len(gates_in_flight(gate, now, tips)) >= GATES_MOST:
        CAPPED_NOW.add(tip)
        return CAPPED
    return (ask or ask_gate)(b, tip)


def asked_path():
    return os.path.join(L.cache_dir(), "train.gates_asked.json")


def asked_on_disk(path=None, now=None):
    """(Stage 852) The tips whose gate any conductor asked within OWN_GATE_WAIT_S: {tip: when}."""
    now = time.time() if now is None else now
    try:
        got = json.load(open(path or asked_path()))
    except (OSError, ValueError):
        return {}
    return {t: at for t, at in got.items() if isinstance(at, (int, float)) and now - at < OWN_GATE_WAIT_S}


def asked_kept(tip, now, path=None):
    path = path or asked_path()
    got = asked_on_disk(path, now)
    got[tip] = now
    tmp = f"{path}.{os.getpid()}"
    with open(tmp, "w") as f:
        json.dump(got, f)
    os.replace(tmp, path)


# (Stage 1116; Watch, 2026-12-24 04:33) the inbox's sign-off queues a stage at the commit it asked about, then its
# ask-wait COMMIT=1 pushes the sign-off (an empty commit) on top: the conductor asked the gate on the queued commit and
# heard "origin/stage-N is at X, not Y: push it, then ask", 713 times tonight (1027, 1070, 1098, 1111, ...), each held
# until its owner's make land got through some ten pace-holds. Where X holds Y and has Y's very tree (the sign-off
# alone, or any empty commits), the queued entry moves to X and the gate is asked there: what make land would queue.
# LAND_SIGNED_ON=0: as before
SIGNED_ON = os.environ.get("LAND_SIGNED_ON", "1")


def signed_on(b, tip, said, head_of=None, fetch=None, same=None):
    """(Stage 1116) The pushed head of B where SAID (commit_gate.ask's) says it moved on from queued TIP by commits that
    change no file: the queue's entry moved to it, and it; else None."""
    m = re.search(r"is at ([0-9a-f]{7,}), not ", said or "")
    if SIGNED_ON == "0" or not m:
        return None
    try:
        import commit_gate
        head = (head_of or commit_gate.origin_tip)(b) or ""
        if not head.startswith(m.group(1)):
            return None
        (fetch or (lambda sha: L.git("fetch", "-q", "origin", sha, check=False)))(head)
        same = same or (lambda a, h: L.git("merge-base", "--is-ancestor", a, h, check=False).returncode == 0
                        and L.out("rev-parse", f"{a}^{{tree}}") == L.out("rev-parse", f"{h}^{{tree}}"))
        if not same(tip, head):
            return followed(b, tip, head)  # (Stage 1198)
    except (SystemExit, OSError, ValueError, RuntimeError):
        return None
    with Queue() as q:
        hit = [it for it in q.items if it["branch"] == b and it.get("tip") == tip]
        for it in hit:
            it["tip"] = head
    if not hit:
        return None
    log(f"{b}: its branch moved on from {tip[:9]} to {head[:9]} by commits that change no file (its sign-off): "
        "queued at it, its gate asked there")
    return head


# (Stage 1198, docs/TDD_1198_FOLLOWED.md; the inbox's answer to q1122, 2026-12-24) and where its owner pushed main
# merged, or generated files made again, past the signed tip (tools/follow.py judges, by the files), the entry moves too:
# 1177 rode a full gate that could not pass at the commit before its sessions' own (13:11), and 1174's gate could not be
# asked (13:26). Two places: where the gate cannot be asked at the queued tip, and before a branch boards, there only
# where files were made again (main merged alone is what its train does anyway, and would ask a passed gate anew). Said in
# the log, in land-status and in the inbox's request. LAND_FOLLOW=0: as before
FOLLOW = os.environ.get("LAND_FOLLOW", "1")
NOT_FOLLOWED = {}  # (branch, tip, head, before boarding): why; judged once, said once


def followed(b, tip, head, remade_only=False, judge=None, note=None):
    """(Stage 1198) B's entry moved from TIP to HEAD where tools/follow.py lets it: HEAD, else None."""
    if FOLLOW != "1" or not tip or not head or tip == head or (b, tip, head, remade_only) in NOT_FOLLOWED:
        return None
    try:
        import follow
        why, commits, remade = (judge or (lambda t, h: follow.follow(t, h, L.MAIN, ROOT)))(tip, head)
    except Exception as e:  # (a guard: never the conductor's end; asked again next round)
        log(f"{b}: whether {head[:9]} may be followed not told ({type(e).__name__}: {str(e)[:80]})")
        return None
    if why or (remade_only and not remade):
        NOT_FOLLOWED[(b, tip, head, remade_only)] = why
        if why:
            log(f"{b}: queued at {tip[:9]}, its branch at {head[:9]}: not followed: {why} (ask again, then make land)")
        return None
    with Queue() as q:
        hit = [it for it in q.items if it["branch"] == b and it.get("tip") == tip]
        for it in hit:
            it["tip"] = head
    if not hit:
        return None
    said = f"followed from the signed {tip[:9]} to {head[:9]}: " + "; ".join(f"{c[:9]} {t}" for c, t in commits)
    log(f"{b}: {said} (Stage 1198)")
    outcome(b, "queued", train_tip=head, train_hint=said[:400])
    try:
        (note or followed_noted)(b, said)
    except Exception as e:
        log(f"{b}: its request not told it was followed ({type(e).__name__}: {str(e)[:80]})")
    return head


def followed_noted(b, said):
    """(Stage 1198) SAID in the history of B's newest signed request, its status as it was."""
    import inbox
    mine = [e for e in inbox.requests() if e.get("branch") == b and inbox.kind_of(e) == "signoff"
            and e.get("status") in ("signed", "escalated")]
    if mine:
        e = inbox.load(max(mine, key=lambda e: float(e.get("at") or 0))["id"])
        e.setdefault("history", []).append({"at": time.time(), "by": "train", "verdict": "followed", "why": said})
        inbox.save(e)


def follow_queued(items, busy=(), head_of=None, judge=None, note=None):
    """(Stage 1198) ITEMS, those not BUSY whose owner has made generated files again past the queued tip moved to it."""
    if FOLLOW != "1":
        return items
    head_of = head_of or (lambda b: L.git("rev-parse", "--verify", "-q", f"refs/remotes/origin/{b}", check=False).stdout.strip())
    out = []
    for e in items:
        head = None if e["branch"] in busy else followed(e["branch"], e.get("tip"), head_of(e["branch"]), True, judge, note)
        out.append({**e, "tip": head} if head else e)
    return out


@beside
def self_test_1198():
    """(Stage 1198) An entry follows what follow.py lets it, and it is said; not a refusal, one riding, or main merged
    alone before it boards; off: never."""
    import tempfile
    import follow
    follow.self_test()
    global FOLLOW
    real_log, was, saved, told, lines = globals()["log"], os.environ.get("LAND_STATE_DIR"), FOLLOW, [], []
    globals()["log"] = lines.append
    with tempfile.TemporaryDirectory() as d:
        os.environ["LAND_STATE_DIR"] = d
        try:
            tips = {f"stage-{i}": str(i) * 40 for i in range(1, 6)}
            head_of = lambda b: "" if b == "stage-5" else "a" * 39 + b[-1]
            verdicts = {"1": ("", [("c" * 40, "its records")], True), "2": ("cccc changes a.cpp", [], False),
                        "3": ("", [("c" * 40, "main merged")], False), "4": ("", [("c" * 40, "its records")], True)}
            judge = lambda t, h: verdicts[t[0]]
            items = [{"branch": b, "tip": t} for b, t in tips.items()]
            with Queue() as q:
                q.items = [dict(e) for e in items]
            note = lambda b, said: told.append((b, said))
            got = follow_queued(items, {"stage-4"}, head_of, judge, note)
            moved = {**tips, "stage-1": "a" * 39 + "1"}
            assert {e["branch"]: e["tip"] for e in got} == moved, got
            with Queue() as q:
                assert {e["branch"]: e["tip"] for e in q.items} == moved, q.items
            assert [b for b, _ in told] == ["stage-1"] and "its records" in told[0][1], told
            assert "its records" in L.load_state("stage-1")["train_hint"]
            n = len(lines)
            follow_queued(got, {"stage-4"}, head_of, judge, note)
            assert len(lines) == n, "a refusal is judged and said once"
            assert followed("stage-3", tips["stage-3"], head_of("stage-3"), False, judge, note), "where its gate cannot be asked"
            FOLLOW = "0"
            assert followed("stage-4", tips["stage-4"], head_of("stage-4"), False, judge, note) is None
        finally:
            FOLLOW = saved
            globals()["log"] = real_log
            NOT_FOLLOWED.clear()
            if was is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = was


CANCEL_REPLACED = os.environ.get("LAND_CANCEL_REPLACED", "1")  # 0: a replaced tip's gate runs to its end


def replaced_cancelled(b, tip, asked, cancel=None):
    """(Stage 1330; the inbox's follow-up to 1325) B's gate was dispatched on TIP, as no earlier one judges it: those the
    conductors ASKED on B's earlier tips and still unfinished are cancelled. GitHub runs one gate a branch at a time, so
    TIP's would wait for them too. A gate a session asked itself is left. The tips whose gates were cancelled."""
    if CANCEL_REPLACED != "1" or not asked:
        return []
    try:
        gone = (cancel or ci.cancel_replaced)(b, tip, set(asked) - {tip})
    except Exception as e:  # (it runs to its end, as before)
        log(f"{b}: its replaced gates not cancelled ({type(e).__name__}: {str(e)[:80]})")
        return []
    for t in gone:
        log(f"{b}: its gate on {t[:9]} cancelled: the branch is queued at {tip[:9]}")
    return gone


ASK_REFUSED = {}  # (Stage 1347) (branch, tip): when its gate's ask was refused; "push it, then ask" was asked and said 1,489 times
ASK_REFUSED_S = 60.0


def ask_gate(b, tip, api=None, ask=None, now=None, path=None, cancel=None):
    """(Stage 477) TIP's own gate asked on B (stage.yml dispatched; once a tip, not waited for): whether it was.
    (Stage 852, docs/TDD_852_ASKED_ONCE.md; Watch, 2026-12-22 23:55) once a tip across conductors too: OWN_GATE_ASKED
    lived in memory alone, and each new conductor asked stage-703's gate on 740662c15 again (13 times from 21:05), each
    dispatch cancelling the run waiting before it, so its gate never finished. Asked tips are kept on disk."""
    now = time.time() if now is None else now
    if LAND_OWN_GATE == "0" or DRY or tip in OWN_GATE_ASKED:
        return tip in OWN_GATE_ASKED
    if now - ASK_REFUSED.get((b, tip), -ASK_REFUSED_S) < ASK_REFUSED_S:  # (Stage 1347) a new tip is another key: at once
        return False
    kept = ask is None or bool(path)  # (Stage 1330: asked again below, where `ask` was set by then: nothing was ever kept)
    if kept:
        at = asked_on_disk(path, now).get(tip)
        if at is not None:  # (Stage 852) another conductor, or this one before its re-exec, asked it
            OWN_GATE_ASKED[tip] = at
            return True
    try:
        import commit_gate
        ask = ask or commit_gate.ask
        got = ask(api or commit_gate.gh_api(os.environ.get("GITHUB_REPOSITORY") or ci.repo()), b, tip, wait=False)
    except (RuntimeError, OSError, ValueError, KeyError, ci.Offline) as e:
        log(f"{b}: its own gate not asked ({str(e)[:80]})")
        return False
    log(f"{b}: {got[3]}")
    if got[0] is None:
        on = signed_on(b, tip, got[3])  # (Stage 1116)
        if not on:
            ASK_REFUSED[(b, tip)] = now
        # (1864's, 2027-01-02: `ask` is set by now, so without a path the tip was not kept on disk, and the next conductor asked it again)
        return ask_gate(b, on, api, ask, now, path or (asked_path() if kept else None), cancel) if on else False
    OWN_GATE_ASKED[tip] = now
    if kept:
        if got[0] == "asked":
            replaced_cancelled(b, tip, asked_on_disk(path, now), cancel)
        try:
            asked_kept(tip, now, path)
        except OSError as e:
            log(f"{b}: its asked gate not kept ({e})")
    OWN_GATE.pop(tip, None)
    return True


def own_gate_said(b, got):
    v, judged_sha, url, note = got
    return (f"{b}: its own gate failed on {(judged_sha or '')[:9]}" + (f" ({note})" if note else "") + f" {url or ''}").rstrip()


HELD_SAID = {}  # (Stage 447) a branch held for its own gate: said once a tip


# (Stage 1141; Watch, 2026-12-24 07:05) a branch's own gate that failed at a tip a train has since passed whole is
# answered by that train: its full tier ran every entry the commit gate runs, on the branch merged. 1028's train
# e18f3763b passed CI at 06:33 and was held for the game train (892); made again at 06:55 when that landed, 1028 was
# taken out at boarding for its own gate's changelog_form on the same tip 022f2a8c4 (a heading a merge kept wrong, the
# train's merge right), and lost a passed train and 40 minutes. Kept on disk (a conductor's handover), TRAIN_PASSED_S
# at most. LAND_TRAIN_ANSWERS=0: as before
TRAIN_ANSWERS = os.environ.get("LAND_TRAIN_ANSWERS", "1")
TRAIN_PASSED_S = 12 * 3600
TRAIN_PASSED_SAID = {}


def train_passed_path():
    return os.path.join(L.cache_dir(), "train.passed_tips.json")


def train_passed_kept(tips, path=None, now=None):
    """(Stage 1141) TIPS (a train's branches', its CI passed) kept, the newest 400."""
    path, now = path or train_passed_path(), now or time.time()
    try:
        got = json.load(open(path))
    except (OSError, ValueError):
        got = {}
    for t in tips:
        if t:
            got[t] = now
    got = dict(sorted(got.items(), key=lambda kv: kv[1])[-400:])
    with open(path + ".tmp", "w") as f:
        json.dump(got, f)
    os.replace(path + ".tmp", path)


def train_passed(tip, path=None, now=None):
    """(Stage 1141) Whether a train that carried TIP passed CI in the last TRAIN_PASSED_S."""
    if TRAIN_ANSWERS != "1" or not tip:
        return False
    try:
        at = json.load(open(path or train_passed_path())).get(tip)
    except (OSError, ValueError):
        return False
    return at is not None and (now or time.time()) - at <= TRAIN_PASSED_S


@beside
def self_test_1141():
    """(Stage 1141) A tip a train passed is answered; another, an old one, or the switch off, not; boarding boards it."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "p.json")
        train_passed_kept(["a" * 40, None], path, now=1000.0)
        assert train_passed("a" * 40, path, 1000.0 + 60) and not train_passed("b" * 40, path, 1060.0)
        assert not train_passed("a" * 40, path, 1000.0 + TRAIN_PASSED_S + 1), "too old"
        global TRAIN_ANSWERS
        saved, TRAIN_ANSWERS = TRAIN_ANSWERS, "0"
        try:
            assert not train_passed("a" * 40, path, 1060.0)
        finally:
            TRAIN_ANSWERS = saved
        real = globals()["train_passed"]
        globals()["train_passed"] = lambda tip: tip == "a" * 40
        real_log = globals()["log"]
        globals()["log"] = lambda m: None
        try:
            red = lambda tip: ("failed", tip, "u", "changelog_form")
            es = [{"branch": "stage-1", "tip": "a" * 40}, {"branch": "stage-2", "tip": "b" * 40}]
            board, held, out = boarding(es, gate=red, asker=lambda b, t: None)
            assert [e["branch"] for e in board] == ["stage-1"] and [e["branch"] for e, _ in out] == ["stage-2"], (board, out)
        finally:
            globals()["train_passed"], globals()["log"] = real, real_log


def boarding(entries, gate=None, now=None, asker=None, idle=False):
    """(Stage 447) ENTRIES (one lane's) split by their own gates: (those that board, those held while their gate runs,
    those out: [(entry, said)]). An entry queued past its red gate (its "red") boards. (Stage 477) One that no gate
    judges has its gate asked (ASKER(branch, tip)) and is held for it. (Stage 489, docs/TDD_489_ALONE_BOARDS.md) But
    one that would ride alone (the only entry whose gate has not failed) boards at once, its gate asked or running or
    not: its train's full gate holds all a commit gate would, and the gate it would wait for judges only it."""
    gate = gate or own_gate
    asker = asker or (lambda b, tip: capped_ask(b, tip, gate))  # (Stage 807: capped, held)
    now = time.time() if now is None else now
    out, rest = [], []
    for e in entries:
        got = (None, None, None, "red") if e.get("red") else gate(e["tip"])
        if got[0] == "failed" and train_passed(e["tip"]):  # (Stage 1141) a train that carried this tip passed
            if TRAIN_PASSED_SAID.get(e["branch"]) != e["tip"]:
                TRAIN_PASSED_SAID[e["branch"]] = e["tip"]
                log(f"{own_gate_said(e['branch'], got)}; a train carrying {e['tip'][:9]} passed CI since: boards (Stage 1141)")
            got = ("passed",) + tuple(got[1:])
        if got[0] == "failed":
            out.append((e, own_gate_said(e["branch"], got)))
        else:
            rest.append((e, got))
    if len(rest) == 1:
        e, got = rest[0]
        if got[0] in ("running", None) and not got[3] and ALONE_SAID.get(e["branch"]) != e["tip"]:
            ALONE_SAID[e["branch"]] = e["tip"]
            log(f"{e['branch']}: its gate on {e['tip'][:9]} " + ("still runs" if got[0] else "not asked")
                + ", and it rides alone: boards, its train's gate its own")
        return [e], [], out
    board, held = [], []
    for e, got in rest:
        v = got[0]
        # (Stage 499) GitHub silent: whether its gate is red is not known, and a train made now could not be gated on CI
        # either; it was let aboard, and so stage-474 was, its gate red, on 2026-12-14 at 20:55
        if v is None and (got[3] or "").startswith(NOT_ANSWERING) and L.LAND_CI != "0":
            since = OWN_GATE_SILENT.setdefault(e["tip"], now)
            (held if now - since < OWN_GATE_SILENT_S else board).append(e)
            continue
        OWN_GATE_SILENT.pop(e["tip"], None)
        if v == "running" and now - float(e.get("tip_at") or e.get("at") or now) < OWN_GATE_WAIT_S:
            held.append(e)
        elif v is None and not got[3] and e["tip"] in OWN_GATE_ASKED:
            (held if now - OWN_GATE_ASKED[e["tip"]] < OWN_GATE_ASKED_S else board).append(e)  # (asked, not seen yet)
        elif v is None and not got[3]:
            (held if asker(e["branch"], e["tip"]) else board).append(e)
        else:
            board.append(e)
    if idle and not board and held:
        # (Stage 736) a lane with no train, every branch held for its own gate: the oldest queued boards alone (GitHub
        # silent aside), its train's full gate its gate, as one riding alone does (Stage 489); the rest stay held. On
        # 2026-12-22 lanes sat idle while 31 branches were held, up to OWN_GATE_WAIT_S each
        ready = [e for e in held if e["tip"] not in OWN_GATE_SILENT]
        if ready:
            first = min(ready, key=lambda e: (float(e.get("at") or now), e["branch"]))
            if ALONE_SAID.get(first["branch"]) != first["tip"]:
                ALONE_SAID[first["branch"]] = first["tip"]
                log(f"{first['branch']}: the lane is idle and every branch waits for its own gate: the oldest boards alone, "
                    "its train's gate its own")
            board, held = [first], [e for e in held if e is not first]
    return board, held, out


def ask_waiting(entries, gate=None, asker=None):
    """(Stage 489) While a lane's train runs, the gates of the entries queued behind it that no gate judges are asked,
    so they run beside the train: at its end each has a verdict, or rides alone."""
    gate = gate or own_gate
    asker = asker or (lambda b, tip: capped_ask(b, tip, gate))
    if LAND_OWN_GATE == "0":
        return
    # (Stage 807) the first GATES_AHEAD to board, by priority (the queue's order within one)
    for e in sorted(entries, key=lambda e: -priority_of(e))[:GATES_AHEAD]:
        if e.get("red") or e["tip"] in OWN_GATE_ASKED:
            continue
        got = gate(e["tip"])
        if got[0] is None and not got[3]:
            asker(e["branch"], e["tip"])


ALONE_SAID = {}  # (Stage 489) a branch boarded alone, its gate not judging it yet: said once a tip


def take_out_red(out):
    """(Stage 447) Each (entry, said) whose own gate failed: out of the queue, its wait ended, logged."""
    if not out:
        return
    with Queue() as q:
        q.items = dequeued(q.items, {e["branch"] for e, _ in out})
    for e, said in out:
        log(f"{said}: out of the queue (fixed and pushed, make land again: its gate is asked; LAND_RED=1: queued past it)")
        outcome(e["branch"], "failed", train_hint=said + ": fix it, push, and make land again (its gate is asked)")


# (Stage 687, docs/TDD_687_STACKED_STAGES_WAIT.md) A stage made on another that has not landed carries that one's commits and its
# `Unreleased` entry in CHANGELOG.md. It waits for that one: Stage 676 (on 668, which rode a train of its own) was made a
# train alone on 2026-12-21, refused by the CHANGELOG's lint, and its session told to put its entry first, where it was. And a
# stage nobody queued, not signed perhaps, would have landed inside it.
LAND_BELOW = os.environ.get("LAND_BELOW", "1")  # 0: never held so
UNRELEASED = re.compile(r"^## Unreleased \([^\n]*?\bStage (\d+)", re.M)
RELEASED = re.compile(r"^## \d+\.\d+\.\d+ \([^\n]*?\bStage (\d+)", re.M)
CHANGELOGS = {}  # (a commit's, by its id: it never changes)
BELOW_SAID = {}


def stages_in(rev, pattern, show=None):
    """The stages whose entries in CHANGELOG.md at REV have a heading PATTERN finds (UNRELEASED, RELEASED); none unread."""
    key = (rev, pattern.pattern)
    if show or key not in CHANGELOGS:
        got = show(rev) if show else L.git("show", f"{rev}:CHANGELOG.md", check=False).stdout
        found = set(pattern.findall(got or ""))
        if show:
            return found
        CHANGELOGS[key] = found
    return CHANGELOGS[key]


def by_below(board, landed, aboard=(), unreleased=None):
    """(Stage 687) BOARD (one lane's entries, in the queue's order) by the stages under each, those whose Unreleased entries its
    branch holds beside its own: ([entries], [(entry, the stages under it neither LANDED nor ABOARD)]). One whose stage below
    boards the same train rides behind it. ABOARD: the stages of the train this one is stacked on."""
    unreleased = unreleased or (lambda tip: stages_in(tip, UNRELEASED))
    there, ride, rest = {str(n) for n in landed} | {str(n) for n in aboard}, [], list(board)
    under = lambda e: unreleased(e["tip"]) - {str(e["stage"])} if e.get("stage") else set()
    while True:
        ready = next((e for e in rest if under(e) <= there), None)
        if ready is None:
            break
        rest.remove(ready)
        ride.append(ready)
        there.add(str(ready.get("stage")))
    return ride, [(e, sorted(under(e) - there, key=int)) for e in rest]


def queued_stages():
    """(Stage 794) The stages the queue holds (their numbers, as text)."""
    with Queue() as q:
        return {str(e.get("stage") or L.stage_of(e["branch"]) or "") for e in q.items} - {""}


def on_main(main, stages_of=None):
    """(Stage 823, docs/TDD_823_ON_MAIN_HOLDS_NOTHING.md) The stages landed for `by_below`: those MAIN's CHANGELOG released,
    and those whose Unreleased entry is on main already (a stage that rode another's land unnamed: its commits are on
    main). 787 rode 815's land at 21:14 on 12-22, then left the queue on its own gate: every branch that merged main
    after it held "made on Stage 787, not landed" (816, 713 at 21:35)."""
    stages_of = stages_of or stages_in
    return stages_of(main, RELEASED) | stages_of(main, UNRELEASED)


# (Stage 1060; Watch, 2026-12-23 19:58: 959's tip held 956's and 965's queued tips whole, their conflict with main
# settled in it, and rode cb2bf1a86 so; made again at 19:57, after 956 and 965 had left by "conflict", 959, 978, 980 and
# 1011 were held as made on stages not queued: three lost a train they were on) a stage below that left the queue by a
# conflict alone, is signed by the inbox, and whose last queued tip the branch above holds whole, is carried by it: not
# work unsigned or not there, which is what Stage 687's hold is for. LAND_CARRY_BELOW=0: held, as before
CARRY_BELOW = os.environ.get("LAND_CARRY_BELOW", "1")
# (Stage 1073; Watch, 2026-12-23 21:40: 956 was queued again at 21:14, a merge of main alone, and its own gate ran up to
# 90 min; 959, 978, 980 and 1011, holding 956's signed tip whole, rode 744aa778b but not 65ac2e08d, "made on Stage 956,
# not landed": merging main as asked cost them a train) a stage below that is queued but not boarding now carries over
# the same way where its signed head is an ancestor of the branch above's tip. LAND_CARRY_QUEUED=0: held, as before
CARRY_QUEUED = os.environ.get("LAND_CARRY_QUEUED", "1")


def signed_branches():
    """(Stage 1060) The branches the inbox has signed off (or provisionally): {branch: the head signed, its newest
    request's} (Stage 1073), empty where it cannot be read."""
    try:
        import inbox
        got = {}
        for e in sorted(inbox.requests(), key=lambda e: float(e.get("at") or 0)):
            if inbox.kind_of(e) == "signoff" and e.get("branch") and (
                    e.get("status") == "signed" or (e.get("status") == "escalated" and e.get("provisional"))):
                got[e["branch"]] = e.get("head") or ""
        return got
    except Exception:
        return {}


# (Stage 1142, docs/TDD_1142_CARRIES_NAMED.md; Watch, 2026-12-24 07:50) a stage made on a signed stage that stopped for
# what the top mends is carried by name: make land CARRIES=stage-N on the top. 946 (signed, Mishap's boiling mends) is
# made on 924 (signed), taken out at 18:23 for crucible_lab.1 and kept.1, which 946 mends; 924's own land is refused by
# its pace hold (its approved costs are in 946's data/pace.json); 1060 carries a stage below only where it left by
# "conflict", so 946 was held "made on Stage 924, not queued" from 12-23 16:00. Named, as a stage stopped for a fault is
# never carried in silence; the top's own gate and pace judge both whole.


@beside
def self_test_1142():
    """(Stage 1142) A named stage below is carried, signed and held whole, whatever it left by; not unsigned, not
    unnamed (a "stopped" one), not one the top does not hold."""
    states = {"stage-924": {"train": "stopped", "train_tip": "L"}}
    load = lambda b: states.get(b, {})
    holds = lambda low, high: (low, high) == ("H", "T")
    saved = dict(UNDER_OF)
    UNDER_OF["T"] = {"924"}
    try:
        top = {"branch": "stage-946", "stage": 946, "tip": "T", "carries": ["924"]}
        signed = lambda: {"stage-924": "H"}
        assert carried_below([top], set(), load, signed, holds) == {"924": "stage-946"}
        assert carried_below([dict(top, carries=[])], set(), load, signed, holds) == {}, "not named: stopped stays"
        assert carried_below([top], set(), load, lambda: {}, holds) == {}, "not signed"
        assert carried_below([top], set(), load, lambda: {"stage-924": "X"}, holds) == {}, "not held whole"
    finally:
        UNDER_OF.clear()
        UNDER_OF.update(saved)


def carried_below(board, queued, load=None, signed=None, holds=None):
    """(Stage 1060) The stages under BOARD's branches, not QUEUED, that a branch above carries: left by "conflict",
    signed, and their last queued tip an ancestor of that branch's tip. {stage: the branch carrying it}. (Stage 1073)
    And a stage QUEUED but not boarding now (its own gate runs, it is behind another) whose signed head is an
    ancestor of that branch's tip: carried too; its newer tip (a merge of main) lands after, or leaves as on main."""
    if CARRY_BELOW == "0":
        return {}
    load = load or L.load_state
    holds = holds or (lambda low, high: L.git("merge-base", "--is-ancestor", low, high, check=False).returncode == 0)
    got, signed_ = {}, None
    boarding = {str(x.get("stage") or L.stage_of(x["branch"]) or "") for x in board}
    for e in board:
        for n in sorted(under_of(e)) if e.get("tip") else ():
            if n in got or n in boarding:
                continue
            b = f"stage-{n}"
            if n in queued:  # (Stage 1073) waiting in the queue: carried where its signed head is held whole
                if CARRY_QUEUED == "1":
                    signed_ = signed_ if signed_ is not None else (signed() if signed else signed_branches())
                    head = (signed_.get(b) if isinstance(signed_, dict) else None) or ""
                    if head and holds(head, e["tip"]):
                        got[n] = e["branch"]
                continue
            s = load(b) or {}
            if n in (e.get("carries") or ()):  # (Stage 1142) named by the top's land: whatever it left by, signed
                signed_ = signed_ if signed_ is not None else (signed() if signed else signed_branches())
                low = (signed_.get(b) if isinstance(signed_, dict) else None) or s.get("train_tip")
                if b in signed_ and low and holds(low, e["tip"]):
                    got[n] = e["branch"]
                continue
            if "conflict" not in (s.get("train"), s.get("train_left")) or not s.get("train_tip"):
                continue
            signed_ = signed_ if signed_ is not None else (signed() if signed else signed_branches())
            if b in signed_ and holds(s["train_tip"], e["tip"]):
                got[n] = e["branch"]
    return got


# (Stage 1145; Watch, 2026-12-24 08:10) a stage carried below is said once a carrier, not each time the lanes look:
# BELOW_SAID kept the last carrier alone, and 1106, 980, 959 and 965, each held whole by several queued branches, were
# said 48 times at 08:10. One on main already (959 and 965 rode 1045 at 07:42, their states still "conflict") is not
# carried again: its state is settled landed, once
CARRIED_LANDED = set()


def carried_once(carried, landed, load=None, settle=None):
    """(Stage 1145) CARRIED ({stage: its carrier}) less the stages on main (LANDED), those settled landed once; the
    rest said once a carrier."""
    load, settle = load or L.load_state, settle or (lambda b: outcome(b, "landed", train_note="on main within the "
                                                                          "stage that carried it (Stage 1145)"))
    kept = {}
    for n, by in sorted(carried.items()):
        if n in landed:
            b = f"stage-{n}"
            if n not in CARRIED_LANDED and (load(b) or {}).get("train") not in ("landed", None):
                CARRIED_LANDED.add(n)
                settle(b)
                log(f"Stage {n}: on main already, within the stage that carried it: settled landed (Stage 1145)")
            continue
        kept[n] = by
        if ("carried", n, by) not in BELOW_SAID:
            BELOW_SAID[("carried", n, by)] = True
            log(f"Stage {n}: left by a conflict, signed, and held whole by {by}: carried by it (Stage 1060)")
    return kept


@beside
def self_test_1145():
    """(Stage 1145) Each carrier said once, whatever order the lanes look in; one on main settled landed once."""
    said, settled = [], []
    real_log = globals()["log"]
    globals()["log"] = said.append
    saved = dict(BELOW_SAID), set(CARRIED_LANDED)
    try:
        load = lambda b: {"train": "conflict"}
        for carried in ({"980": "stage-1102", "959": "stage-1045"}, {"980": "stage-1111"}, {"980": "stage-1102"}):
            got = carried_once(carried, {"959"}, load, settled.append)
            assert "959" not in got
        assert len([x for x in said if x.startswith("Stage 980")]) == 2, said
        assert settled == ["stage-959"], settled
    finally:
        globals()["log"] = real_log
        BELOW_SAID.clear()
        BELOW_SAID.update(saved[0])
        CARRIED_LANDED.clear()
        CARRIED_LANDED.update(saved[1])


def hold_stacked(board, aboard=()):
    """`by_below` on main as it is, the held said once a tip."""
    if not board or LAND_BELOW == "0":
        return board
    main = L.out("rev-parse", L.MAIN)
    landed_ = on_main(main)
    carried = carried_once(carried_below(board, queued_stages()), landed_)  # (Stage 1060; 1145)
    ride, held = by_below(board, landed_, list(aboard) + list(carried))
    queued = queued_stages() if held else set()
    for e, under in held:
        lost = [n for n in under if n not in queued]  # (Stage 794) a stage below left the queue: none lands it for this one
        if BELOW_SAID.get(e["branch"]) != (e["tip"], under, tuple(lost)):
            BELOW_SAID[e["branch"]] = (e["tip"], under, tuple(lost))
            names = "Stage " + ", ".join(under)
            if lost:
                gone = "Stage " + ", ".join(lost)
                log(f"!! {e['branch']}: made on {names}, not landed, and {gone} not queued: held until "
                    + ("it is landed (make land on its branch again)" if len(lost) == 1 else "they are landed (make land on their branches again)"))
                outcome(e["branch"], "queued", train_hint=f"it holds {names}, not landed, and {gone} is out of the queue (left out: "
                        "a conflict, a failure): make land on that branch again, or merge it into this one's base differently",
                        train_held=f"made on {names}, {gone} not queued: make land on it",
                        train_held_at=held_since(e["branch"], f"made on {names}, {gone} not queued: make land on it"))
                continue
            log(f"{e['branch']}: made on {names}, not landed: held until " + ("it does" if len(under) == 1 else "they do"))
            outcome(e["branch"], "queued", train_hint=f"it holds {names}, not landed: it waits for " + ("that one" if len(under) == 1 else "those")
                    + " (queued by its own make land), and needs nothing done here",
                    train_held=f"made on {names}, not landed: waits for " + ("it" if len(under) == 1 else "them"),
                    train_held_at=held_since(e["branch"], f"made on {names}, not landed: waits for " + ("it" if len(under) == 1 else "them")))
    held_cleared(ride)
    return ride


def held_cleared(entries, load=None, save=None):
    """(Stage 915; Watch, 2026-12-23: stage-882 listed "queued" while held below since 04:48) The branches of ENTRIES
    that board: their train_held (hold_stacked's, read by the queue's listing and the errors' ledger) cleared."""
    load, save = load or L.load_state, save or L.save_state
    for e in entries:
        s = load(e["branch"])
        if s.get("train_held"):
            save(e["branch"], {k: v for k, v in s.items() if k not in ("train_held", "train_held_at")})


# (Stage 1038, docs/TDD_1038_WITH_ITS_TOP.md; Torch and the inbox, 2026-12-23: a stack 721, 753, 770, 813 under 783, the
# bases queued past their red gates (LAND_RED=1) on the condition that they land only with 783) a stage queued with its
# top (make land WITH=stage-M: the queue entry's "with") boards a train only where that top boards the same train; and a
# train made of part of one (halved, a branch left out) that would carry such a stage without its top leaves the whole
# group out of the queue together, its owners told: never a base landed alone.
WITH_SAID = {}


def with_tops(entries, landed=None):
    """(Stage 1038) ENTRIES without those queued with a top that is not among them: (kept, held). (Stage 1126) A top on
    main (its stage in LANDED(), main's by default) is met: 1111 was queued with 1097, which landed without it at 04:46
    on 2026-12-24, and waited for it from then on."""
    names = {e["branch"] for e in entries}
    alone = [e for e in entries if e.get("with") and e["with"] not in names]
    done = (landed or (lambda: on_main(main_now())))() if alone else set()
    held = [e for e in alone if str(L.stage_of(e["with"]) or "") not in done]
    kept = [e for e in entries if e not in held]
    for e in held:
        if WITH_SAID.get(e["branch"]) != e.get("tip"):
            WITH_SAID[e["branch"]] = e.get("tip")
            log(f"{e['branch']}: queued with {e['with']}: boards only beside it, held until it does")
    return kept, held


def tops_told(held, queued=None, tell=None):
    """(Stage 1126) with_tops' HELD, in each one's state as hold_stacked's are: read by the queue's listing, land-status
    and the errors' ledger, which tells the owner where the top is not queued."""
    if not held:
        return
    queued = queued_stages() if queued is None else queued
    for e in held:
        top = e["with"]
        why = f"queued with {top}: boards only beside it" if str(L.stage_of(top) or "") in queued else (
            f"queued with {top}, {top} not queued: make land on it, or on {e['branch']} again without WITH=")
        (tell or outcome)(e["branch"], "queued", train_held=why, train_held_at=held_since(e["branch"], why))


# (Stage 1591, docs/TDD_1591_REVIEW_GATE.md; the user, 2026-12-26) the review gate's second lock: a stage that needs a review
# and has none that passes neither boards nor is pushed, whatever its request says (the first: inbox.py's decide). A self-test's
# branches have no requests: it gives a lock of its own
REVIEW_LOCK = None
REVIEW_PASSED = set()


def unreviewed(entries, lock=None, asked=None):
    """(Stage 1591) [(entry, why)] of ENTRIES that may not land for want of a review."""
    lock = lock or REVIEW_LOCK
    if lock is None:
        if L.MAIN != "main" or DRY:
            return []
        import review_gate
        lock, asked = review_gate.lock, asked or review_gate.newest
    out = []
    for e in entries:
        key = None
        try:
            r = asked(e["branch"]) if asked else {}
            key = (e["branch"], e["tip"], json.dumps(r, sort_keys=True)) if r else None
            if key and key in REVIEW_PASSED:
                continue
            why = "no sign-off request of its is found" if r is None else lock(r, e["tip"])
        except Exception as err:  # (a guard: closed, never the conductor's end)
            why = f"the review gate cannot tell: {type(err).__name__}: {err}"
        if why:
            out.append((e, why))
        elif key:
            REVIEW_PASSED.add(key)
    return out


def take_out_unreviewed(out):
    """(Stage 1591) They leave the queue, each told what it lacks."""
    if not out:
        return
    with Queue() as q:
        q.items = dequeued(q.items, {e["branch"] for e, _ in out})
    for e, why in out:
        log(f"{e['branch']}: not landed without its review: {why}: out of the queue")
        outcome(e["branch"], "failed", train_hint=f"{e['branch']}: {why}. Then make land again")


def boarded(entries, aboard=(), idle=False):
    """(Stage 499, docs/TDD_499_ONE_WAY_ABOARD.md) Those of ENTRIES (one lane's) that board a train now, by `boarding`:
    the red out of the queue, the held said once. Every train made of the queue asks it, a stacked one too (Stage 687:
    ABOARD, the stages of the train it is stacked on). (Stage 687) One made on a stage not landed waits for that one."""
    out = unreviewed(entries)  # (Stage 1591)
    take_out_unreviewed(out)
    entries = [e for e in entries if e["branch"] not in {x["branch"] for x, _ in out}]
    entries = hold_stacked(entries, aboard)  # (first: one held so does not ride, so one beside it may ride alone; `boarding`)
    if not entries:
        return []
    board, held, out = boarding(entries, idle=idle and not aboard)
    take_out_red(out)
    board = hold_stacked(board, aboard)  # (again: the stage below may be held for its own gate)
    board, apart = with_tops(board)  # (Stage 1038) a stage queued with its top: only beside it
    tops_told(apart)
    for e in held:
        if HELD_SAID.get(e["branch"]) != e["tip"]:
            HELD_SAID[e["branch"]] = e["tip"]
            log(f"{e['branch']}: " + (f"GitHub does not answer for its own gate on {e['tip'][:9]}: held until it does "
                                      f"(at most {OWN_GATE_SILENT_S / 60:.0f} min)" if e["tip"] in OWN_GATE_SILENT else
                                      f"its own gate on {e['tip'][:9]} not asked yet, a train's jobs wait for a runner: held till they have one "
                                      f"(at most {GIVE_WAY_S / 60:.0f} min)" if e["tip"] in GIVING_WAY else
                                      f"its own gate on {e['tip'][:9]} not asked yet, {GATES_MOST} run already: held till one ends"
                                      if e["tip"] in CAPPED_NOW else
                                      f"its own gate runs on {e['tip'][:9]}: held for it (at most {OWN_GATE_WAIT_S / 60:.0f} min)"))
    return board


def red_aboard(carried, gate=None):
    """(Stage 499) The branches a failed train carries whose own gate has failed by now: [(entry, said)]. One asked while
    it ran, or riding beside others before its gate ended, may be red since; one queued past its red gate is not
    looked at."""
    out = []
    for e, _ in carried:
        if e.get("red") or not e.get("tip"):
            continue
        if OWN_GATE.get(e["tip"], (0, ("passed",)))[1][0] not in ("passed", "failed"):
            OWN_GATE.pop(e["tip"], None)  # (running when last asked: asked afresh)
        got = (gate or own_gate)(e["tip"])
        if got[0] == "failed":
            out.append((e, own_gate_said(e["branch"], got)))
    return out


# ------------------------------------------------------------------------------------------------ the train made

DRY = L.MAIN != "main"  # (a dry run: LAND_MAIN another ref, LAND_STATE_DIR its own queue)
TRAIN_REF = "land/train" if not DRY else "land/train-" + re.sub(r"[^\w.-]", "-", L.MAIN)


# (Stage 1119; Watch, 2026-12-24 04:45) a self-test's scratches never the conductor's: Stage 318's conductor case queues
# the tree's own HEAD and ran the direct lane (Stage 811's self-tested path) on it, which checked that HEAD out in the
# real .claude/worktrees/train-tools-3 while the conductor's recheck ran there: 1099's trains 261cfb657 and 612f5e8e1
# were rechecked on 1108's and 1116's trees (04:39-04:50). In --self-test the real primary is a temporary folder.
SELF_TEST_PRIMARY = None
REAL_WORKTREES = L.worktrees


def scratch_dir(n=0, lane="game"):
    """The train's scratch worktree; (Stage 309) N=1 the one stacked on it; (Stage 375) the tooling lane's apart."""
    _, primary = L.worktrees()
    if SELF_TEST_PRIMARY and L.worktrees is REAL_WORKTREES:  # (Stage 1119)
        primary = SELF_TEST_PRIMARY
    return os.path.join(primary, ".claude", "worktrees", ("train" if not DRY else "train-dry")
                        + lane_suffix(lane) + ("2" if n else ""))


def lane_suffix(lane):
    """(Stage 743) "", "-tools", and a second lane's "-2", "-tools-2"."""
    return ("-tools" if kind_of(lane) == "tools" else "") + ("-" + lane.split("-")[1] if "-" in lane else "")


def tooling_scratch(scratch):
    """(Stage 656) Whether SCRATCH is one of the tooling lane's (scratch_dir's "-tools", "-tools2")."""
    return re.search(r"-tools(-\d+)?2?$", os.path.basename(os.path.normpath(scratch))) is not None


def train_ref(n=0, lane="game"):
    """(Stage 309) The branch CI's full gate runs on: land/train, land/train2 for the train stacked on it; (Stage 375)
    land/train-tools, land/train-tools2 for the tooling lane's (land/train* to CI and its readers alike)."""
    return TRAIN_REF + lane_suffix(lane) + ("2" if n else "")


def lane_of_ref(ref):
    """(Stage 375) The lane whose train REF is, and whether it is the stacked one: (lane, n)."""
    ref = ref or TRAIN_REF
    m = re.match(re.escape(TRAIN_REF) + r"(-tools)?(?:-(\d))?(2)?$", ref)  # (Stage 1347: one digit, "-22" is lane 2's stacked train)
    if not m:
        return ("tools" if ref.startswith(TRAIN_REF + "-tools") else "game"), (1 if ref.endswith("2") else 0)
    kind = "tools" if m.group(1) else "game"
    return kind + (f"-{m.group(2)}" if m.group(2) else ""), (1 if m.group(3) else 0)


def sh(*args, cwd):
    return L.git(*args, cwd=cwd, check=False)


# (Stage 367) a train's points (Stage 310) and the records both sides made (Stage 359) checked once, on its tip, not
# at each stage's merge: each merge's build and parts took some three minutes a stage (2026-12-09: a train of eleven
# made in 30 minutes). LAND_POINTS_ONCE=0: at each merge, as before.
POINTS_ONCE = os.environ.get("LAND_POINTS_ONCE", "1")
TRAIN_SUBJECT = "The train: "  # (Stage 367) the trailing commit's subject: never "Merge Stage" (prefixes, ci.train_stages)


# (Stage 976; Watch, 2026-12-23 13:40) a train made again at each merge after its points' check failed starts from main
# as it is then, not the base it was formed on: 17a6d49bb, formed at 11:20 on f6d2c07a2, was made again at 12:04 on it
# though five lands had moved main (953 mended vapour's cost); 800 was left out over battery and vapour, and 921 blamed
# at 13:25 for kc and vapour, which main passed by then: some 75 minutes of the Mac's records. Its records are made anew
# either way. REBASED: the scratch -> the main it was made again on, for the caller to settle over.
REBASED = {}
LAND_REBASE = os.environ.get("LAND_REBASE", "1")


def rebased(main_tip, now=None, ancestor=None):
    """(Stage 976) Main as it is, where MAIN_TIP is behind it; else MAIN_TIP."""
    if LAND_REBASE != "1":
        return main_tip
    try:
        if now is None:
            with PUSH_LOCK:
                now = L.out("rev-parse", L.MAIN)
        ancestor = ancestor or (lambda a, b: sh("merge-base", "--is-ancestor", a, b).returncode == 0)
        return now if now != main_tip and ancestor(main_tip, now) else main_tip
    except Exception:
        return main_tip


def records_carried(scratch, old_tip, old_main, new_main, git=None, out=None):
    """(Stage 979; Watch, 2026-12-23 14:22: d462fd97b passed, main moved by 974 and 976 alone, and the settling made
    demo, alkaline_earths, alum and solubility again for 592 s, which differed from the gated ones in one pace figure of
    the Mac's alone: gated again) OLD_TIP's own commits after its last merge (its records, its shares) carried onto
    SCRATCH's HEAD, file for file, where main's move (OLD_MAIN to NEW_MAIN) changed none of them: True, committed; else
    False (made as before)."""
    git, out = git or L.git, out or L.out
    try:
        base = old_tip
        while len(out("rev-list", "--parents", "-n", "1", base, cwd=scratch).split()) == 2:  # (one parent: its own)
            base = out("rev-parse", f"{base}^", cwd=scratch)
        if base == old_tip:
            return False
        files = out("diff", "--name-only", base, old_tip, cwd=scratch).split()
        moved = set(out("diff", "--name-only", old_main, new_main, cwd=scratch).split())
        if not files or moved & set(files):
            return False
        git("checkout", old_tip, "--", *files, cwd=scratch)
        if not out("status", "--porcelain", cwd=scratch).strip():
            return True  # (already so)
        git("commit", "-q", "-m", f"The train's records and shares carried from {old_tip[:9]}, which CI passed (Stage 979)",
            cwd=scratch)
        return True
    except Exception as e:
        log(f"the train {old_tip[:9]}: its records not carried over ({type(e).__name__}: {str(e)[:80]}): made again")
        return False


def make_train(entries, main_tip, scratch, per_entry=None, run=None, hold=None, early=None, rebase=False, carry=None):
    """The train on MAIN_TIP for ENTRIES in order: (tip, [(entry, its landed commit)], [(entry, why, what)]): those
    left out, why ('conflict', 'records', (Stage 337) 'build' or, Stage 318, 'version') and what (the files, or the
    lint's lines). (Stage 367) Each merge's parted experiments in doubt and marked records collected, then checked and
    made again once on the train's tip (points_once: one build, one commit after the last merge); where they cannot be
    made right there (a record beyond its resolution, the build failed), the train made again with them at each merge
    (PER_ENTRY, as before Stage 367), which leaves out the branch whose merge moved them. RUN, HOLD: points_checked's
    (tests give their own). (Stage 397) EARLY(tip, carried): called with the merged tip before its points are checked
    (prepare: CI's run started on it meanwhile, push_early)."""
    per_entry = POINTS_ONCE == "0" if per_entry is None else per_entry
    tip, carried, left, doubt, marked = merged_train(entries, main_tip, scratch, per_entry, run, hold)
    marked = marked_moved(marked, carried)  # (Stage 618) the records its last ride's CI found moved
    # (Stage 656) the shares measured after a land written in by the game's trains alone: a tooling train's change is
    # the tooling's (its verdict carried over a game land where the entries are apart: data/shares.json is read by most)
    follow = bool(carried) and not tooling_scratch(scratch)
    tip = shares_applied(scratch, tip) if follow else tip
    # (Stage 904) a branch alone made again for records its CI failed on (Stage 618): no early run, its records first
    again_for = moved_alone(moved_key([e for e, _ in carried])) if len(carried) == 1 and not per_entry else []
    if carry and carried and not per_entry and records_carried(scratch, carry[0], carry[1], main_tip):  # (Stage 979)
        top = L.out("rev-parse", "HEAD", cwd=scratch)
        log(f"the train {tip[:9]}: the records and shares of {carry[0][:9]}, which CI passed, carried over as {top[:9]}: "
            "none made again")
        return top, carried, left
    if early and carried and not per_entry and not again_for:
        early(tip, carried)
    if per_entry or not (doubt or marked):
        return tip, carried, left
    top, why = points_once(scratch, main_tip, carried, doubt, marked, run, hold)
    if not why and again_for and top == tip:
        return tip, [], left + [(carried[0][0], "records", [not_the_record(again_for)])]
    if not why:
        return top, carried, left
    log(f"the train {tip[:9]}: {why[0][:200]}: made again with its points and records checked at each stage's merge, "
        "to find whose")
    if rebase:  # (Stage 976) on main as it is now
        now = rebased(main_tip)
        if now != main_tip:
            log(f"the train {tip[:9]}: made again on main as it is, {now[:9]} (it was formed on {main_tip[:9]})")
            main_tip = REBASED[scratch] = now
    es = [e for e, _ in carried]
    only = failed_ids(why, ids_of(doubt, carried) + ids_of(marked, carried))  # (Stage 1270)
    bad = bisect_whose(es, main_tip, scratch, run, hold, only=only) if LAND_BISECT == "1" and len(es) >= 3 else None  # (Stage 1004)
    if bad is not None and out_since_boarded(bad["branch"]):  # (Stage 1270)
        log(f"the train {tip[:9]}: {bad['branch']} taken out of the queue while it was searched: made a train again without it")
        tip, carried, more = make_train([e for e in es if e is not bad], main_tip, scratch, False, run, hold)
        return tip, carried, left + more
    if bad is not None:
        rest = [e for e in es if e is not bad]
        log(f"the train {tip[:9]}: bisected: {bad['branch']}'s merge brings it: left out; "
            f"{', '.join(e['branch'] for e in rest)} made a train again")
        tip, carried, more = make_train(rest, main_tip, scratch, False, run, hold)
        return tip, carried, left + [(bad, "records", why)] + more
    tip, carried, more, _, _ = merged_train([e for e, _ in carried], main_tip, scratch, True, run, hold)
    tip = shares_applied(scratch, tip) if carried and not tooling_scratch(scratch) else tip
    return tip, carried, left + more


# (Stage 1004; Flow's measure of 2026-12-23: the day's two searches "to find whose" took 107 and 75 min, every stage's
# merge checked in turn; the inbox's B on q708) A train whose tip's records or points do not hold is bisected: its
# first half merged and checked, then the half that holds the failure, until one branch is left: about log2(N) checks,
# not N. The failure taken to come with one merge and stay (a later one that mends it is not looked for); where a
# prefix cannot be merged (a conflict), the merge-by-merge search as before. LAND_BISECT=0: as before.
LAND_BISECT = os.environ.get("LAND_BISECT", "1")


def failed_ids(why, marked):
    """(Stage 1270) The experiments the failures WHY name ("ID, ID: what moved"), where every one names only some of
    MARKED (the ids the train's merges marked or put in doubt); None otherwise (a build that failed): all are checked."""
    got = []
    for w in why:
        m = re.match(r"([A-Za-z0-9_]+(?:, [A-Za-z0-9_]+)*): ", w)
        ids = m.group(1).split(", ") if m else []
        if not ids or not set(ids) <= set(marked):
            return None
        got += ids
    return list(dict.fromkeys(got)) or None


def bisect_whose(entries, main_tip, scratch, run=None, hold=None, merged=None, check=None, only=None, is_out=None):
    """(Stage 1004) The entry of ENTRIES whose merge first brings the train's failure (every entry merged fails), by
    halves; None where a prefix left a branch out (searched merge by merge instead). (Stage 1270) ONLY: the experiments
    that failed, the only ones each check makes again (2026-12-24: separate alone had failed, and each check made some
    80 experiments' records again, half an hour). One of ENTRIES taken out of the queue meanwhile (IS_OUT) ends the
    search: it is given back, as the merges skip it (Stage 1099), and the last branch in line would be blamed for it."""
    merged = merged or merged_train
    is_out = is_out or out_since_boarded
    check = check or (lambda c, d, m: points_once(scratch, main_tip, c, d, m, run, hold)[1] if (d or m) else [])
    some = lambda pairs: pairs if only is None else [(e, k) for e, k in ((e, [i for i in ids if i in only]) for e, ids in pairs) if k]
    lo, hi, n = 0, len(entries), 0
    while True:
        out = next((e for e in entries if is_out(e["branch"])), None)
        if out is not None:
            log(f"bisecting: {out['branch']} taken out of the queue: searched no further ({n} checks)")
            return out
        if hi - lo <= 1:
            break
        mid = (lo + hi) // 2
        _, carried, left, doubt, marked = merged(entries[:mid], main_tip, scratch, False, run, hold)
        if left:
            log(f"bisecting: the first {mid} merged with {len(left)} left out: searched merge by merge")
            return None
        n += 1
        failed = bool(check(carried, some(doubt), some(marked)))
        log(f"bisecting: the first {mid} ({entries[mid - 1]['branch']} last) " + ("fail" if failed else "hold"))
        lo, hi = (lo, mid) if failed else (mid, hi)
    log(f"bisecting: {entries[lo]['branch']} in {n} checks of {len(entries)} merges")
    return entries[lo]


# (Stage 1008; Flow's measure of 2026-12-23: 13 full record remakes on branches after merging main, about 7.2 runner-h
# and 2.4 Mac-h; the inbox's C on q714) A branch's own records (its digests changed from the merge base) made before
# main's game files moved are marked at its merge and made once on the train's tip, before its CI: a branch is not made
# to remake records only main moved, and no CI ride is spent failing on them first. LAND_RECORDS_MAIN_MOVED=0: as before.
RECORDS_MAIN_MOVED = os.environ.get("LAND_RECORDS_MAIN_MOVED", "1")
# at most so many made on the Mac at a merge: a whole set (830's moved some 100) is CI's to judge on its runners, and
# only those it finds moved are made again (Stage 618), not a hundred on the Mac for every merge of main
RECORDS_MAIN_MOVED_MOST = int(os.environ.get("LAND_RECORDS_MAIN_MOVED_MOST", "10"))
RECORD_DIGEST = re.compile(r"^bench/verify/([A-Za-z0-9_]+)\.jsonl$")
NOT_GAME = ("data/pace.json", "data/times.json", "data/shares.json")


def boarded_records(branch_tip, already=(), of=None, branch=None, load=None):
    """(Stage 1036) The experiments BRANCH_TIP's own gate failed on, where it boarded on the verdict 'records' (Stage
    757): [ids], not those ALREADY marked, RECORDS_MAIN_MOVED_MOST at most (a larger set left to CI's runners).
    (Stage 1056) And those a train left BRANCH out for at this same tip (its state's train_records)."""
    got = list((of if of is not None else RECORDS_OF).get(branch_tip, []))
    if branch and RECORDS_LEFT_KEEP == "1":
        s = (load or L.load_state)(branch) or {}
        left = s.get("train_records") or {}
        if left.get("tip") == branch_tip:
            got += [i for i in left.get("ids") or () if i not in got]
    ids = [i for i in got if i not in set(already)]
    return ids if len(ids) <= RECORDS_MAIN_MOVED_MOST else []


def main_moved_records(scratch, train_tip, branch_tip, already=(), diff=None):
    """(Stage 1008) The experiments whose digest BRANCH_TIP changed from its merge base with TRAIN_TIP, where TRAIN_TIP
    changed a game file (native/, data/ but the records' own) since: [ids], not those ALREADY marked."""
    diff = diff or (lambda a, b: L.out("diff", "--name-only", a, b, cwd=scratch).split())
    try:
        base = L.out("merge-base", train_tip, branch_tip, cwd=scratch)
        if not any(f.startswith(("native/", "data/")) and f not in NOT_GAME for f in diff(base, train_tip)):
            return []
        own = [m.group(1) for f in diff(base, branch_tip) for m in [RECORD_DIGEST.match(f)] if m]
        return [i for i in dict.fromkeys(own) if i not in set(already)]
    except Exception:
        return []


SHARES_FOLLOW = os.environ.get("LAND_SHARES_FOLLOW", "1")  # (Stage 416)
# (Stage 819) the files the shares' follow-up writes on a game train's tip: the train's own, not a branch's (a direct
# land of 810 was refused as "differs from what its gate judged" in them, 2026-12-22 21:19)
SHARES_FILES = ("data/shares.json", "bench/verify/shares_pending.txt")


def shares_module():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python3 -I leaves the script's own directory out
    import shares
    return shares


def shares_applied(scratch, tip, apply=None):
    """(Stage 416) The train's tip (SCRATCH's HEAD, TIP) with the shares measured on main after their land
    (tools/shares.py follow) written in, where each one's golden record is the tip's still: one commit. The tip."""
    if SHARES_FOLLOW == "0":
        return tip
    try:
        done = (apply or shares_module().apply)(scratch)
    except (OSError, ValueError, KeyError) as err:
        log(f"the train {tip[:9]}: the shares measured after a land not written in ({type(err).__name__}: {err})")
        return tip
    if not done or not L.committed(scratch, SHARES_FILES,
                                   f"{TRAIN_SUBJECT}{', '.join(done)}'s shares, measured on main after their land"
                                   + tier_tail(scratch)):  # (Stage 835: no entry reads the shares)
        return tip
    top = L.out("rev-parse", "HEAD", cwd=scratch)
    log(f"the train {tip[:9]}: {', '.join(done)}'s shares (measured after their land) written in, {top[:9]}")
    return top


def start_follow(tip, pending=None, running=None, start=None):
    """(Stage 416) After a land: main's (TIP's) pending shares measured on the runners in the background
    (tools/shares.py follow), where any is named and none is under way. Whether one was started."""
    if SHARES_FOLLOW == "0":
        return False
    sh_ = shares_module()
    text = pending(tip) if pending else L.git("show", f"{tip}:{sh_.PENDING}", check=False).stdout
    if not sh_.pending_ids(text) or (running or (lambda: sh_.follow_running(sh_.follow_path())))():
        return False
    if start:
        start(tip)
        return True
    logf = open(os.path.join(L.cache_dir(), "shares_follow.log"), "a")
    subprocess.Popen([sys.executable, "-I", os.path.join(os.path.dirname(os.path.abspath(__file__)), "shares.py"),
                      "follow", "--main", tip], cwd=ROOT, stdout=logf, stderr=subprocess.STDOUT,
                     stdin=subprocess.DEVNULL, start_new_session=True)
    log(f"main {tip[:9]}: {', '.join(sh_.pending_ids(text))}'s shares measured on the runners in the background "
        f"({os.path.join(L.cache_dir(), 'shares_follow.log')})")
    return True


# (Stage 492, docs/TDD_492_VERSION_LINE_SETTLED.md) A merge whose only conflict is GAME_SPEC.md's Version line: a
# branch that merged main while another lane's train ran carries main's newer Version line, and a train stacked on
# that one (made on the main before) carries its own; the line is written again for each stage the train versions
# (`versioned`, from the train's tip so far), so the train's is kept. 2026-12-14: Stage 491 left out twice so, its
# merge with main holding 0.489.0 against the train's 0.482.0.
VERSION_LINE = re.compile(r"^Version \d+\.\d+\.\d+\b")
# (Stage 1415, docs/TDD_1415_NO_REMEMBERED_ANSWERS.md) without git's rerere, on wherever .git/rr-cache is: the same Version
# lines met a second time were filled in from the first settling and left unmerged, no hunk to settle: seven stages left out
# of a train in two days
MERGE = ("-c", "rerere.enabled=false", "merge")


def version_hunks_settled(text):
    """TEXT with conflict markers, each hunk's lines both sides' Version lines alone: the text with the train's side
    (the merge's theirs: the train's tip merged in) in each; else None."""
    out, i, lines, settled = [], 0, text.split("\n"), False
    while i < len(lines):
        if not lines[i].startswith("<<<<<<< "):
            out.append(lines[i])
            i += 1
            continue
        try:
            mid = lines.index("=======", i)
            end = next(k for k in range(mid, len(lines)) if lines[k].startswith(">>>>>>> "))
        except (ValueError, StopIteration):
            return None
        ours, theirs = lines[i + 1:mid], lines[mid + 1:end]
        base = next((k for k, x in enumerate(ours) if x.startswith("||||||| ")), None)  # (diff3's base, if shown)
        if base is not None:
            ours = ours[:base] + ours[base + 1:]
        if not ours or not theirs or not all(VERSION_LINE.match(x) for x in ours + theirs):
            return None
        out += theirs
        settled = True
        i = end + 1
    return "\n".join(out) if settled else None


def versions_settled(scratch):
    """(Stage 492) Whether a merge in SCRATCH stopped on GAME_SPEC.md's Version line alone: settled to the train's line
    and added (the merge left to commit), or nothing touched (False)."""
    files = L.out("diff", "--name-only", "--diff-filter=U", cwd=scratch).split()
    if files != ["GAME_SPEC.md"]:
        return False
    path = os.path.join(scratch, "GAME_SPEC.md")
    text = version_hunks_settled(open(path, encoding="utf-8").read())
    if text is None:
        return False
    open(path, "w", encoding="utf-8").write(text)
    return L.git("add", "GAME_SPEC.md", cwd=scratch, check=False).returncode == 0


# (Stage 775, docs/TDD_775_COMMIT_TIER_TRAINS.md; the inbox's yes on q324, within the user's lever B) A train whose
# branches all passed their own gates asks CI for the commit tier's limits: its last merge's message carries
# COMMIT_TIER_LINE, which preland.yml reads (Gate's stage: `level` stays full, with its names and states; the entries
# the limits leave have no pass, so main's verification runs them). Only once main's preland.yml reads the line;
# a trailing commit of the train's own (records, shares made again) is gated in full. LAND_COMMIT_TIER=0: never.
COMMIT_TIER = os.environ.get("LAND_COMMIT_TIER", "1")
COMMIT_TIER_LINE = "Gate-Level: commit"


def commit_tier_read(main_tip):
    """(Stage 775) Whether main's preland.yml at MAIN_TIP reads COMMIT_TIER_LINE (and it is not turned off)."""
    if COMMIT_TIER != "1":
        return False
    r = L.git("show", f"{main_tip}:.github/workflows/preland.yml", check=False)
    return r.returncode == 0 and COMMIT_TIER_LINE in r.stdout


# (Stage 814, docs/TDD_814_GATE_MUST.md; Gate's form, 2026-12-22 21:20) A train at the commit tier names the records its
# branches change in its merge's line `Gate-Must: <regex>`: their verify_golden and pace entries are never left out by
# the tier's limits (670's hole). Read where main's preland.yml or gate_cache.py names it; until then a train changing a
# record drops to the full tier (Stage 811)
MUST_LINE = "Gate-Must:"
MUST_ID = re.compile(r"^[A-Za-z0-9_]+$")


def must_read(main_tip):
    """(Stage 814) Whether main's gate at MAIN_TIP reads MUST_LINE."""
    for path in (".github/workflows/preland.yml", "tools/gate_cache.py"):
        r = L.git("show", f"{main_tip}:{path}", check=False)
        if r.returncode == 0 and MUST_LINE in r.stdout:
            return True
    return False


# (Stage 826; Gate, from the ctest list of 810's build, 2026-12-22 22:00) the entries that check the other records, by
# file (a case's number moves): each a part of the Gate-Must line; and the records no test checks at either tier (the
# commit tier loses nothing by them: smooth.yml, the Mac's GPU holds after the land, land.py's re-record)
RECORD_ENTRIES = (
    (re.compile(r"^bench/sessions/[^/]+\.results\.txt$"), ()),
    (re.compile(r"^bench/sessions/pressure\."), (r"^(pressure_session|chem_tool_tables_in_play|chemsim_run)$",
                                                  r"^lab_tests\.(record|table_set|tables)\.")),
    (re.compile(r"^bench/sessions/demo\.readings\.jsonl$"), ()),
    (re.compile(r"^bench/sessions/demo\."), (r"^lab_tests\.(demo_record|table_set)\.",)),
    (re.compile(r"^bench/carry/carried(_over)?\.json$"), (r"^(carry_record|carry_record_over)$",)),
    (re.compile(r"^bench/carry/poured\.json$"), (r"^carry_record_poured$",)), # (Stage 1737)
    (re.compile(r"^bench/carry/poured_near\.json$"), (r"^carry_record_poured_near$",)), # (Stage 1765)
    (re.compile(r"^bench/carry/[^/]+_gpu\.json$"), ()),
    (re.compile(r"^bench/smooth/[^/]+\.json$"), ()),
    (re.compile(r"^bench/o4/screenshots\.json$"), ()),
)


def record_ids(files, a, b, show=None):
    """(Stage 814) The experiments whose records FILES (a change from A to B) changes: bench/verify/<id>.*, and the
    entries of data/pace.json and data/times.json that differ. None where one is not to be named (a session's record,
    an id outside MUST_ID, a file not read): the train is then gated in full."""
    show = show or (lambda rev, path: L.git("show", f"{rev}:{path}", check=False).stdout)
    ids = set()
    for f in files:
        m = re.match(r"^bench/verify/([^/.]+)\.", f)
        if m:
            ids.add(m.group(1))
        elif f in ("data/pace.json", "data/times.json"):
            try:
                old, new = (json.loads(show(r, f) or "{}").get("experiments", {}) for r in (a, b))
            except ValueError:
                return None
            ids |= {k for k in set(old) | set(new) if old.get(k) != new.get(k)}
        elif records_changed([f]):
            named = next((parts for rx, parts in RECORD_ENTRIES if rx.match(f)), None)  # (Stage 826)
            if named is None:
                return None
            ids |= set(named)
    return ids if all(i.startswith("^") or MUST_ID.match(i) for i in ids) else None


def doubted(pairs):
    """(Stage 1938; the Judge, 2027-01-02) The experiments of PAIRS, [(a branch's entry, ids)], whose points a merge puts in doubt or whose records it marks: no
    branch changed them, so nothing named them, and ac608ea5d's gate was green with alum.3 left out for its time, which had failed on the train before."""
    return {i for _, ids in pairs for i in ids if MUST_ID.match(i)}


def tier_tail(scratch, ids=(), message=None):
    """(Stage 835, docs/TDD_835_TIER_AT_THE_HEAD.md; Gate, 2026-12-22 23:00) The tier lines of SCRATCH's HEAD (MESSAGE:
    its message) for a commit the train puts on top of its last merge ("" where it has none): preland.yml reads the
    head's message alone, and a train with its shares or its records made again on top ran in full. IDS, the
    experiments whose records that commit makes again, join the Gate-Must line: those entries must run; an id not to
    be named drops the tier (""): the train is gated in full."""
    msg = message if message is not None else L.out("log", "-1", "--format=%B", cwd=scratch)
    if COMMIT_TIER_LINE not in msg.splitlines():
        return ""
    must = next((line for line in msg.splitlines() if line.startswith(MUST_LINE)), "")
    if ids:
        if not all(MUST_ID.match(i) for i in ids):
            return ""
        more = must_line(set(ids)).split(" ", 1)[1]
        must = f"{must}|{more}" if must else f"{MUST_LINE} {more}"
    return f"\n\n{COMMIT_TIER_LINE}" + (f"\n{must}" if must else "")


def must_line(ids):
    """(Stage 814) The Gate-Must line naming IDS' verify_golden and pace entries ("" where none). (Stage 826) An id
    beginning "^" is a part of its own (RECORD_ENTRIES'), joined by "|"."""
    exps, parts = sorted(i for i in ids if not i.startswith("^")), sorted(i for i in ids if i.startswith("^"))
    got = ([f"^(verify_golden\\.|pace_)({'|'.join(exps)})(\\.|$)"] if exps else []) + parts
    return f"{MUST_LINE} {'|'.join(got)}" if got else ""


def own_passed(e, gate=None):
    """(Stage 775) Whether queued branch E's own gate passed (or failed on main's known failures alone) on its tip."""
    try:
        return (gate or own_gate)(e["tip"])[0] in ("passed", "main")
    except Exception:  # (GitHub not to be asked: gated in full)
        return False


def gateless_tier(entries, main_tip, files_of=None):
    """(Stage 845, docs/TDD_845_ONE_BRANCH_TIER.md; Gate, 2026-12-22 23:45) Whether ENTRIES take the commit tier with no
    gate of their own: one branch alone (its train's commit gate is what its own would have run, on main as it is), or
    tooling and documents alone. 840's and 841's trains, tools/train.py and docs alone, boarded with "its gate not
    asked" and ran in full: 24 shards, about 170 runner-minutes each. Records keep Gate-Must and the owed entries."""
    if len(entries) == 1:
        return True
    files_of = files_of or (lambda e: changed(main_tip, e["tip"], three_dot=True))
    try:
        return all(all(tooling_path(f) or soft_file(f) or f in VERSION_FILES for f in files_of(e)) for e in entries)
    except (ValueError, OSError, subprocess.CalledProcessError):
        return False


class LeftSaid(list):
    """(Stage 972; Watch, 2026-12-23 12:59: 800 left its train at 12:39, said nowhere until the train was formed, six
    sessions planning on "800 lands at 13:15") merged_train's left-outs, each said in the log and the branch's state as
    it is left out (train_left, train_left_why, train_left_at), not when the train is formed."""
    def append(self, item):
        super().append(item)
        try:
            e, kind, what = item
            why = "; ".join(str(w) for w in what)[:400]
            log(f"{e['branch']}: left out of the train being made ({kind}): {why}")
            L.save_state(e["branch"], {**L.load_state(e["branch"]), "train_left": kind, "train_left_why": why,
                                       "train_left_at": int(time.time())})
        except Exception:  # (said or not, the train goes on)
            pass


# (Stage 1093; Watch, 2026-12-24 00:45) a merge that marks the sessions, played again on the merged build to the very
# records the merge made, had nothing to commit: `git commit` failed, L.git raised SystemExit, which a thread ends on
# without a word (threading's excepthook), and the conductor made the same train again every 18 s (00:37 to 00:46,
# stage-911 first: the game lane stood). Committed only where they changed; and a lane's round met by SystemExit is
# an error like any other (Stage 318: said, and the second running stops its train)
def sessions_changed(scratch):
    """(Stage 1093) Whether the index differs from HEAD (the sessions re-recorded and added)."""
    return L.git("diff", "--cached", "--quiet", cwd=scratch, check=False).returncode != 0
# (Stage 1099; Watch, 2026-12-24 01:50) a branch taken out of the queue (train.py out, Stage 987) after its train boarded
# it was merged all the same, and its records made: 951 at 00:22 (a halved train made from the failed one's list), 830
# at 01:47 (a stacked train boarded at 01:44, its merges not begun); each such train ended at its verdict (Stage 1035),
# its merges and records for nothing. Each merge asks first, by 1035's state: one taken out since is not merged, the
# train made of the rest. LAND_SKIP_OUT=0: merged as boarded, as before
SKIP_OUT = os.environ.get("LAND_SKIP_OUT", "1")


def out_since_boarded(b, state_of=None):
    """(Stage 1099) Whether branch B was taken out of the queue since it boarded (carried_out's state)."""
    return SKIP_OUT != "0" and bool(carried_out([b], state_of))


def merged_train(entries, main_tip, scratch, per_entry, run=None, hold=None):
    if not per_entry:  # (Stage 873) a new train: main's parts measured again on its own tip
        L.PARTS_BESIDE.pop(scratch, None)
        L.PARTS_MAIN_OWN.pop(scratch, None)
    floors_beside(scratch, main_tip, run)  # (Stage 974) this train's main
    """make_train's merges: (tip, carried, left, doubt, marked); (Stage 367) DOUBT [(entry, parted ids its merge put
    in doubt)] and MARKED [(entry, ids its merge marked records of)], collected where not PER_ENTRY."""
    if not os.path.isdir(scratch):
        L.git("worktree", "add", "--detach", scratch, main_tip)
    sh("merge", "--abort", cwd=scratch)
    L.git("reset", "--hard", "-q", cwd=scratch)
    L.git("clean", "-fdq", "-e", "native/build*", "-e", "engines/godot/bin", "-e", "engines/godot/.godot", cwd=scratch)
    subprocess.run(["tools/setup_git.sh"], cwd=scratch, capture_output=True)
    tip, carried, left, doubt, marked = main_tip, [], LeftSaid(), [], []
    git_dir = L.out("rev-parse", "--path-format=absolute", "--git-dir", cwd=scratch)
    tier = commit_tier_read(main_tip)  # (Stage 775) every merge so far of a branch its own gate passed
    musts = set()  # (Stage 814) the records the merges so far change
    gateless = tier and gateless_tier(entries, main_tip)  # (Stage 845)
    for e in entries:
        b, n = e["branch"], e["stage"]
        if out_since_boarded(b):  # (Stage 1099)
            log(f"{b}: taken out of the queue since it boarded: not merged, the train made without it")
            continue
        base = on_one_left(e, left)  # (Stage 1273)
        if base:
            log(f"{b}: made on {base}, left out of this train, and does not hold its tip whole: not merged, queued still")
            continue
        L.git("checkout", "--detach", "-q", e["tip"], cwd=scratch)
        mark = os.path.join(git_dir, "golden_rerecord")
        if os.path.exists(mark):
            os.unlink(mark)
        budgets = os.path.join(git_dir, "budget_rewrite")  # (Stage 358)
        if os.path.exists(budgets):
            os.unlink(budgets)
        records = os.path.join(git_dir, L.RECORDS_MARK)  # (Stage 359)
        if os.path.exists(records):
            os.unlink(records)
        if sh("merge-base", "--is-ancestor", tip, "HEAD", cwd=scratch).returncode != 0:
            landed = re.findall(r"Merge Stage (\d+)", L.out("log", "--format=%s", "--merges", "--first-parent",
                                                            f"{L.out('merge-base', 'HEAD', tip, cwd=scratch)}..{tip}", cwd=scratch))
            msg = f"Stage {n}: main merged" + (f" (Stages {', '.join(landed)})" if landed else "")
            # (Stage 359) by the train's attributes, the branch's own aside: the newest rules, the drivers registered
            r = sh(*L.attrs(scratch, tip), *MERGE, "--no-ff", "--no-edit", "-m", msg, tip, cwd=scratch)
            if r.returncode != 0 and versions_settled(scratch):
                log(f"{b}: its merge met the train's Version line alone (GAME_SPEC.md): the train's kept")
                r = sh("commit", "-q", "--no-edit", cwd=scratch)
            if r.returncode != 0:
                files = L.out("diff", "--name-only", "--diff-filter=U", cwd=scratch).split()
                sh("merge", "--abort", cwd=scratch)
                left.append((e, "conflict", files))
                continue
            if e["tip"] in SESSIONS_OF and not (os.path.exists(mark) and os.path.getsize(mark) > 0):
                open(mark, "w").write("bench/sessions\n")  # (Stage 1149) its own gate red on the sessions' digests
            if os.path.exists(mark) and os.path.getsize(mark) > 0:
                # (Stage 277) the sessions played on the train's build and re-recorded, where every reading is one
                # side's (the train's or the branch's) or within its instrument's resolution of one; else left out
                log(f"{b}: its merge marks {', '.join(open(mark).read().split())[:200]}: re-recorded on the train's build")
                moved = L.rerecord(scratch, e["tip"], main_rev=tip, who=f"{b}, on the train")
                os.unlink(mark)
                if moved:
                    sh("reset", "--hard", "-q", cwd=scratch)
                    left.append((e, "build" if L.build_failed(moved) else "records", moved[:20]))
                    continue
                L.git("add", "bench/sessions", cwd=scratch)
                if sessions_changed(scratch):  # (Stage 1093) the same records: nothing to commit
                    L.git("commit", "-q", "-m", f"Stage {n}: the sessions re-recorded on the merged build (every "
                          "measured result main's or the branch's)", cwd=scratch)
            # (Stage 358) the shader's budgets both sides changed (tools/merge_budget.sh): written again on the merged
            # source and committed; where they cannot be written, left out as a conflict in them
            if os.path.exists(budgets) and os.path.getsize(budgets) > 0:
                files = open(budgets).read().split()
                os.unlink(budgets)
                why = budgets_rewritten(scratch, n, writers_of(files))
                if why:
                    sh("reset", "--hard", "-q", cwd=scratch)
                    left.append((e, "conflict", files + [why]))
                    continue
                log(f"{b}: {', '.join(files)} written again on the merged source")
            # (Stage 359) the experiments both sides made records of (tools/merge_records.py): made again on the
            # train's build (the golden record within its readings' resolutions; else left out, as a session's)
            if os.path.exists(records) and os.path.getsize(records) > 0:
                ids = L.marked_records(open(records).read())
                os.unlink(records)
                # (Stage 503) each one's files one side's whole, before CI's run is pushed: where they are the merged
                # build's (points_once), the tip stays and that run goes on
                if L.one_side(scratch, ids, tip, e["tip"]):
                    L.committed(scratch, ("bench/verify", "data/pace.json", "data/times.json"),
                                f"Stage {n}: {', '.join(ids)}'s records one side's whole (main's or the branch's)")
                if not per_entry:  # (Stage 367) made again once, on the train's tip
                    log(f"{b}: its merge marks {', '.join(ids)}'s records (made on both sides): checked on the train's tip")
                    marked.append((e, ids))
                else:
                    log(f"{b}: its merge marks {', '.join(ids)}'s records (made on both sides): made again on the train's build")
                    remade, moved = L.records_remade(scratch, b, ids, run=run, sides=(tip, e["tip"]))
                    if moved:
                        sh("reset", "--hard", "-q", cwd=scratch)
                        left.append((e, "build" if L.build_failed(moved) else "records", moved[:20]))
                        continue
            # (Stage 1008) the records the branch made that main's game files moved under since: the train's to make,
            # once on its tip before its CI (not the branch's after merging main, nor a CI ride failed first)
            if not per_entry and RECORDS_BOARD_MARK == "1":  # (Stage 1036) those its own gate failed on: before CI
                ids = boarded_records(e["tip"], [i for _, xs in marked for i in xs], branch=b)
                if ids:
                    log(f"{b}: boarded on its gate's 'records' ({', '.join(ids[:8])}{', ...' if len(ids) > 8 else ''}): "
                        "made on the train's tip before its CI")
                    marked.append((e, ids))
            if not per_entry and RECORDS_MAIN_MOVED == "1":
                ids = main_moved_records(scratch, tip, e["tip"], [i for _, xs in marked for i in xs])
                if len(ids) > RECORDS_MAIN_MOVED_MOST:  # (the Mac's: a whole set is left to CI's runners, Stage 618)
                    log(f"{b}: its records of {len(ids)} experiments were made before main's game files moved: left to "
                        f"CI's gate (over {RECORDS_MAIN_MOVED_MOST} to make on the Mac); those CI finds moved made after")
                    ids = []
                if ids:
                    log(f"{b}: its records of {', '.join(ids[:8])}{', ...' if len(ids) > 8 else ''} were made before "
                        "main's game files moved: made on the train's tip")
                    marked.append((e, ids))
            # (Stage 310) the parted experiments' points the merge may have left behind: checked by their parts on
            # the train's build, made again where they do not hold (within the record's resolution; else left out).
            # (Stage 367) Not at each merge: those in doubt (git alone) checked once on the train's tip
            if not per_entry:
                ids = L.parts_in_doubt(scratch, [tip, e["tip"]])
                if ids:
                    log(f"{b}: its merge puts {', '.join(ids)}'s points in doubt: checked on the train's tip")
                    doubt.append((e, ids))
            else:
                remade, moved = L.points_remade(scratch, b, [tip, e["tip"]], run, hold)
                if moved and main_beside(scratch, main_tip, moved, run):  # (Stage 873) again, beside main's tip's
                    sh("reset", "--hard", "-q", cwd=scratch)
                    remade, moved = L.points_remade(scratch, b, [tip, e["tip"]], run, hold)
                if not moved:
                    main_owes_told(scratch, main_tip)
                if moved:
                    sh("reset", "--hard", "-q", cwd=scratch)
                    left.append((e, "build" if L.build_failed(moved) else "records", moved[:20]))
                    continue
                if remade:
                    log(f"{b}: {', '.join(remade)}'s points did not hold on the train's build: made again")
        version, refused = versioned(scratch, n)
        if refused:  # (Stage 318) left out, the train goes on without it
            sh("reset", "--hard", "-q", cwd=scratch)
            left.append((e, "version", refused))
            continue
        branch_landed = L.out("rev-parse", "HEAD", cwd=scratch)
        L.git("checkout", "--detach", "-q", tip, cwd=scratch)
        changelog = L.git("show", f"{branch_landed}:CHANGELOG.md", cwd=scratch).stdout
        summary = L.summary_of(changelog, n)
        msg = f"Merge Stage {n}: {summary}" + (f" (GAME_SPEC {version})" if version else "")
        if tier:  # (Stage 811) a record changed: its entries named (Stage 814), else the full tier
            own_files = changed(main_tip, e["tip"], three_dot=True)
            ids = record_ids(own_files, main_tip, e["tip"]) if records_changed(own_files) else set()
            must = must_read(main_tip) if ids else True
            docs = bool(own_files) and all(soft_file(f) or f in VERSION_FILES or f == "CHANGELOG.md" for f in own_files)
            tier = (docs or gateless or own_passed(e)) and ids is not None and must  # (Stage 835: documents alone, no gate asked)
            musts |= ids or set()
            due = owed_parts(owed(b)) if tier else set()  # (Stage 841) what a train carrying it failed on
            tier = tier and due is not None
            musts |= due or set()
            musts |= doubted([*doubt, *marked])  # (Stage 1938) the records this train checks or makes itself, whoever changed them
            tier = tier and (not musts or must_read(main_tip))
        msg += f"\n\n{COMMIT_TIER_LINE}" + (f"\n{must_line(musts)}" if musts else "") if tier else ""
        r = sh("merge", "--no-ff", "-q", "-m", msg, branch_landed, cwd=scratch)
        if r.returncode != 0:  # (it holds the train's tip: a merge into it cannot conflict)
            sh("merge", "--abort", cwd=scratch)
            left.append((e, "conflict", [r.stderr.strip()[-200:]]))
            continue
        tip = L.out("rev-parse", "HEAD", cwd=scratch)
        carried.append((e, branch_landed))
    # (Stage 799, docs/TDD_799_LEFT_OUT_LAST.md) the scratch at the train's tip: a branch left out last left it at that
    # branch's merge (its own tip, or main merged into it), and points_once checks and commits on SCRATCH's HEAD. At 19:13
    # on 12-22 the train of 665, 698 and 725 was so built on 693's merge (693 left out for its CHANGELOG, 675 under it):
    # its records commit carried 693 and 675 whole to CI, unnamed, and alum's list was attributed to no branch
    L.git("checkout", "--detach", "-q", tip, cwd=scratch)
    return tip, carried, left, doubt, marked


def ids_of(pairs, carried):
    """(Stage 367) The ids of PAIRS [(entry, ids)] whose entry the train carried, once each, in order."""
    on = {e["branch"] for e, _ in carried}
    return list(dict.fromkeys(i for e, ids in pairs if e["branch"] in on for i in ids))


# (Stage 618, docs/TDD_618_MOVED_ON_THE_MERGED_BUILD.md) A record no merge marked (one side made it, or neither) can
# still move on the train's build: what each side changed moves it only together. Before, CI's verify_golden failed
# the train on it and its branch went out after its ride (2026-12-20: stage-589, extraction, 5678 readings, the most
# by 1.31 of its resolution, an hour aboard with six stages behind). Such a train is made again once on the same
# branches with those records marked: points_once makes them again on its tip, a reading beyond its resolution
# recorded and listed for the user (Stage 597: land first, approve after). LAND_MOVED_RECORDS=0: as before.
MOVED_RECORDS = os.environ.get("LAND_MOVED_RECORDS", "1")
MOVED_ALONE = {}  # the branches' tips (a train's key) -> the ids whose records its merged build moved
# (Stage 917; Watch, 2026-12-23: 780's train made again for torricelli, then a handover could make it a third time) kept
# on disk too, a day at most: "once" holds across a conductor that takes over. LAND_MOVED_KEEP=0: in memory alone.
MOVED_KEEP = os.environ.get("LAND_MOVED_KEEP", "1")
MOVED_KEEP_S = 86400


def moved_path():
    return os.path.join(L.cache_dir(), "train.moved_alone.json")


def moved_name(key):
    return " ".join(f"{b}@{t}" for b, t in key)


def moved_alone(key, path=None, now=None):
    """(Stage 917) The ids KEY's train was made again for: this conductor's, else one before it's (on disk)."""
    if key in MOVED_ALONE or MOVED_KEEP != "1":
        return list(MOVED_ALONE.get(key, []))
    got = proven_read(path or moved_path()).get(moved_name(key)) or {}
    if (now or time.time()) - got.get("at", 0) > MOVED_KEEP_S:
        return []
    return list(got.get("ids") or [])


def moved_noted(key, ids, path=None, now=None):
    if MOVED_KEEP != "1":
        return
    path, now = path or moved_path(), now or time.time()
    with PROVEN_LOCK:
        got = {k: v for k, v in proven_read(path).items() if now - (v or {}).get("at", 0) <= MOVED_KEEP_S}
        got[moved_name(key)] = {"ids": list(ids), "at": now}
        proven_write(path, got)


def moved_key(entries):
    """(Stage 618) A train's branches as its tips: the same branches at the same tips, the same key."""
    return tuple(sorted((e["branch"], e.get("tip", "")) for e in entries))


def moved_ids(new):
    """(Stage 618) The experiments of NEW (CI's failed entries new to main) where every one is a golden record's
    check (verify_golden.ID, or a parted one's verify_golden.ID.N): their ids, else [] (anything else failed)."""
    ids = []
    for n in new:
        m = re.fullmatch(r"verify_golden\.([A-Za-z0-9_]+)(?:\.\d+)?", n)
        if not m:
            return []
        ids.append(m.group(1))
    return list(dict.fromkeys(ids))


def not_the_record(ids):
    """(Stage 904; Watch, 2026-12-23: stage-780's train run twice on torricelli's pace) A branch alone whose CI failed on
    IDS' verify_golden entries, made again with them made on its tip, where they came out the merged build's digest for
    digest: what failed is not the golden record but what the entry holds besides (its pace, its time): out, as it was,
    no CI run again."""
    said = ", ".join(f"verify_golden.{i}" for i in ids)
    log(f"{said}: its records came out the merged build's again, digest for digest: the failure is not a record to "
        "make (the entry's pace or time): out of the queue as it failed, no CI run again (Stage 904)")
    return (f"{said} failed on CI and its golden records are the merged build's, digest for digest: what failed is the "
            "entry's pace or time (CI's log: '!! all_steps', '!! work_all'). Make the step cheaper, or ask the inbox "
            "for a slower pace (the user's); then make land again")


def paced_alone(ids, url, text_of=None):
    """(Stage 918; Watch, 2026-12-23: 780's verify_golden.torricelli failed on its pace, 629 steps to 568 and 10 %, its
    record "the same, digest for digest", and was made again as a record) Where CI's failed log says every one of IDS'
    golden records is the same, digest for digest, and gives a pace line ("!! all_steps ..."): those lines; else []
    (a record moved, or the log not read: made again as before)."""
    try:
        text = (text_of or failed_log)(url)
    except Exception:
        return []
    if not text:
        return []
    said = []
    for i in ids:
        if not re.search(rf"golden\s+{re.escape(i)}: the same, digest for digest", text):
            return []
        m = re.search(rf"verify_golden\.{re.escape(i)}\b[^\n]*\*\*\*Failed.*?(?=Test #|\Z)", text, re.S)
        pace = re.findall(r"!! ((?:all_steps|most_steps|samples|work_all|work_most|worst)[^\n]*)", m.group(0) if m else "")
        if not pace:
            return []
        said += [f"{i}: {p.strip()}" for p in dict.fromkeys(pace)]
    return said


def failed_log(url):
    """CI's failed jobs' log of the run URL names (through the shared reader)."""
    run = run_of(url)
    return ci.gh("run", "view", str(run), "--log-failed") if run else ""


def marked_moved(marked, carried):
    """(Stage 618) MARKED with the ids the train of CARRIED's branches (at their tips) was failed on, as its first
    branch's marks: points_once makes those records again on the tip."""
    ids = moved_alone(moved_key([e for e, _ in carried])) if carried else []
    return marked + [(carried[0][0], ids)] if ids else marked


def records_moved(tip, main_tip, carried, local, url, failures=None, known=None, again=None, text_of=None):
    """(Stage 618) A train whose CI failed only on golden records new to main (no build, no shard, no other entry):
    made again once on the same branches with those records marked (AGAIN(entries): conduct_once's). What AGAIN
    returns, or None: something else failed, a local tier's failure, or this train was made again for them already."""
    if MOVED_RECORDS == "0" or local != "ok" or not carried:
        return None
    try:
        entries, only = (failures or train_failures)(tip, local, url)
    except (ci.Offline, OSError, ValueError, KeyError) as e:
        log(f"the train {tip[:9]}: its failures not read ({e})")
        return None
    if not only or not entries:
        return None
    k = known if known is not None else (main_known(main_tip) or {})
    ids = moved_ids(sorted(n for n in entries if n not in k or k[n].get("expired")))
    key = moved_key([e for e, _ in carried])
    if not ids or set(ids) <= set(moved_alone(key)):
        return None
    paced = paced_alone(ids, url, text_of)  # (Stage 918) the record held; its pace failed: nothing to make
    if paced:
        log(f"the train {tip[:9]}: CI failed on {', '.join(ids)}: their golden records the same, digest for digest; "
            f"what failed is their pace ({'; '.join(paced)[:200]}): not made again (Stage 918)")
        return None
    MOVED_ALONE[key] = list(dict.fromkeys(MOVED_ALONE.get(key, []) + ids))
    MOVED_ALONE[key] = list(dict.fromkeys(moved_alone(key) + ids))
    moved_noted(key, MOVED_ALONE[key])
    try:  # (Stage 1938) owed as any other failure is (Stage 841): the train made again runs them, whatever their time
        owe([e["branch"] for e, _ in carried], [n for n in entries if moved_ids([n])])
    except OSError as err:
        log(f"the train {tip[:9]}: its failures not kept for the next ({err})")
    log(f"the train {tip[:9]}: CI failed on {', '.join(ids)}'s golden records alone, which no merge marked: made "
        "again with them made on its tip (a reading beyond its resolution listed for the user, Stage 597)")
    return (again or (lambda es: conduct_once(es, lane_of_ref(L.MAIN)[0])))([e for e, _ in carried])


# (Stage 461) A train's tip's records put right, kept by what they are made from (records_key): a train made again
# where main moved by files no record reads (remade_on: the tooling lane's land) takes them as they were made, not
# made again (2026-12-13: alum's 1259 s, then 1168 s more on a main moved by five tool files). Its CI full gate holds
# the records still (verify_golden.*). LAND_RECORDS_REUSE=0: made again each time, as before.
RECORDS_REUSE = os.environ.get("LAND_RECORDS_REUSE", "1")
RECORDS_TOOLS = ("tools/pace_survey.py", "tools/check_pace.py", "tools/shares.py")  # what records_remade runs
REMADE_MOST = 16
REMADE_LOCK = threading.Lock()  # (the lanes' threads: one writer at a time)


def remade_path():
    """(Stage 461) The records kept, {records_key: [the tip they were made on, the commit that made them or None: they
    held]}, in a file: a conductor started again on main's new tools (own_tools) keeps them (2026-12-13's did not)."""
    return os.path.join(L.cache_dir(), "train.records.json")


def remade():
    try:
        kept = json.load(open(remade_path()))
        return kept if isinstance(kept, dict) else {}
    except (OSError, ValueError):
        return {}


def records_key(scratch, ids, rev="HEAD"):
    """(Stage 461) What SCRATCH's REV's records are made from: its tree but for the tooling lane's files (the records'
    own tools kept; native/CMakeLists.txt without its tools' self-tests), and IDS."""
    lines = []
    for line in L.out("ls-tree", "-r", rev, cwd=scratch).splitlines():
        path = line.split("\t", 1)[-1]
        if path == SELF_TEST_CMAKE:
            text = L.git("show", f"{rev}:{path}", cwd=scratch).stdout
            kept = "\n".join(t for t in text.splitlines() if not SELF_TEST_LINE.fullmatch(t))
            line = f"{hashlib.sha256(kept.encode()).hexdigest()}\t{path}"
        elif tooling_path(path) and path not in RECORDS_TOOLS:
            continue
        lines.append(line)
    return hashlib.sha256(json.dumps([lines, ids]).encode()).hexdigest()


def records_kept(key, tip, top):
    """(Stage 461) KEY's records as TIP's: made by commit TOP (None: they held)."""
    if key is None:
        return
    with REMADE_LOCK:
        kept = remade()
        kept.pop(key, None)
        kept[key] = [tip, top]
        while len(kept) > REMADE_MOST:
            kept.pop(next(iter(kept)))
        path = remade_path()
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path + ".new", "w") as f:
            json.dump(kept, f)
        os.replace(path + ".new", path)


def records_reused(scratch, tip, was, checked):
    """(Stage 461) The records of an earlier train WAS (its tip, the commit that made them or None) taken on SCRATCH's
    HEAD (TIP), what they are made from the same: (tip, []) as points_once's."""
    old, top = was
    if top is None:
        log(f"{checked}: held, as on the train {old[:9]} (what its records are made from the same)")
        return tip, []
    files = [f for f in L.out("diff", "--name-only", f"{top}^", top, cwd=scratch).splitlines() if f]
    there = set(L.out("ls-tree", "-r", "--name-only", top, "--", *files, cwd=scratch).splitlines()) if files else set()
    if there:
        L.git("checkout", top, "--", *sorted(there), cwd=scratch)
    gone = [f for f in files if f not in there]
    if gone:
        L.git("rm", "-q", "--ignore-unmatch", "--", *gone, cwd=scratch)
    subject = L.out("log", "-1", "--format=%B", top, cwd=scratch)
    subject = subject.split(f"\n\n{COMMIT_TIER_LINE}")[0] + tier_tail(  # (Stage 835) the tier of the tip it is put on
        scratch, sorted({m.group(1) for f in files for m in [re.match(r"^bench/verify/([^/.]+)\.", f)] if m}))
    if not files or not L.committed(scratch, files, subject):
        log(f"{checked}: made again the same as on the train {old[:9]}")
        return tip, []
    made = L.out("rev-parse", "HEAD", cwd=scratch)
    log(f"{checked}: taken as the train {old[:9]} made them ({top[:9]}; what they are made from the same), {made[:9]}")
    return made, []


PARTS_FAILED = re.compile(r"^([\w, ]+): pace's parts not made: ")
FLOOR_FAILED = re.compile(r"^([\w, ]+): the pace floor not made: ")  # (Stage 974)
MOVED_HINT = ("its sessions' readings on the merged build moved beyond their instruments' resolution (train_files: what "
              "moved): with the user's approval, make pre-land APPROVED=1 on the branch, then make land again")
PARTS_HINT = ("its pace parts on the merged build are over the record's (train_files: which; no reading moved, nothing "
              "to approve): the merge is dearer than main by more than the record allows, so merge main into the branch "
              "and make the step cheaper; or, where the experiment's points moved, ask the inbox about a re-cut "
              "(make ask KIND=question); then make land again")


FLOOR_HINT = ("its pace floor on the merged build is over the record's, and main's tip's where measured, by more than the "
              "margin (train_files: which; no reading moved, nothing to approve): merge main into the branch and make the "
              "step cheaper (make pace-hold ONLY=...); then make land again")


def records_hint(what):
    """(Stage 886, Watch's ledger reported:1797995921) A branch left out for its records, told by what refused it: pace
    parts alone (PARTS_FAILED) are not readings that moved, and approving is not their remedy (786 and 800, 2026-12-23,
    were told to approve); (Stage 974) nor a whole experiment's pace floor (FLOOR_FAILED); moved readings as before;
    each where each."""
    parts = [w for w in what if PARTS_FAILED.match(w)]
    floors = [w for w in what if FLOOR_FAILED.match(w)]
    pace = [PARTS_HINT] * bool(parts) + [FLOOR_HINT] * bool(floors)
    if pace and len(parts) + len(floors) == len(what):
        return "; and ".join(pace)
    return "; and ".join([MOVED_HINT] + pace)
MAIN_PARTS = {}  # (Stage 873) (main's tip, ids) -> the path of main's tip's parts' figures, or None


def cut_files(ids):
    """(Stage 873) Where a parted experiment's parts are cut: bench/verify/parts.json and each one's points."""
    return ["bench/verify/parts.json"] + [f"bench/verify/{i}.points.jsonl" for i in sorted(ids)]


def main_parts_figures(main_tip, ids, run=None, where=None, cut_from=None):
    """(Stage 873) IDS' (parted experiments') pace parts played on main's own tip as a train's are (`make core`, then
    check_pace.py --parts-figures, in a worktree of main's tip kept for it), nothing written there: the path of their
    JSON, kept by tip and cut; None where not known (main not built, a part failed): then a train is judged as before.
    CUT_FROM (the train's scratch): its cut points played by main's build, so both sides hold the same samples (Watch's
    figures, 2026-12-23: main passes on its own cut while the merged tree's re-cut part 1 held 76 samples to 59); main's
    build resumes the merged tree's points, and where it cannot, not known."""
    cut = hashlib.sha1(b"".join(open(os.path.join(cut_from, f), "rb").read() for f in cut_files(ids)
                                if os.path.exists(os.path.join(cut_from, f)))).hexdigest()[:12] if cut_from else ""
    k = (main_tip, tuple(sorted(ids)), cut)
    if k in MAIN_PARTS and (MAIN_PARTS[k] is None or os.path.exists(MAIN_PARTS[k])):  # (Stage 982: one gone, made again)
        return MAIN_PARTS[k]
    run = run or L.records_run
    where = where or os.path.join(L.cache_dir(), "main-parts")
    out = os.path.join(L.cache_dir(), f"main-parts.{main_tip[:12]}.{'-'.join(sorted(ids))}.{cut or 'own'}.json")
    code, said = main_tool(main_tip, run, where, "its pace parts")
    if code is None:
        return None
    step = "make core"
    if code == 0:
        try:
            for f in cut_files(ids) if cut_from else []:  # (the merged tree's cut, main's code)
                if os.path.exists(os.path.join(cut_from, f)):
                    shutil.copyfile(os.path.join(cut_from, f), os.path.join(where, f))
        except Exception as e:  # (not made: not known)
            log(f"main's {main_tip[:9]}: its pace parts not measured ({str(e)[:80]})")
            return None
        tool = os.path.join(where, "native", "build-core", "chem_tool")
        step = "check_pace.py --parts-figures"
        code, said = run([sys.executable, "-I", "tools/check_pace.py", "--parts-figures", tool,
                          *(["--whole"] if cut_from else []), *sorted(ids)], where)  # (Stage 1910: another build's cut, so main's whole play beside it)
    lines = [l for l in (said or "").splitlines() if l.startswith("{")]
    L.git("checkout", "-q", "--force", "--", "bench", cwd=where, check=False)  # (the cut put back)
    if code != 0 or not lines:
        tail = [l for l in (said or "").splitlines() if l.strip() and not l.startswith("{")][-6:]  # (Stage 970) why
        log(f"main's {main_tip[:9]}: its pace parts not measured{' on the train' + chr(39) + 's cut' if cut else ''} (code {code}, "
            f"at {step}): " + (" | ".join(tail)[:600] or "nothing said"))
        return None
    with open(out, "w") as f:
        f.write(lines[-1] + "\n")
    MAIN_PARTS[k] = out
    log(f"main's {main_tip[:9]}: {', '.join(sorted(ids))}'s pace parts measured there{' on the train' + chr(39) + 's cut' if cut else ''}: {lines[-1][:300]}")
    return out


def main_tool(main_tip, run, where, what):
    """(Stage 974, from 873's main_parts_figures) Main's own tip built in WHERE (a worktree of it kept for the train's
    measures of main, the conductor's alone): (code, said) of its `make core`; code None where the worktree could not be
    put at the tip (said in the log, as WHAT not measured)."""
    built = os.path.join(where, ".main-tool-built")  # (Stage 981) the tip its build was last made at
    try:
        if not os.path.isdir(where):
            L.git("worktree", "add", "-q", "--detach", where, main_tip)
        L.git("checkout", "-q", "--detach", "--force", main_tip, cwd=where)
    except Exception as e:  # (not made: not known)
        log(f"main's {main_tip[:9]}: {what} not measured ({str(e)[:80]})")
        return None, ""
    try:
        before = open(built).read().strip()
    except OSError:
        before = ""
    if before and os.path.exists(os.path.join(where, "native", "build-core", "chem_tool")):
        # (Stage 1050; Pack: L.out takes no check, and every pace-parts RECUT=1 after main moved died of it)
        moved = (L.git("diff", "--name-only", before, main_tip, cwd=where, check=False).stdout or "").split() \
            if before != main_tip else []
        if before == main_tip or (moved and all(unbuilt(f) for f in moved)):
            log(f"main's {main_tip[:9]}: {what}: its build at {before[:9]} kept (main moved by no file it is built from)")
            return 0, ""
    log(f"main's {main_tip[:9]}: {what}: its build made (make core in {os.path.basename(where)})")
    code, said = run(["make", "-s", "core"], where)
    if code == 0:
        with open(built, "w") as f:
            f.write(main_tip + "\n")
    return code, said


def unbuilt(f):
    """(Stage 981; Watch, 2026-12-23) A file main's chem_tool is not built from: the tooling, the docs, CI, the records,
    the changelogs (GAME_SPEC.md's version line; its catalogue's names are the tests', from tools/catalogue_names.py)."""
    return (f.startswith(("tools/", "docs/", ".github/", "bench/", ".claude/")) and f != "tools/catalogue_names.py"
            or f in ("CHANGELOG.md", "GAME_SPEC.md", "CLAUDE.md", "README.md", "THIRD_PARTY.md"))


MAIN_FLOORS = {}  # (Stage 974) (main's tip, ids) -> the path of main's tip's survey of them, or None


def main_floors(main_tip, ids, run=None, where=None):
    """(Stage 974, Watch's ask of 2026-12-23: 800 left out for battery's and vapour's floors, main as dear) IDS'
    (whole experiments' whose floors a merge's survey is over) pace played on main's own tip (main_tool, then
    tools/pace_survey.py on those alone, main's own points: a whole experiment has no cut): the survey's path, kept by
    tip and ids; None where not known (then the floor is refused as before)."""
    k = (main_tip, tuple(sorted(ids)))
    if k in MAIN_FLOORS and (MAIN_FLOORS[k] is None or os.path.exists(MAIN_FLOORS[k])):  # (Stage 982)
        return MAIN_FLOORS[k]
    run = run or L.records_run
    where = where or os.path.join(L.cache_dir(), "main-parts")
    out = os.path.join(L.cache_dir(), f"main-floors.{main_tip[:12]}.{'-'.join(k[1])}.json")
    code, said = main_tool(main_tip, run, where, "its pace floors")
    if code == 0:
        code, said = run([sys.executable, "-I", "tools/pace_survey.py", "--out", out, *k[1]], where)
    if code != 0 or not os.path.exists(out):
        if code is not None:
            tail = [l for l in (said or "").splitlines() if l.strip()][-4:]
            log(f"main's {main_tip[:9]}: {', '.join(k[1])}'s pace floors not measured (code {code}): " + " | ".join(tail)[:400])
        MAIN_FLOORS[k] = None
        return None
    MAIN_FLOORS[k] = out
    log(f"main's {main_tip[:9]}: {', '.join(k[1])}'s pace floors measured there, beside the merge's (Stage 974)")
    return out


def floors_beside(scratch, main_tip, run=None, measure=None):
    """(Stage 974) A merged build's pace floors over their records checked once more beside main's tip's
    (L.PACE_MAIN: records_remade asks it for those over alone): a merge is refused only for what it adds."""
    L.PACE_MAIN[scratch] = lambda ids: (measure or main_floors)(main_tip, ids, run)


def main_beside(scratch, main_tip, moved, run=None, measure=None):
    """(Stage 873) Where every line of MOVED is a parted experiment's pace parts refused: main's tip's parts measured
    (main_parts_figures) and set beside SCRATCH's (L.PARTS_BESIDE), so the check made again blames the merge only for
    a part worse than main's by more than the margin. Whether they were set (the caller checks once more)."""
    got = [PARTS_FAILED.match(m) for m in moved]
    if not moved or not all(got) or scratch in L.PARTS_BESIDE:
        return False
    ids = {i.strip() for m in got for i in m.group(1).split(",") if i.strip()}
    path = (measure or main_parts_figures)(main_tip, ids, run, cut_from=scratch) if not measure else measure(main_tip, ids, run)
    if not path:
        return False
    L.PARTS_BESIDE[scratch] = path
    log(f"{', '.join(sorted(ids))}: pace's parts refused: checked again beside main's own tip {main_tip[:9]}'s (Stage 873)")
    return True


def main_owes_told(scratch, main_tip, report=None):
    """(Stage 873) The parts a check beside main's found main's own (L.PARTS_MAIN_OWN): logged with main's tip and
    their figures, and told to the errors' ledger once a text (Watch finds the owner); main's rows were kept."""
    own = L.PARTS_MAIN_OWN.pop(scratch, [])
    if not own:
        return []
    log(f"main's own tip {main_tip[:9]}: {'; '.join(own)[:400]}: main's failure, not this train's; main's rows kept")
    ids = sorted({re.split(r" part |: ", o, maxsplit=1)[0] for o in own})  # (Stage 974: a floor's "id: ...")
    what = f"main: {', '.join(ids)}: pace over the record's (a train's check, Stages 873 and 974)"
    if report:
        report(what)
    elif not DRY:
        subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "errors.py"), "report", what, "Watch"],
                       cwd=ROOT, capture_output=True)
    return ids


def points_once(scratch, main_tip, carried, doubt, marked, run=None, hold=None, check=None, measure=None, measure_floors=None):
    """(Stage 367) The train's tip (SCRATCH's HEAD, every merge made) put right once: one build; the records its merges
    marked (MARKED) made again (records_remade, held to main's tip's and each carried branch's); the parted
    experiments in doubt (DOUBT) checked by their parts side by side and made again where they do not hold
    (points_checked); what changed, one commit after the last merge. (tip, []), or (the tip as it was, what moved:
    a record beyond its readings' resolution, or the build failed), nothing committed."""
    tip = L.out("rev-parse", "HEAD", cwd=scratch)
    records, points = ids_of(marked, carried), ids_of(doubt, carried)
    if not records and not points:
        return tip, []
    key = records_key(scratch, [records, points]) if RECORDS_REUSE != "0" else None
    was = remade().get(key) if key else None
    if was and L.git("cat-file", "-e", f"{was[1] or was[0]}^{{commit}}", cwd=scratch, check=False).returncode == 0:
        return records_reused(scratch, tip, was, f"the train {tip[:9]}: "
                              + ", ".join(dict.fromkeys(records + points)) + " on its tip")
    t0 = time.time()
    if L.stopped(scratch):  # (Stage 1089) its early run failed an entry no record explains: judged on it
        return tip, []
    code, said = (run or L.records_run)(["make", "-s", "core"], scratch)
    if L.stopped(scratch):  # (Stage 1214) stopped as it built: not a build that failed
        return tip, []
    if code != 0:
        return tip, [f"{L.BUILD_FAILED}: {said[-400:]}"]
    floors_beside(scratch, main_tip, run, measure_floors)  # (Stage 974)
    # (Stage 503) the marked ones that are one side's and this build's, digest for digest: not made again
    held = L.records_held(scratch, records, main_tip, [e["tip"] for e, _ in carried], check) if records else []
    if held:
        log(f"the train {tip[:9]}: {', '.join(held)}'s records are the merged build's, digest for digest: not made again")
    records, points = [i for i in records if i not in held], [i for i in points if i not in held]
    trains = "the train of " + ", ".join(e["branch"] for e, _ in carried)  # (Stage 597: who the list names)
    made, moved = L.records_remade(scratch, trains, records, run=run, commit=False, build=False,
                                   sides=(main_tip, *[e["tip"] for e, _ in carried])) if records else ([], [])
    if not moved:  # (a record made again made its points on this build too)
        stale, moved = L.points_checked(scratch, [i for i in points if i not in made], run, hold, build=False,
                                        who=trains)
    if L.stopped(scratch):  # (Stage 1089) records stopped: the tip as it was, judged by its early run
        sh("reset", "--hard", "-q", cwd=scratch)
        log(f"the train {tip[:9]}: its records stopped ({time.time() - t0:.0f} s in): its early run failed "
            f"{', '.join(EARLY_FATAL.get(tip, [])[:4]) or 'an entry no record explains'} (Stage 1089)")
        return tip, []
    if moved and main_beside(scratch, main_tip, moved, run, measure):  # (Stage 873) once again, beside main's tip's
        sh("reset", "--hard", "-q", cwd=scratch)
        made, moved = L.records_remade(scratch, trains, records, run=run, commit=False, build=False,
                                       sides=(main_tip, *[e["tip"] for e, _ in carried])) if records else ([], [])
        if not moved:
            stale, moved = L.points_checked(scratch, [i for i in points if i not in made], run, hold, build=False,
                                            who=trains)
    if moved:
        sh("reset", "--hard", "-q", cwd=scratch)
        return tip, moved
    main_owes_told(scratch, main_tip)
    checked = f"the train {tip[:9]}: " + ", ".join(dict.fromkeys(held + records + points)) + f" on its tip ({time.time() - t0:.0f} s)"
    what = " and ".join(([f"{', '.join(made)}'s records"] if made else [])
                        + ([f"{', '.join(stale)}'s points and pace parts"] if stale else []))
    if not what:
        log(f"{checked}: held")
        records_kept(key, tip, None)
        return tip, []
    if not L.committed(scratch, ("bench/verify", "data/pace.json", "data/times.json"), f"{TRAIN_SUBJECT}{what} made "
                       "again on the merged build (each record within its readings' resolutions)"
                       + tier_tail(scratch, list(dict.fromkeys(made + stale)))):  # (Stage 835)
        log(f"{checked}: {what} made again the same (what failed is another's: CI's gate says)")
        return tip, []
    top = L.out("rev-parse", "HEAD", cwd=scratch)
    log(f"{checked}: {what} made again, {top[:9]}")
    records_kept(key, tip, top)
    return top, []


# (Stage 1097) each file written from source, by its writer; only the marked files' writers run (Flow: a credits-only
# merge runs no glslang)
BUDGET_WRITER_OF = {"tools/shader_budget.json": ("tools/check_shader_budget.py", "--write"),
                    "tools/pass_budget.json": ("tools/pass_compile.py", "--write"),
                    "data/CREDITS.md": ("tools/credits.py", "--write"),
                    # (Stage 1111) §20, marked by merge_tables.py where data/simplifications.json merged from both sides
                    "GAME_SPEC.md": ("tools/simplifications.py", "--write"),
                    # (Stage 1919) each puzzle's place, written from data/puzzles.json
                    "docs/roadmap/PUZZLE_PLACES.md": ("tools/puzzle_places.py", "--write")}
BUDGET_WRITERS = tuple(dict.fromkeys(BUDGET_WRITER_OF.values()))
BUDGET_FILES = tuple(BUDGET_WRITER_OF)


def writers_of(files):
    """The writers of the marked FILES, each once, in BUDGET_WRITER_OF's order (an unknown file: all of them)."""
    if any(f not in BUDGET_WRITER_OF for f in files):
        return BUDGET_WRITERS
    return tuple(dict.fromkeys(w for f, w in BUDGET_WRITER_OF.items() if f in files))


def budgets_rewritten(scratch, n, writers=BUDGET_WRITERS):
    """(Stage 358) The shader's budgets written again on SCRATCH's merged source and committed: '' when done (or
    nothing changed), else why not."""
    for w in writers:
        r = subprocess.run([sys.executable, "-I", *w], cwd=scratch, capture_output=True, text=True)
        if r.returncode != 0:
            return f"{w[0]} --write failed: {(r.stderr or r.stdout).strip()[-200:]}"
    L.git("add", *[f for f in BUDGET_FILES if os.path.exists(os.path.join(scratch, f))], cwd=scratch)
    if L.git("diff", "--cached", "--quiet", cwd=scratch, check=False).returncode != 0:
        L.git("commit", "-q", "-m", f"Stage {n}: the files written from source (budgets, credits) written again on the "
              "merged source", cwd=scratch)
    return ""


def versioned(scratch, n):
    """The stage's version on the commit checked out in SCRATCH (land.py's rule: 0.N.0 past main's minor, else the
    next patch, read from the train's tip so far), committed: (version, errors); version None for an entry that
    changes no version. (Stage 318) A CHANGELOG the lint refuses once versioned is that branch's ([the lint's lines],
    nothing committed), not the conductor's end: it stopped every stage's train once (2026-12-08, Stage 299's)."""
    path, spec_path = os.path.join(scratch, "CHANGELOG.md"), os.path.join(scratch, "GAME_SPEC.md")
    changelog, spec = open(path, encoding="utf-8").read(), open(spec_path, encoding="utf-8").read()
    changelog, settled = L.settled_changelog(changelog, n)  # (Stage 306) a merge's copies and placing settled, said
    for note in settled:
        log(f"Stage {n}: CHANGELOG.md settled: {note}")
    errors = L.versioning_errors(changelog, spec, n)
    if errors:
        return None, errors
    changelog, spec, version = L.versioned_texts(changelog, spec, n)
    if version is None:
        return None, []
    open(path, "w", encoding="utf-8").write(changelog)
    open(spec_path, "w", encoding="utf-8").write(spec)
    L.git("commit", "-q", "-am", f"Stage {n}: GAME_SPEC {version}", cwd=scratch)
    return version, []


# ------------------------------------------------------------------------------------------------ the gates

# (Stage 337) a gate fails the train on what is new to main, not on what main already fails: an entry main's own
# verification fails (ci.py known: its gate after a land, its sanitizers) is the stage that broke it's to fix, not
# every train's after it. Known past LAND_KNOWN_MOST_H hours since main first failed it, it counts again (the fix is
# owed), unless a person says it again (`train.py known`, Stages 932, 1771), for as many hours. LAND_KNOWN=0: every
# failure the train's.
LAND_KNOWN = os.environ.get("LAND_KNOWN", "1")
KNOWN_MOST_H = float(os.environ.get("LAND_KNOWN_MOST_H", "24"))
CONDUCTOR = "the conductor"  # who says what a train's search found (main_fails_told)


def known_past(info):
    """(Stage 337) Whether INFO's hours are over: from main's first failing it, or (Stage 1771) from a person's word said since."""
    return time.time() - (utc_s(info.get("again_at") or info.get("since_at")) or time.time()) > KNOWN_MOST_H * 3600


def by_person(info):
    """(Stage 1771) Whether INFO, said by hand (known_by_hand), is a person's word within its hours, not the conductor's."""
    return not info["by_hand"].startswith(CONDUCTOR + ":") and not known_past(info)


def main_known(main_tip=None, known=None):
    """(Stage 337) Main's known failures (ci.known_failures) on main's tip: {entry: info}, each with "expired" where
    main first failed it over KNOWN_MOST_H hours ago and (Stage 1771) no person said it again within them; None when
    GitHub cannot be asked."""
    try:
        main_tip = main_tip or (None if known else L.out("rev-parse", L.MAIN))  # (Stage 1289: the tip read is the tip noted)
        got = (known or ci.known_failures)(main_tip or L.out("rev-parse", L.MAIN))
    except (ci.Offline, OSError, ValueError, KeyError) as e:
        log(f"main's known failures not had ({e})")
        return None
    got = dict(got)
    for e, info in known_by_hand().items():  # (Stage 932) said by hand: main's until main's own run passes it
        if e in got:
            # (Stage 1771) main's own record past its hours hid a word said again since: a person's word's hours count, in main's own
            # trees; the conductor's never (it would put off the mend each day by itself)
            # ("again_at", read by known_past alone: since_at stays main's, the failure's age in the alarms and the ledger)
            if known_past(got[e]) and by_person(info):
                got[e] = {**got[e], "again_at": info["since_at"], "by_hand": info["by_hand"]}
            continue
        if not known and hand_passed(e, info.get("seen", ""), main_tip):
            known_hand_said(e, None)
            log(f"main's known failure said by hand, {e}: main's own verification passed it since: dropped")
            continue
        got[e] = info
    for info in got.values():
        info["expired"] = known_past(info)
    if not known:  # (Stage 628) kept for the alarms (tools/alarms.py): they ask GitHub nothing themselves
        import alarms
        alarms.note_known(got, main_tip, until=utc_s(ci.NEWEST_JUDGED))
    return got


def utc_s(stamp):
    """GitHub's STAMP in seconds, or None."""
    try:
        return time.mktime(time.strptime(stamp or "", "%Y-%m-%dT%H:%M:%SZ")) - time.timezone
    except ValueError:
        return None


def mended_since(api, run):
    """(Stage 1360, docs/TDD_1360_JUDGED_BY_ITS_TIME.md) What main failed when the gate RUN began and passes now."""
    import alarms
    got = alarms.load(alarms.known_path(), {})
    return alarms.mended_then(got, utc_s((api(f"actions/runs/{run}") or {}).get("created_at"))) if run and got.get("mended") else {}


def known_hand_path():
    return os.path.join(L.cache_dir(), "train.known_by_hand.json")


def known_by_hand(path=None):
    """(Stage 932; Watch, 2026-12-23: lab_tests.freezing_lab.4 failed main's own tip on this Mac before main's
    verification ran it, so a train would be put out for main's failure) The entries said to be main's by hand
    (`train.py known ENTRY WHY`): {entry: info} as ci.known_failures gives them, its since_at when said (so
    LAND_KNOWN_MOST_H holds them too)."""
    return {e: {"since": v.get("seen", ""), "since_at": v.get("since_at", ""), "seen": v.get("seen", ""),
                "by_hand": f"{v.get('who', '?')}: {v.get('why', '')}", "workflow": "by hand"}
            for e, v in proven_read(path or known_hand_path()).items()}


HAND_ENTRY = re.compile(r"[A-Za-z0-9_\-]+(\.[A-Za-z0-9_\-]+)+")  # one ctest entry by its full name, no pattern


def one_entry(entry, cmake=None):
    """(Stage 1580) Whether ENTRY, a name with no dot (shares_drift), is one ctest entry's full name: native/CMakeLists.txt
    adds a test of that very name."""
    if not re.fullmatch(r"[A-Za-z0-9_\-]+", entry or ""):
        return False
    try:
        text = cmake if cmake is not None else open(os.path.join(ROOT, "native", "CMakeLists.txt"), encoding="utf-8").read()
    except OSError:
        return False
    return re.search(rf"\badd_test\(NAME {re.escape(entry)}\s", text) is not None


def hand_refused(entry, seen, on_main=None):
    """(Stage 932; Watch's guards) Why ENTRY at SEEN may not be said main's by hand, or None."""
    if not HAND_ENTRY.fullmatch(entry or "") and not one_entry(entry):
        return f"{entry!r} is not one entry's full name (lab_tests.freezing_lab.4): no patterns"
    if not re.fullmatch(r"[0-9a-f]{7,40}", seen or ""):
        return f"{seen!r} is not a commit"
    on_main = on_main or (lambda c: subprocess.run(["git", "merge-base", "--is-ancestor", c, f"origin/{L.MAIN}"],
                                                   capture_output=True).returncode == 0)
    if not on_main(seen):
        return f"{seen} is not on origin/{L.MAIN} (git fetch first): say the main commit it was seen to fail on"
    return None


def hand_passed(entry, seen, main_tip=None, runs=None, failures=None, ancestor=None):
    """(Stage 932) Whether the newest finished run of one of main's verifications, on a main at or past SEEN, ran ENTRY
    and passed it (as ci.py's Stage 699 clears a remote run's failure). False when not read."""
    try:
        ancestor = ancestor or (lambda a, b: subprocess.run(["git", "merge-base", "--is-ancestor", a, b],
                                                            capture_output=True).returncode == 0)
        failures = failures or (lambda run: ci.run_failures(run))
        if runs is None:
            r = ci.repo()
            runs = []
            for wf in ci.KNOWN_WORKFLOWS:
                got = json.loads(ci.gh("api", f"repos/{r}/actions/workflows/{wf}/runs?branch={L.MAIN}&status=completed"
                                              "&per_page=30"))
                ok = sorted((w for w in got.get("workflow_runs", []) if w.get("conclusion") in ("success", "failure")
                             and w.get("head_sha") and ancestor(seen, w["head_sha"])),
                            key=lambda w: w.get("created_at", ""), reverse=True)
                runs += ok[:1]
        for w in runs:
            f = failures(w["id"])
            if any(entry in v for v in f.get("ran", {}).values()) and \
                    not any(entry in v for v in f.get("entries", {}).values()):
                return True
    except Exception as e:  # (not read: kept, its hours bound it)
        log(f"main's runs not read for {entry} ({type(e).__name__}: {e})")
    return False


def known_hand_said(entry, why=None, path=None, now=None, seen="", who=""):
    """(Stage 932) ENTRY said main's by hand (WHY, by WHO, seen failing on main's SEEN), or (WHY None) no more."""
    path = path or known_hand_path()
    with PROVEN_LOCK:
        got = proven_read(path)
        if why is None:
            got.pop(entry, None)
        else:
            got[entry] = {"why": why, "who": who, "seen": seen, "since_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(now or time.time()))}
        proven_write(path, got)
    return got


def known_said(n, info):
    stages = info.get("stages") or []
    if info.get("by_hand") is not None:  # (Stage 932)
        return f"{n} (main's, said by hand: {info['by_hand']})"
    return (f"{n} (main fails it since {info.get('since', '')[:9]}"
            + (f"; landed since it last passed: Stages {', '.join(stages)}" if stages else "") + ")")


# (Stage 1106; Watch, 2026-12-24 02:38) main's verify-main (asan, 51475195433) stopped 173 entries on one Debug-only
# assertion, and all were main's known failures (182 of 183 in asan's tree); forgiven compared names alone, so a train
# whose RELEASE gate failed only on those names would have been let past them, though main passes each in release: the
# train's own failure. A failure in a tree is forgiven only by main's known failure in that tree (ci.known_failures'
# "tree"); one said by hand, or a gate's failure whose tree is not known, by the name as before. LAND_KNOWN_TREES=0:
# by name alone, as before
KNOWN_TREES = os.environ.get("LAND_KNOWN_TREES", "1")


def known_in(n, tree, known):
    """(Stage 1106) Whether N failing in TREE is main's known failure there (not expired)."""
    info = known.get(n)
    if not info or info.get("expired"):
        return False
    trees = ci.run_kinds(info)
    return KNOWN_TREES == "0" or not trees or not tree or tree in trees


def known_then_too(mended, known):
    """(Stage 1596) What main failed when a gate began (MENDED) with what it fails now (KNOWN): an entry in both is main's in
    the kinds of run of each; one whose time is up is main's in none."""
    out = {**mended, **known}
    for n in mended.keys() & known.keys():
        if not known[n].get("expired"):
            a, b = ci.run_kinds(mended[n]), ci.run_kinds(known[n])
            out[n] = {**known[n], "tree": None, "trees": sorted({*a, *b}) if a and b else []}
    return out


def forgiven(entries, only_tests, known):
    """(Stage 337) A gate's failures ENTRIES when every one is main's (KNOWN, none expired) and nothing but entries
    failed (ONLY_TESTS): what to say of them; else None (the train's own failure). (Stage 1106) ENTRIES {tree: [name]}:
    each known in its own tree; a set of names: by name."""
    if LAND_KNOWN == "0" or not only_tests or not entries or not known:
        return None
    pairs = [(t, n) for t, ns in entries.items() for n in ns] if isinstance(entries, dict) else [(None, n) for n in entries]
    if not pairs or any(not known_in(n, t, known) for t, n in pairs):
        return None
    return "; ".join(known_said(n, known[n]) for n in sorted({n for _, n in pairs}))


def results_path(tip):
    """(Stage 337) The train's local gate's ctest results (gate_cache.py --results-out: what ran, what passed)."""
    return os.path.join(L.cache_dir(), f"train.results.{tip[:9]}.json")


def local_failures(logf, results):
    """(Stage 337) A local gate's failures: (entries, only_tests): its failed ctest entries (RESULTS), and whether
    ctest's was its only failed gate (the log's table: gate, seconds, ok or FAIL)."""
    rows = re.findall(r"^(\w+)\s+\d+\s+(ok|FAIL)\s*$", open(logf).read() if os.path.exists(logf) else "", re.M)
    failed_gates = {g for g, r in rows if r == "FAIL"}
    try:
        entries, _ = ci.results_failed([json.load(open(results))])
    except (OSError, ValueError):
        return set(), False
    names = {n for v in entries.values() for n in v}
    return names, bool(rows) and failed_gates == {"ctest"} and bool(names)


def local_forgiven(logf, tip, known=None):
    """(Stage 337) A local gate (the fast tier, or the full gate here) that failed only on main's known failures:
    what to say of them, logged; else None."""
    entries, only = local_failures(logf, results_path(tip))
    if not only:
        return None
    try:  # (Stage 1106) by tree: the local gate's are release's (core)
        by_tree, _ = ci.results_failed([json.load(open(results_path(tip)))])
    except (OSError, ValueError):
        by_tree = {"core": sorted(entries)}
    note = forgiven(by_tree or {"core": sorted(entries)}, only, known if known is not None else main_known())
    if note:
        log(f"{tip[:9]}: the local gate failed only on main's known failures, passed past them: {note}")
        FORGIVEN[tip] = note
    return note


FORGIVEN = {}  # (Stage 337) a train's tip: the known failures it was let past, said in its branches' outcomes


def local_env(**kw):
    """(Stage 409, docs/TDD_409_TRAIN_CPU_FREE.md) A train's own gate here runs beside CI's and every session's work:
    pace's CPU floor (data/pace.json, the quiet M3 Pro's seconds) is a note there, as on CI's runners (Stage 191), its
    steps still held. On 12-09 and 12-10 every flake a train noted was one (pace_heating_curve 43.4 lab s a CPU second
    under its 50.4 at 100x's cap, then over it run once more)."""
    return dict(os.environ, CHEM_PACE_CPU="off", **kw)


def fast_tier(scratch, tip):
    env = local_env(SLOTS_WAIT_MOST_S=os.environ.get("LAND_TRAIN_SLOTS_WAIT_S", "60"), LEVEL="commit", GATE_QUEUE="0", GATE_NICE="0", GATE_FAST_S=os.environ.get("GATE_FAST_S", "10"),
               GATE_TEST_BUDGET_S=os.environ.get("GATE_TEST_BUDGET_S", "30"), GATE_RESULTS_OUT=results_path(tip), GATE_LIMITS="1", GATE_RETRY="1")
    env.pop("GATE_QUEUE_HELD", None)
    logf = os.path.join(L.cache_dir(), f"train.gate.{tip[:9]}.log")  # (a train's own: the next's does not hide it)
    for f in glob.glob(os.path.join(L.cache_dir(), "train.gate.*.log")):  # (a week's kept)
        if os.path.getmtime(f) < time.time() - 7 * 86400:
            os.unlink(f)
    slots = [sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "run", "--slots",
             os.environ.get("JOBS", str(max(1, (os.cpu_count() or 2) // 2))), "--kind", "gate", "--name", "train", "--"]
    with open(logf, "w") as f:
        rc = subprocess.run(slots + ["./gates.sh"], cwd=scratch, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
    if rc not in (0, 75) and local_forgiven(logf, tip):
        return "ok", logf
    return "ok" if rc in (0, 75) else "fail", logf  # (75: no slots within a minute: left to CI's full gate)


# (Stage 307) a train gated here, on its tree already built, where that ends sooner than CI's run and within the
# five-minute rule (the user, 2026-12-08: "not reach a situation where the local queue is longer than the time it
# would take to run in parallel in the CI"). CI's finish from its measured parts (TDD 307): its build (where the
# game's code changed, else a cached one), its longest shard at its pace against this machine's, its jobs' start and
# verdict, the runs queued ahead of it.
LAND_HERE = os.environ.get("LAND_HERE", "1")
CI_BUILD_S = float(os.environ.get("LAND_CI_BUILD_S", "120"))
CI_BUILD_NATIVE_S = float(os.environ.get("LAND_CI_BUILD_NATIVE_S", "540"))
CI_SLOWDOWN = float(os.environ.get("LAND_CI_SLOWDOWN", "3"))
CI_TAIL_S = float(os.environ.get("LAND_CI_TAIL_S", "60"))
CI_QUEUE_RUN_S = float(os.environ.get("LAND_CI_QUEUE_RUN_S", "60"))


def ci_finish(est, native, queued):
    """(Stage 307) Seconds until CI's full gate on the train would end, from now: EST the run's estimate (gate_cache.py
    --estimate-out), NATIVE whether the train changes the game's code (CI builds it again), QUEUED the runs waiting."""
    return (queued * CI_QUEUE_RUN_S + (CI_BUILD_NATIVE_S if native else CI_BUILD_S)
            + CI_SLOWDOWN * est.get("ci_shard_s", 0.0) + CI_TAIL_S)


def choose(est, wait_s, ci_s, most_s):
    """(Stage 307) Where the train's full gate runs: ("here", why) where its wait for slots and its makespan here end
    before CI's run would and within MOST_S (LOCAL_MOST_S); else ("ci", why)."""
    here = wait_s + est["here_s"]
    said = (f"{est['entries']} entries: here {here:.0f} s (a wait of {wait_s:.0f} s, {est['here_s']:.0f} s run), "
            f"CI about {ci_s:.0f} s")
    if here <= most_s and here < ci_s:
        return "here", said
    return "ci", said + (f"; over {most_s:.0f} s here" if here > most_s else "")


def queued_runs():
    try:  # (Stage 626) through the shared reader
        return int(json.loads(ci.gh("api", f"repos/{ci.repo()}/actions/runs?status=queued&per_page=1"))["total_count"])
    except (ci.Offline, OSError, ValueError, KeyError):
        return 0


def jobs():
    return int(os.environ.get("JOBS", str(max(1, (os.cpu_count() or 2) // 2))))


def estimated(scratch, tip):
    """(Stage 307) The train's tree built (`make core`, under the slots; the local tier builds it anyway) and what CI's
    full gate would run on it estimated, nothing run (gate_cache.py --estimate-out): the estimate, or None."""
    logf = os.path.join(L.cache_dir(), f"train.here.{tip[:9]}.log")
    env = dict(os.environ, LEVEL="commit", LAB_SPARSE="3", GATE_QUEUE="0",
               GATE_LEAVE=os.path.join(scratch, "tools", "ci", "main_only.txt"))
    env.pop("GATE_QUEUE_HELD", None)
    out = os.path.join(L.cache_dir(), f"train.estimate.{tip[:9]}.json")
    with open(logf, "w") as f:
        if subprocess.run(["make", "core"], cwd=scratch, env=env, stdout=f, stderr=subprocess.STDOUT).returncode != 0:
            return None
        if subprocess.run([sys.executable, "-I", "tools/gate_cache.py", "ctest", "native/build-core", "--estimate-out",
                           out, "--cores", str(jobs()), "--shards", "8", "--ci-cores", "4"], cwd=scratch, env=env,
                          stdout=f, stderr=subprocess.STDOUT).returncode != 0:
            return None
    try:
        return json.load(open(out))
    except (OSError, ValueError):
        return None


def full_here(scratch, tip, est_s, most_s):
    """(Stage 307) CI's full gate run here: the commit gate with no fast tier's limit and no budget, main_only's left
    to main's gate, the Godot suite; its slots taken with its estimate and a bound of CI's finish (a wait that would
    pass it refused, at once or as it grows). ("ok" | "fail" | "refused", its log)."""
    env = local_env(LEVEL="commit", GATE_QUEUE="0", GATE_NICE="0", GATE_FAST_S="0", GATE_TEST_BUDGET_S="0",
               GATE_LEAVE=os.path.join(scratch, "tools", "ci", "main_only.txt"), GATE_RESULTS_OUT=results_path(tip), GATE_LIMITS="1", GATE_RETRY="1")
    for k in ("GATE_QUEUE_HELD", "SLOTS_WAIT_MOST_S"):
        env.pop(k, None)
    logf = os.path.join(L.cache_dir(), f"train.gate.{tip[:9]}.log")
    slots = [sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "run", "--slots", str(jobs()), "--kind",
             "gate", "--name", "train-here", "--estimate", f"{est_s:.0f}", "--most", f"{most_s:.0f}", "--"]
    with open(logf, "w") as f:
        rc = subprocess.run(slots + ["./gates.sh"], cwd=scratch, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
    if rc not in (0, 75) and local_forgiven(logf, tip):
        return "ok", logf
    return ("ok" if rc == 0 else "refused" if rc == 75 else "fail"), logf


def gate_here(scratch, tip, entries):
    """(Stage 307) The train gated here where that is sooner (choose): (local, state, where) as gates gives it, or None
    for CI's gate. A run CI already passed on the same tree is CI's; a wait for slots that grew past CI's finish goes
    to CI."""
    if passed_before(tip, entries):
        return None
    est = estimated(scratch, tip)
    if est is None:
        log("here: no estimate (the build or its plan failed): to CI")
        return None
    native = bool(L.out("diff", "--name-only", f"{L.MAIN}...{tip}", "--", "native").strip())
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import slots
    where, why = choose(est, slots.wait_now(jobs()), ci_finish(est, native, queued_runs()), slots.MOST_S)
    log(f"{where}: {why}")
    if where != "here":
        return None
    result, logf = full_here(scratch, tip, est["here_s"], min(slots.MOST_S, ci_finish(est, native, 0)))
    if result == "refused":
        log("here: the wait for slots grew past CI's finish: to CI")
        return None
    log(f"here: {result} ({logf})")
    return result, ("ok" if result == "ok" else "failed"), f"this Mac ({est['entries']} entries): {logf}"


def passed_before(tip, entries, diff=None, state=None):
    """(Stage 276) A merge whose run passed and whose tree is TIP's but for the versions' and sign-offs' lines: a
    pre-land's merge of a train of one, most often. Its commit, or None."""
    diff = diff or (lambda a, b: L.out("diff", "--name-only", a, b).split())
    state = state or (lambda sha: L.ci_state(sha)[0])
    for e in entries:
        for sha in reversed(L.load_state(e["branch"]).get("ci_shas", [])):
            if L.git("cat-file", "-e", sha, check=False).returncode != 0:
                continue
            changed = diff(sha, tip)
            if all(f in VERSION_FILES or L.SIGN_OFF_ONLY.match(f) for f in changed) and state(sha) == "ok":
                return sha
    return None


def ci_gate(tip, entries, stop=None, ref=None):
    """CI's full gate on TIP (pushed to land/train), or a passed run on the same tree: (state, url). (Stage 306) STOP()
    true ends the wait: ("stopped", url), the run left to the caller. (Stage 309) REF: a stacked train's branch."""
    ref = ref or TRAIN_REF
    if L.LAND_CI == "0" or not L.git("remote", check=False).stdout.strip():
        return "ok", "(LAND_CI=0: the local fast tier alone)"
    before = passed_before(tip, entries)
    if before:
        state, url = L.ci_state(before)
        log(f"CI's full gate passed on {before[:9]}, the same tree but the versions: not run again")
        return state, url
    # (no wait for CI's queue: the train is the run every land waits for, and GitHub queues it as it would later)
    if early_on(tip, ref):  # (Stage 397) pushed while its points were checked: that run; (Stage 1010) or at once, moved
        log(f"{tip[:9]} on {EARLY[tip]} since its points' check: CI's full gate runs on it")
    else:
        if stop and stop():  # (Stage 1076) main moved past it while its records were made: not pushed
            return "stopped", ""
        r = L.git("push", "-q", "--force", "origin", f"{tip}:refs/heads/{ref}", check=False)
        if r.returncode != 0:
            return "offline", r.stderr.strip()[-200:]
        log(f"{tip[:9]} pushed to {ref}: CI's full gate runs on it")
    start = time.time()
    end, said, misses, looked = start + WAIT_S, "", 0, 0.0
    unread, done_seen, done_at, jobs_looked, past = 0, None, start, 0.0, False
    asked_again = None
    while True:
        state, url = L.ci_state(tip)
        misses = misses + 1 if state == "offline" else 0
        if state == "cancelled" and run_of(url):  # (Stage 1311) no verdict: the same run once more, here and now
            if asked_again is None and not (stop and stop()) and cancelled_again(
                    tip, url, EARLY.get(tip) or ref, [e["branch"] for e in entries]):
                asked_again = time.time()
            if asked_again is not None and time.time() - asked_again < RERUN_LEAVE_S:  # (cancelled still, until GitHub shows it)
                time.sleep(L.CI_POLL_S)
                continue
        if state == "failed" and run_of(url):
            note = ci_forgiven(tip, url)
            if note:
                return "ok", url
            # (Stage 632) its failures not read (GitHub did not answer): read again before the train is failed, as a
            # run that failed only on main's known failures is the train's pass
            if tip in UNREAD and unread < FORGIVE_TRIES:
                unread += 1
                time.sleep(L.CI_POLL_S)
                continue
        # (Stage 632) still queued or running at the wait's end: waited for while its jobs keep finishing, up to
        # CI_HARD_S; past that its branches go back to the queue (settle: "timeout"), never failed
        if state in ("running", "queued") and time.time() >= end:
            now = time.time()
            if run_of(url) and now - jobs_looked >= JOBS_LOOK_S:
                jobs_looked = now
                done = jobs_done(run_of(url))
                if done is not None and done != done_seen:
                    done_seen, done_at = done, now
            if now - start < CI_HARD_S and now - done_at < CI_STALL_S:
                if not past:
                    log(f"CI's full gate on {tip[:9]}: {state} past {WAIT_S / 60:.0f} min, its jobs finishing "
                        f"({done_seen} done): waited for (at most {CI_HARD_S / 3600:.1f} h) {url}")
                    past = True
                if stop and stop():
                    return "stopped", url
                time.sleep(L.CI_POLL_S)
                continue
            log(f"CI's full gate on {tip[:9]}: {state} after {(now - start) / 60:.0f} min"
                + (f", no job finished in {CI_STALL_S / 60:.0f} min" if now - start < CI_HARD_S else "")
                + f": its branches queued again as they were {url}")
            return "timeout", url
        if state in ("ok", "failed", "cancelled") or misses >= L.CI_MISSES or time.time() >= end:
            if state in ("ok", "failed"):
                note_cost(tip, url)
            return state, url
        if stop and stop():
            return "stopped", url
        if state != said:
            log(f"CI's full gate on {tip[:9]}: {state} {url}")
            said = state
        # (Stage 499) its build failed while its shards run: its verdict is known, they are not waited for
        # (Stage 1311) or "queued": GitHub says so of a run whose jobs run while another of them waits for a runner
        if state in ("running", "queued") and run_of(url) and LAND_BUILD_ENDS != "0" and time.time() - looked >= BUILD_LOOK_S:
            looked = time.time()
            early_ended(tip, url)  # (Stage 1012)
            job = build_failed(run_of(url))
            if job:
                log(f"the train {tip[:9]}: {job} failed: its run ended, no shard waited for")
                end_run(url)
                note_cost(tip, url)
                return "failed", url
        time.sleep(L.CI_POLL_S)


LAND_BUILD_ENDS = os.environ.get("LAND_BUILD_ENDS", "1")  # (Stage 499; 0: a train's run runs to its end)
BUILD_LOOK_S = 60.0  # (Stage 499) a running train's jobs asked no sooner (one question of GitHub's a look)


def jobs_done(run, lookup=None):
    """(Stage 632) How many of RUN's jobs have finished (its latest attempt's); None where GitHub does not answer."""
    try:
        r = os.environ.get("GITHUB_REPOSITORY") or (ci.repo() if not lookup else "o/r")
        got = (lookup or (lambda p: json.loads(ci.gh("api", p))))(f"repos/{r}/actions/runs/{run}/jobs?filter=latest&per_page=100")
    except (ci.Offline, OSError, ValueError, KeyError):
        return None
    return sum(1 for j in got.get("jobs", []) if j.get("status") == "completed")


def build_failed(run, lookup=None):
    """(Stage 499) The name of RUN's build or Godot job that failed, the run still going; None where none did, where it
    failed making its runner ready (Stage 415: run once more at the run's end), or where GitHub does not answer. A
    shard that failed ends nothing: its entry may be main's known failure, and the others' results name the culprit."""
    try:
        r = os.environ.get("GITHUB_REPOSITORY") or (ci.repo() if not lookup else "o/r")
        got = (lookup or (lambda p: json.loads(ci.gh("api", p))))(f"repos/{r}/actions/runs/{run}/jobs?filter=latest&per_page=100")
    except (ci.Offline, OSError, ValueError, KeyError):
        return None
    for j in got.get("jobs", []):
        if j.get("conclusion") not in ("failure", "timed_out") or ci.job_kind_of(j.get("name") or "") not in BUILD_JOBS:
            continue
        steps = [s.get("name") or "" for s in j.get("steps", []) if s.get("conclusion") in ("failure", "timed_out")]
        if steps and not all(ci.SETUP_STEPS.match(s) for s in steps):
            return j["name"]
    return None


def end_run(url, cancel=None, lookup=None, most=180.0, poll_s=10.0):
    """(Stage 499) URL's run cancelled, and its end waited for (MOST seconds): its failures and its logs are read whole
    only once it has ended. Whether it ended."""
    (cancel or cancel_run)(url)
    end = time.time() + most
    while True:
        try:
            r = os.environ.get("GITHUB_REPOSITORY") or (ci.repo() if not lookup else "o/r")
            got = (lookup or (lambda p: json.loads(ci.gh("api", p))))(f"repos/{r}/actions/runs/{run_of(url)}")
            if got.get("status") == "completed":
                return True
        except (ci.Offline, OSError, ValueError, KeyError):
            pass
        if time.time() >= end:
            return False
        time.sleep(poll_s)


def costs_path():
    return os.path.join(L.cache_dir(), "train_costs.jsonl")


def note_cost(tip, url, cost_of=None):
    """(Stage 348) The train's CI run's cost (ci.run_cost: its wall minutes, those it waited for runners, its
    runner-minutes, its shards), logged and kept in land/train_costs.jsonl for make land-status. Never in the way."""
    run = run_of(url)
    if not run:
        return None
    try:
        cost = (cost_of or ci.run_cost_of)(run)
    except Exception as e:  # (a report: whatever it meets, the train goes on)
        log(f"{tip[:9]}: CI's cost not read ({e})")
        return None
    log(f"the train {tip[:9]} on CI: {ci.cost_said(cost)}")
    try:
        with open(costs_path(), "a") as f:
            f.write(json.dumps(dict(cost, tip=tip, noted=int(time.time()))) + "\n")
    except OSError:
        pass
    return cost


TIMEOUTS_AGAIN_H = 24  # (Stage 632) a second train timed out within it: the inbox told


def timed_out(tip, names, url, now=None, ask=None):
    """(Stage 632) A train whose CI gave no verdict in time, noted (land/timeouts.json); a second within
    TIMEOUTS_AGAIN_H asks the inbox (a question: the runners or the limits). Whether it asked."""
    now = now or time.time()
    path = os.path.join(L.cache_dir(), "timeouts.json")
    try:
        with open(path) as f:
            seen = [t for t in json.load(f) if now - t.get("at", 0) < TIMEOUTS_AGAIN_H * 3600]
    except (OSError, ValueError):
        seen = []
    seen.append({"at": now, "tip": tip, "names": names, "url": url})
    try:
        with open(path + ".tmp", "w") as f:
            json.dump(seen, f)
        os.replace(path + ".tmp", path)
    except OSError:
        pass
    if len(seen) < 2 or L.MAIN != "main" or os.environ.get("GITHUB_ACTIONS"):
        return False
    try:
        if ask is None:
            import inbox
            ask = inbox.ask
        _, primary = L.worktrees()
        ask(f"the conductor: {len(seen)} trains in {TIMEOUTS_AGAIN_H} h had no verdict from CI in time and were queued "
            f"again (the last {tip[:9]}: {', '.join(names)}; {url})", kind="question", cwd=primary,
            question="Runners short, or LAND_CI_WAIT_S / LAND_CI_HARD_S too tight? (land/timeouts.json, train.log)")
        return True
    except (ImportError, OSError, ValueError, RuntimeError) as e:
        log(f"the inbox not asked of the timeouts ({e})")
        return False


def ci_forgiven(tip, url, failures=None, known=None):
    """(Stage 337) CI's failed run on TIP that failed only on main's known failures: what to say of them, logged;
    else None."""
    try:
        got = (failures or ci.run_failures)(run_of(url))
    except (ci.Offline, OSError, ValueError, KeyError) as e:
        log(f"{tip[:9]}: CI's failures not read ({e})")
        UNREAD.add(tip)
        return None
    UNREAD.discard(tip)
    note = forgiven(got.get("entries", {}), got.get("only_tests"), known if known is not None else main_known())  # (Stage 1106: by tree)
    if note:
        log(f"{tip[:9]}: CI's full gate failed only on main's known failures, passed past them: {note}")
        FORGIVEN[tip] = note
    return note


# (Stage 1067; Watch, 2026-12-23 20:58: train 01533319c, its verdict "failed" at a failed job's first sight (Stage 499),
# was bisected and made again without 780 at 20:43; its CI run 51428736552 went on, 15 jobs, while game-2's train had
# jobs waiting for runners) a failed train's run is cancelled once the train is made again without its culprit or halved:
# nothing reads it after (the new tip's run is its own). LAND_FAILED_RUN_ENDS=0: left to run out, as before
FAILED_RUN_ENDS = os.environ.get("LAND_FAILED_RUN_ENDS", "1")


def failed_run_ends(tip, url, local, cancel=None):
    """(Stage 1067) The failed train TIP's CI run (URL) cancelled where CI judged it (LOCAL ok): True where asked."""
    if FAILED_RUN_ENDS == "0" or local != "ok" or not run_of(url):
        return False
    (cancel or cancel_run)(url)
    log(f"the train {tip[:9]}: made again: its run {run_of(url)} cancelled, its runners freed (Stage 1067)")
    return True


# (Stage 1076; Watch, 2026-12-23 21:55) a train whose verdict main has already moved past is made again at once, not
# after its CI run: 87b195dad was made on b89d817fb at 20:43, main took records it shares at 20:50 (1025, 1024, 1016,
# 992), its records were made until 21:12, then pushed; CI passed at 21:50 (37 min, 227 runner-minutes) and settle made
# it again ("main and the train both changed bench/verify/battery..."). The same test (carried_over) is asked before
# the push and while CI runs, each time main moves; where it would send the train back, its run is ended there and
# then. LAND_MOVED_ENDS=0: settled at CI's end, as before
MOVED_ENDS = os.environ.get("LAND_MOVED_ENDS", "1")
MOVED_SEEN = {}  # tip -> {main's tip looked at: why or None}
MOVED_WHY = {}   # tip -> why main moved past it (gates' "moved" verdict)


def doomed(which, tip, main_tip, carried, now_of=None, over=None, gone_of=None):
    """(Stage 1076) Why a train (TIP made on MAIN_TIP, CARRIED, lane WHICH) would be made again at its settling over
    main as it is now (carried_over's test), or None: main not moved, its verdict carries over, its branches landed
    meanwhile (settled as they are), or it cannot be told. Asked once a main tip."""
    if MOVED_ENDS == "0" or not main_tip:
        return None
    try:
        now = (now_of or (lambda: L.out("rev-parse", L.MAIN)))()
    except Exception:
        return None
    if not now or now == main_tip:
        return None
    seen = MOVED_SEEN.setdefault(tip, {})
    if now in seen:
        return seen[now]
    why = None
    try:
        if (gone_of or landed_meanwhile)(tip, carried, now) is None:
            kept = RECHECK.get(tip)  # (carried_over writes RECHECK: settle asks again and writes its own)
            holds, said = (over or carried_over)(which, tip, main_tip, now)
            if kept is None:
                RECHECK.pop(tip, None)
            else:
                RECHECK[tip] = kept
            why = None if holds else said
    except Exception:
        why = None
    seen[now] = why
    return why


# (Stage 1108; Watch, 2026-12-24 02:56) the stacked train e96250876 (1066, 944, 880, 978) was gated on cebfd40d3, the
# train below it, which had landed; 800 then landed on the game-2 lane (e253081c5), and the two together left some 100
# records to make again: its run could pass only for a tip that could not land as it was. Stage 1076's check was given
# to the lane's first train alone. A stacked one asks it too, once the train below is in main (main at it or past it):
# main moved past that, it ends before CI's verdict and its branches are made again. LAND_STACKED_MOVED=0: as before
STACKED_MOVED = os.environ.get("LAND_STACKED_MOVED", "1")


def stacked_doomed(which, tip, base, carried, now_of=None, ancestor=None, doomed_of=None):
    """(Stage 1108) doomed for a stacked train (TIP made on the train BASE): None until BASE is in main, and while main
    is at it; then doomed's answer over main as it is."""
    if STACKED_MOVED == "0" or not base:
        return None
    try:
        now = (now_of or (lambda: L.out("rev-parse", L.MAIN)))()
    except Exception:
        return None
    if not now or now == base:
        return None
    ancestor = ancestor or (lambda a, b: L.git("merge-base", "--is-ancestor", a, b, check=False).returncode == 0)
    if not ancestor(base, now):  # (the train below not landed, or landed as another commit: settled as before)
        return None
    return (doomed_of or doomed)(which, tip, base, carried)


# (Stage 1150, docs/TDD_1150_MOVED_FAILED.md; Watch, 2026-12-24 08:50) a train main moved past whose early run had
# already failed entries no record explains (Stage 1089's EARLY_FATAL) has failed: 692's train at 08:47 failed
# chemsim_run, lab_tests.record.1 and lab_tests.table_set.2 (nine jobs red), main moved at 08:49, and moved_ends kept and
# protected its set as "the set CI passed before main moved", 692 alone again, 1143 (main's mend) and 911 behind it. It
# is settled as failed now (its culprit found as any failed train's), not kept nor protected. And a set kept with
# nothing known (no pass, no failure) is protected once, not at each remake: Stage 1148 makes each protection dearer.
# LAND_MOVED_FAILED=0: kept and protected each time, as before
MOVED_FAILED = os.environ.get("LAND_MOVED_FAILED", "1")
MOVED_PROTECTED = set()  # (lane, the set): protected once by moved_ends


def moved_fatal(tip):
    """(Stage 1150) The entries TIP's early run failed that no record explains (EARLY_FATAL): [] where none or off."""
    return [] if MOVED_FAILED == "0" else list(EARLY_FATAL.get(tip) or ())


# (Stage 1217, docs/TDD_1217_STACKED_GUARDED.md; Watch, 2026-12-24 16:16) a train gated stacked is settled only after the one
# below it has landed: from then on it is its lane's train, and made again it is kept and guarded as any. LAND_STACKED_KEPT=0: not
STACKED_KEPT = os.environ.get("LAND_STACKED_KEPT", "1")


def set_kept(ref):
    """(Stage 1217) Whether a train of REF, passed by main, has its set kept for its lane and guarded (Stages 887, 892)."""
    return STACKED_KEPT != "0" or not lane_of_ref(ref)[1]


def moved_ends(tip, why, url, ref, names, main_tip, cancel=None, keep=None, prove=None):
    """(Stage 1076) A train main moved past: its run cancelled, its branches queued again (the lane's next train), its
    set kept as settle keeps it. (Stage 1150) Protected once per set, not at each remake."""
    if run_of(url):
        (cancel or cancel_run)(url)
    log(f"the train {tip[:9]}: main moved past it before CI's verdict ({why}): "
        + (f"its run {run_of(url)} cancelled, " if run_of(url) else "not pushed, ")
        + "made again on it (Stage 1076)")
    lane_name = lane_of_ref(ref)[0]
    if set_kept(ref):
        try:
            key = (lane_name, tuple(sorted(names)))
            if MOVED_FAILED == "0" or key not in MOVED_PROTECTED:
                MOVED_PROTECTED.add(key)
                (keep or protect)(lane_name, names, tip, main_tip)
            else:
                log(f"the train {tip[:9]}: its set protected once already, with no verdict: not again (Stage 1150)")
            (prove or proven_kept)(lane_name, names)
        except OSError as e:
            log(f"the train {tip[:9]}: its set not kept ({e})")


@beside
def self_test_1217():
    """(Stage 1217) A stacked train main moved past has its set kept and guarded, as one that was not; off: it has not."""
    saved, real_log = globals()["STACKED_KEPT"], globals()["log"]
    before, kept = set(MOVED_PROTECTED), []
    keep = lambda lane, names, tip, main: kept.append(("guarded", lane, tuple(names)))
    prove = lambda lane, names: kept.append(("kept", lane, tuple(names)))
    both = [("guarded", "game", ("stage-7",)), ("kept", "game", ("stage-7",))]
    try:
        globals()["log"] = lambda *a, **k: None
        for on, n, want in (("1", 1, both), ("1", 0, both), ("0", 1, []), ("0", 0, both)):
            globals()["STACKED_KEPT"] = on
            MOVED_PROTECTED.clear()
            kept.clear()
            moved_ends("T", "main moved", "", train_ref(n, "game"), ["stage-7"], "M", keep=keep, prove=prove)
            assert kept == want, (on, n, kept)
        import inspect
        assert "if set_kept(ref):" in inspect.getsource(settle), "a passed train's too"
    finally:
        globals().update(STACKED_KEPT=saved, log=real_log)
        MOVED_PROTECTED.clear()
        MOVED_PROTECTED.update(before)


@beside
def self_test_1150():
    """(Stage 1150) An early run's fatal entries make a moved train failed; a set kept with nothing known is protected
    once; off: as before."""
    saved_f, saved_p = dict(EARLY_FATAL), set(MOVED_PROTECTED)
    real_log = globals()["log"]
    globals()["log"] = lambda *_: None
    try:
        EARLY_FATAL["T"] = ["chemsim_run"]
        assert moved_fatal("T") == ["chemsim_run"] and moved_fatal("U") == []
        kept, proved = [], []
        keep = lambda *a: kept.append(a)
        prove = lambda *a: proved.append(a)
        for t in ("T1", "T2"):
            moved_ends(t, "main moved", "", train_ref(0, "game"), ["stage-1", "stage-2"], "M", keep=keep, prove=prove)
        assert len(kept) == 1 and len(proved) == 2, (kept, proved)
        global MOVED_FAILED
        saved, MOVED_FAILED = MOVED_FAILED, "0"
        try:
            assert moved_fatal("T") == []
            moved_ends("T3", "main moved", "", train_ref(0, "game"), ["stage-1", "stage-2"], "M", keep=keep, prove=prove)
            assert len(kept) == 2
        finally:
            MOVED_FAILED = saved
    finally:
        globals()["log"] = real_log
        EARLY_FATAL.clear()
        EARLY_FATAL.update(saved_f)
        MOVED_PROTECTED.clear()
        MOVED_PROTECTED.update(saved_p)


def cancel_run(url):
    run = run_of(url)
    if run:
        subprocess.run(["gh", "run", "cancel", str(run)], cwd=ROOT, capture_output=True)


# (Stage 397) a train's tip pushed to its branch before its points were checked: {tip: ref}. The check (points_once: a
# build, then alum's parts, 110-561 s, every one of nine held from 12-09 on) ran before CI's run was pushed; CI's run
# now starts beside it. A tip that held is gated by that run; one that moved is pushed again (preland.yml cancels the
# run in progress on a ref), or its run cancelled (cancel_early) where nothing is pushed after it
EARLY = {}
LAND_EARLY = os.environ.get("LAND_EARLY", "1")


def push_early(tip, entries, ref):
    """(Stage 397) TIP pushed to REF before its points are checked: True where pushed (EARLY); not where CI is not
    asked (LAND_CI=0, no remote, LAND_EARLY=0) or a passed run on the same tree will be taken."""
    if LAND_EARLY == "0" or L.LAND_CI == "0" or not L.git("remote", check=False).stdout.strip():
        return False
    if passed_before(tip, entries):
        return False
    r = L.git("push", "-q", "--force", "origin", f"{tip}:refs/heads/{ref}", check=False)
    if r.returncode != 0:
        log(f"{tip[:9]}: not pushed early ({r.stderr.strip()[-120:]}): pushed once gated")
        return False
    EARLY[tip] = ref
    log(f"{tip[:9]} pushed to {ref} while its points are checked: CI's full gate runs on it")
    return True


def cancel_early(tip, state_of=None, cancel=None, tries=6, wait_s=5.0):
    """(Stage 397) The run of TIP pushed early, cancelled once GitHub shows it (a minute at most)."""
    state_of, cancel = state_of or L.ci_state, cancel or cancel_run
    for _ in range(tries):
        state, url = state_of(tip)
        if run_of(url):
            if state not in ("ok", "failed", "cancelled"):
                cancel(url)
            return url
        time.sleep(wait_s)
    return None


def gates(scratch, tip, entries, local_tier=None, ci=None, cancel=None, here=None, ref=None, halt=None, moved=None):
    """(Stage 306) The train's local fast tier and CI's full gate side by side, not one after the other (the local
    tier took some two minutes a train before CI's run was pushed): (local, state, url). A local failure cancels CI's
    run (at most its build spent) and is the train's verdict: ("fail", "failed", its log). (Stage 307) First, the
    full gate here where that is sooner (HERE, gate_here): its verdict, CI not asked."""
    # (Stage 309) a stacked train is gated on CI alone: never a full gate here beside the first's
    if L.LAND_CI != "0" and LAND_HERE != "0" and (ref or TRAIN_REF) == TRAIN_REF:
        verdict = (here or gate_here)(scratch, tip, entries)
        if verdict is not None:
            if EARLY.pop(tip, None):  # (Stage 397) gated here: CI's early run not wanted
                cancel_early(tip, cancel=cancel)
            return verdict
    if local_tier is None and kind_of(lane_of_ref(ref)[0]) == "tools":  # (Stage 375) its scratch has no build: CI alone
        local_tier = lambda scratch, tip: ("ok", "(the tooling lane: CI's gate alone)")
    local_tier, ci, cancel = local_tier or fast_tier, ci or ci_gate, cancel or cancel_run
    box = {}

    def run_local():
        try:
            box["local"] = local_tier(scratch, tip)
        except Exception as e:  # (a tier that cannot run is a failed one, said)
            box["local"] = ("fail", f"the local tier: {e}")
    t = threading.Thread(target=run_local, daemon=True)
    t.start()
    # (Stage 309) HALT set: the train this one is stacked on did not land: CI's wait ends ("stopped"); (Stage 1035) so
    # does a train whose every branch was taken out: nothing is left for it to land
    names = [e["branch"] for e in entries if isinstance(e, dict) and e.get("branch")]

    def gone():  # (Stage 1076) main moved past the train: why, kept for the verdict
        if moved and "moved" not in box:
            why = moved()
            if why:
                box["moved"] = why
        return "moved" in box
    stop = lambda: ("local" in box and box["local"][0] != "ok") or bool(halt and halt.is_set()) or bool(
        names and (carried_out(names) if OUT_ENDS != "0" else len(carried_out(names)) == len(names))) or gone()
    state, url = ci(tip, entries, stop=stop, ref=ref) if ref else ci(tip, entries, stop=stop)
    if state == "stopped" and "moved" in box:
        MOVED_WHY[tip] = box["moved"]
        if "local" not in box:  # (its local tier not waited for: the train is made again whatever it says)
            return "ok", "moved", url
        state = "moved"
    t.join()
    local, logf = box["local"]
    if local != "ok":
        if state not in ("ok", "failed", "cancelled"):
            # (Stage 1311) said: a stacked train is settled only after the train below it, and its log told nothing till then
            log(f"the train {tip[:9]}: failed here ({logf}): its CI run cancelled {url}")
            cancel(url)
        return local, "failed", logf
    return local, state, url


def run_of(url):
    m = re.search(r"/runs/(\d+)", url or "")
    return m.group(1) if m else ""


def rerun_failed(url):
    """A train whose run failed on its runners alone (infra_failed): its failed jobs once more."""
    run = run_of(url)
    if not run:
        return False
    return subprocess.run(["gh", "run", "rerun", str(run), "--failed"], cwd=ROOT, capture_output=True).returncode == 0


def run_again(url):
    """(Stage 1311) URL's run once more, whole: True where GitHub took it."""
    return subprocess.run(["gh", "run", "rerun", str(run_of(url))], cwd=ROOT, capture_output=True).returncode == 0


CANCELLED_AGAIN = set()  # (Stage 1311) the tips whose cancelled run was run once more: never twice


def cancelled_again(tip, url, ref, names, again=None, heads=None, out_of=None):
    """(Stage 1311, docs/TDD_1311_CANCELLED_IS_NO_VERDICT.md) TIP's run, cancelled from outside, run once more: True where
    asked. Not twice; not where a branch of the train was taken out (Stage 1035: made again without it); not where REF has
    another tip (that push cancelled it, preland.yml's concurrency, and a re-run would cancel the newer run in turn)."""
    if tip in CANCELLED_AGAIN or (out_of or carried_out)(names):
        return False
    if (heads or remote_heads)([ref]).get(ref) != tip:
        return False
    CANCELLED_AGAIN.add(tip)
    if not (again or run_again)(url):
        return False
    log(f"the train {tip[:9]}: its run was cancelled, not by the conductor: no verdict, run once more {url}")
    return True


def infra_failed(url):
    """(Stage 415) The train's CI run failed on its runners alone: no entry failed, every failed job failed making its
    runner ready (ci.run_failures' "infra"). False where it cannot be read."""
    if not run_of(url):
        return False
    try:
        return bool(ci.run_failures(run_of(url), cache=False).get("infra"))
    except (ci.Offline, OSError, ValueError, KeyError):
        return False


RERUN_LEAVE_S = 180  # (Stage 415) how long a run re-run may still read as failed before GitHub shows it again under way
RERUNS = set()       # (Stage 415) the tips whose run was re-run once: never twice


def rerun_wait(tip, url, rerun=None, state_of=None, poll_s=None, leave_s=RERUN_LEAVE_S, wait_s=None):
    """(Stage 415) TIP's run re-run (its failed jobs) and waited for, the train kept as it is: (state, url). Until
    Stage 415 a train of one re-ran them and returned; the conductor then made the same train again, a new commit,
    whose push to land/train cancelled the re-run (preland.yml's concurrency), and every entry ran again: 12-10's four
    trains lost to apt's mirror. None where the re-run could not be asked."""
    if tip in RERUNS or not (rerun or rerun_failed)(url):
        return None
    RERUNS.add(tip)
    try:  # (the first attempt's failures, kept by ci.run_failures once read: the re-run's are read afresh)
        os.remove(os.path.join(ci.failures_dir(), f"{run_of(url)}.json"))
    except OSError:
        pass
    state_of = state_of or L.ci_state
    poll_s = L.CI_POLL_S if poll_s is None else poll_s
    start = time.time()
    end = start + (WAIT_S if wait_s is None else wait_s)
    left = False
    while True:
        state, now_url = state_of(tip)
        left = left or state in ("running", "queued")
        # (the old attempt's verdict until GitHub has the re-run under way; past LEAVE_S it is the new one's)
        if left or time.time() - start >= leave_s:
            if state in ("ok", "failed", "cancelled") or time.time() >= end:
                return state, now_url or url
        if poll_s:
            time.sleep(poll_s)


# ------------------------------------------------------------------------------------------------ landed

def remote_heads(branches):
    """(Stage 355) Each branch's tip on origin, as ls-remote says ({branch: sha}; a branch not there: absent)."""
    if not branches:
        return {}
    r = L.git("ls-remote", "origin", *[f"refs/heads/{b}" for b in branches], check=False)
    got = {}
    for line in r.stdout.splitlines():
        sha, _, name = line.partition("\t")
        if name.startswith("refs/heads/"):
            got[name[len("refs/heads/"):]] = sha.strip()
    return got


def held_back(carried, heads, contains):
    """(Stage 355) The branches whose push would not move them forward: their remote moved on since the train took
    them (pushed again, or queued again at a newer tip), so their merge does not contain it. They are left out of the
    push and main lands with the rest; what each had when the train took it is in main. HEADS {branch: remote sha},
    CONTAINS(ancestor, commit) -> bool."""
    out = []
    for e, c in carried:
        r = heads.get(e["branch"])
        if r and r != e["tip"] and not contains(r, c):
            out.append(e["branch"])
    return out


def contains_commit(a, c):
    """(Stage 355) Whether commit C has A in its history (A fetched first where it is not here)."""
    if L.git("cat-file", "-e", f"{a}^{{commit}}", check=False).returncode != 0:
        L.git("fetch", "-q", "origin", a, check=False)
    return L.git("merge-base", "--is-ancestor", a, c, check=False).returncode == 0


def land_train(tip, main_tip, carried, moved=None, ref=None, held=None):
    """Main and every branch at its merge, at once; the main checkout brought to TIP, and each branch's worktree to
    its merge (Stage 292: MOVED, {branch: what land.advance did}). (Stage 355) A branch whose remote moved on since
    the train took it is left out of the push (HELD, a list, says which), each other branch leased at its remote tip:
    one session's push no longer refuses main and every other branch after CI passed."""
    # (a dry run's branches stay here: pushed, each would start a commit gate of its own)
    remote = bool(L.git("remote", check=False).stdout.strip())
    heads = remote_heads([e["branch"] for e, _ in carried]) if remote and not DRY else {}
    back = held_back(carried, heads, contains_commit) if heads else []
    if held is not None:
        held.extend(back)
    pushed = [(e, c) for e, c in carried if e["branch"] not in back]
    refs = [f"{tip}:refs/heads/{L.MAIN}"] + ([] if DRY else [f"{c}:refs/heads/{e['branch']}" for e, c in pushed])
    leases = [f"--force-with-lease={L.MAIN}:{main_tip}"] + [f"--force-with-lease=refs/heads/{e['branch']}:{heads.get(e['branch'], '')}"
                                                           for e, _ in pushed if not DRY]
    if remote:
        r = L.git("push", "-q", "--atomic", *leases, "origin", *refs, check=False)
        if r.returncode != 0:
            return f"the push was refused: {r.stderr.strip()[-300:]}"
        L.git("push", "-q", "origin", f":refs/heads/{ref or TRAIN_REF}", check=False)
    _, primary = L.worktrees()
    if L.MAIN == "main":
        if L.out("rev-parse", "--abbrev-ref", "HEAD", cwd=primary) != "main":
            return f"{primary} is not on main: main pushed, the checkout not moved"
        r = L.git("merge", "--ff-only", "-q", tip, cwd=primary, check=False)
        if r.returncode != 0:
            return f"the main checkout not brought to {tip[:9]}: {r.stderr.strip()[-200:]}"
    else:
        L.git("update-ref", f"refs/heads/{L.MAIN}", tip, main_tip, check=False)
    trees, _ = L.worktrees()
    for e, c in carried:  # (the branch here, and its worktree's files with it, where it has not moved on)
        did = L.advance(e["branch"], c, e["tip"], trees)
        if moved is not None:
            moved[e["branch"]] = did
    return ""


# ------------------------------------------------------------------------------------------------ the conductor

# (Stage 337) A failed train's culprit found, not halved: the entries it failed on (new to main) run here on the
# train's tree after each branch's merge, bisected: the first merge they fail on is that branch's; it leaves the queue
# with what failed, and the rest are made a train again at once (one CI round, its unchanged entries cached, instead
# of a round a halving). Where they do not fail here (Linux's alone, a flake), or the search would pass
# LAND_CULPRIT_MOST_S, or more than entries failed (a build, the Godot suite), the train is halved as before.
LAND_CULPRIT = os.environ.get("LAND_CULPRIT", "1")
CULPRIT_MOST_S = float(os.environ.get("LAND_CULPRIT_MOST_S", "900"))


def train_failures(tip, local, url):
    """(Stage 337) What a failed train failed on: (entries, only_tests), from its local gate's results and log (the
    fast tier, or the full gate here: "this Mac (...): LOG") or CI's run."""
    if local != "ok":
        logf = url.rsplit(": ", 1)[-1] if url.startswith("this Mac") else url
        return local_failures(logf, results_path(tip))
    if not run_of(url):
        return set(), False
    got = ci.run_failures(run_of(url))
    return {n for v in got.get("entries", {}).values() for n in v}, bool(got.get("only_tests"))


def prefixes(main_tip, tip, carried):
    """(Stage 337) The train's tip after each branch's merge, in CARRIED's order: its first-parent "Merge Stage N"
    commits (None where one is not found). (Stage 367) The last merge's is the tip where only the train's own
    commits ("The train: ...", its points made again once) follow it."""
    by, top = {}, None
    for k, line in enumerate(L.out("log", "--first-parent", "--format=%H %s", f"{main_tip}..{tip}").splitlines()):
        sha, _, subject = line.partition(" ")
        if subject.startswith(TRAIN_SUBJECT) and (k == 0 or top):
            top = top or sha
            continue
        m = re.match(r"Merge Stage (\d+)", subject)
        if m:
            by.setdefault(m.group(1), top or sha)
        top = None
    return [by.get(str(e["stage"])) for e, _ in carried]


def present(entries, listing):
    """(Stage 366) Which of ENTRIES a build has, from its `ctest -N` LISTING ("  Test #586: name" lines): a case a
    later branch adds (an entry is its file's n-th case) is not in an earlier merge's build, so it cannot fail there."""
    have = set(re.findall(r"^\s*Test\s+#\d+:\s+(\S+)\s*$", listing, re.M))
    return [n for n in entries if n in have]


def probe(scratch, commit, entries):
    """(Stage 337) ENTRIES run on COMMIT, built in SCRATCH (the train's tree, built already: what differs is built
    again), as CI's full gate runs them (every sample): ("pass" | "fail" | "error", seconds, its log). The build and run
    wait for the slots (LOCAL=only: the train's, every waiting stage's). (Stage 366) Only those its build has: one
    it has not cannot fail on it (none: "pass"); before, one missing stopped the search and the train was halved."""
    t0 = time.time()
    logf = os.path.join(L.cache_dir(), f"train.culprit.{commit[:9]}.log")
    env = dict(os.environ, LOCAL="only", REASON="the train: its failed entries on each branch's merge", LAB_SPARSE="1")
    for k in ("GATE_QUEUE_HELD", "SLOTS_WAIT_MOST_S"):
        env.pop(k, None)
    L.git("reset", "--hard", "-q", cwd=scratch)
    if sh("checkout", "--detach", "-q", commit, cwd=scratch).returncode != 0:
        return "error", time.time() - t0, logf
    listed = os.path.join(scratch, "native", "build-core", "Testing", "culprit_run.txt")
    with open(logf, "w") as f:
        if subprocess.run(["make", "core"], cwd=scratch, env=env, stdout=f, stderr=subprocess.STDOUT).returncode != 0:
            return "error", time.time() - t0, logf
        os.makedirs(os.path.dirname(listed), exist_ok=True)
        r = subprocess.run(["ctest", "--test-dir", "native/build-core", "-N"], cwd=scratch, env=env,
                           capture_output=True, text=True)
        here = present(entries, r.stdout) if r.returncode == 0 else list(entries)
        if len(here) < len(entries):
            f.write(f"train: not in this build (a later merge adds them): {', '.join(sorted(set(entries) - set(here)))}\n")
        if not here:
            return "pass", time.time() - t0, logf
        entries = here
        open(listed, "w").write("".join(n + "\n" for n in entries))
        slots = [sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "run", "--slots", str(jobs()), "--kind",
                 "test", "--name", "train-culprit", "--"]
        r = subprocess.run(slots + ["ctest", "--test-dir", "native/build-core", "-j", str(jobs()), "--output-on-failure",
                                    "--tests-from-file", listed], cwd=scratch, env=env, capture_output=True, text=True)
        f.write(r.stdout + r.stderr)
    m = re.search(r"tests passed, (\d+) tests? failed out of (\d+)", r.stdout)
    if r.returncode == 75 or not m or int(m.group(2)) < len(entries):  # (refused, or not every entry found here)
        return "error", time.time() - t0, logf
    return ("pass" if r.returncode == 0 else "fail"), time.time() - t0, logf


def culprit_of(scratch, tip, main_tip, carried, entries, run=None):
    """(Stage 337) The branch whose merge first makes ENTRIES fail on the train, its prefixes bisected here (RUN:
    probe's): (entry, its failing probe's log), or None where they do not fail here on the tip, a probe cannot run, or
    the search would take past CULPRIT_MOST_S."""
    run = run or probe
    heads = prefixes(main_tip, tip, carried)
    if None in heads or heads[-1] != tip:
        log(f"the train {tip[:9]}: its merges not found one a branch: halved")
        return None
    got, took, logf = run(scratch, tip, entries)
    if got != "fail":
        log(f"the train {tip[:9]}: its failed entries " + ("pass here (Linux's alone, or a flake)" if got == "pass" else
            "could not be run here") + f" ({logf}): halved")
        return None
    steps = max(1, (len(carried) - 1).bit_length())
    if took * steps > CULPRIT_MOST_S:
        log(f"the train {tip[:9]}: its failed entries took {took:.0f} s here, {steps} more runs would pass "
            f"{CULPRIT_MOST_S:.0f} s: halved")
        return None
    lo, hi, logs, t0 = 0, len(carried) - 1, {len(carried) - 1: logf}, time.time()
    while lo < hi:
        mid = (lo + hi) // 2
        got, _, logs[mid] = run(scratch, heads[mid], entries)
        if got == "fail":
            hi = mid
        elif got == "pass":
            lo = mid + 1
        else:
            log(f"the train {tip[:9]}: {carried[mid][0]['branch']}'s merge could not be run here ({logs[mid]}): halved")
            return None
        if time.time() - t0 > 2 * CULPRIT_MOST_S:
            log(f"the train {tip[:9]}: the search passed {2 * CULPRIT_MOST_S:.0f} s: halved")
            return None
    if lo == 0 and LAND_MAIN_PROBE == "1":  # (Stage 1021) the first merge blamed: main alone asked first
        got, _, mlog = run(scratch, main_tip, entries)
        if got == "fail":
            log(f"the train {tip[:9]}: main {main_tip[:9]} alone fails {', '.join(entries[:6])} here ({mlog}): main's own "
                f"failure, not {carried[0][0]['branch']}'s: none left out for it, halved")
            main_fails_told(main_tip, entries, mlog)
            return None
    return carried[lo][0], logs.get(lo, logf)


# (Stage 1021; the scoping of 2026-12-23: 921 was left out of train 2f35bff05 for kc and vapour's instruction counts on
# the Mac, which its change (pace.json rows alone) did not reach; the search ends at the first merge without asking main
# alone) Where the search blames the first merge, main is run alone on the same entries first: one that fails there too
# is main's own failure, told (main_fails.jsonl, the log), and no branch is left out for it. LAND_MAIN_PROBE=0: as before.
LAND_MAIN_PROBE = os.environ.get("LAND_MAIN_PROBE", "1")


def failed_named(logf):
    """(Stage 1580) The entries ctest's summary in LOGF names as failed (not one cut at its time: the Mac's load)."""
    try:
        text = open(logf, encoding="utf-8", errors="replace").read()
    except OSError:
        return []
    at = text.rfind("The following tests FAILED:")
    return re.findall(r"^\s*\d+ - (\S+) \(Failed\)", text[at:], re.M) if at >= 0 else []


def main_fails_told(main_tip, entries, logf, path=None, known=None):
    """(Stage 1021) Main's own failure found by a train's search, kept for Watch and the inbox: main_fails.jsonl.
    (Stage 1580, docs/TDD_1580_WHAT_MAIN_FAILS_IS_KEPT.md) And as main's known, those ctest names failed on main alone: the halves
    after it fail on them too, and the last, a train of one, went out of the queue for main's failure. Held as one said by
    hand: until main's verification passes it, LAND_KNOWN_MOST_H hours at most."""
    held = known_by_hand(known)
    for e in sorted(set(entries) & set(failed_named(logf))):
        if e in held and by_person(held[e]):  # (Stage 1771) it renews main's own record; the conductor's in its place would not
            log(f"{e}: said main's by hand already ({held[e]['by_hand']}): kept")
            continue
        try:
            known_hand_said(e, f"main {main_tip[:9]} alone fails it, tried by a train's search ({logf})", known,
                            seen=main_tip, who=CONDUCTOR)
            log(f"{e}: main's known failure from now on: main {main_tip[:9]} alone fails it (at most {KNOWN_MOST_H:g} h)")
        except OSError as err:
            log(f"{e}: not kept as main's known ({err})")
    try:
        with open(path or os.path.join(L.cache_dir(), "main_fails.jsonl"), "a") as f:
            f.write(json.dumps({"at": int(time.time()), "main": main_tip, "entries": list(entries)[:40], "log": logf}) + "\n")
    except OSError as e:
        log(f"main's failure not kept ({e})")


# (Stage 841, docs/TDD_841_FAILURES_OWED.md; Gate, 2026-12-22 23:30) the entries a train failed on (new to main), kept
# with the branches it carried and named in the Gate-Must line of every commit-tier train carrying one of them, until
# a train carrying it passes. 3e6eaa502 failed on 16; f76fcb28d carried the same stages, and the tier left out 15 of
# the 16 (each over 10 s, "left to main"): it could have landed a known break.
OWED_ENTRY = re.compile(r"^[A-Za-z0-9_.]+$")


# (Stage 887, docs/TDD_887_PROVEN_SET_KEPT.md; Watch, 2026-12-23) a train CI passed and made again only because main
# moved keeps its set: 01ae16215 (eight, 683 main's fix among them) passed at 03:14, main had moved, and its lane's next
# train took 766 and 741 too, risking another merge by merge search for the eight. Its names kept by lane (on disk: a
# handover starts a new conductor), the lane's next train is those alone where every one is queued still; used once.
PROVEN_KEEP = os.environ.get("LAND_PROVEN_KEEP", "1")


PROVEN_LOCK = threading.Lock()


def proven_path():
    return os.path.join(L.cache_dir(), "train.proven.json")


def proven_read(path):
    try:
        got = json.load(open(path))
        return got if isinstance(got, dict) else {}
    except (OSError, ValueError):
        return {}


def proven_write(path, got):
    tmp = path + ".tmp"
    with open(tmp, "w") as f:
        json.dump(got, f)
    os.replace(tmp, path)


def proven_kept(lane_name, names, path=None):
    if PROVEN_KEEP != "1":
        return
    path = path or proven_path()
    with PROVEN_LOCK:
        got = proven_read(path)
        got[lane_name] = list(names)
        proven_write(path, got)


def proven_taken(lane_name, entries, path=None):
    """(Stage 887) ENTRIES (lane LANE_NAME's queued) cut to its proven set, where one is kept and every branch of it is
    among them; the set forgotten either way. ENTRIES as they are where none is kept."""
    path = path or proven_path()
    if not os.path.exists(path):
        return entries
    with PROVEN_LOCK:
        got = proven_read(path)
        names = got.pop(lane_name, None)
        if names is not None:
            proven_write(path, got)
    if not names:
        return entries
    by = {e["branch"]: e for e in entries}
    if not all(n in by for n in names):
        log(f"the {lane_name} lane's proven set ({', '.join(names)}) not all queued still: a train as the queue gives")
        return entries
    log(f"the {lane_name} lane: {', '.join(names)}, the set kept when main moved past it (passed, or no verdict yet), "
        "again alone (Stage 887)")
    return [by[n] for n in names]


# (Stage 892, docs/TDD_892_REMADE_TRAIN_FIRST.md; Watch, 2026-12-23 04:05) a train made again because main moved lands
# before another lane lands over its files: three game trains passed CI (03:14, 03:48, 04:00) and none landed, each
# voided by the second lane landing one or two branches over the same files during its 30 minutes of CI. Kept by lane
# (on disk, across a handover); valid while every branch of it is queued, PROTECT_MOST_S at most.
PROTECT = os.environ.get("LAND_PROTECT", "1")
PROTECT_MOST_S = float(os.environ.get("LAND_PROTECT_MOST_S") or 90 * 60)
# (Stage 1414, docs/TDD_1414_PROTECTED_WHILE_IT_GATES.md) past PROTECT_MOST_S a set is protected on while its lane's train carries it,
# to this age: 1389's set waited an hour for the train before it, its 90 minutes ended in its gate and 1397 landed over it
PROTECT_RUN_MOST_S = float(os.environ.get("LAND_PROTECT_RUN_MOST_S") or 180 * 60)  # (90 * 60: as before)
# (the Inbox, 04:06: "hold every direct land, tooling and docs too ... queue them behind it") every other lane's land
# held, its files apart or not; LAND_PROTECT_ALL=0: those over the remade train's files alone (Watch's rule)
PROTECT_ALL = os.environ.get("LAND_PROTECT_ALL", "0")  # (Stage 905; the inbox, q550: files only after 683)
EVERY_LAND = "every land (the Inbox, Stage 892)"


def protected_path():
    return os.path.join(L.cache_dir(), "train.protected.json")


def protect(lane_name, names, tip, main_tip, path=None, now=None, tips=None):
    if PROTECT != "1":
        return
    path = path or protected_path()
    with PROVEN_LOCK:
        got = proven_read(path)
        got[lane_name] = {"names": list(names), "tip": tip, "main": main_tip, "at": now or time.time(),
                          **({"tips": dict(tips)} if tips else {})}
        proven_write(path, got)


# (Stage 1194, docs/TDD_1194_A_LIVE_RECORD.md; Watch, 2026-12-24 13:00) a remade set's record is live only while the set
# is: it was taken as live whenever its branches' names were queued, for 90 min. 1151's train failed at 12:19 and left
# the queue; at 12:48 1151 was queued again, at a new tip, and its record of 12:02 came alive with it: from 12:53 no game
# lane boarded 1169 or 1152 "while the game-2 lane's set, made again, gates", and none was gating. Now the conductor's
# round drops a record as a branch of it leaves the queue, or is queued with another content; and a set another lane
# boards takes its record along (Flow, 11:17: left at its old lane's name it did not guard against that lane).
# LAND_PROTECT_LIVE=0: as before
PROTECT_LIVE = os.environ.get("LAND_PROTECT_LIVE", "1")


def same_content(a, b):
    """Whether two tips hold the same tree (a sign-off's empty commit moves a tip and no file); not to be read: True."""
    if a == b:
        return True
    try:
        return L.out("rev-parse", f"{a}^{{tree}}") == L.out("rev-parse", f"{b}^{{tree}}")
    except Exception:
        return True


def dead_dropped(queued, path=None, same=None):
    """(Stage 1194) The records dropped (their lanes): a branch of the set is not in QUEUED ({branch: tip}), or is there
    with another content than the set was made of."""
    path, same = path or protected_path(), same or same_content
    if PROTECT_LIVE != "1" or PROTECT != "1" or not os.path.exists(path):
        return []
    with PROVEN_LOCK:
        got, gone = proven_read(path), {}
        for lane_name, p in got.items():
            tips = p.get("tips") or {} if isinstance(p, dict) else {}
            names = p.get("names") or [] if isinstance(p, dict) else []
            out_ = [b for b in names if b not in queued]
            other = [b for b in names if b in queued and tips.get(b) and queued[b] and not same(tips[b], queued[b])]
            if out_ or other or not names:
                gone[lane_name] = f"{', '.join(out_)} left the queue" if out_ else f"{', '.join(other)} queued anew"
        if gone:
            proven_write(path, {k: v for k, v in got.items() if k not in gone})
    for lane_name, why in gone.items():
        log(f"the {lane_name} lane's remade set guards no longer: {why} (Stage 1194)")
    return sorted(gone)


def record_moves(which, names, path=None):
    """(Stage 1194) Lane WHICH boards NAMES: a remade set all of them, recorded under another lane's name, is its own now."""
    path = path or protected_path()
    if PROTECT_LIVE != "1" or PROTECT != "1" or not os.path.exists(path):
        return None
    with PROVEN_LOCK:
        got = proven_read(path)
        for lane_name, p in got.items():
            if lane_name != which and isinstance(p, dict) and p.get("names") and set(p["names"]) <= set(names):
                got[which] = got.pop(lane_name)
                proven_write(path, got)
                return lane_name
    return None


@beside
def self_test_1194():
    """(Stage 1194) A record goes as its set's branch leaves the queue, for good; as one is queued with another content;
    it stays for an empty commit; it goes along to the lane that boards its set; off: as before."""
    import tempfile
    global PROTECT_LIVE
    real_log, saved = globals()["log"], PROTECT_LIVE
    globals()["log"] = lambda m: None
    same = lambda a, b: a.split("+")[0] == b.split("+")[0]  # ("t1+" is t1 and an empty commit)
    try:
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "p.json")
            ch, ap = (lambda a, b: ["native/core/x.hpp"]), (lambda own, theirs: False)
            over = lambda q: protected_against("game", ["native/core/x.hpp"], q, path, 1010.0, ch, apart_of=ap)
            fresh = lambda: protect("game-2", ["stage-1", "stage-2"], "T", "M", path, now=1000.0,
                                    tips={"stage-1": "t1", "stage-2": "t2"})
            q = {"stage-1": "t1", "stage-2": "t2", "stage-3": "t3"}
            fresh()
            assert dead_dropped(q, path, same) == [] and over(q), "its set queued as it was made: live"
            assert dead_dropped(dict(q, **{"stage-1": "t1+"}), path, same) == [] and over(q), "an empty commit: live"
            assert dead_dropped({"stage-2": "t2"}, path, same) == ["game-2"], "its train failed, 1 left the queue"
            assert not over(q), "and queued again (1151 on 12-24), it guards nothing"
            fresh()
            assert dead_dropped(dict(q, **{"stage-1": "u1"}), path, same) == ["game-2"] and not over(q), "queued anew"
            fresh()
            assert record_moves("game", ["stage-1"], path) is None, "a part of the set: not the set"
            assert record_moves("game", ["stage-1", "stage-2", "stage-3"], path) == "game-2"
            assert not over(q) and protected_against("game-2", ["native/core/x.hpp"], q, path, 1010.0, ch, apart_of=ap), (
                "the lane that has it now is not held by it, the one it left is")
            fresh()
            PROTECT_LIVE = "0"
            assert dead_dropped({}, path, same) == [] and record_moves("game", ["stage-1", "stage-2"], path) is None and over(q)
    finally:
        PROTECT_LIVE = saved
        globals()["log"] = real_log


# (Stage 1148, docs/TDD_1148_HOLD_BY_REACH.md; Watch, 2026-12-24 08:35) a remade train's hold over another lane's land
# judges as its void does: a game train is made again where main moves by game files whose reach on its entries is not
# known (a header, CMake, data, a new test) or is reached (carried_over, game_reached), but the hold looked only for a
# file both change. From 07:05 to 08:30 the game lane's train was made again six times, each within minutes, as single
# branches landed beside it (1102, 1045, 1115, 1120, 1144), none sharing a file with it, each "what both reach not
# known": 7 of the day's 11 remakes. The hold now asks `apart` (Stage 765: the second game lane's test). LAND_HOLD_REACH=0:
# files alone, as before
HOLD_REACH = os.environ.get("LAND_HOLD_REACH", "1")


@beside
def self_test_1148():
    """(Stage 1148) A land over a remade train's reach is held though no file is shared; one apart is not; off: files."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "p.json")
        protect("game", ["stage-1"], "T", "M", path, now=1000.0)
        ch = lambda a, b: ["native/game/src/a.cpp"]
        apart_of = lambda own, theirs: "native/core/x.hpp" not in own
        q = {"stage-1"}
        hit = protected_against("game-2", ["native/core/x.hpp"], q, path, 1010.0, ch, apart_of=apart_of)
        assert hit and hit[0] == "game", hit
        assert protected_against("game-2", ["native/game/src/b.cpp"], q, path, 1010.0, ch, apart_of=apart_of) is None
        global HOLD_REACH
        saved, HOLD_REACH = HOLD_REACH, "0"
        try:
            assert protected_against("game-2", ["native/core/x.hpp"], q, path, 1010.0, ch, apart_of=apart_of) is None
        finally:
            HOLD_REACH = saved


# (Stage 1226, docs/TDD_1226_OLDER_FIRST.md; Flow's rule, Watch, 2026-12-24 17:10) of two remade sets, each over the other, the
# older goes first: 692's passed train was held at its land for game-2's set, which no lane boarded for 692's; neither could go
# until a record ran out, 50 min later. LAND_OLDER_FIRST=0: each holds the other, as before
OLDER_FIRST = os.environ.get("LAND_OLDER_FIRST", "1")


def set_live(lane_name, p, now, runs=None):
    """(Stage 1414) Whether LANE_NAME's remade set (its record P) is of an age to be protected: PROTECT_MOST_S, or up to
    PROTECT_RUN_MOST_S while the train that lane runs now (RUNS(lane): its branches) carries all of it."""
    age = now - p.get("at", 0)
    if age <= PROTECT_MOST_S:
        return True
    return age <= PROTECT_RUN_MOST_S and bool(p.get("names")) and set(p["names"]) <= set((runs or lane_elsewhere)(lane_name) or ())


def older_than(got, lane_name, names, queued, now):
    """(Stage 1226) Whether NAMES (a train's branches, or one branch) have a live record in GOT older than LANE_NAME's: that one
    does not hold them. The lanes' names part two made in the same moment."""
    if OLDER_FIRST == "0":
        return False
    live = [(p.get("at", 0), k) for k, p in got.items() if k != lane_name and isinstance(p, dict) and set(p.get("names") or ()) & set(names)
            and all(n in queued for n in p["names"]) and set_live(k, p, now)]
    return bool(live) and min(live) < (got[lane_name].get("at", 0), lane_name)


@beside
def self_test_1226():
    """(Stage 1226) Two remade sets, each over the other's files: the older lands and boards, the younger waits for both; once the
    older has left the queue the younger is free; a branch in neither is held by both; off: each holds the other."""
    import tempfile
    saved, real_log = globals()["OLDER_FIRST"], globals()["log"]
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "p.json")
        protect("game", ["stage-1", "stage-2"], "T1", "M", path, now=1000.0)
        protect("game-2", ["stage-3"], "T2", "M", path, now=1500.0)
        ch = lambda a, b: ["native/a.cpp"]
        ap = lambda own, theirs: not (set(own) & set(theirs))
        q = {"stage-1", "stage-2", "stage-3", "stage-4"}
        land = lambda which, names, q=q: protected_against(which, ["native/a.cpp"], q, path, 2000.0, ch, names, ap)
        es = lambda *n: [{"branch": f"stage-{k}", "tip": "x"} for k in n]
        board = lambda which, *n: [e["branch"] for e in remade_apart(which, es(*n), q, path, 2000.0, ch, ap, "M")]
        try:
            globals()["log"] = lambda *a, **k: None
            assert land("game", ["stage-1", "stage-2"]) is None, "the older lands"
            assert land("game-2", ["stage-3"])[0] == "game", "the younger waits for it"
            assert board("game", 1, 2) == ["stage-1", "stage-2"] and board("game-2", 3) == [], "and so to board"
            assert land("game-2", ["stage-3"], {"stage-3", "stage-4"}) is None, "the older gone: free"
            assert land("tools", ["stage-4"]) and board("tools", 4) == [], "one in neither: held as before"
            globals()["OLDER_FIRST"] = "0"
            assert land("game", ["stage-1", "stage-2"]) and land("game-2", ["stage-3"]), "off: each holds the other"
        finally:
            globals().update(OLDER_FIRST=saved, log=real_log)
            REMADE_SAID.clear()


def protected_against(which, own, queued, path=None, now=None, changed_of=None, carried=(), apart_of=None):
    """(Stage 892) The lane (not WHICH) whose remade train OWN (files) would land over: (lane, the files both change),
    or None. Its record holds while every branch of it is in QUEUED (names) and for PROTECT_MOST_S."""
    path = path or protected_path()
    if PROTECT != "1" or not os.path.exists(path):
        return None
    now, changed_of = now or time.time(), changed_of or changed
    got = proven_read(path)
    for lane_name, p in got.items():
        if lane_name == which or not isinstance(p, dict) or not set_live(lane_name, p, now):
            continue
        if not p.get("names") or not all(n in queued for n in p["names"]):
            continue
        if set(p["names"]) & set(carried):  # (Stage 963) its own branches' record (one boarded in another lane): not held
            continue
        if older_than(got, lane_name, carried, queued, now):  # (Stage 1226)
            continue
        if PROTECT_ALL == "1":
            return lane_name, [EVERY_LAND]
        try:
            theirs = set(changed_of(p["main"], p["tip"])) - set(VERSION_FILES)
        except Exception:
            continue
        both = sorted(f for f in set(own) & theirs if not merged_apart(f))  # (Stage 993)
        if both:
            return lane_name, both
        if HOLD_REACH == "1":  # (Stage 1148) what would void it: an entry both reach, or a reach not known
            try:
                ok = (apart_of or apart)({f for f in own if not merged_apart(f)} - set(VERSION_FILES),
                                         {f for f in theirs if not merged_apart(f)})  # (Stage 993's documents apart)
            except Exception:
                ok = False
            if not ok:
                return lane_name, ["what both reach (a header, CMake, data, a new test, or an entry both read)"]
    return None


# (Stage 1122, docs/TDD_1122_REMADE_FIRST.md; Watch's rule, the inbox's yes on q1025, 2026-12-24) a remade set goes
# first: while it is made again and gated (its Stage 892 record), no other lane boards a branch over it, as a second game
# lane's `apart` tells (a file both change, or an entry both reach, or a reach not known), the direct lands included.
# Before, Stage 892 held the other lane's passed train only at its land: it had boarded, gated and passed already, and
# its land waited or (past the hold) voided the remade set again. Trains made again: 33 on 12-22, 45 on 12-23; 1066's
# train three times on 12-24 before it landed at 05:00. LAND_REMADE_FIRST=0: as before
REMADE_FIRST = os.environ.get("LAND_REMADE_FIRST", "1")
REMADE_SAID = {}
# (Stage 1221, docs/TDD_1221_ITS_OWN_CHANGE.md; Watch, 2026-12-24 16:55) a branch's own change is told against main as it is, not
# as it was when the set was made: main has moved since (so it is made again), and a branch that had merged it was held for
# all that landed. LAND_REMADE_OWN=0: as before
REMADE_OWN = os.environ.get("LAND_REMADE_OWN", "1")


def remade_apart(which, entries, queued, path=None, now=None, changed_of=None, apart_of=None, now_main=None):
    """(Stage 1122) ENTRIES lane WHICH may board while another lane's remade set (its Stage 892 record, valid while all
    of it is queued, PROTECT_MOST_S at most) is made again: those apart from that set, and its own branches."""
    path = path or protected_path()
    if REMADE_FIRST != "1" or PROTECT != "1" or not entries or not os.path.exists(path):
        return entries
    now, apart_of = now or time.time(), apart_of or apart
    changed_of = changed_of or (lambda a, b: changed(a, b, three_dot=True))  # (a branch's own change, not main's since)
    sets = []
    got = proven_read(path)
    for lane_name, p in got.items():
        if lane_name == which or not isinstance(p, dict) or not set_live(lane_name, p, now):
            continue
        if not p.get("names") or not all(n in queued for n in p["names"]):
            continue
        try:
            sets.append((lane_name, set(p["names"]), set(changed_of(p["main"], p["tip"])) - set(VERSION_FILES)))
        except Exception:
            continue
    if not sets:
        return entries
    if REMADE_OWN != "0":
        now_main = now_main or L.out("rev-parse", L.MAIN)
    kept = []
    for e in entries:
        over = None
        for lane_name, names, files in sets:
            if e["branch"] in names or older_than(got, lane_name, [e["branch"]], queued, now):  # (Stage 1226)
                continue
            try:
                ok = apart_of(set(changed_of(p_main(path, lane_name) if REMADE_OWN == "0" else now_main, e["tip"])) - set(VERSION_FILES), files)
            except Exception:
                ok = False  # (not to be read: not apart)
            if not ok:
                over = lane_name
                break
        if over is None:
            kept.append(e)
        elif REMADE_SAID.get(e["branch"]) != (e.get("tip"), over):
            REMADE_SAID[e["branch"]] = (e.get("tip"), over)
            log(f"{e['branch']}: not boarded by the {which} lane while the {over} lane's set, made again, gates: it is "
                "over that set's change (Stage 1122)")
    return kept


def p_main(path, lane_name):
    """(Stage 1122) The main a lane's remade set was made on (its record's)."""
    return proven_read(path)[lane_name]["main"]


@beside
def self_test_1221():
    """(Stage 1221) A branch that merged main since the set was made is held for its own change alone; off: for main's too."""
    import tempfile
    saved, real_log = globals()["REMADE_OWN"], globals()["log"]
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "p.json")
        protect("game", ["stage-1"], "T", "OLD", path, now=1000.0)
        files = {("OLD", "T"): ["native/a.cpp"], ("OLD", "x"): ["native/a.cpp", "tools/z.py"], ("NOW", "x"): ["tools/z.py"],
                 ("OLD", "y"): ["native/a.cpp"], ("NOW", "y"): ["native/a.cpp"]}
        ap = lambda own, theirs: not (set(own) & set(theirs))
        es = [{"branch": "stage-3", "tip": "x"}, {"branch": "stage-4", "tip": "y"}]
        try:
            globals()["log"] = lambda *a, **k: None
            for on, want in (("1", ["stage-3"]), ("0", [])):
                globals()["REMADE_OWN"] = on
                got = remade_apart("tools", es, {"stage-1", "stage-3", "stage-4"}, path, 1010.0, lambda a, b: files[(a, b)], ap, "NOW")
                assert [e["branch"] for e in got] == want, (on, got)
        finally:
            globals().update(REMADE_OWN=saved, log=real_log)
            REMADE_SAID.clear()


def merged_apart(f):
    """(Stage 993; Flow's measure of 2026-12-23: of 478 train-minutes passed trains were held for another lane's, 230
    cited docs/ARCHITECTURE.md alone, the longest 74 min) A file two lands both change that merges apart, by the added
    driver or as a document (soft_file): no hold over it."""
    return soft_file(f) or f in ("data/CREDITS.md",)


# (Stage 1212, docs/TDD_1212_DEARER_FIRST.md; Watch, 2026-12-24 15:14) the hold cannot save a passed train whose records the
# other set changes too: that set's land voids it. So the one dearer to make again lands first: a passed train of more
# records is not held for a set of fewer. LAND_DEARER_FIRST=0: held as before
DEARER_FIRST = os.environ.get("LAND_DEARER_FIRST", "1")


def records_in(files):
    """(Stage 1212) The records among FILES, each made again on its own: bench/verify's experiments, the sessions."""
    return {m.group(1) + m.group(2) for m in (re.match(r"bench/(verify/|sessions/)([A-Za-z0-9_]+)\.", f) for f in files) if m}


def dearer(own, lane_name, changed_of=None, path=None):
    """(Stage 1212) (OWN's records, the set of LANE_NAME's) where both change a record and OWN (a passed train's files)
    has more of them to make again than that set; else None: held, as Stages 892 and 1122 say."""
    if DEARER_FIRST != "1":
        return None
    try:
        p = proven_read(path or protected_path())[lane_name]
        theirs = records_in((changed_of or changed)(p["main"], p["tip"]))
    except Exception:
        return None
    mine = records_in(own)
    return (len(mine), len(theirs)) if mine & theirs and len(mine) > len(theirs) else None


@beside
def self_test_1212():
    """(Stage 1212) 692's hundred records are not held for 780's eight; the eight are held for the hundred; none for as many,
    for a set that changes none of its records, or where it is off."""
    import contextlib
    import io
    import tempfile
    many = [f"bench/verify/{x}.{k}" for x in ("alum", "beer", "boyle") for k in ("jsonl", "readings.jsonl")]
    few = ["bench/verify/alum.jsonl", "native/core/src/a.cpp"]
    assert records_in(many + ["bench/sessions/demo.jsonl", "bench/verify/README", "data/pace.json"]) == {
        "verify/alum", "verify/beer", "verify/boyle", "sessions/demo"}
    with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()) as said:
        path = os.path.join(d, "train.protected.json")
        files = {"FEW": few, "MANY": many, "CODE": ["native/core/src/a.cpp"], "PASSED": many}
        ch = lambda a, b: files[b]
        saved = protected_path
        globals()["protected_path"] = lambda: path

        def held(own, theirs):
            files["PASSED"] = own
            protect("game-2", ["stage-7"], theirs, "M", path)
            left, slept = iter([{"stage-7"}, set()]), []
            protected_wait("game", "PASSED", "M", sleep=slept.append, queued_of=lambda: next(left), changed_of=ch)
            return bool(slept)
        try:
            assert not held(many, "FEW") and "not held" in said.getvalue()
            assert held(few, "MANY"), "the cheaper one waits"
            assert held(many, "MANY"), "as many: the set made again goes first"
            assert held(many + ["native/core/src/a.cpp"], "CODE"), "no record of both: as before"
            globals()["DEARER_FIRST"] = "0"
            assert held(many, "FEW")
        finally:
            globals()["DEARER_FIRST"] = "1"
            globals()["protected_path"] = saved


# (Stage 1407, docs/TDD_1407_HELD_FOR_NOBODY.md) a train is held for another lane's set only while some conductor runs that lane: none
# at NOBODY_LOOKS looks a minute apart, and it lands. On 2026-12-25 at 14:52 a conductor handing over held its passed train
# for the set of a second lane it no longer ran, and the next conductor, of one game lane (Stage 1392), waited for that train's lane
# to make the set: 20 minutes with no game train, 90 but for a hand
NOBODY_LOOKS = 3


def protected_wait(which, tip, main_tip, sleep=None, queued_of=None, changed_of=None, most_s=None, carried=(), during=None,
                   runs=None):
    """(Stage 892) A passed train of lane WHICH (TIP on MAIN_TIP) held before its land while another lane's remade train
    changes its files too, until that one lands or leaves the queue (PROTECT_MOST_S at most). Seconds held. (Stage 1388)
    DURING(that lane, the seconds held) at each look. (Stage 1407) RUNS(lane): its train's branches, None where nobody's."""
    changed_of, runs, nobody = changed_of or changed, runs or lane_elsewhere, 0
    own = set(changed_of(main_tip, tip)) - set(VERSION_FILES)
    def queued_now():
        with Queue() as q:
            return {e["branch"] for e in q.items}
    queued_of = queued_of or queued_now
    sleep, most_s = sleep or time.sleep, PROTECT_MOST_S if most_s is None else most_s
    t0, said = time.time(), False
    while True:
        hit = protected_against(which, own, queued_of(), changed_of=changed_of, carried=carried)
        if not hit or time.time() - t0 > most_s:
            if said:
                log(f"the train {tip[:9]}: held {time.time() - t0:.0f} s for the {said} lane's train: lands now")
            return time.time() - t0
        more = dearer(own, hit[0], changed_of)
        if more:  # (Stage 1212)
            log(f"the train {tip[:9]}: passed; not held for the {hit[0]} lane's train: both change records, and it has "
                f"{more[0]} to make again against {more[1]}: lands now (Stage 1212)")
            return time.time() - t0
        if not said:
            said = hit[0]
            log(f"the train {tip[:9]}: passed; held until the {hit[0]} lane's train, made again before, lands "
                f"(both change {', '.join(hit[1][:4])}) (Stage 892)")
        nobody = nobody + 1 if runs(hit[0]) is None else 0  # (a lane's lock, this process's own too)
        if nobody >= NOBODY_LOOKS:
            log(f"the train {tip[:9]}: held {time.time() - t0:.0f} s for the {hit[0]} lane's set, and no conductor runs that lane: "
                "lands now (Stage 1407)")
            return time.time() - t0
        if during is not None:
            during(hit[0], time.time() - t0)
        sleep(60)


@beside
def self_test_1414():
    """(Stage 1414) A remade set is protected past PROTECT_MOST_S while its lane's train carries all of it (the lane's real lock),
    from a land and from a boarding; not once that train is over, nor where it carries a part, nor past PROTECT_RUN_MOST_S."""
    import contextlib
    import io
    import tempfile
    was = os.environ.get("LAND_STATE_DIR")
    with tempfile.TemporaryDirectory() as d:
        os.environ["LAND_STATE_DIR"] = d
        try:
            path = os.path.join(d, "set.json")
            with open(path, "w") as f:
                json.dump({"game": {"names": ["stage-1", "stage-2"], "tip": "T", "main": "M", "at": 1000.0}}, f)
            files, q, e = lambda *a, **k: ["tools/ci.py"], {"stage-1", "stage-2", "stage-3"}, {"branch": "stage-3", "tip": "t3"}

            def held(age):
                against = protected_against("tools", {"tools/ci.py"}, q, path, 1000.0 + age, files) is not None
                with contextlib.redirect_stdout(io.StringIO()):
                    boards = remade_apart("tools", [e], q, path, 1000.0 + age, files, lambda a, b: False, "M")
                assert against == (not boards), (age, against, boards)
                return against
            late = PROTECT_MOST_S + 1
            assert held(late - 2) and not held(late), "no train of its lane: its 90 minutes"
            for names, want in ((["stage-1", "stage-2", "stage-9"], True), (["stage-1"], False)):
                lock = lane_taken("game", names)
                assert held(late) == want, names
                assert not held(PROTECT_RUN_MOST_S + 1), "bounded"
                lock.close()
            assert not held(late), "its train over"
        finally:
            if was is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = was


@beside
def self_test_1422():
    """(Stage 1422) A queue with work and no conductor: a make starts one, once in START_AGAIN_S; none for an empty queue,
    a young one, or one a conductor runs; and one that could not be started is not said to be."""
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        path, starts, now = os.path.join(d, "again"), [], 1e9
        start = lambda: starts.append(1) or True
        again = lambda at=now: started_again(at, start, path)
        old = [{"branch": "stage-1", "at": now - STALL_GRACE_S - 1}]
        with contextlib.redirect_stderr(io.StringIO()):
            assert stalled_banner(now, [], False, ["x"], again) == "" and not starts, "an empty queue: started"
            assert stalled_banner(now, [{"branch": "stage-1", "at": now}], False, ["x"], again) == "" and not starts, "young: started"
            assert stalled_banner(now, old, True, ["x"], again) == "" and not starts, "one runs: another started"
            assert "started now" in stalled_banner(now, old, False, ["x"], again) and len(starts) == 1, "not started"
            assert "started now" not in stalled_banner(now + 60, old, False, ["x"], lambda: again(now + 60)) and len(starts) == 1, \
                "started again a minute after"
            assert again(now + START_AGAIN_S) and len(starts) == 2, "not started again after the while"
            assert not started_again(now + 9 * START_AGAIN_S, lambda: False, path), "said to be started where it was not"
            assert again(now + 9 * START_AGAIN_S) and len(starts) == 3, "a start that failed counted"
            assert "started now" not in stalled_banner(now, old, False, ["x"]), "a test's queue started a conductor"


def self_test_1407():
    """(Stage 1407) A train is held while the set's lane runs, however long; let go at the third look in a row that finds it run by
    nobody; a lane idle for a look or two between its trains holds it on. The lane's real lock tells: held here, or free."""
    import tempfile
    saved, was = {k: globals()[k] for k in ("protected_against", "dearer", "log")}, os.environ.get("LAND_STATE_DIR")

    def held(ran):
        left, slept = list(ran), []
        globals()["protected_against"] = lambda *a, **k: ("game-2", ["x"]) if left else None
        protected_wait("game", "T", "M", sleep=slept.append, queued_of=set, changed_of=lambda a, b: [], runs=lambda w: left.pop(0))
        return len(slept)
    try:
        globals().update(dearer=lambda *a: None, log=lambda m: None)
        assert held([["stage-1"]] * 9) == 9, "its lane runs: to the set's end"
        assert held([None] * 9) == 2, "nobody's: let go at the third look"
        assert held([None, None, ["stage-1"], None, None, ["stage-1"]]) == 6, "between two trains of it"
        assert held([["stage-1"], None, None, None, ["stage-1"]]) == 3
        with tempfile.TemporaryDirectory() as d:
            os.environ["LAND_STATE_DIR"] = d
            lock = lane_taken("game-2", ["stage-1"])
            assert lane_elsewhere("game-2") == ["stage-1"], "this conductor's own lane is run"
            lock.close()
            assert lane_elsewhere("game-2") is None
    finally:
        globals().update(saved)
        if was is None:
            os.environ.pop("LAND_STATE_DIR", None)
        else:
            os.environ["LAND_STATE_DIR"] = was


# (Stage 1388, docs/TDD_1388_GATED_WHILE_HELD.md; the inbox's yes, 2026-12-25) a held train is made again on the other lane's set
# as it is gated, and gated there while it waits. In the two days to 12-25 12:00 all six holds of over 20 minutes ended with the
# train made again on the set, landed; the four of 4 minutes or less are not reached. Its first pass is kept: where the set
# does not land, the early train is dropped, and nobody is put out of the queue for it. LAND_HELD_GATED=0: as before
HELD_GATED = os.environ.get("LAND_HELD_GATED", "1")
HELD_GATED_AFTER_S = float(os.environ.get("LAND_HELD_GATED_AFTER_S", "300"))


def running_path():
    return os.path.join(L.cache_dir(), "train.running.json")  # (a file: another lane's conductor may be another process)


RUNNING_LOCK = threading.Lock()


def running_noted(which, tip=None, carried=(), path=None):
    """(Stage 1388) The train lane WHICH gates now, TIP with its branches' tips; no TIP: none. Told, never fatal."""
    path = path or running_path()
    try:
        with RUNNING_LOCK, open(path + ".lock", "w") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            got = proven_read(path)
            if tip:
                got[which] = {"tip": tip, "tips": {e["branch"]: e.get("tip") for e, _ in carried}, "at": time.time()}
            else:
                got.pop(which, None)
            proven_write(path, got)
    except OSError as e:
        log(f"the {which} lane's train not noted ({e})")


class Early:
    """(Stage 1388) The held train CARRIED made again on the set it waits for and gated there, on REF (its lane's other scratch,
    free): begun by `look` once a hold has lasted HELD_GATED_AFTER_S and the set's train is known, at most once a hold.
    No branch's state or place in the queue is written here: a failure may be the set's."""

    def __init__(self, carried, ref, make=None, gating=None, running_of=None, set_of=None):
        self.carried, self.ref, self.on, self.tips, self.over = carried, ref, None, {}, None
        self.make, self.gating_of = make or make_train, gating or Gating
        self.running_of = running_of or (lambda lane_name: proven_read(running_path()).get(lane_name))
        self.set_of = set_of or (lambda lane_name: (proven_read(protected_path()).get(lane_name) or {}).get("names"))
        self.made = self.gating = self.thread = self.pushed = None
        self.lock = threading.Lock()

    def look(self, lane_name, held_s):
        if self.over:
            return
        now = self.running_of(lane_name)
        if self.on is None:
            waits_for = set(self.set_of(lane_name) or ()) if held_s >= HELD_GATED_AFTER_S and now else set()
            # (that lane's train may be another than the set waited for: one of all the set's branches alone)
            if waits_for and now.get("tip") and waits_for <= set(now.get("tips") or ()):
                self.on, self.tips = now["tip"], dict(now["tips"])
                log(f"{', '.join(e['branch'] for e, _ in self.carried)}: held {held_s / 60:.0f} min: made again on the {lane_name} "
                    f"lane's train {self.on[:9]} meanwhile, its first pass kept (Stage 1388)")
                self.thread = threading.Thread(target=self.go, daemon=True)
                self.thread.start()
        elif now and now.get("tip") != self.on:
            self.drop(f"the {lane_name} lane's train is {now['tip'][:9]} now, not {self.on[:9]}")

    def go(self):
        which, n = lane_of_ref(self.ref)
        scratch = scratch_dir(n, which)

        def early(tip, carried):
            if not self.over and len(carried) == len(self.carried) and push_early(tip, [e for e, _ in carried], self.ref):
                self.pushed = tip
        L.STOPS[scratch] = threading.Event()  # (drop sets it: its records stop there, Stage 1089)
        try:
            tip, carried, left = self.make([e for e, _ in self.carried], self.on, scratch, early=early)
            if left or [e["branch"] for e, _ in carried] != [e["branch"] for e, _ in self.carried]:
                return self.drop("not every branch merges on it")
            if self.pushed and self.pushed != tip:
                EARLY.pop(self.pushed, None)
                cancel_early(self.pushed)
                self.pushed = None
            with self.lock:
                if self.over:
                    return
                self.made = (tip, carried)
                self.gating = self.gating_of(scratch, tip, carried, self.ref,
                                             moved=lambda: stacked_doomed(which, tip, self.on, carried))
        except Exception as e:
            self.drop(f"not made ({type(e).__name__}: {str(e)[:120]})")
        finally:
            L.STOPS.pop(scratch, None)

    def drop(self, why):
        """The early train let go: its run ended, its branches as they were."""
        with self.lock:
            if self.over or self.on is None:
                self.over = self.over or why
                return
            self.over = why
        log(f"the train made early on {self.on[:9]}: {why}: let go (Stage 1388)")
        e = L.STOPS.get(scratch_dir(*reversed(lane_of_ref(self.ref))))
        if e is not None:
            e.set()
        if self.pushed and self.gating is None:
            EARLY.pop(self.pushed, None)
            cancel_early(self.pushed)
        if self.gating is not None:
            self.gating.halt.set()
            self.gating.wait()
            _, state, url = self.gating.result or ("ok", "none", "")
            if state not in ("ok", "failed", "cancelled") and run_of(url):
                cancel_run(url)

    def finished(self):
        """Its thread let go of its scratch (its merges and records ended)."""
        if self.thread is not None and self.thread is not threading.current_thread():
            self.thread.join()

    def passed(self, main, is_on=None):
        """Once the hold ended, with main at MAIN: (tip, on, carried, local, state, url) of the early train where every branch
        of the set it was made on is in main and its gates pass, waited for; else None, and it is let go."""
        if self.on is None or self.over:
            self.over = self.over or "never begun"
            return None
        is_on = is_on or (lambda t: L.git("merge-base", "--is-ancestor", t, main, check=False).returncode == 0)
        out = sorted(b for b, t in self.tips.items() if not t or not is_on(t))
        if out:  # (its verdict was given with the set's changes: carried over a main without them, it would say nothing)
            self.drop(f"{', '.join(out)} not in main")
            return None
        self.finished()
        if self.over:
            return None
        self.gating.wait()
        local, state, url = self.gating.result
        if local != "ok" or state != "ok":
            self.drop(f"{'its local tier failed' if local != 'ok' else 'CI ' + state} {url}: nobody is out of the queue for it")
            return None
        return (self.made[0], self.on, self.made[1], local, state, url)


@beside
def self_test_1388():
    """(Stage 1388) A train held five minutes is made again on the set's train and gated there. The set landed: that verdict is
    settled, over a main moved by tooling files alone too (the two carried cases of 12-24 and 12-25), not where the rule refuses
    it. The set failed, main where it was: the first pass; main moved: by today's rule. The set made again on another tip, or a
    branch of it not in main: the early verdict never. The early gate failed: nobody's state written. A short hold: nothing made."""
    import contextlib
    import io
    import tempfile
    names = ("outcome", "push_early", "cancel_early", "cancel_run", "running_path", "protected_path", "changed", "carried_over", "settle",
             "land_train", "stowaways", "remade_on", "scratch_dir")
    saved = {k: globals().get(k) for k in names}
    carried = [({"branch": "stage-1", "tip": "t1"}, "c1")]
    the_set = {"tip": "SET", "tips": {"stage-7": "t7", "stage-8": "t8"}}

    class Gate:
        def __init__(self, result):
            self.result, self.halt = result, threading.Event()

        def wait(self, s=None):
            pass
    wrote, ended = [], []

    def early(result=("ok", "ok", "https://x/actions/runs/5"), running=the_set, waits=("stage-7", "stage-8"), left=()):
        box = {"now": running}
        made = lambda entries, on, scratch, early=None: ("EARLY", [(e, "c") for e in entries if e["branch"] not in left],
                                                         [(e, "conflict", "f") for e in entries if e["branch"] in left])
        e = Early(carried, "land/train2", make=made, gating=lambda *a, **k: Gate(result), running_of=lambda w: box["now"],
                  set_of=lambda w: waits)
        return e, box

    def begun(**k):
        e, box = early(**k)
        e.look("game-2", HELD_GATED_AFTER_S)
        e.finished()
        return e, box
    landed = lambda t: True
    holds = lambda *a: (True, "tooling files alone")
    refused = lambda *a: (False, "both changed native/a.cpp")
    after = lambda e, main="SET", over=refused, is_on=landed: held_settled(e, "game", "FIRST", "M", main_of=lambda: main, over=over, is_on=is_on)
    try:
        globals()["outcome"] = lambda b, state, **more: wrote.append((b, state))
        globals()["cancel_run"] = ended.append
        globals()["cancel_early"] = lambda *a, **k: None
        globals()["push_early"] = lambda *a: False
        globals()["scratch_dir"] = lambda n=0, lane="game": f"/none/{lane}{n}"
        with contextlib.redirect_stdout(io.StringIO()) as said:
            e, _ = early()
            e.look("game-2", HELD_GATED_AFTER_S - 1)
            assert e.on is None and after(e, main="M") is None, "a short hold: nothing made"
            e, _ = early(running={"tip": "OTHER", "tips": {"stage-9": "t9"}})
            e.look("game-2", 999)
            assert e.on is None, "that lane's train is not the set's: nothing made on it"
            # 1. the set landed
            e, _ = begun()
            assert e.on == "SET" and after(e) == ("EARLY", "SET", [(carried[0][0], "c")], "ok", "ok", "https://x/actions/runs/5")
            # 2. the set failed or left: the first pass, main where it was
            e, _ = begun()
            assert after(e, main="M", over=lambda *a: 1 / 0) is None and "first pass holds" in e.over
            # 3. the set made again on another tip while the early train is gated: never its verdict, though the set lands
            e, box = begun()
            box["now"] = {**the_set, "tip": "SET-2"}
            e.look("game-2", 999)
            assert "SET-2"[:9] in e.over and after(e) is None
            # ... or landed without one of its branches, whose changes the verdict was given with
            e, _ = begun()
            assert after(e, is_on=lambda t: t != "t8") is None and "stage-8 not in main" in e.over
            # 4. main moved in the hold, the set not in it: the first pass by today's rule, held or refused
            e, _ = begun()
            assert after(e, main="M2", over=holds) is None and "first pass holds" in e.over
            e, _ = begun()
            assert after(e, main="M2", over=refused, is_on=lambda t: False) is None and "not in main" in e.over
            # 5. the early gate failed, or a branch does not merge on the set
            for bad in (("ok", "failed", "https://x/actions/runs/6"), ("fail", "failed", "log"), ("ok", "moved", "https://x/actions/runs/7")):
                e, _ = begun(result=bad)
                assert after(e) is None and "nobody is out of the queue" in e.over
            e, _ = begun(left=("stage-1",))
            assert "not every branch" in e.over and after(e) is None
        assert wrote == [], wrote
        assert "its first pass kept" in said.getvalue()
        # settle itself: what the early train passed is settled in the held one's place, over the set, on the other ref
        waits = {k: globals()[k] for k in ("protected_wait", "held_settled", "Early", "note_flakes", "train_passed_kept", "paid")}
        settle_, got = globals()["settle"], []

        class Begun:
            def __init__(self, carried, ref):
                self.on, self.look = None, lambda lane_name, s: setattr(self, "on", "SET")
        try:
            globals().update(protected_wait=lambda *a, during=None, **k: during("game-2", 999), Early=Begun,
                             held_settled=lambda e, *a: ("EARLY", e.on, carried, "ok", "ok", "u2"), note_flakes=lambda *a: None,
                             train_passed_kept=lambda *a: None, paid=lambda *a: None, settle=lambda *a, **k: got.append(a) or ["stage-1"])
            with contextlib.redirect_stdout(io.StringIO()):
                assert settle_("FIRST", "M", carried, ["stage-1"], "ok", "ok", "u1", "land/train", spare="land/train2") == ["stage-1"]
            assert got == [("EARLY", "SET", carried, ["stage-1"], "ok", "ok", "u2", "land/train2")], got
        finally:
            globals().update(waits, settle=settle_)
        # the two carried cases: the set gated at SET, landed as MAIN over a tooling land; and a game file moved: refused
        files = {"FIRST": ["native/a.cpp", "bench/verify/alum.jsonl"]}
        for moved, want in ((["docs/TDD_1204_MODEL_VERSIONS.md", "docs/roadmap/MODELS.md", "docs/roadmap/ROADMAP.md"], True),
                            (["docs/TDD_1289_NOT_WRITTEN_BACK.md", "tools/alarms.py", "tools/git_upkeep.py", "tools/train.py"], True),
                            (["native/a.cpp"], False)):
            got = saved["carried_over"]("game", "EARLY", "SET", "MAIN", changed_of=lambda a, b: moved if b == "MAIN" else files["FIRST"],
                                        lane_of=lambda a, b: "game" if any(f.startswith("native") for f in moved) else "tools",
                                        same_of=lambda a, b, f: False, lines_of=lambda a, b, f: ([], []))
            assert got[0] is want, (moved, got)
        # what each lane gates, by a file: one lane's leaves the other's
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "train.running.json")
            running_noted("game", "A", carried, path)
            running_noted("game-2", "SET", [({"branch": "stage-7", "tip": "t7"}, "c")], path)
            running_noted("game", path=path)
            got = proven_read(path)
            assert list(got) == ["game-2"] and got["game-2"]["tips"] == {"stage-7": "t7"}, got
    finally:
        for k, v in saved.items():
            if v is not None:
                globals()[k] = v


def owed_path():
    # (Stage 851) a train's file by its name: land's refresh forgets any other JSON there with no branch of its name, and
    # forgot owed_entries.json twice on 2026-12-22 (23:33 seeded, gone by 23:50)
    return os.path.join(L.cache_dir(), "train.owed_entries.json")


def owed(branch=None):
    """(Stage 841) {branch: [entries]} (BRANCH's list alone, where given)."""
    try:
        got = json.load(open(owed_path()))
    except (OSError, ValueError):
        got = {}
    return got.get(branch, []) if branch is not None else got


def owe(branches, entries):
    """(Stage 841) ENTRIES owed by each of BRANCHES."""
    got = owed()
    for b in branches:
        got[b] = sorted(set(got.get(b, [])) | set(entries))
    tmp = owed_path() + ".tmp"
    json.dump(got, open(tmp, "w"), indent=1)
    os.replace(tmp, owed_path())


def paid(branches):
    """(Stage 841) BRANCHES' owed entries cleared: a train carrying them passed."""
    got = owed()
    if any(b in got for b in branches):
        for b in branches:
            got.pop(b, None)
        tmp = owed_path() + ".tmp"
        json.dump(got, open(tmp, "w"), indent=1)
        os.replace(tmp, owed_path())


def owed_parts(entries):
    """(Stage 841) Each owed entry as a Gate-Must part of its own ("^name$", its dots escaped); None where one is not
    to be written in Gate's characters (the train then in full)."""
    if not all(OWED_ENTRY.match(n) for n in entries):
        return None
    return {"^" + n.replace(".", "\\.") + "$" for n in entries}


def culprit_search(scratch, tip, main_tip, carried, local, url, failures=None, known=None, run=None):
    """(Stage 337) A failed train's culprit: (entry, the entries new to main it failed on, its log), or None (halve)."""
    try:
        entries, only = (failures or train_failures)(tip, local, url)
    except (ci.Offline, OSError, ValueError, KeyError) as e:
        log(f"the train {tip[:9]}: its failures not read ({e}): halved")
        return None
    if not only or not entries:
        log(f"the train {tip[:9]}: more failed than its entries (its build, the Godot suite, a shard): halved")
        return None
    k = known if known is not None else (main_known(main_tip) or {})
    new = sorted(n for n in entries if n not in k or k[n].get("expired"))
    if not new:
        return None
    log(f"the train {tip[:9]} failed on {len(new)} entries new to main ({', '.join(new[:6])}"
        + (", ..." if len(new) > 6 else "") + "): the branch that brings them, found here")
    try:
        owe([e["branch"] for e, _ in carried], new)  # (Stage 841)
    except OSError as err:
        log(f"the train {tip[:9]}: its failures not kept for the next ({err})")
    quick = impact_culprit(main_tip, carried, new) if LAND_IMPACT_CULPRIT == "1" else None  # (Stage 1004)
    if quick:
        log(f"the train {tip[:9]}: {quick[0]['branch']}'s change alone reaches {', '.join(new[:6])}"
            + (", ..." if len(new) > 6 else "") + f" (the impact map): left out, no merge-by-merge search ({quick[1]})")
        return quick[0], new, quick[1]
    found = culprit_of(scratch, tip, main_tip, carried, new, run)
    return (found[0], new, found[1]) if found else None


# (Stage 1004; Flow's measure of 2026-12-23: 182 min of the day's trains went to merging and checking each stage again
# "to find whose"; the inbox's B on q708) The culprit read off the impact map first: where one carried branch's own
# change reaches every entry the train failed on new to main, and no other's reaches any, it is left out at once and the
# rest made a train again; else the merge-by-merge search as before. A change to a file the map cannot follow (a header,
# a CMakeLists.txt, data/, the generated tables: HARD_REACH) reaches every entry. LAND_IMPACT_CULPRIT=0: as before.
LAND_IMPACT_CULPRIT = os.environ.get("LAND_IMPACT_CULPRIT", "1")


def impact_culprit(main_tip, carried, entries, impact_map=None, changed_of=None):
    """(Stage 1004) (entry, why) of the one carried branch whose own change reaches every one of ENTRIES by the impact
    map, none other reaching any; else None."""
    try:
        if impact_map is None:
            import impact
            impact_map = impact.load() or {}
        changed_of = changed_of or (lambda e: changed(main_tip, e.get("tip") or e["branch"], three_dot=True))
        files_of = lambda m: {x for x in (m.get("sources") or []) if not x.startswith("gen:")} | set(m.get("data") or []) \
            | ({m["test_file"]} if m.get("test_file") else set())
        reach = {}
        for name in entries:
            m = impact_map.get(name) or impact_map.get(name.rsplit(".", 1)[0])  # (a shard's entry: its experiment's)
            if not m:
                return None
            reach[name] = files_of(m)
        hits = []
        for e, _ in carried:
            own = set(changed_of(e)) - set(VERSION_FILES)
            hard = any(HARD_REACH.search(f) for f in own)
            got = [name for name, files in reach.items() if hard or files & own]
            hits.append((e, got, hard))
        whole = [(e, hard) for e, got, hard in hits if len(got) == len(entries)]
        if len(whole) != 1 or sum(1 for _, got, _ in hits if got) != 1 or whole[0][1]:
            return None  # (none, several, or one reaching all by a file the map cannot follow: searched)
        return whole[0][0], "its change reaches them all, no other's any"
    except Exception as err:  # (not told: searched)
        log(f"the impact map's culprit not read ({type(err).__name__}: {str(err)[:80]}): searched")
        return None


# (Stage 493, docs/TDD_493_BUILD_CULPRIT.md) A train failed on its build (CI's build or Godot job), not its entries:
# the files the compiler's errors name, matched to the one branch whose merge changed them, and that branch left out,
# the rest made a train again at once. Before, such a train was halved: 2026-12-14, train 5123dd02b (465, 473, 474,
# 476, 481, 482) failed on stage-474's world.cpp (std::fabs without <cmath>, the Godot job's build alone), and halving
# would have taken some three more CI rounds to leave it out. Where no error names a file, or more than one branch (or
# none) changed the files named (a header another branch changed, say), halved as before.
COMPILE_ERROR = re.compile(r"(?:^|[\s'\"(])((?:/|\.{1,2}/)?[\w.+/-]+\.(?:c|cc|cpp|cxx|h|hh|hpp|hxx|inc|glsl|mm|m))"
                           r":(\d+)(?::\d+)?:\s+(?:fatal\s+)?error:")
BUILD_JOBS = ("build", "godot")
BUILD_LOGS_MOST = 3


def compile_errors(text):
    """The source files TEXT's compiler errors name ("path:line[:col]: [fatal ]error:"), as written."""
    return sorted({p for p, _ in COMPILE_ERROR.findall(text)})


def compile_error_lines(text):
    """TEXT's compiler errors as (path as written, line)."""
    return sorted({(p, int(n)) for p, n in COMPILE_ERROR.findall(text)})


def named(path, f):
    """Whether a compiler's PATH (absolute, or relative to its build folder: ../core/src/x.cpp) is the repository's F."""
    p = path
    while p.startswith(("../", "./")):
        p = p[3:] if p.startswith("../") else p[2:]
    return bool(p) and (p == f or p.endswith("/" + f) or f.endswith("/" + p))


def build_logs(run, why, lookup=None, fetch=None):
    """The failed build and Godot jobs' logs of RUN (WHY: run_failures's lines, "<job>: failure (...)"): {job: text}."""
    names = [w.split(": ", 1)[0] for w in why if ": failure" in w]
    names = [n for n in names if ci.job_kind_of(n) in BUILD_JOBS][:BUILD_LOGS_MOST]
    if not names:
        return {}
    r = os.environ.get("GITHUB_REPOSITORY") or (ci.repo() if not (lookup and fetch) else "o/r")
    lookup = lookup or (lambda p: json.loads(ci.gh("api", p)))
    fetch = fetch or (lambda job_id: ci.gh("run", "view", str(run), "-R", r, "--job", str(job_id), "--log-failed"))
    ids = {j.get("name"): j.get("id") for j in lookup(f"repos/{r}/actions/runs/{run}/jobs?filter=latest&per_page=100")
           .get("jobs", [])}
    return {n: fetch(ids[n]) for n in names if ids.get(n)}


def blame_branches(tip, main_tip, heads, carried, lines):
    """(Stage 493) The one carried entry whose own commits wrote every one of LINES ([(file, line)]) as they stand at
    TIP (git blame), its commits those its merge brought (HEADS[i]'s second parent, not main's); else None."""
    owners = set()
    for f, n in lines:
        got = L.git("blame", "--porcelain", "-L", f"{n},{n}", tip, "--", f, check=False)
        sha = (got.stdout.split() or [""])[0] if got.returncode == 0 else ""
        if not re.fullmatch(r"[0-9a-f]{40}", sha):
            return None
        mine = [i for i, h in enumerate(heads)
                if L.git("merge-base", "--is-ancestor", sha, f"{h}^2", check=False).returncode == 0
                and L.git("merge-base", "--is-ancestor", sha, main_tip, check=False).returncode != 0]
        if not mine:
            return None
        owners.add(mine[0])  # (the first merge that brought it: a later branch merged that one's tip)
    return carried[owners.pop()][0] if len(owners) == 1 else None


def build_culprit(tip, main_tip, carried, url, failures=None, logs=None, diff=None, blamed=None):
    """(Stage 493) A train that failed on its build: (entry, the files its errors name, the log kept), the one branch
    whose merge changed them; or None (halve)."""
    run = run_of(url)
    if not run:
        return None
    try:
        got = (failures or ci.run_failures)(run)
        if got.get("only_tests"):
            return None  # (its entries: Stage 337's search)
        texts = (logs or build_logs)(run, got.get("why") or [])
    except (ci.Offline, OSError, ValueError, KeyError, RuntimeError) as e:
        log(f"the train {tip[:9]}: its build's log not read ({str(e)[:100]}): halved")
        return None
    errors = sorted({p for t in texts.values() for p in compile_errors(t)})
    if not errors:
        if texts:
            log(f"the train {tip[:9]}: its build failed, no compiler error naming a file ({', '.join(texts)}): halved")
        return None
    heads = prefixes(main_tip, tip, carried)
    if None in heads:
        log(f"the train {tip[:9]}: its merges not found one a branch: halved")
        return None
    diff = diff or (lambda a, b: L.out("diff", "--name-only", a, b).split())
    by = []
    for i, (e, _) in enumerate(carried):
        files = diff(main_tip if i == 0 else heads[i - 1], heads[i])
        hit = sorted({f for f in files for p in errors if named(p, f)})
        if hit:
            by.append((e, hit))
    if len(by) > 1:  # (more than one changed the file: the lines in error, by whose commit wrote them)
        lines = sorted({(f, n) for t in texts.values() for p, n in compile_error_lines(t) for _, hit in by for f in hit
                        if named(p, f)})
        who = (blamed or blame_branches)(tip, main_tip, heads, carried, lines)
        if who is not None:
            by = [(e, hit) for e, hit in by if e is who]
    if len(by) != 1:
        log(f"the train {tip[:9]}: its build failed in {', '.join(errors[:4])}, changed by "
            + (", ".join(e["branch"] for e, _ in by) if by else "none of its branches") + ": halved")
        return None
    e, hit = by[0]
    logf = os.path.join(L.cache_dir(), f"train.build.{tip[:9]}.log")
    with open(logf, "w") as f:
        for name, text in texts.items():
            f.write(f"== {name}\n" + "\n".join(l for l in text.splitlines() if "error" in l.lower())[:20000] + "\n")
    log(f"the train {tip[:9]} failed on its build in {', '.join(hit[:4])}: {e['branch']}'s merge brought what failed")
    return e, hit, logf


def halves(n):
    """A failed train of N: the first half, gated alone next (the rest wait for the next train)."""
    return max(1, n // 2)


LAND_STACK = os.environ.get("LAND_STACK", "1")
STACK_POLL_S = float(os.environ.get("LAND_STACK_POLL_S", "15"))
# (Stage 630, docs/TDD_630_RECORDS_BESIDE_THE_LANE.md) what a train's points and records made again on its tip commit:
# a tip moved by these alone keeps its early run (to its end) for CI's gate on the new tip to start from
RECORD_FILES = ("bench/verify/", "bench/sessions/", "data/times.json", "data/pace.json", "data/shares.json")
LAND_EARLY_KEEP = os.environ.get("LAND_EARLY_KEEP", "1")
EARLY_KEEP_MOST_S = float(os.environ.get("LAND_EARLY_KEEP_MOST_S", "2700"))
EARLY_KEEP_POLL_S = 60.0


# (Stage 1010, docs/TDD_1010_MOVED_TIP_AT_ONCE.md; Flow's measure of 2026-12-23: 12 game trains' tips moved by their records,
# each pushed only once its early run ended, 20-25 minutes a train, 194 in all) A tip its records alone moved is pushed at
# once to its train's moved ref (land/train-moved, -moved2, -moved-2: preland.yml cancels a run on the same ref), its
# early run left to its end beside it: the moved tip's plan starts from what the early run's shards passed by then
# (gate.yml, tools/ci.py early-results). LAND_MOVED_AT_ONCE=0: the early run waited for, as before.
LAND_MOVED_AT_ONCE = os.environ.get("LAND_MOVED_AT_ONCE", "1")


# (Stage 1012; Gate's review of 1010) {moved tip: its early run's tip}: once the moved tip's run has planned (its shards
# are there), nothing the early run finishes is used, and its shards' runners are freed for the moved run's
MOVED_FROM = {}
LAND_EARLY_ENDS = os.environ.get("LAND_EARLY_ENDS", "1")


def planned(run, lookup=None):
    """(Stage 1012) Whether RUN's plan is done: a shard job of it is there; None where GitHub does not answer."""
    try:
        r = os.environ.get("GITHUB_REPOSITORY") or (ci.repo() if not lookup else "o/r")
        got = (lookup or (lambda p: json.loads(ci.gh("api", p))))(f"repos/{r}/actions/runs/{run}/jobs?filter=latest&per_page=100")
    except (ci.Offline, OSError, ValueError, KeyError):
        return None
    return any(ci.job_kind_of(j.get("name") or "") == "shard" for j in got.get("jobs", []))


def early_ended(tip, url, is_planned=None, cancel=None):
    """(Stage 1012) TIP's early run (MOVED_FROM) cancelled once TIP's run (URL) has planned: True where it was."""
    early = MOVED_FROM.get(tip)
    if not early or LAND_EARLY_ENDS == "0" or not run_of(url) or not (is_planned or planned)(run_of(url)):
        return False
    MOVED_FROM.pop(tip, None)
    got = (cancel or cancel_early)(early)
    log(f"{tip[:9]}'s run has planned: the early run on {early[:9]} cancelled, its runners freed ({got or 'not seen'})")
    return True


def moved_ref(ref):
    """(Stage 1010) The ref a game train's tip its records moved is pushed to beside REF's early run."""
    return re.sub(r"^land/train", "land/train-moved", ref or TRAIN_REF, count=1)


def early_on(tip, ref):
    """(Stage 1010) Whether TIP was pushed before its gate: to REF while its points were checked (Stage 397), or to REF's
    moved ref when its records moved it."""
    return EARLY.get(tip) is not None and EARLY.get(tip) in (ref, moved_ref(ref))


def moved_at_once(tip, entries, ref, early):
    """(Stage 1010) TIP, moved from EARLY by its records alone, pushed now to REF's moved ref: True where pushed (EARLY)."""
    if LAND_MOVED_AT_ONCE == "0" or kind_of(lane_of_ref(ref)[0]) == "tools":
        return False
    to = moved_ref(ref)
    r = L.git("push", "-q", "--force", "origin", f"{tip}:refs/heads/{to}", check=False)
    if r.returncode != 0:
        log(f"{tip[:9]}: not pushed to {to} ({r.stderr.strip()[-120:]}): the early run on {early[:9]} waited for")
        return False
    EARLY[tip] = to
    MOVED_FROM[tip] = early
    log(f"{tip[:9]} pushed to {to} at once: its plan starts from what the early run on {early[:9]} passed by then "
        "(that run left to its end beside it)")
    return True


def records_only(files):
    """(Stage 630) Whether FILES (what moved a train's tip after its early push) are all records the train makes."""
    return bool(files) and all(f.startswith(RECORD_FILES) or f in RECORD_FILES for f in files)


def early_kept(sha, state_of=None, most_s=None, poll_s=None, sleep=time.sleep, now=time.time):
    """(Stage 630) The early run on SHA waited for to its end (its gate state saved: CI's gate on the moved tip starts
    from its passes, tools/ci.py train-states, and runs what reads the records made again: their keys moved), MOST_S at
    most: its state then ('none' where GitHub shows no run on it)."""
    state_of = state_of or L.ci_state
    most_s = EARLY_KEEP_MOST_S if most_s is None else most_s
    poll_s = EARLY_KEEP_POLL_S if poll_s is None else poll_s
    end = now() + most_s
    while True:
        state, _ = state_of(sha)
        if state in ("ok", "failed", "cancelled", "none", "offline") or now() >= end:
            return state
        sleep(poll_s)


# (Stage 1089; Watch, 2026-12-23 23:40) a train's early run (pushed while its records are made, Stage 397) that fails
# an entry no record explains (not a golden record's check, a session's, a pace's or a share's; not main's known
# failure) has its verdict: the train cannot pass. Its records stop there (the runs not started are not; the tip as it
# was), and it is judged on that run, as any failed train (its culprit found, or halved). a995738ba: its early run
# failed lab_tests.phase_family.1 (951's own) by 23:38, while its records, times and paces were made past 23:40, then a
# second CI round. LAND_EARLY_FATAL=0: its records made to their end, as before
EARLY_FATAL_ON = os.environ.get("LAND_EARLY_FATAL", "1")
EARLY_FATAL = {}  # tip -> the entries its early run failed that no record explains
EARLY_LOOK_S = float(os.environ.get("LAND_EARLY_LOOK_S", "120"))
# (Stage 1244, docs/TDD_1244_TIMES_ARE_MADE_AGAIN.md; Watch, 2026-12-24 18:27) lab_tests.times.* hold data/times.json, whose marked
# rows the train makes again with the records (Stage 1082); SESSION_ENTRY's hold the sessions, which it plays again (Stage 277).
# dd36b7bdf: 1167 and main had each changed the demo's time, the merge kept main's, and lab_tests.times.2 stopped the very
# records that would have mended it. LAND_TIMES_MADE=0: they stop the records, as before
RECORDISH = re.compile(r"^(verify_golden\.|session_record|[a-z_]+_session(_|\.|$)|pace_|shares_drift|times_"
                       + ("" if os.environ.get("LAND_TIMES_MADE", "1") == "0" else r"|lab_tests\.times\.") + ")")


def early_fatal(names, known=None):
    """(Stage 1089) Of NAMES (failed entries), those no record explains and main does not fail already (KNOWN). (Stage
    1395) NAMES {tree: [name]}: forgiven by main's known failure in that tree alone, as the gate's end forgives."""
    made = lambda n: RECORDISH.match(n) or (os.environ.get("LAND_TIMES_MADE", "1") != "0" and SESSION_ENTRY.match(n))
    if isinstance(names, dict):
        return sorted({n for tree, ns in names.items() for n in ns if not made(n) and not known_in(n, tree, known or {})})
    return sorted(n for n in names if not made(n) and n not in (known or {}))


def failed_jobs(run, lookup=None):
    """(Stage 1089) How many of RUN's jobs have failed so far (one question); None where GitHub does not answer. (Stage
    1395) A job that may fail (ci.MAY_FAIL) is none: 5757f3040's three compile jobs, refused by GitHub's rate limit, had
    its records stopped at 14:07 and its eight stages marked as a failed train's, its build going on without them."""
    try:
        r = os.environ.get("GITHUB_REPOSITORY") or (ci.repo() if not lookup else "o/r")
        got = (lookup or (lambda p: json.loads(ci.gh("api", p))))(f"repos/{r}/actions/runs/{run}/jobs?filter=latest&per_page=100")
    except (ci.Offline, OSError, ValueError, KeyError):
        return None
    return sum(1 for j in got.get("jobs", []) if j.get("conclusion") == "failure"
               and ci.job_kind(j.get("name") or "") not in ci.MAY_FAIL)


# (Stage 1090; Watch, 2026-12-23 23:50) a train one of whose branches was taken out (train.py out, a land of its own)
# ends at the conductor's next look: its records stop (looked at with its early run), its CI wait stops, and settle
# makes it again without it (Stage 1035). Until now only a train whose every branch was out ended before its push to
# main: 4733d31cc, carrying 951 (out at 23:41) and 1061 (23:42), was pushed to CI at 23:48 for nothing.
# LAND_OUT_ENDS=0: only where every branch is out, as before
OUT_ENDS = os.environ.get("LAND_OUT_ENDS", "1")
# (Stage 1291, docs/TDD_1291_LET_GO_BEFORE_ITS_RECORDS.md; Watch, 2026-12-25 00:24) the trains ended while one was being made on
# them (their tips): one whose records had not begun had nothing to stop yet, and made them all (17 min) to be dropped
LET_GONE = set()
LET_GO = []  # (Stage 1090) the threads letting a stacked train being made go (self-tests join them)


def remade_from(entries, which, items=None):
    """(Stage 1090) A failed train's branches made again (halved, its culprit left out): those still queued at the tip
    that rode (still_queued); one taken out or queued again at another tip meanwhile waits for its own round.
    LAND_OUT_ENDS=0: all of them, as before."""
    return entries if OUT_ENDS == "0" else still_queued(entries, which, items)


def early_fatal_watch(tip, main_tip, scratch, done, state_of=None, failed_of=None, failures_of=None, known_of=None,
                      look_s=None, names=(), out_of=None):
    """(Stage 1089) While DONE is not set: TIP's early run looked at every LOOK_S; once a job has failed, its entries
    read; one no record explains stops SCRATCH's records (L.STOPS) and is kept in EARLY_FATAL. Ends with the run."""
    state_of, failed_of = state_of or L.ci_state, failed_of or failed_jobs
    failures_of = failures_of or (lambda run: ci.run_failures(run, cache=False))
    known_of = known_of or (lambda: main_known(main_tip) or {})
    look_s = EARLY_LOOK_S if look_s is None else look_s
    seen = 0
    out_of = out_of or carried_out
    while not done.wait(look_s):
        try:
            out = out_of(list(names)) if names and OUT_ENDS != "0" else []
            if out:  # (Stage 1090) a branch taken out: its records stop, settle makes it again without it
                e = L.STOPS.get(scratch)
                if e is not None:
                    e.set()
                log(f"the train {tip[:9]}: {', '.join(out)} taken out of the queue: its records stop (Stage 1090)")
                return
            state, url = state_of(tip)
            run = run_of(url)
            if not run:
                continue
            n = failed_of(run)
            if n and n > seen:
                seen = n
                got = failures_of(run)
                failed = {t: v for t, v in got.get("entries", {}).items() if v}
                fatal = early_fatal(failed, known_of()) or ([f"its {got['why'][:80]}"] if got.get("why") and not failed else [])
                if fatal:
                    EARLY_FATAL[tip] = fatal
                    e = L.STOPS.get(scratch)
                    if e is not None:
                        e.set()
                    log(f"the train {tip[:9]}: its early run failed {', '.join(fatal[:4])}, which no record explains: "
                        "its records stop, it is judged on that run (Stage 1089)")
                    return
            if state in ("ok", "failed", "cancelled"):
                return
        except Exception as err:  # (a look that fails is tried again; the records go on)
            log(f"the train {tip[:9]}: its early run not read ({type(err).__name__}: {str(err)[:120]})")


def prepare(entries, base, scratch, on=None, ref=None, push=None, rebase=False, carry=None):
    """The train for ENTRIES made on BASE (main's tip; (Stage 309) or ON, the train it is stacked on): those left out
    told and out of the queue, the rest 'on its way'. (tip, carried), or None when none is left. (Stage 397) REF, the
    train's branch: CI's run started on the merged tip while its points are checked (PUSH: push_early); a tip that
    then moved (points made again, a branch left out) cancels it where no later push to REF will."""
    pushed = []
    early = None
    watching = threading.Event()
    if ref:
        def early(tip, carried):
            if on is not None and on in LET_GONE:
                L.STOPS[scratch] = threading.Event()
                L.STOPS[scratch].set()
                log(f"the train {on[:9]} below ended: {tip[:9]}, made on it, makes no records and no early run (Stage 1291)")
                return
            if (push or push_early)(tip, [e for e, _ in carried], ref):
                pushed.append(tip)
                if EARLY_FATAL_ON != "0":  # (Stage 1089) its early run read while its records are made
                    L.STOPS[scratch] = threading.Event()
                    threading.Thread(target=early_fatal_watch, args=(tip, base, scratch, watching), daemon=True,
                                     kwargs={"names": [e["branch"] for e, _ in carried]}).start()
                    if on is not None and on in LET_GONE:  # (Stage 1291: it ended between the look above and here)
                        L.STOPS[scratch].set()
    try:
        tip, carried, left = make_train(entries, base, scratch, early=early, **({"rebase": True} if rebase else {}),
                                        **({"carry": carry} if carry else {}))
    finally:
        watching.set()
        L.STOPS.pop(scratch, None)
    if pushed and (pushed[0] != tip or not carried):
        moved = L.out("diff", "--name-only", pushed[0], tip, cwd=scratch).split() if carried else []
        keep = carried and LAND_EARLY_KEEP != "0" and records_only(moved)
        log(f"the train's early run on {pushed[0][:9]}: its tip moved to {tip[:9]}"
            + ("" if carried else " (no branch left): cancelled")
            + (f" by its records alone ({len(moved)} files): kept to its end, CI's gate on {tip[:9]} starts from its "
               "passes" if keep else ""))
        EARLY.pop(pushed[0], None)
        if not carried:
            cancel_early(pushed[0])
        elif keep and moved_at_once(tip, [e for e, _ in carried], ref, pushed[0]):  # (Stage 1010)
            pass
        elif keep:
            log(f"the train's early run on {pushed[0][:9]}: {early_kept(pushed[0])}")
    with Queue() as q:  # (Stage 1273) one mended and queued again since: its new tip stays, and its state
        q.items, newer = dequeued_at(q.items, [e for e, _, _ in left])
    for e, why, what in left:
        if e["branch"] in newer:
            log(f"{e['branch']}: {why} at {e['tip'][:9]}: left out; queued again since at another tip: that one stays queued")
            continue
        hint = {"conflict": "merge main in by hand (the drivers do the bookkeeping), then make land again",
                "records": records_hint(what),
                "build": "the merged build its records are made on failed (train_files: its last lines): merge main "
                         "into the branch and fix its build, then make land again",
                "version": "its CHANGELOG.md with its version given does not lint (train_files: the lint's lines): "
                           "an Unreleased entry goes first, above every version; fixed on the branch (a CHANGELOG "
                           "change after the sign-off needs none again), then make land again"}[why]
        # (Stage 337) a build's failure is told as "failed" (with its own hint): a waiter on an older branch's tools
        # knows no other outcome by that name, and would wait on
        outcome(e["branch"], "failed" if why == "build" else why, train_files=what, train_hint=hint)
        log(f"{e['branch']}: {why} ({', '.join(what)[:200]}): left out")
    if not carried:
        return None
    names = [e["branch"] for e, _ in carried]
    log(f"the train {tip[:9]} on " + (f"main's {base[:9]}" if on is None else f"the train {on[:9]} (stacked)")
        + f": {', '.join(names)}")
    out = set(carried_out(names)) if OUT_ENDS != "0" else set()  # (Stage 1090) taken out while it was made: kept so
    for e, _ in carried:                                             # (4733d31cc wrote over 951's and 1061's at 23:48)
        if e["branch"] not in out:
            outcome(e["branch"], "on its way", train_with=names)
    return tip, carried


class Gating:
    """(Stage 309) A train's gates (gates) on a thread of their own: a train stacked on it is made and gated
    meanwhile; HALT ends its wait for CI."""

    def __init__(self, scratch, tip, carried, ref, run=None, moved=None):
        self.halt, self.result = threading.Event(), None
        run = run or gates
        import inspect  # (Stage 1076) MOVED to a gates that asks it (the self-tests' own take none)
        kw = {"moved": moved} if moved and "moved" in inspect.signature(run).parameters else {}

        def go():
            try:
                self.result = run(scratch, tip, [e for e, _ in carried], ref=ref, halt=self.halt, **kw)
            except Exception as err:  # (said as a failed local tier: the conductor's own errors are its, Stage 318)
                self.result = ("fail", "failed", f"the gates met an error: {type(err).__name__}: {err}")
        self.thread = threading.Thread(target=go, daemon=True)
        self.thread.start()

    def alive(self):
        return self.thread.is_alive()

    def wait(self, s=None):
        self.thread.join(s)


# (Stage 791, docs/TDD_791_STACKED_KEPT.md) A stacked train whose train below passed CI but did not land (main moved,
# its verdict not carried: made again) was dropped, its CI run cancelled: 7 from 14:00 to 18:30 on 12-22. Its own verdict
# is kept now and settled over main as any train's is: its branches land where it carries over (carried_over: what the
# train below changed counts as main's move), else they are made again. LAND_STACK_KEEP=0: dropped, as before.
STACK_KEEP = os.environ.get("LAND_STACK_KEEP", "1")


def unstacked(tip, carried, gating, why):
    """(Stage 309) A stacked train whose base did not land: its gates halted, its CI run cancelled, its branches
    queued again as they were (gated again on the next train)."""
    gating.halt.set()
    gating.wait()
    local, state, url = gating.result or ("ok", "stopped", "")
    if state not in ("ok", "failed", "cancelled"):
        cancel_run(url)
    for e, _ in carried:
        outcome(e["branch"], "queued", train_with=None, train_hint=f"stacked on a train that did not land ({why}): "
                "gated again on the next")
    log(f"the stacked train {tip[:9]}: {why}: its {len(carried)} branches wait for the next train")


def newer_entries(names, which="game", lane_of=None):
    """(Stage 309) The queue's branches not in a train under way (NAMES): queued since it was made; (Stage 375) of lane
    WHICH alone; (Stage 1318) nor another conductor's, one that ends with its trains (its lanes' locks)."""
    taken = claimed_elsewhere(which)  # (Stage 743) a second lane's branch rides no stacked train of the first's
    taken |= {b for w in LANES if w != which for b in lane_elsewhere(w) or []}  # (read before the queue: Stage 855)
    with Queue() as q:
        items = [e for e in q.items if e["branch"] not in names and e["branch"] not in taken]
    return lane(in_lane(items, which, lane_of))  # (Stage 371) the highest priority's alone


class Making:
    """(Stage 630) A stacked train made (prepare: its merges, its points and records made again on its tip, minutes to
    hours) on a thread of its own, so the train below settles as soon as its gates end: 586's train passed CI at 10:08
    on 2026-12-20 and landed at 11:25, behind 589's records made again on the train stacked on it."""

    def __init__(self, entries, base, which):
        self.result = None

        def go():
            try:
                self.result = prepare(entries, base, scratch_dir(1, which), on=base, ref=train_ref(1, which))
            except Exception as err:  # (its branches stay queued: made again on the next train)
                log(f"the stacked train on {base[:9]} not made: {type(err).__name__}: {err}")
        self.thread = threading.Thread(target=go, daemon=True)
        self.thread.start()

    def alive(self):
        return self.thread.is_alive()

    def wait(self, s=None):
        self.thread.join(s)


def unmade(made, why):
    """(Stage 630) A stacked train made while the train below failed or did not land, never gated: its branches queued
    again as they were, its early run cancelled."""
    tip, carried = made
    if EARLY.pop(tip, None):
        cancel_early(tip)
    for e, _ in carried:
        outcome(e["branch"], "queued", train_with=None, train_hint=f"stacked on a train that did not land ({why}): "
                "gated again on the next")
    log(f"the stacked train {tip[:9]}: {why}: its {len(carried)} branches wait for the next train")


# (Stage 821, docs/TDD_821_OLD_TOOLS_NO_NEW_TRAIN.md; the inbox, 2026-12-22) set where this conductor handed over to
# one on main's newer tools (Stage 506): it makes no new train, no stacked one and no train made again, and its lane
# ends with the train it has; its branches stay queued for the new one. The conductor of 18:24 kept its game lane
# three hours on older tools by trains made again, and at 21:25 left 665, 698 and 725 out for a CHANGELOG the tools
# of 805 version well.
HANDED = threading.Event()


# (Stage 1347, docs/TDD_1347_BEHIND_THE_SECOND_LANE.md; the inbox, 2026-12-25 08:29: no game stage landed in an hour, 22 queued) a
# set remade in the second lane is gated there, and while it is no first lane boards what is over it (Stage 1122): with a
# set in the first lane those ride stacked behind it, but the second lane stacked nothing, so the first lane stood idle
# (12-25 from 07:51). Now the second lane stacks them on its set while the first has no train. LAND_SECOND_STACKS=0: as before
SECOND_STACKS = os.environ.get("LAND_SECOND_STACKS", "1")


@beside
def self_test_1392():
    """(Stage 1392) One game lane, by the conductor itself: branches queued while a game train gates ride one stacked on it, never
    one of a second lane, and land after it. The first train failed: the stacked one, gated with the culprit's change, never
    lands, its branches still queued, and the next train carries them with the first's others, the culprit left out alone. No
    train over TRAIN_MOST. Two lanes where LAND_GAME_LANES says so; a tooling lane never off."""
    import contextlib
    import io
    import tempfile
    names = ("prepare", "gates", "settle", "cancel_run", "cancel_early", "outcome", "newer_entries", "scratch_dir", "STACK_POLL_S", "LAND_STACK",
             "STACK_KEEP", "boarded", "tools_print", "STOP_RETRY_S", "LAND_OWN_GATE", "main_now", "apart_from", "DIRECT", "GAME_LANES", "HANDED",
             "LET_GO", "running_noted", "already_on_main", "behind_looked_at", "BATCH")
    saved, saved_out, was = {k: globals()[k] for k in names}, L.out, os.environ.get("LAND_STATE_DIR")
    here = L.out("rev-parse", "HEAD", cwd=ROOT)  # (a tip that is a commit: the round looks)
    entry = lambda n: {"branch": f"stage-{n}", "tip": here, "at": n, "stage": n}
    assert [w for w in ("game", "tools", "game-2", "tools-2", "game-3") if lane_off(w)] == [
        w for w in ("game-2", "game-3") if int(w[-1]) > GAME_LANES]

    def run(culprit=None, later=(503, 504), lanes=1):
        trains, said, landed, first, rounds = [], [], [], threading.Event(), []

        def looked(es, main):  # (once a round of the conductor)
            rounds.append(1)
            return es

        def fake_prepare(entries, base, scratch, on=None, ref=None, rebase=False, **_):
            tip = f"{len(trains):040d}"
            trains.append(([e["stage"] for e in entries], ref, on))
            if len(trains) == 1:
                with Queue() as q:
                    q.items += [entry(n) for n in later]
            if len(trains) == 2:
                first.set()
            return tip, [(e, "c") for e in entries]

        def fake_gates(scratch, tip, entries, ref=None, halt=None):
            if int(tip) == 0:
                first.wait(10)
                n, until = len(rounds), time.time() + 20  # (whole rounds beside this gate, not seconds: a second lane had its turn)
                while len(rounds) < n + 4 and time.time() < until:
                    time.sleep(0.005)
                assert len(rounds) >= n + 4, "the conductor's rounds stopped while the first train gated"
            elif halt is not None and culprit and int(tip) == 1:
                halt.wait(5)
                return "ok", "stopped", "https://x/actions/runs/88"
            return "ok", "failed" if culprit in [e["stage"] for e in entries] else "ok", "u"

        def fake_settle(tip, main_tip, carried, names, local, state, url, ref, **_):
            out = set(names) if state == "ok" else {f"stage-{culprit}"}
            with Queue() as q:
                q.items = dequeued(q.items, out)
            landed.extend(sorted(out) if state == "ok" else [])
            return names if state == "ok" else []

        def newer(aboard, which="game", lane_of=None):
            with Queue() as q:
                return lane([e for e in q.items if e["branch"] not in aboard and e["branch"] not in claimed_elsewhere(which)])
        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
            os.environ["LAND_STATE_DIR"] = d
            with Queue() as q:
                q.items = [entry(501), entry(502)]
            globals().update(prepare=fake_prepare, gates=fake_gates, settle=fake_settle, newer_entries=newer, cancel_run=lambda u: None,
                             cancel_early=lambda *a, **k: None, outcome=lambda b, train, **more: said.append((b, train)),
                             scratch_dir=lambda n=0, which="game": f"s{n}{which}", STACK_POLL_S=0.01, LAND_STACK="1", STACK_KEEP="1",
                             boarded=lambda es, aboard=(), **_: es, tools_print=lambda root=None: {}, STOP_RETRY_S=0, LAND_OWN_GATE="0",
                             main_now=lambda: "M", apart_from=lambda entries, theirs, main: entries, DIRECT="0", GAME_LANES=lanes,
                             HANDED=threading.Event(), LET_GO=[], running_noted=lambda *a, **k: None,
                             already_on_main=lambda es, main: [], behind_looked_at=looked, BATCH="1")
            L.out = lambda *a, **k: "m" * 40
            try:
                assert conduct(poll_s=0.01, lane_of=lambda e: "game") == 0
                for t in LET_GO:
                    t.join(10)
            finally:
                L.out = saved_out
        return trains, said, landed
    self_test_506(game_lanes=1)  # (the handover: a game train an older conductor still runs is left its lane)
    try:
        trains, said, landed = run()
        assert trains == [([501, 502], train_ref(0), None), ([503, 504], train_ref(1), "0" * 40)], trains
        assert landed == [f"stage-{n}" for n in (501, 502, 503, 504)] and not said, (landed, said)
        trains, said, landed = run(culprit=501)
        assert trains[:2] == [([501, 502], train_ref(0), None), ([503, 504], train_ref(1), "0" * 40)], trains
        assert trains[2] == ([502, 503, 504], train_ref(0), None) and len(trains) == 3, trains
        assert landed == ["stage-502", "stage-503", "stage-504"] and {t for _, t in said} == {"queued"}, (landed, said)
        trains, said, landed = run(later=range(503, 503 + 2 * TRAIN_MOST))
        assert max(len(t[0]) for t in trains) == TRAIN_MOST and len(landed) == 2 + 2 * TRAIN_MOST, trains
        assert not any(t[1] in (train_ref(0, "game-2"), train_ref(1, "game-2")) for t in trains), trains
        assert any(t[1] == train_ref(0, "game-2") for t in run(lanes=2, later=range(503, 503 + 2 * TRAIN_MOST))[0]), "two lanes, as before"
    finally:
        globals().update(saved)
        L.out = saved_out
        if was is None:
            os.environ.pop("LAND_STATE_DIR", None)
        else:
            os.environ["LAND_STATE_DIR"] = was
        unclaim("game"), unclaim("game-2")


def second_stacks(which, newer, names, path=None, busy=None, boards=None):
    """(Stage 1347) Of NEWER, the queued entries second lane WHICH stacks on its train of NAMES: where that train is WHICH's
    remade set and the first lane of its kind has no train, those the first lane is refused for a remade set (Stage 1122)
    and WHICH is not. One the first lane may board is left to it."""
    if SECOND_STACKS != "1" or not newer or (busy or lane_elsewhere)(kind_of(which)) is not None:
        return []
    record = proven_read(path or protected_path()).get(which)
    if not isinstance(record, dict) or not names or not set(names) <= set(record.get("names") or ()):
        return []
    if boards is None:
        with Queue() as q:
            queued = {e["branch"] for e in q.items}
        boards = lambda lane_name, es: remade_apart(lane_name, es, queued, path)
    free = {e["branch"] for e in boards(kind_of(which), newer)}
    return [e for e in boards(which, newer) if e["branch"] not in free]


def conduct_once(entries, which="game"):
    """One train for ENTRIES (in the queue's order): what landed, [branch]; the outcomes written. (Stage 309) While
    its gates run, the branches queued since are made a train on its tip and gated at once (land/train2): landed
    after it where both pass; queued again where it does not land. (Stage 375) WHICH: the lane, its scratch and refs.
    (Stage 630) The stacked train is made on a thread (Making): the train below settles when its gates end, its
    stacked one's records still being made; the stacked one is gated once made, and settles only after the train
    below did and its own gates ended (one train moves main at a time, none before its records are made)."""
    if HANDED.is_set():  # (Stage 821)
        log(f"the conductor on older tools makes no new train: {', '.join(e['branch'] for e in entries)} wait for the new one")
        return []
    entries, apart = with_tops(entries)  # (Stage 1038) a part of a train (halved, one left out): never a base alone
    if apart:
        with Queue() as q:
            group = {e["branch"] for e in apart} | {x["branch"] for x in q.items if x.get("with") in {e["with"] for e in apart}}
            group |= {e["with"] for e in apart}
            q.items = dequeued(q.items, group)
        for b in sorted(group):
            outcome(b, "failed", train_hint=f"its train, carrying {', '.join(sorted(group))} queued together (make land "
                    "WITH=), failed and was split: the group out of the queue together; fixed, make land again on each")
        log(f"{', '.join(sorted(group))}: queued together, their train split: out of the queue together")
        if not entries:
            return []
    with PUSH_LOCK:  # (Stage 375) main as it is: not between another lane's push and its checkout's
        main_tip = L.out("rev-parse", L.MAIN)
    REBASED.pop(scratch_dir(0, which), None)
    made = prepare(entries, main_tip, scratch_dir(0, which), ref=train_ref(0, which), rebase=True)
    main_tip = REBASED.pop(scratch_dir(0, which), main_tip)  # (Stage 976) made again on a newer main: settled over it
    if made is None:
        return []
    tip, carried = made
    names = [e["branch"] for e, _ in carried]
    running_noted(which, tip, carried)  # (Stage 1388)
    gating, stacked, making = Gating(scratch_dir(0, which), tip, carried, train_ref(0, which),
                                     moved=lambda: doomed(which, tip, main_tip, carried)), None, None  # (Stage 1076)

    def gated(made2, base=tip):  # (Stage 1108) its own moved check, once the train below is main
        return (made2[0], made2[1], Gating(scratch_dir(1, which), made2[0], made2[1], train_ref(1, which),
                                           moved=lambda: stacked_doomed(which, made2[0], base, made2[1])))
    while gating.alive():
        gating.wait(STACK_POLL_S)
        if making is not None and not making.alive():
            made2, making = making.result, None
            if made2:
                stacked = gated(made2)
        if stacked is None and making is None and LAND_STACK != "0" and gating.alive() \
                and not HANDED.is_set():  # (Stage 821)
            newer = boarded(newer_entries(names, which), [e.get("stage") for e, _ in carried])  # (Stage 499: the queue's own rule, not past it)
            if "-" in which:  # (Stage 1347)
                newer = second_stacks(which, newer, names)
            got = claim(which, [e["branch"] for e in newer])  # (Stage 743: none a second lane took meanwhile)
            newer = [e for e in newer if e["branch"] in got]
            if newer:
                making = Making(newer, tip, which)
                lane_noted(which, [e["branch"] for e in newer])  # (Stage 906)
    local, state, url = gating.result
    if stacked and state != "ok":
        unstacked(stacked[0], stacked[1], stacked[2], f"the train {tip[:9]} failed")
        stacked = None
    if making is not None and (state != "ok" or local != "ok") and OUT_ENDS != "0":
        # (Stage 1090; Watch, 2026-12-24 00:05) a train being made on one that failed is let go now, not after the
        # failed one is made again (halved, bisected: a whole train's round, its early run running all the while):
        # its records stopped (Stage 1089's STOPS), its branches queued again as they were
        LET_GONE.add(tip)  # (Stage 1291: before the look, so a stop asked for before its records begin is met there)
        e = L.STOPS.get(scratch_dir(1, which))
        if e is not None:
            e.set()
        let_go, why = making, f"the train {tip[:9]} failed"  # (on a thread: the failed train settles at once, Stage 630)

        def go():
            let_go.wait()
            if let_go.result:
                unmade(let_go.result, why)
        LET_GO.append(threading.Thread(target=go, daemon=True))
        LET_GO[-1].start()
        making = None
    # (Stage 1388) the lane's other scratch, for this train made again while it is held: free where nothing is stacked on it
    spare = {"spare": train_ref(1, which)} if state == "ok" and local == "ok" and stacked is None and making is None else {}
    landed = settle(tip, main_tip, carried, names, local, state, url, train_ref(0, which), **spare)
    if making is not None:  # (Stage 630) still made when the train below settled: gated once made, and only then
        making.wait()
        made2 = making.result
        if made2 and not (state == "ok" and landed):
            unmade(made2, f"the train {tip[:9]} " + ("failed" if state != "ok" else "did not land"))
            return landed
        if made2:
            stacked = gated(made2)
    if stacked:
        tip2, carried2, gating2 = stacked
        if not landed and not (state == "ok" and STACK_KEEP == "1"):
            unstacked(tip2, carried2, gating2, f"the train {tip[:9]} did not land")
            return landed
        if not landed:  # (Stage 791) its own verdict kept: settled over main as any train's (carried_over, else made again)
            log(f"the stacked train {tip2[:9]}: the train {tip[:9]} passed and did not land: its own verdict waited for, "
                "then settled over main")
            gating2.wait()
            local2, state2, url2 = gating2.result
            if state2 != "ok" or local2 != "ok":  # (its failure may be the train below's: queued again as they were)
                unstacked(tip2, carried2, gating2, f"the train {tip[:9]} did not land")
                return landed
            landed2 = settle(tip2, tip, carried2, [e["branch"] for e, _ in carried2], local2, state2, url2,
                             train_ref(1, which))
            return landed2 or landed
        running_noted(which, tip2, carried2)  # (Stage 1388: the train below landed)
        gating2.wait()
        local2, state2, url2 = gating2.result
        landed2 = settle(tip2, tip, carried2, [e["branch"] for e, _ in carried2], local2, state2, url2, train_ref(1, which),
                         **({"spare": train_ref(0, which)} if state2 == "ok" and local2 == "ok" else {}))
        return landed + (landed2 or [])
    return landed


@beside
def self_test_1347():
    """(Stage 1347) The game-2 lane's remade set gates and the game lane has no train: what the game lane is refused for that set
    rides stacked on it, what it may board is left to it; the set failed, the stacked train is thrown away, its branches queued
    again. No train is stacked with the game lane's own running, on a train that is no remade set, or with the mend off."""
    import contextlib
    import io
    import tempfile
    names = ("prepare", "gates", "settle", "cancel_run", "cancel_early", "outcome", "newer_entries", "scratch_dir", "STACK_POLL_S",
             "LAND_STACK", "boarded", "protected_path", "changed", "apart", "lane_elsewhere", "SECOND_STACKS",
             "HANDED", "LET_GO")
    saved, saved_out, was = {k: globals()[k] for k in names}, L.out, os.environ.get("LAND_STATE_DIR")
    own = {"a": ["native/a.cpp"], "over": ["native/a.cpp"], "apart": ["native/b.cpp"], "A" * 40: ["native/a.cpp"]}
    waiting = [{"branch": "stage-3", "tip": "over"}, {"branch": "stage-4", "tip": "apart"}]

    def run(state, busy=None, remade=True, on="1"):
        order, said, cancelled = [], [], []
        with tempfile.TemporaryDirectory() as d:
            os.environ["LAND_STATE_DIR"] = d
            path = os.path.join(d, "p.json")
            with Queue() as q:
                q.items = [{"branch": "stage-1", "tip": "a"}] + [dict(e) for e in waiting]
            if remade:
                protect("game-2", ["stage-1"], "A" * 40, "M", path)

            def fake_prepare(entries, base, scratch, on=None, ref=None, rebase=False):
                order.append(f"{'stacked' if on else 'made'} {','.join(e['branch'] for e in entries)} {ref}")
                if on:
                    EARLY["B" * 40] = ref
                return ("B" if on else "A") * 40, [(e, "c") for e in entries]

            def fake_gates(scratch, tip, entries, ref=None, halt=None):
                if tip[0] == "A":
                    time.sleep(0.3)
                    return "ok", state, "u1"
                if state != "ok" and halt is not None:
                    halt.wait(5)
                return "ok", "ok", "u2"

            def fake_settle(tip, main_tip, carried, names, local, state, url, ref, **_):
                order.append(f"{tip[0]} settled")
                return names if state == "ok" else []
            globals().update(prepare=fake_prepare, gates=fake_gates, settle=fake_settle, cancel_run=cancelled.append,
                             cancel_early=cancelled.append, outcome=lambda b, train, **more: said.append((b, train)),
                             STACK_POLL_S=0.01, LAND_STACK="1", boarded=lambda es, aboard=(): es,
                             scratch_dir=lambda n=0, which="game": f"s{n}{which}", newer_entries=lambda names, which="game": list(waiting),
                             protected_path=lambda: path, changed=lambda a, b, three_dot=False: own[b],
                             apart=lambda mine, theirs: not set(mine) & set(theirs), lane_elsewhere=lambda w: busy, SECOND_STACKS=on,
                             HANDED=threading.Event(), LET_GO=[])
            L.out = lambda *a, **k: "m" * 40
            REMADE_SAID.clear()
            try:
                with contextlib.redirect_stdout(io.StringIO()):
                    got = conduct_once([{"branch": "stage-1", "tip": "a"}], "game-2")
                for t in LET_GO:
                    t.join(10)
            finally:
                unclaim("game-2")
                EARLY.pop("B" * 40, None)
        return got, order, said
    first = f"made stage-1 {train_ref(0, 'game-2')}"
    stacked = f"stacked stage-3 {train_ref(1, 'game-2')}"
    try:
        got, order, said = run("ok")
        assert got == ["stage-1", "stage-3"] and order == [first, stacked, "A settled", "B settled"], (got, order)
        got, order, said = run("failed")
        assert got == [] and order == [first, stacked, "A settled"] and ("stage-3", "queued") in said, (got, order, said)
        for more in ({"busy": ["stage-9"]}, {"remade": False}, {"on": "0"}):
            got, order, said = run("ok", **more)
            assert got == ["stage-1"] and order == [first, "A settled"], (more, got, order)
    finally:
        globals().update(saved)
        L.out = saved_out
        REMADE_SAID.clear()
        if was is None:
            os.environ.pop("LAND_STATE_DIR", None)
        else:
            os.environ["LAND_STATE_DIR"] = was
    # a refused ask: asked again after a minute, a new tip at once
    asked, kept = [], (dict(OWN_GATE_ASKED), globals()["LAND_OWN_GATE"], globals()["DRY"], globals()["log"])
    refuse = lambda api, b, tip, wait=False: (asked.append(tip), (None, None, None, "not on origin: push it, then ask"))[1]
    globals().update(LAND_OWN_GATE="1", DRY=False, log=lambda m: None)
    try:
        ASK_REFUSED.clear()
        for at, tip in ((1000.0, "t1"), (1008.0, "t1"), (1016.0, "t2"), (1061.0, "t1")):
            assert not ask_gate("stage-1", tip, api=object(), ask=refuse, now=at)
        assert asked == ["t1", "t2", "t1"], asked
    finally:
        ASK_REFUSED.clear()
        OWN_GATE_ASKED.clear()
        OWN_GATE_ASKED.update(kept[0])
        globals().update(LAND_OWN_GATE=kept[1], DRY=kept[2], log=kept[3])


# (Stage 346) a flake (failed, then passed when run once more: gate_cache.py's GATE_RETRY) does not fail the train; it
# is said against the stage that last changed its test, in the log, land/flaky.jsonl and make land-status
def flaky_path():
    return os.path.join(L.cache_dir(), "flaky.jsonl")


def test_source(entry):
    """(Stage 346) An entry's test file: lab_tests.<file>.<n> in native/tests/game/test_<file>.cpp, chem_tests.<file>.<n>
    in native/tests/test_<file>.cpp; None for another."""
    m = re.match(r"(lab|chem)_tests\.([A-Za-z0-9_]+)\.", entry)
    if not m:
        return None
    return os.path.join("native", "tests", "game" if m.group(1) == "lab" else "", f"test_{m.group(2)}.cpp").replace("//", "/")


def owner_of(entry, rev=None, log_of=None):
    """(Stage 346) The stage that last changed ENTRY's test file on REV (main): its number, or None."""
    src = test_source(entry)
    if not src:
        return None
    log_of = log_of or (lambda f: L.out("log", "-1", "--format=%s", rev or L.MAIN, "--", f))
    m = re.search(r"Stage (\d+)", log_of(src) or "")
    return m.group(1) if m else None


def flakes_of(tip, local, url, failures=None):
    """(Stage 346) What the train's gates passed only when run once more: its local results' and CI's run's."""
    got = set()
    try:
        got |= set(json.load(open(results_path(tip))).get("flaky", []))
    except (OSError, ValueError):
        pass
    if local == "ok" and run_of(url):
        try:
            got |= set((failures or ci.run_failures)(run_of(url)).get("flaky", []))
        except (ci.Offline, OSError, ValueError, KeyError) as e:
            log(f"{tip[:9]}: CI's flakes not read ({e})")
    return sorted(got)


def note_flakes(tip, url, names, flakes, owner=None):
    """(Stage 346) Each flake said in the log and kept in land/flaky.jsonl, with its test's last stage."""
    owner = owner or owner_of
    for n in flakes:
        o = owner(n)
        log(f"flaky on the train {tip[:9]}: {n} failed, then passed" + (f" (its test last changed by Stage {o})" if o else ""))
        with open(flaky_path(), "a") as f:
            f.write(json.dumps({"at": int(time.time()), "entry": n, "owner": o, "train": tip, "url": url,
                                "with": names}) + "\n")
    return flakes


def soft_file(f):
    """(Stage 746) A file two lands both change and still merge apart: the documents (every stage adds its lines)."""
    return f.startswith("docs/") or f in ("README.md", "CLAUDE.md")


HARD_REACH = re.compile(r"(\.(h|hpp|hh|inc|inl|cmake)$|(^|/)CMakeLists\.txt$|^data/|^native/datagen/|^native/tables/)")


def game_reached(own, moved, impact_map=None):
    """(Stage 746) The entries a game train's change (OWN: its game files) and main's (MOVED: main's game files since the
    train was made) both reach, by the impact map's sources, data and test file; None where it cannot be told: a
    header, a CMakeLists.txt, data/ or the generated tables' sources on either side (they reach every entry that
    includes or embeds them, which the map does not hold), or a test file of the train's no entry is mapped from."""
    if not own or not moved:
        return []
    if any(HARD_REACH.search(f) for f in set(own) | set(moved)):
        return None
    if impact_map is None:
        import impact
        impact_map = impact.load() or {}
    if not impact_map:
        return None
    files_of = lambda m: {x for x in (m.get("sources") or []) if not x.startswith("gen:")} | set(m.get("data") or []) \
        | ({m["test_file"]} if m.get("test_file") else set())
    mapped = set()
    both = []
    own, moved = set(own), set(moved)
    for name, m in impact_map.items():
        files = files_of(m)
        mapped |= files
        if files & own and files & moved:
            both.append(name)
    tests = {f for f in own if f.startswith("native/tests/")}
    if tests - mapped:
        return None  # (a new test file's entries: what they read is not known yet)
    return sorted(both)


# (Stage 746, docs/TDD_746_GAME_CARRY.md; design C (b)) A game train's verdict over another game train's land: before, any
# game file main changed meanwhile gated it again, and any file both changed (docs/ARCHITECTURE.md, which every stage
# adds lines to) too. With two lanes of each kind (Stage 743) two game trains land side by side as a rule. It holds now
# where the documents alone are both's, and no entry (the impact map's) reaches both changes. LAND_GAME_CARRY=0: as before.
GAME_CARRY = os.environ.get("LAND_GAME_CARRY", "1")


# (Stage 1062; Flow's measure of 2026-12-23, inbox q912: nine passed game trains were made again when main moved under
# them, 194 CI minutes; in four the files both changed were append-only registries alone, data/sources.json above all, 72
# minutes) a game train's verdict carries over a land where the files both changed are append-only registries alone
# (REGISTRIES, and add_test lines of native/CMakeLists.txt on both sides): merged again on the new main (remade_on; a
# conflict there is made again as before) and their own checks (REGISTRY_CHECKS: sources, the credits written byte for
# byte, the simplifications) run here on the merged tip before it lands. Any other file both changed is gated again.
# Main's verification after is the backstop. LAND_REGISTRY_CARRY=0: gated again, as before
REGISTRY_CARRY = os.environ.get("LAND_REGISTRY_CARRY", "1")
REGISTRIES = ("data/sources.json", "data/simplifications.json", "data/references.json", "data/references_todo.json",
              "data/CREDITS.md")
REGISTRY_CHECKS = ("data_sources", "credits_drift", "simplifications_drift", "references")  # (1040's registry: the inbox, q915)
REGISTRY_CMAKE = "native/CMakeLists.txt"
TEST_LINE = re.compile(r"^\s*(add_test\(|set_tests_properties\(|set_property\(TEST|#|$)")


def cmake_lines(a, b, f):
    """(Stage 1062) The lines F's diff from A to B changes: (added, removed)."""
    got = L.git("diff", "-U0", a, b, "--", f, check=False).stdout or ""
    added = [l[1:] for l in got.splitlines() if l.startswith("+") and not l.startswith("+++")]
    removed = [l[1:] for l in got.splitlines() if l.startswith("-") and not l.startswith("---")]
    return added, removed


def registry_file(f, main_tip, tip, new_main, lines_of=None):
    """(Stage 1062) Whether F is an append-only registry: one of REGISTRIES, or native/CMakeLists.txt where each side
    (main_tip to tip, main_tip to new_main) adds test lines alone (add_test, its properties, comments, blanks)."""
    if f in REGISTRIES:
        return True
    if f != REGISTRY_CMAKE:
        return False
    lines_of = lines_of or cmake_lines
    for b in (tip, new_main):
        added, removed = lines_of(main_tip, b, f)
        if removed or not all(TEST_LINE.match(l) for l in added):
            return False
    return True


def carried_over(which, tip, main_tip, new_main, changed_of=None, lane_of=None, gated_of=None, same_of=None, reached_of=None,
                 lines_of=None):
    """(Stage 375) Whether a train's verdict, gated on TIP made on MAIN_TIP, holds on NEW_MAIN, main moved meanwhile by
    another lane's land: (holds, why). It holds where main moved by its versions alone; or, a game train (WHICH), where
    main moved by the tooling lane's files alone and none of them is the train's own. (Stage 656) A tooling train's
    holds where none of main's files is the train's own and no entry the train's change reaches also reaches what main
    changed (GATED_OF(tip, own, moved): those entries' names, None where they cannot be told: gated again). A file both
    changed lets it hold where both made it the same (SAME_OF(a, b, f)), or it is a document or native/CMakeLists.txt
    (the tooling lane's lines there its self-tests' alone) and the entries are apart over it too."""
    changed_of = changed_of or changed
    lane_of = lane_of or (lambda a, b: lane_between(a, b))
    moved = set(changed_of(main_tip, new_main)) - set(VERSION_FILES)
    if not moved:
        return True, "main moved by its versions alone"
    which = kind_of(which)  # (Stage 743: a second lane's train as its kind's)
    if which == "tools":
        own = set(changed_of(main_tip, tip)) - set(VERSION_FILES) - set(ADDED_FILES)
        if TOOLS_CARRY != "1":
            return False, f"a tooling train over {len(moved)} files main changed"
        same_of = same_of or same_file
        both = sorted(f for f in moved & own if not same_of(tip, new_main, f))
        # (Stage 771) a tooling file both changed (tools/train.py by two tooling stages) is one main moved: the scripts
        # that read it run again here on the merge, as for any file main moved
        hard = [f for f in both if not (f.startswith("docs/") or f == SELF_TEST_CMAKE or (TOOLS_BOTH == "1" and f.startswith("tools/") and f.endswith(".py")))]
        if hard:
            return False, f"main and the train both changed {', '.join(hard[:5])}"
        apart = sorted(f for f in moved - set(ADDED_FILES) if f not in own or f in both)
        if not apart:
            return True, "main moved by the documents both add lines to alone"
        # (native/CMakeLists.txt of the train's: its self-tests' lines alone, which reach by the scripts they name)
        reached = (gated_of or gated_reached)(tip, sorted(own - {SELF_TEST_CMAKE}), apart)
        if reached is None:
            return False, f"a tooling train over {len(moved)} files main changed (its entries not listed)"
        scripts, binaries = reached
        said = lambda names: ", ".join(names[:4]) + (", ..." if len(names) > 4 else "")
        if binaries:
            return False, f"main changed {len(apart)} files that {len(binaries)} entries the train's change reaches read: {said(binaries)}"
        if scripts:
            most = max(script_cost(n) for n in scripts)
            if most > RECHECK_MOST_S:
                return False, (f"main changed {len(apart)} files that {len(scripts)} scripts the train's change reaches read, "
                               f"one of {most:.0f} s: {said(scripts)}")
            RECHECK[tip] = scripts
            return True, (f"main moved by {len(apart)} files that {len(scripts)} scripts the train's change reaches read "
                          f"({said(scripts)}): run again here on the new main")
        return True, f"main moved by {len(apart)} files no entry the train's change reaches reads"
    own = set(changed_of(main_tip, tip)) - set(VERSION_FILES) - set(ADDED_FILES)
    both = sorted(moved & own)
    if GAME_CARRY == "1":  # (Stage 746) the documents both add to merge apart (remade_on: its merges again, the same)
        same_of = same_of or same_file
        both = [f for f in both if not soft_file(f) and not same_of(tip, new_main, f)]
    regs = set()
    if REGISTRY_CARRY == "1":  # (Stage 1062) the append-only registries: merged again (remade_on), their checks run here
        regs = {f for f in moved | own if registry_file(f, main_tip, tip, new_main, lines_of)}
        if any(f in regs for f in both):
            RECHECK[tip] = sorted(set(RECHECK.get(tip) or ()) | set(REGISTRY_CHECKS))
        both = [f for f in both if f not in regs]
        moved, own = moved - regs, own - regs
        if not moved:
            return True, "main moved by the append-only registries alone (merged again, their checks run here)"
    # (Stage 1927; the Judge, 2027-01-02) a tool of ours that both changed, main by the tooling lane alone: what reads it is run again here on the merge
    # (remade_on; a conflict there is made again as before), as Stage 771 has it for a tooling train. One that a test of the game reads: gated again
    tool = [f for f in both if TOOLS_BOTH == "1" and f.startswith("tools/") and f.endswith(".py")]
    if tool and tool == both and lane_of(main_tip, new_main) == "tools":
        scripts, binaries = (gated_of or gated_reached)(tip, tool, tool) or (None, None)
        if scripts is not None and not binaries and max((script_cost(n) for n in scripts), default=0) <= RECHECK_MOST_S:
            RECHECK[tip] = sorted(set(RECHECK.get(tip) or ()) | set(scripts))
            return True, (f"main moved by the tooling lane's {len(moved)} files alone, {', '.join(tool[:3])} the train's too: "
                          f"the {len(scripts)} scripts that read it run again here on the new main")
    if both:
        RECHECK.pop(tip, None)
        return False, f"main and the train both changed {', '.join(both[:5])}"
    if lane_of(main_tip, new_main) == "tools":
        return True, f"main moved by the tooling lane's {len(moved)} files alone, none the train's"
    if GAME_CARRY != "1":
        return False, f"main moved by the game's files ({len(moved)})"
    game_moved = sorted(f for f in moved - set(ADDED_FILES) if not tooling_path(f) and not soft_file(f))
    game_own = sorted(f for f in own if not tooling_path(f) and not soft_file(f))
    if not game_moved:
        return True, f"main moved by {len(moved)} documents and tooling files alone, none the train's"
    reached = (reached_of or game_reached)(game_own, game_moved)
    if reached is None:
        return False, f"main moved by the game's files ({len(game_moved)}), what both reach not known (a header, CMake, data, a new test)"
    if reached:
        return False, f"main changed {len(game_moved)} game files that {len(reached)} entries the train's change reaches read: {', '.join(reached[:4])}"
    return True, f"main moved by {len(game_moved)} game files no entry the train's change reaches reads (the impact map)"


# (Stage 656, the inbox's q97, 2026-12-21) A tooling train's verdict over a game train's land. Before, any change of
# main's gated it again: in the 24 hours to 12-21 09:00 ten tooling trains passed CI and were made again (1,133
# runner-minutes), 628/632/641/642 five times in seven hours, landed at 02:16 when the game lane was quiet. It holds now
# where no entry its change reaches (as the gate keys entries: reads: labels, a binary's map, what a command names and
# the tools/ modules those import) also reaches what main changed; an entry whose reads are not known reaches all of
# it. Main's verification stays the backstop. LAND_TOOLS_CARRY=0: gated again over any change, as before.
TOOLS_CARRY = os.environ.get("LAND_TOOLS_CARRY", "1")
LISTING_DIR = "build-listing"  # (Stage 656) the scratch's configured tree whose ctest listing is read (no build)
TEST_SCRIPT = re.compile(r"(^|/)test_[\w-]+\.(py|sh)$")


TOOLS_BOTH = os.environ.get("LAND_TOOLS_BOTH", "1")  # (Stage 771) 0: a tooling file both changed gates again
RECHECK_MOST_S = float(os.environ.get("LAND_RECHECK_MOST_S", "300"))  # (Stage 656) the longest script run again here
# (Stage 756) the slots a recheck asks: two, not JOBS (six). On 12-22 13:20 a recheck of 22 scripts (26 s on six) waited
# 402 s for six slots behind a record's run, was refused past five minutes, and the train was gated again on CI (23 min)
RECHECK_SLOTS = int(os.environ.get("LAND_RECHECK_SLOTS", "2"))
RECHECK = {}  # (Stage 656) a tooling train's tip -> the scripts both changes reach, run again on its new main's tip


def script_cost(name, costs=None):
    """(Stage 656) An entry's measured seconds on this machine (gate_cache's costs of the release tree), 60 where none
    is."""
    if costs is None:
        import gate_cache
        costs = gate_cache.costs_of(os.path.join(os.path.dirname(L.cache_dir()), "costs", "build-core.txt"))
    return costs.get(name, 60.0)


def recheck_slots(names):
    """(Stage 756) The slots a recheck of NAMES asks (and its ctest's -j)."""
    return max(1, min(RECHECK_SLOTS, jobs(), len(names)))


RECHECK_FIRST = os.environ.get("LAND_RECHECK_FIRST", "1")


# (Stage 1128; Watch, 2026-12-24 05:20) a recheck that failed names the entries that failed (ctest's own list), not the
# first four it ran: "failed here on main's b0936d739" named four of 25 and not split_build_self_test, the one that failed
CTEST_FAILED = re.compile(r"^\s*\d+\s*-\s*(\S+)\s+\((?:Failed|Timeout|Not Run|SEGFAULT|Subprocess aborted|Exception)", re.M)


def failed_in(logf, text=None):
    """(Stage 1128) The entries a ctest run's log (LOGF) lists as failed, in its order."""
    if text is None:
        try:
            text = open(logf).read()
        except OSError:
            return []
    tail = text.rsplit("The following tests FAILED:", 1)
    return CTEST_FAILED.findall(tail[1]) if len(tail) == 2 else []


@beside
def self_test_1128():
    """(Stage 1128) The failed entries read from ctest's own list; none where it has none."""
    log_text = ("1/3 Test #1: a_self_test ...   Passed\n90% tests passed, 2 tests failed out of 25\n\n"
                "The following tests FAILED:\n\t 12 - split_build_self_test (Failed)\n\t 40 - x_test (Timeout)\n"
                "Errors while running CTest\n")
    assert failed_in(None, log_text) == ["split_build_self_test", "x_test"], failed_in(None, log_text)
    assert failed_in(None, "100% tests passed, 0 tests failed out of 3\n") == []
    assert failed_in("/nonexistent/x.log") == []


def recheck_here(scratch, tip, names, run=None):
    """(Stage 656) The scripts NAMES run on SCRATCH's tree at TIP (its listing's tree configured, nothing built), under
    the machine's slots: whether they passed (a wait for slots past a minute is no pass: gated again on CI)."""
    build = os.path.join(scratch, "native", LISTING_DIR)
    logf = os.path.join(L.cache_dir(), f"train.recheck.{tip[:9]}.log")
    slots = [sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "run", "--slots", str(recheck_slots(names)),
             "--kind", "test", "--name", "train-recheck", "--"]
    pattern = "^(" + "|".join(re.escape(n) for n in names) + ")$"
    # (Stage 795) the slots first (Stage 792's SLOTS_FIRST): a direct land's scripts (some 30 s on 2 slots) were refused
    # behind the Mac's queue (12-22 19:06: 787 waited 181 s and went by a train); the train waits on them. LAND_RECHECK_FIRST=0: queued
    env = dict(os.environ, SLOTS_WAIT_MOST_S="60", **({"SLOTS_FIRST": "1"} if RECHECK_FIRST == "1" else {}))
    try:
        with open(logf, "w") as f:
            if run is None:
                subprocess.run(["cmake", "-S", os.path.join(scratch, "native"), "-B", build, "-G", "Ninja",
                                "-DCHEM_BUILD_EXTENSION=OFF", "-DCHEM_BUILD_TESTS=ON"], cwd=scratch, check=True,
                               stdout=f, stderr=subprocess.STDOUT, timeout=300)
            rc = (run or subprocess.run)(slots + ["ctest", "-R", pattern, "-j", str(recheck_slots(names)), "--output-on-failure",
                                                  "--timeout", str(int(RECHECK_MOST_S * 3))],
                                         cwd=build, env=env, stdout=f, stderr=subprocess.STDOUT,
                                         timeout=RECHECK_MOST_S * 4).returncode
    except (OSError, subprocess.SubprocessError) as e:
        log(f"the train {tip[:9]}: its scripts not run again here ({e})")
        return False
    log(f"the train {tip[:9]}: {', '.join(names)} run again here: " + ("passed" if rc == 0 else
        f"failed: {', '.join(failed_in(logf)) or 'which not read'} ({logf})"))
    return rc == 0


def same_file(a, b, f):
    """(Stage 656) Whether F is the same at commits A and B (both there, one blob)."""
    got = [L.git("rev-parse", "--verify", "-q", f"{c}:{f}", check=False).stdout.strip() for c in (a, b)]
    return bool(got[0]) and got[0] == got[1]


def under(f, paths):
    """(Stage 656) Whether file F is one of PATHS or under one."""
    return any(f == p.rstrip("/") or f.startswith(p.rstrip("/") + "/") for p in paths)


def entry_reach(t, root, build, impact_map, read):
    """(Stage 656) What an entry of a ctest listing (ROOT's, its tree BUILD) reaches, as the gate keys it: (paths,
    game, everything). PATHS: its reads: labels, the repository's paths its command names (a tools/ script with the
    tools/ modules it imports at any depth (READ(path): its text or None), a shell script the whole of tools/), its
    map's files read. GAME: it runs a binary of the tree (every file of the game's reaches it). EVERYTHING: a script
    that names no reads and is no self-test (what it reads is not known)."""
    import workflow_imports
    cmd = t.get("command") or []
    props = {p["name"]: p["value"] for p in t.get("properties", [])}
    reads = [l[6:] for l in (props.get("LABELS") or []) if l.startswith("reads:")]
    text = " ".join(cmd)
    game = any(b + "/" in text or text.endswith(b) for b in {build, os.path.realpath(build)})
    named = set()
    for r in {root, os.path.realpath(root)}:
        for m in re.finditer(re.escape(r) + r"/([^\s\"';&|)]+)", text):
            p = m.group(1).rstrip("/")
            if not p.startswith(os.path.relpath(build, root)):
                named.add(p)
    paths = set(reads) | named
    for p in named:
        if p.startswith("tools/") and p.endswith(".py"):
            paths |= workflow_imports.imports(p, read)
        elif p.startswith("tools/") and p.endswith(".sh") and not reads:
            paths.add("tools")  # (a shell script's reads unnamed: what it runs of tools/ is not known)
    paths |= set((impact_map.get(t["name"]) or {}).get("data", []))
    self_test = "--self-test" in cmd or "self-test" in cmd or any(TEST_SCRIPT.search(p) for p in named)
    everything = not game and not reads and not self_test and any(p.startswith("tools/") for p in named)
    return sorted(paths), game, everything


def reached_both(listing, root, build, own, moved, impact_map, read):
    """(Stage 656) The entries of LISTING that OWN (the train's files) reaches and MOVED (main's) reaches too, as
    (scripts, binaries): those that run a binary of the tree apart. OWN reaches an entry by its PATHS; MOVED by its
    paths, any file of the game's where it runs a binary, anything where its reads are not known."""
    scripts, binaries = [], []
    for t in listing:
        paths, game, everything = entry_reach(t, root, build, impact_map, read)
        if not any(under(f, paths) for f in own):
            continue
        if everything or any(under(f, paths) for f in moved) or (game and any(not tooling_path(f) for f in moved)):
            (binaries if game else scripts).append(t["name"])
    return sorted(scripts), sorted(binaries)


# (Stage 1084) a tooling train whose lane's scratch had moved on (held for another lane's train, 9fe1c31c2 5,291 s on
# 12-23) had no tree to list its entries from: made again in full ("no scratch at its tip", seven on 12-23). Its tip is
# checked out apart for the listing (a detached worktree: about 3 s with the configure) and removed after.
# LAND_LIST_APART=0: made again, as before
LIST_APART = os.environ.get("LAND_LIST_APART", "1")


def tip_apart(tip):
    """(Stage 1084) A detached worktree of TIP under the cache (its path), None where it cannot be made."""
    import tempfile
    path = tempfile.mkdtemp(prefix="list_apart.", dir=L.cache_dir())
    r = subprocess.run(["git", "worktree", "add", "-q", "--detach", path, tip], cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        shutil.rmtree(path, ignore_errors=True)
        log(f"the train {tip[:9]}: no tree of its tip made to list its entries from ({r.stderr.strip()[-120:]})")
        return None
    return path


def apart_gone(path):
    shutil.rmtree(path, ignore_errors=True)
    subprocess.run(["git", "worktree", "prune"], cwd=ROOT, capture_output=True)


def gated_reached(tip, own, moved, scratches=None, apart=None):
    """(Stage 656) The entries a tooling train's change (OWN, gated on TIP) reaches that main's change (MOVED) reaches
    too, by the ctest listing of TIP's tree (its scratch, configured in LISTING_DIR: about a second, nothing built) and
    the impact map. None where they cannot be told (the configure or the listing failed). (Stage 1084) No scratch at
    TIP: a tree of its own (APART(tip) -> path, removed after)."""
    found = [s for s in (scratches if scratches is not None else
                         [scratch_dir(n, w) for w in LANES + ("game-3", "tools-3") for n in (0, 1)])
             if os.path.isdir(s) and sh("rev-parse", "HEAD", cwd=s).stdout.strip() == tip]
    if found:
        return listed_reached(tip, own, moved, found[0])
    if LIST_APART == "0":
        log(f"the train {tip[:9]}: no scratch at its tip to list its entries from")
        return None
    path = (apart or tip_apart)(tip)
    if path is None:
        return None
    try:
        log(f"the train {tip[:9]}: no scratch at its tip: its entries listed from a tree of its own (Stage 1084)")
        return listed_reached(tip, own, moved, path)
    finally:
        apart_gone(path)


def listed_reached(tip, own, moved, scratch):
    """(Stage 656) gated_reached's, from SCRATCH (a tree at TIP)."""
    import impact
    # (Stage 765) every lane's scratches: a second lane's tooling train (land/train-tools-2) had none listed, and 755's
    # train 7b8de5b2d, CI ok at 14:43, was gated again in full (40 minutes, 109 runner-minutes) for it
    build = os.path.join(scratch, "native", LISTING_DIR)
    try:
        subprocess.run(["cmake", "-S", os.path.join(scratch, "native"), "-B", build, "-G", "Ninja",
                        "-DCHEM_BUILD_EXTENSION=OFF", "-DCHEM_BUILD_TESTS=ON"], cwd=scratch, check=True,
                       capture_output=True, timeout=300)
        got = subprocess.run(["ctest", "--show-only=json-v1"], cwd=build, check=True, capture_output=True,
                             text=True, timeout=120)
        listing = json.loads(got.stdout)["tests"]
    except (OSError, subprocess.SubprocessError, ValueError, KeyError) as e:
        log(f"the train {tip[:9]}: its entries not listed ({e})")
        return None

    def read(p):
        try:
            with open(os.path.join(scratch, p), errors="replace") as f:
                return f.read()
        except OSError:
            return None
    return reached_both(listing, scratch, build, own, moved, impact.load() or {}, read)


def remade_on(ref, tip, main_tip, new_main, carried, why, make=None, changed_of=None):
    """(Stage 375) A train whose verdict holds on NEW_MAIN (carried_over) made again on it: (tip, main, carried), the
    same branches merged the same way but for main's own change and the versions; else None (gated again: those its
    merges on NEW_MAIN left out were told why by prepare)."""
    which, n = lane_of_ref(ref)
    changed_of = changed_of or changed
    REBASED.pop(scratch_dir(n, which), None)
    made = (make or (lambda entries: prepare(entries, new_main, scratch_dir(n, which), rebase=True,
                                             carry=(tip, main_tip))))([e for e, _ in carried])  # (Stage 979)
    new_main = REBASED.pop(scratch_dir(n, which), new_main)  # (Stage 976)
    if made is None:
        return None
    new_tip, again = made
    if [e["branch"] for e, _ in again] != [e["branch"] for e, _ in carried]:
        log(f"the train {tip[:9]} on main's {new_main[:9]}: not every branch merged again: gated again")
        return None
    stray = sorted(set(changed_of(tip, new_tip)) - set(changed_of(main_tip, new_main)) - set(VERSION_FILES) - set(SHARES_FILES))
    if stray:
        log(f"the train {tip[:9]} on main's {new_main[:9]}: its merges differ in {', '.join(stray[:5])}: gated again")
        return None
    log(f"the train {tip[:9]}'s verdict holds on main's {new_main[:9]} as {new_tip[:9]} ({why})")
    return new_tip, new_main, again


def stowaways(tip, main_tip, carried, git=None):
    """(Stage 799) Why the train TIP on MAIN_TIP is not what it names (None: it is): main's tip reached by the first
    parents, each merge on the way one of CARRIED's ("Merge Stage N", its second parent the branch's landed commit), the
    rest the train's own commits. Before, a train made on a left-out branch's merge carried it unnamed (12-22 19:13)."""
    git = git or (lambda *a: L.out(*a))
    landed = {c for _, c in carried}
    line = git("rev-list", "--first-parent", "--parents", f"{main_tip}..{tip}").splitlines()
    if line and git("rev-parse", f"{line[-1].split()[0]}^1") != main_tip:
        return f"its first parents do not reach main's {main_tip[:9]}: a branch it does not name rides it"
    for row in line:
        c, *parents = row.split()
        if len(parents) > 1 and parents[1] not in landed:
            return f"{c[:9]} merges {parents[1][:9]}, no branch it carries: a branch it does not name rides it"
    return None


# (Stage 1132; Watch, 2026-12-24 06:25) the rest of a train given up for a rider taken out (Stage 1035) are kept as one
# main moved past is (Stages 887, 892): its lane's next train, and the other lanes board nothing over them (1122) nor land
# over them (892). The game train of ten given up at 05:58 for 1079 had no record; 1027 boarded game-2 beside it, landed
# at 06:16 over data/pace.json, and its remake 395ca48ad was voided again (about 80 minutes of ten stages that day)
OUT_KEEPS = os.environ.get("LAND_OUT_KEEPS", "1")


def out_kept(ref, rest, tip, main_tip, keep=None, prove=None):
    """(Stage 1132) REST, a train's branches left when a rider was taken out, kept for its lane (not a stacked one's)."""
    lane_name, stacked = lane_of_ref(ref)
    if OUT_KEEPS != "1" or stacked or not rest:
        return False
    try:
        (keep or protect)(lane_name, rest, tip, main_tip)
        (prove or proven_kept)(lane_name, rest)
    except OSError as e:
        log(f"the train {tip[:9]}: its rest not kept ({e})")
        return False
    return True


@beside
def self_test_1132():
    """(Stage 1132) The rest kept for the lane; nothing for a stacked train, an empty rest, or the switch off."""
    kept = []
    keep = lambda lane, names, tip, main: kept.append((lane, list(names), tip, main))
    prove = lambda lane, names: kept.append((lane, list(names)))
    assert out_kept(train_ref(0, "game"), ["stage-1", "stage-2"], "T", "M", keep, prove)
    assert kept == [("game", ["stage-1", "stage-2"], "T", "M"), ("game", ["stage-1", "stage-2"])], kept
    kept.clear()
    assert not out_kept(train_ref(1, "game"), ["stage-1"], "T", "M", keep, prove) and not kept, "stacked"
    assert not out_kept(train_ref(0, "game-2"), [], "T", "M", keep, prove) and not kept, "none left"
    global OUT_KEEPS
    saved, OUT_KEEPS = OUT_KEEPS, "0"
    try:
        assert not out_kept(train_ref(0, "game"), ["stage-1"], "T", "M", keep, prove) and not kept
    finally:
        OUT_KEEPS = saved


def held_settled(early, which, tip, main_tip, main_of=None, over=None, is_on=None):
    """(Stage 1388) After a hold of lane WHICH's passed train TIP on MAIN_TIP: what EARLY passed, to be settled in its place, or
    None: the first pass is settled as ever. The first pass goes first where it holds over main as it is."""
    now_main = (main_of or (lambda: L.out("rev-parse", L.MAIN)))()
    first = now_main == main_tip or (over or carried_over)(which, tip, main_tip, now_main)[0]
    RECHECK.pop(tip, None)  # (settle asks again, and keeps its own)
    if first:
        early.drop("the first pass holds on main")
        early.finished()
        return None
    got = early.passed(now_main, is_on=is_on)
    if got is None:
        early.finished()
    return got


def settle(tip, main_tip, carried, names, local, state, url, ref, search=None, builds=None, spare=None):
    """A train's verdict acted on: landed (main and its branches pushed at once), or failed (alone: out of the queue;
    else halved, the first half gated next). What landed, [branch]; None where main moved meanwhile."""
    log(f"the train {tip[:9]}: {'local tier failed' if local != 'ok' else 'CI ' + state} {url}")
    out = carried_out(names)
    if out:  # (Stage 1035) taken out while it rode: never landed by it; the rest a train again without it
        if state not in ("ok", "failed", "cancelled", "timeout") and run_of(url):
            cancel_run(url)
        rest = [b for b in names if b not in out]
        for b in rest:
            outcome(b, "queued", train_with=None, train_hint=f"its train {tip[:9]} carried {', '.join(out)}, taken out "
                    "of the queue meanwhile: made a train again without it")
        log(f"the train {tip[:9]}: {', '.join(out)} taken out of the queue while it rode: not landed; "
            + (f"{', '.join(rest)} made a train again without it" if rest else "nothing left: its run ended"))
        out_kept(ref, rest, tip, main_tip)  # (Stage 1132)
        return []
    if state == "moved" and moved_fatal(tip):  # (Stage 1150) failed already: judged so, not kept
        MOVED_WHY.pop(tip, None)
        log(f"the train {tip[:9]}: main moved past it, but its early run had failed {', '.join(moved_fatal(tip)[:4])}, "
            "which no record explains: settled as failed (Stage 1150)")
        if run_of(url):
            cancel_run(url)
        state = "failed"
    if state == "moved":  # (Stage 1076) main moved past it before CI's verdict: made again now, not after the run
        moved_ends(tip, MOVED_WHY.pop(tip, "main moved"), url, ref, names, main_tip)
        return None
    if local == "ok" and state == "timeout":  # (Stage 632) no verdict: its branches queued again as they were
        cancel_run(url)
        for e, _ in carried:
            outcome(e["branch"], "queued", train_with=None, train_hint=f"its train's CI gave no verdict in time ({url}): "
                    "queued again as it was")
        log(f"the train {tip[:9]}: no verdict from CI: {', '.join(names)} queued again as they were")
        timed_out(tip, names, url)
        return []
    if local == "ok" and state == "cancelled":  # (Stage 1311) nothing in it failed: never halved, no branch out
        for e, _ in carried:
            outcome(e["branch"], "queued", train_with=None, train_hint=f"its train's CI run was cancelled ({url}): "
                    "queued again as it was")
        log(f"the train {tip[:9]}: cancelled, no verdict: {', '.join(names)} queued again as they were")
        return []
    try:
        note_flakes(tip, url, names, flakes_of(tip, local, url))
    except OSError as e:
        log(f"{tip[:9]}: its flakes not noted ({e})")
    if state == "ok":
        try:
            train_passed_kept([e.get("tip") for e, _ in carried])  # (Stage 1141)
        except OSError as e:
            log(f"the train {tip[:9]}: its passed tips not kept ({e})")
        try:
            paid(names)  # (Stage 841) every entry it was owed ran: named in its Gate-Must, or its full tier
        except OSError:
            pass
        meanwhile = Early(carried, spare) if spare and HELD_GATED == "1" else None  # (Stage 1388)
        try:  # (Stage 892) another lane's remade train over the same files lands first
            protected_wait(lane_of_ref(ref)[0], tip, main_tip, carried=names,  # (Stage 963) never by its own
                           **({"during": meanwhile.look} if meanwhile else {}))
        except Exception as e:
            log(f"the train {tip[:9]}: the remade trains not asked ({type(e).__name__}: {e})")
        if meanwhile is not None and meanwhile.on is not None:
            got = held_settled(meanwhile, lane_of_ref(ref)[0], tip, main_tip)
            if got is not None:
                return settle(got[0], got[1], got[2], [e["branch"] for e, _ in got[2]], *got[3:], spare)
        with PUSH_LOCK:  # (Stage 375) one lane's push at a time: main checked, pushed and its checkout brought along
            now_main = L.out("rev-parse", L.MAIN)
            if now_main != main_tip and carried and L.MAIN == "main":  # (Stage 906) landed by another train meanwhile
                gone = landed_meanwhile(tip, carried, now_main)
                if gone is not None:
                    return gone
            if now_main != main_tip:
                holds, why = carried_over(lane_of_ref(ref)[0], tip, main_tip, now_main)
                again_on = remade_on(ref, tip, main_tip, now_main, carried, why) if holds else None
                scripts = RECHECK.pop(tip, None)  # (Stage 656) those both changes reach, run on the new tip here
                if again_on is not None and scripts and not recheck_here(scratch_dir(*reversed(lane_of_ref(ref))),
                                                                         again_on[0], scripts):
                    again_on, why = None, f"{why}; they failed here"
                if again_on is None:
                    log(f"main moved while the train was gated ({why}): made again on it")
                    lane_name = lane_of_ref(ref)[0]
                    if set_kept(ref):  # (Stage 887; Stage 1217 a stacked one's too) its set kept for the lane's next train
                        try:
                            protect(lane_name, names, tip, main_tip,
                                    tips={e["branch"]: e.get("tip") for e, _ in carried})  # (Stage 892) and landed before another over it
                            proven_kept(lane_name, names)
                        except OSError as e:
                            log(f"the train {tip[:9]}: its set not kept ({e})")
                    return None
                tip, main_tip, carried = again_on
                names = [e["branch"] for e, _ in carried]
            moved, held = {}, []
            err = stowaways(tip, main_tip, carried)  # (Stage 799) what the train carries is what it names
            if err:
                log(f"the train {tip[:9]}: {err}: made again")
                return None
            lacking = unreviewed([e for e, _ in carried])  # (Stage 1591) whatever way it came here
            err = ("; ".join(f"{e['branch']}: {why}" for e, why in lacking) if lacking else
                   land_train(tip, main_tip, carried, moved, ref, held))
        if err:
            log(f"not landed: {err}")
            for e, _ in carried:
                outcome(e["branch"], "queued", train_error=err)
            return []
        with Queue() as q:
            again = queued_again(q.items, carried)
            q.items = dequeued(q.items, set(names) - set(again))
        for e, c in carried:
            b = e["branch"]
            if b in again:
                # (Stage 355) queued again at a newer tip while its train ran: what the train took is in main, the rest
                # waits for the next train (its wait, the newer make land's, goes on)
                outcome(b, "queued", train_tip=again[b], train_partly=f"{e['tip'][:9]} landed in main at {tip[:9]}; "
                        f"{again[b][:9]} waits for the next train")
                log(f"{b}: its tip {e['tip'][:9]} landed; queued again at {again[b][:9]}, it waits for the next train")
                continue
            hint = (f"its remote moved on after the train took {e['tip'][:9]}: that landed, its newer commits did not "
                    "(make land again if they should)") if b in held else None
            if hint:
                log(f"{b}: {hint}")
            # (Stage 292) the worktree brought to its branch, the pre-land's tree removed
            outcome(b, "landed", train_main=tip, train_url=url, train_commit=c,
                    train_tree=moved.get(b, ""), train_scratch=L.drop_scratch(b),
                    train_known=FORGIVEN.get(tip), train_hint=hint)
        log(f"landed {', '.join(names)}: main at {tip[:9]}" + (f" (past main's known failures: {FORGIVEN[tip]})"
                                                              if tip in FORGIVEN else ""))
        if L.MAIN == "main":
            gates_cancelled(tip)  # (Stage 920)
            # (Stage 726, the user: the remote's cleanup phase) each landed branch and its land/ branch deleted on
            # origin where main holds their tips (one queued again, or pushed since, kept)
            try:
                import branch_cleanup
                heads = branch_cleanup.remote_heads()
                for b in names:
                    if b not in again and b not in held:
                        gone = branch_cleanup.landed(b, tip, heads=heads)
                        if gone:
                            log(f"{b}: deleted on origin: {', '.join(gone)}")
            except (OSError, RuntimeError, ValueError) as err:
                log(f"the landed branches not deleted on origin ({err})")
            try:  # (Stage 448) every session told at its next make (tools/peers.py), not by a message each
                import peers
                peers.told([L.stage_of(b) for b in names if L.stage_of(b)], tip, before=main_tip)
            except (OSError, ValueError) as err:
                log(f"the news not written ({err})")
            _, primary = L.worktrees()
            subprocess.run([sys.executable, "-I", os.path.join(primary, "tools", "verify_main.py"), "merged", tip],
                           cwd=primary, check=False, capture_output=True)
            L.start_refresh(primary)  # (the land records of branches gone forgotten; Stage 451: pre-lands only with LAND_REFRESH_PRE=1)
            try:
                start_follow(tip)
            except (OSError, ValueError) as err:
                log(f"main {tip[:9]}: the shares' follow-up not started ({type(err).__name__}: {err})")
        return names
    if state in ("offline",):
        log("GitHub cannot be asked: the train waits and tries again")
        time.sleep(300)
        return []
    # (Stage 415) failed on its runners alone (a mirror, a runner lost at its start): its failed jobs once more, on the
    # same run, and waited for here; whatever the train carries, not made again, not halved, no branch out
    if local == "ok" and state == "failed" and tip not in RERUNS and infra_failed(url):
        log(f"the train {tip[:9]}: CI failed making its runners ready, not on its tests: its failed jobs run once more "
            "and waited for")
        again = rerun_wait(tip, url)
        if again is not None:
            log(f"the train {tip[:9]}: once more: CI {again[0]} {again[1]}")
            return settle(tip, main_tip, carried, names, local, again[0], again[1], ref, search=search)
    # (Stage 618) failed on golden records alone that no merge marked: made again with them made on its tip
    again_moved = records_moved(tip, main_tip, carried, local, url,
                                again=lambda es: conduct_once(es, lane_of_ref(ref)[0]))
    if again_moved is not None:
        return again_moved
    if len(carried) == 1:
        e = carried[0][0]
        if not failed_out(e, "failed alone"):  # (Stage 1078)
            return []
        outcome(e["branch"], "failed", train_url=url, train_rerun=None,
                train_hint=(f"its log: gh run view {run_of(url)} --log-failed" if run_of(url) else
                            f"the train's local tier failed: its log {url}") + "; fixed on the branch, make land again")
        log(f"{e['branch']}: failed alone: out of the queue")
        return []
    # (Stage 499) a branch whose own gate has failed by now is out, nothing searched: the rest made a train again
    red = red_aboard(carried)
    if red:
        with Queue() as q:
            again = queued_again(q.items, [(e, None) for e, _ in red])  # (fixed and queued again meanwhile: left there)
        for b, t in again.items():
            log(f"{b}: its own gate failed on the train's tip; queued again at {t[:9]}, it waits for the next train")
        take_out_red([(e, said) for e, said in red if e["branch"] not in again])
        rest = [e for e, _ in carried if not any(e is r for r, _ in red)]
        if not rest:
            return []
        log(f"the train {tip[:9]}: {', '.join(e['branch'] for e in rest)} made a train again")
        return conduct_once(rest, lane_of_ref(ref)[0])
    # (Stage 337) the culprit found and left out, the rest made a train again at once; else halved. (Stage 493) A build
    # that failed: the branch that changed the files its errors name, either lane (nothing is built here)
    found = None
    if LAND_CULPRIT != "0" and local == "ok" and (builds or not search):
        found = (builds or build_culprit)(tip, main_tip, carried, url)
    if not found and LAND_CULPRIT != "0" and (search or kind_of(lane_of_ref(ref)[0]) != "tools"):  # (Stage 375: no build here)
        found = (search or culprit_search)(scratch_dir(lane_of_ref(ref)[1], lane_of_ref(ref)[0]), tip, main_tip, carried,
                                           local, url)
    if found:
        e, new, logf = found
        others = [x["branch"] for x, _ in carried if x is not e]
        if not failed_out(e, "its merge brings the failures"):  # (Stage 1078)
            failed_run_ends(tip, url, local)
            return conduct_once([x for x, _ in carried if x is not e], lane_of_ref(ref)[0])
        where = (f"CI's log: gh run view {run_of(url)} --log-failed" if local == "ok" and run_of(url) else
                 f"the train's log: {url}")
        kept = moved_ids(sorted(new)) if RECORDS_LEFT_KEEP == "1" else []  # (Stage 1056) golden records alone: kept
        outcome(e["branch"], "failed", train_url=url if local == "ok" else None, train_rerun=None, train_files=new[:20],
                **({"train_records": {"tip": e.get("tip"), "ids": kept}} if kept and e.get("tip") else {}),
                train_hint=f"the train with {', '.join(others)} failed on {', '.join(new[:6])}"
                           + (", ..." if len(new) > 6 else "") + f" ({where}); here they first fail with this "
                           f"branch's merge (the train's merges bisected: {logf}); fixed on the branch, make land again")
        log(f"{e['branch']}: its merge brings the failures: out of the queue; {', '.join(others)} made a train again")
        failed_run_ends(tip, url, local)  # (Stage 1067)
        others_now = remade_from([x for x, _ in carried if x is not e], lane_of_ref(ref)[0])  # (Stage 1090)
        return conduct_once(others_now, lane_of_ref(ref)[0]) if others_now else []
    rest = remade_from([e for e, _ in carried], lane_of_ref(ref)[0])  # (Stage 1090)
    if not rest:
        return []
    first = rest[:halves(len(rest))]
    log(f"failed: halved, {', '.join(e['branch'] for e in first)} alone next")
    failed_run_ends(tip, url, local)  # (Stage 1067)
    return conduct_once(first, lane_of_ref(ref)[0])


def own_tools():
    """(Stage 334) The files of tools/ the conductor runs in its own process (the rest it starts afresh each time): itself
    and (Stage 678) every module it has loaded from beside it. It was train.py and land.py by name: Stage 667's list of
    main's known failures (ci.py) reached no train of the conductor that ran when it landed, and Stage 668 failed on one."""
    d = os.path.join(ROOT, "tools")
    return {"train.py", "land.py"} | {os.path.basename(f) for f in (getattr(m, "__file__", None) for m in list(sys.modules.values()))
                                      if f and os.path.dirname(os.path.abspath(f)) == d}


def tools_print(root=None):
    """(Stage 334) The tools as they stand in ROOT (the conductor's checkout, which a land moves): {name: hash}."""
    import hashlib
    root = root or os.path.join(ROOT, "tools")
    got = {}
    for name in sorted(n for n in os.listdir(root) if n.endswith(".py")):
        try:
            got[name] = hashlib.sha256(open(os.path.join(root, name), "rb").read()).hexdigest()
        except OSError:
            got[name] = None
    return got


def tools_moved(started, now, own=None):
    """(Stage 334) The conductor's own tools (OWN: own_tools()) that changed since it started: [name]. A conductor ran the
    tools it started with for as long as the queue held a branch (2026-12-08: from 17:12 on, four lands of Stages 307-310
    on main and none of them run by the trains after them)."""
    return [n for n in sorted(own_tools() if own is None else own, key=lambda n: (n != "train.py", n))
            if started.get(n) != now.get(n)]


def again(script=None, execv=None):
    """(Stage 334) The conductor started again on its checkout's tools, in this process (its log, its session)."""
    script = script or os.path.abspath(__file__)
    (execv or os.execv)(sys.executable, [sys.executable, "-I", script, "conduct"])


CONDUCT_POLL_S = float(os.environ.get("LAND_CONDUCT_POLL_S", "5"))


def main_now():
    """(Stage 375) Main's tip here, or "" where there is none (a runner's shallow checkout)."""
    r = L.git("rev-parse", "--verify", "-q", L.MAIN, check=False)  # (land.out exits where git fails)
    return r.stdout.strip() if r.returncode == 0 else ""


def lane_round(which, entries, errors, stops, held=None):
    """(Stage 506) `lane_trains`, and the lane let go (HELD: lane_taken's) at its end, whatever it was."""
    if held is not None:
        HELD[which] = held  # (Stage 906)
    try:
        lane_trains(which, entries, errors, stops)
    finally:
        HELD.pop(which, None)
        running_noted(which)  # (Stage 1388)
        unclaim(which)  # (Stage 743)
        if held is not None:
            held.close()


def apart(own, theirs, reached_of=None):
    """(Stage 765) Whether a game branch's change (OWN, its files) and a game train's (THEIRS) are apart as carried_over
    holds a verdict over the other's land: no file both change but documents, and no entry both reach (the impact map;
    not known: not apart)."""
    both = [f for f in set(own) & set(theirs) if not soft_file(f) and f not in VERSION_FILES and f not in ADDED_FILES]
    if both:
        return False
    game = lambda fs: sorted(f for f in fs if not tooling_path(f) and not soft_file(f) and f not in VERSION_FILES)
    if not game(own) or not game(theirs):
        return True
    reached = (reached_of or game_reached)(game(own), game(theirs))
    return reached is not None and not reached


# (Stage 765) 1: a second game lane takes only branches apart from its first lane's train. (Stage 872, docs/TDD_872_SECOND_
# LANE_NOT_APART.md) 0 now: almost every game change reaches lab_tests, so none was apart (01:15 on 12-23: 0 of 10 queued
# beside a train of 17) and the second lane made no game train after 848 turned it on. Its train is gated beside the
# first's; where the first's land reaches it, it is made again on the new main and gated again, from the gate's cache
SECOND_APART = os.environ.get("LAND_SECOND_APART", "0")


def apart_from(entries, theirs, main, changed_of=None, reached_of=None):
    """(Stage 765, docs/TDD_765_SECOND_LANE_APART.md) ENTRIES a second game lane may take beside its first lane's train
    (THEIRS: its entries), those apart from it (`apart`). Two game trains side by side, the second to pass was gated
    again where main's land reached it: 05afb69b1, daa636ccd and a7ad82f4b on 12-22 13:00 to 15:15, CI ok each, then 35 to
    80 minutes again (546 runner-minutes)."""
    def three_dot(a, b):
        r = L.git("diff", "--name-only", f"{a}...{b}", check=False)
        if r.returncode != 0:
            raise ValueError(f"{b[:9]} not read")
        return [f for f in r.stdout.split() if f]
    changed_of = changed_of or three_dot
    theirs_files = set()
    for e in theirs:
        theirs_files |= set(changed_of(main, e["tip"]))
    return [e for e in entries if apart(changed_of(main, e["tip"]), theirs_files, reached_of)]


# (Stage 771, docs/TDD_771_TOOLING_LANDS_ALONE.md; Flow's lever A, the inbox's yes on q322) A tooling branch whose own
# gate passed (stage.yml, the commit level, on its tip or below it through documents) lands with no train of its own:
# made on main as a train is (its merge, the versions) and pushed, where its gate's verdict holds on main as a tooling
# train's does over main's moves (carried_over: no entry its change reaches reads what main changed; the scripts both
# reach run again here). On 12-22 the trains used 5,343 runner-minutes, 99 a train, 17 of their 32 minutes waiting for
# runners, and 23 of the 49 stages that landed were tooling. LAND_DIRECT=0: every branch by a train, as before.
DIRECT = os.environ.get("LAND_DIRECT", "1")
# (Stage 771, lever B: the user's yes, 2026-12-22 17:25, "Recommendation approved") a game branch the same, without the
# train's full tier: main's verification the backstop, failures fixed forward. LAND_DIRECT_GAME=0: by a train
# (Stage 871, docs/TDD_871_GAME_BY_A_TRAIN.md; the inbox's option A on q490, 2026-12-23) a game branch goes by a train,
# a train of one if need be, never on its own gate alone: Gate's 870 cuts a stage branch's own gate to the tests that
# between them run every line (and no Godot part unless the branch reaches it), and the tests it leaves out are a
# train's to run. A tooling or documents branch lands alone as before. LAND_DIRECT_GAME=1: lever B again
DIRECT_GAME = os.environ.get("LAND_DIRECT_GAME", "0")


def direct_lane(kind):
    return f"{kind_of(kind)}-3"  # (its scratch, .claude/worktrees/train-3 or train-tools-3; its ref, never pushed)
DIRECT_SAID = {}


VOID_SAID = {}


def both_change(e, theirs, main, files_of=None):
    """(Stage 1927) The files that E's branch and those of THEIRS (a game train's entries) both change, where one alone voids the train's verdict:
    not the documents, the version's and the changelog's lines, nor a registry every stage adds to."""
    files_of = files_of or (lambda x: changed(L.out("merge-base", main, x["tip"]), x["tip"]))
    add_to = set(VERSION_FILES) | set(ADDED_FILES) | set(REGISTRIES) | {SELF_TEST_CMAKE}
    own = {f for f in files_of(e) if f not in add_to and not soft_file(f)}
    return sorted(own & {f for x in theirs for f in files_of(x)}) if own else []


def not_voiding(tried, theirs, main, apart_of=None, files_of=None):
    """(Stage 840, docs/TDD_840_DIRECT_WAITS_FOR_THE_TRAIN.md; Gate, 2026-12-22 23:20) TRIED's game branches apart from
    THEIRS (the game trains gating now: their entries), as a second lane's (apart_from): one that is not would land
    alone and void the train's verdict ("made again on it"). (Stage 1927) A tooling branch that changes a file the train
    changes waits too: 1919 landed alone at 07:26 on 2027-01-02 beside 74e1b827c, both with lines in tools/train.py, and the
    train, passed at 08:16, was made again: two hours of the runners. 123541c1f passed at 23:02 (188 runner-minutes) and was made
    again for 797, landed alone at 22:51; f76fcb28d, the first game train at the commit tier, for 820 at 23:18. Every other
    tooling branch passes: it voids no game train."""
    if not theirs:
        return tried
    game = [e for e, kind in tried if kind == "game"]
    try:
        ok = {x["branch"] for x in (apart_of or apart_from)(game, theirs, main)} if game else set()
    except (ValueError, OSError):
        ok = set()
    out = []
    for e, kind in tried:
        if kind != "game":
            try:
                both = both_change(e, theirs, main, files_of)
            except (ValueError, OSError, RuntimeError):
                both = ["what it changes, which could not be read"]
            if not both:
                out.append((e, kind))
            elif VOID_SAID.get(e["branch"]) != e["tip"]:
                VOID_SAID[e["branch"]] = e["tip"]
                log(f"{e['branch']}: not alone while the game train of {', '.join(x['branch'] for x in theirs)} gates: both change "
                    f"{', '.join(both[:4])}, and landed now it could void that train's verdict; it waits for it (Stage 1927)")
        elif e["branch"] in ok:
            out.append((e, kind))
        elif VOID_SAID.get(e["branch"]) != e["tip"]:
            VOID_SAID[e["branch"]] = e["tip"]
            log(f"{e['branch']}: not alone while the game train of {', '.join(x['branch'] for x in theirs)} gates: "
                "landed now, it would void that train's verdict; it waits for it")
    return out


# (Stage 869, docs/TDD_869_ON_MAIN_NOT_AGAIN.md; Watch, 2026-12-23 01:05) a queued branch whose tip main has already
# is dequeued as landed, not landed again: stage-789 landed at 00:52 (8c0d53e68) and again at 00:56 as an empty merge
# (79bc14449), queued a second time by its make land while its train ran; main moved for nothing and its checks after a
# land ran again
TIP_ON_MAIN = {}  # (tip, main) -> whether main has the tip
ON_MAIN_DROP = os.environ.get("LAND_ON_MAIN_DROP", "1")  # 0: never (the conductor's cases queue this tree's own HEAD)


def merges_nothing(tip, main):
    """(Stage 877; Watch, 2026-12-23: 859 landed three times, twice changing no file) Whether TIP merged into MAIN
    leaves MAIN's tree as it is: a tip that only merged main in after its stage landed. A conflict: not nothing."""
    r = L.git("merge-tree", "--write-tree", main, tip, check=False)
    if r.returncode != 0:
        return False
    tree = (r.stdout or "").split("\n", 1)[0].strip()
    return bool(tree) and tree == L.out("rev-parse", f"{main}^{{tree}}")


CANCEL_LANDED = os.environ.get("LAND_CANCEL_LANDED", "1")


def gates_cancelled(tip, cancel=None, start=None):
    """(Stage 920; Gate, 2026-12-23: stage-906's gate still ran a minute after its land, 857's `spent` job waiting for a
    runner) The landed branches' own gates cancelled right after the push (ci.py cancel-landed: those on a commit main
    TIP holds), on a thread of its own: 857's job stays as the net. LAND_CANCEL_LANDED=0: 857's alone."""
    if CANCEL_LANDED != "1":
        return False

    def go():
        try:
            (cancel or ci.cancel_landed)(tip)
        except Exception as e:  # (857's job stays the net)
            log(f"main's {tip[:9]}: the landed branches' gates not cancelled here ({type(e).__name__}: {e})")
    (start or (lambda f: threading.Thread(target=f, daemon=True).start()))(go)
    return True


def landed_meanwhile(tip, carried, main, is_on=None):
    """(Stage 906) Where every branch of a passed train (CARRIED) is on MAIN already, landed by another train while it
    was gated (stage-893 on 2026-12-23, an empty merge at 05:15): nothing landed again, its branches told landed. Their
    names, or None."""
    items = [e for e, _ in carried]
    is_on = is_on or (lambda t: L.git("merge-base", "--is-ancestor", t, main, check=False).returncode == 0
                      or merges_nothing(t, main))
    if not items or not all(e.get("tip") and is_on(e["tip"]) for e in items):
        return None
    log(f"the train {tip[:9]}: {', '.join(e['branch'] for e in items)} on main's {main[:9]} already, landed by another "
        "train while it was gated: nothing landed again (Stage 906)")
    return [e["branch"] for e in already_on_main(items, main, is_ancestor=is_on)]


def already_on_main(items, main, is_ancestor=None):
    """(Stage 869) The ITEMS whose tip MAIN has: each dequeued here, told, its outcome landed. (Stage 877) And those
    whose merge would change no file on MAIN (merges_nothing)."""
    if not main:
        return []
    is_ancestor = is_ancestor or (lambda tip: L.git("merge-base", "--is-ancestor", tip, main, check=False).returncode == 0
                                  or merges_nothing(tip, main))
    gone = []
    for e in items:
        k = (e.get("tip"), main)
        if k not in TIP_ON_MAIN:
            TIP_ON_MAIN[k] = bool(e.get("tip")) and is_ancestor(e["tip"])
        if TIP_ON_MAIN[k]:
            gone.append(e)
    if gone:
        with Queue() as q:
            q.items = dequeued(q.items, {e["branch"] for e in gone})
        for e in gone:
            log(f"{e['branch']}: its tip {e['tip'][:9]} is on main's {main[:9]} already, or its merge changes no file there: "
                "out of the queue, landed (Stages 869, 877)")
            outcome(e["branch"], "landed", train_note="on main already: not landed again")
    return gone


def direct_round(tried, errors, theirs=(), main=None):
    """(Stage 771) The first of TRIED ((entry, kind), oldest first) that holds landed alone; the others wait. (Stage 840)
    A game branch not apart from THEIRS (the game trains gating) waits."""
    tried = not_voiding(tried, list(theirs), main) if main else tried
    for e, kind in tried:
        try:
            if direct_land(e, kind):
                return
        except Exception as err:  # (a branch not to be read, a scratch in a bad state: by a train, as before)
            errors["direct"] = f"{type(err).__name__}: {err}"
            log(f"{e['branch']}: not landed alone ({type(err).__name__}: {str(err)[:200]}): by a train")


# (Stage 811, docs/TDD_811_DIRECT_LANDS_TOLD.md; the inbox, 2026-12-22 21:00) A tooling branch (tools/, .github/,
# docs/, the Makefile, the versions) lands alone with no own gate yet where the scripts its change reaches pass here:
# its self-tests are its gate, said as "self-tested (tooling)". One reaching a binary of the game's waits for its gate.
# Any other branch lands alone on its real own gate alone. A branch that changes a record (bench/, data/pace.json,
# data/times.json) never lands alone: 670's own gate left alum out by its budget, its points moved without their pace
# parts, and main was red from 19:41; a train's full gate runs every record. LAND_SELF_TESTED=0: the real gate alone
SELF_TESTED = os.environ.get("LAND_SELF_TESTED", "1")
SELF_TESTED_PATHS = ("tools/", ".github/", "docs/")
SELF_TESTED_FILES = ("Makefile", "CLAUDE.md") + VERSION_FILES
RECORD_PATHS = re.compile(r"^(bench/|data/pace\.json$|data/times\.json$)")
# (Stage 816; Gate and the inbox, 2026-12-22 21:30) the gate's own files: a change to them waits for one real gate run
# (815 changed gate.yml and landed on its self-tests; its first draft, every self-test passing, would have stopped all gates)
GATE_OWN = re.compile(r"^(\.github/workflows/|tools/(gate_cache|impact|commit_gate)\.py$|tools/gate_env\.sh$)")


def self_testable(files):
    """(Stage 811) Whether a change of FILES is tooling alone: its self-tests its gate. (Stage 816) Not the gate's own."""
    return bool(files) and all((f.startswith(SELF_TESTED_PATHS) or f in SELF_TESTED_FILES) and not GATE_OWN.match(f)
                               for f in files)


def records_changed(files):
    """(Stage 811) The record files among FILES."""
    return sorted(f for f in files if RECORD_PATHS.match(f))


def direct_land(e, kind="tools", gate=None, carry=None, make=None, recheck=None, settle_=None, own_of=None, reach=None):
    """(Stage 771) Queued branch E (of KIND) landed alone on its own gate's verdict, where it holds: whether it was
    (landed, or left out by its merge: out of the queue either way). Else it waits for its lane's train, as before.
    (Stage 811) A tooling branch with no verdict yet: on its self-tests run here. One changing a record: by a train."""
    got = (gate or own_gate)(e["tip"])
    main_now = L.out("rev-parse", L.MAIN)
    own = (own_of or (lambda t: changed(L.out("merge-base", main_now, t), t)))(e["tip"])
    recs = records_changed(own)
    if recs:
        if DIRECT_SAID.get(e["branch"]) != ("records", main_now):
            DIRECT_SAID[e["branch"]] = ("records", main_now)
            log(f"{e['branch']}: it changes records ({', '.join(recs[:4])}): not alone, by a train (its full gate runs them)")
        return False
    self_tested = None
    if got[0] not in ("passed", "main"):
        if SELF_TESTED != "1" or kind != "tools" or not self_testable(own):
            return False
        self_tested, got = own, ("passed", e["tip"], "", "self-tested (tooling)")
    judged, url = got[1], got[2]
    if DIRECT_SAID.get(e["branch"]) == (judged, main_now):
        return False  # (told already: not held on this main)
    base = L.out("merge-base", main_now, judged)
    lane_name = direct_lane(kind)
    scratch = scratch_dir(0, lane_name)
    if not claim(lane_name, [e["branch"]]):
        return False
    try:
        return direct_claimed(e, kind, judged, url, main_now, base, lane_name, scratch, carry, make, recheck, settle_,
                              self_tested, reach)
    finally:
        unclaim(lane_name)


def direct_claimed(e, kind, judged, url, main_now, base, lane_name, scratch, carry, make, recheck, settle_,
                   self_tested=None, reach=None):
    if carry is None:  # (the scratch at the commit judged: its entries listed there, as a train's are at its tip)
        if not os.path.isdir(scratch):
            L.git("worktree", "add", "--detach", scratch, judged)
        else:
            sh("merge", "--abort", cwd=scratch)
            L.git("checkout", "--detach", "-q", "-f", judged, cwd=scratch)
    gate_said = "self-tested (tooling)" if self_tested is not None else "its own gate passed"
    holds, why = (carry or carried_over)(kind, judged, base, main_now)
    if not holds:
        DIRECT_SAID[e["branch"]] = (judged, main_now)
        log(f"{e['branch']}: {gate_said} on {judged[:9]}, but not alone onto main's {main_now[:9]} ({why}): by a train")
        return False
    if self_tested is not None:  # (Stage 811) the scripts its own change reaches, run here on the tip made below
        r = (reach or gated_reached)(judged, self_tested, self_tested, [scratch])
        if r is None or r[1]:
            DIRECT_SAID[e["branch"]] = (judged, main_now)
            log(f"{e['branch']}: " + ("its entries not listed" if r is None else
                                      f"it reaches the game's binaries ({', '.join(r[1][:3])})") + ": waits for its own gate")
            return False
        RECHECK[judged] = sorted(set(RECHECK.get(judged) or []) | set(r[0]))
    if True:
        made = (make or (lambda es: prepare(es, main_now, scratch)))([e])
        if made is None:
            return True  # (left out by its merge: told, and out of the queue)
        tip, carried = made
        moved = set(changed(base, main_now))
        stray = sorted(f for f in changed(judged, tip) if f not in moved and f not in VERSION_FILES and not soft_file(f)
                       and f not in SHARES_FILES)  # (Stage 819: the shares' follow-up, the train's own)
        if stray:
            log(f"{e['branch']}: made on main's {main_now[:9]} it differs from what its gate judged in {', '.join(stray[:5])}: by a train")
            outcome(e["branch"], "queued")
            DIRECT_SAID[e["branch"]] = (judged, main_now)
            return False
        scripts = RECHECK.pop(judged, None)
        if scripts and not (recheck or recheck_here)(scratch, tip, scripts):
            failed = failed_in(os.path.join(L.cache_dir(), f"train.recheck.{tip[:9]}.log")) or scripts[:4]  # (Stage 1128)
            log(f"{e['branch']}: {', '.join(failed)} failed here on main's {main_now[:9]}: by a train")
            outcome(e["branch"], "queued")
            DIRECT_SAID[e["branch"]] = (judged, main_now)
            return False
        log(f"{e['branch']}: {gate_said} on {judged[:9]}" + (f" ({len(scripts or [])} scripts run here)" if self_tested
            is not None else "") + f" and holds on main's {main_now[:9]} ({why}): landed alone, no train")
        return bool((settle_ or settle)(tip, main_now, carried, [e["branch"]], "ok", "ok", url,
                                       TRAIN_REF + lane_suffix(lane_name)))


def lane_trains(which, entries, errors, stops):
    """(Stage 375) One round of lane WHICH on its queued ENTRIES (a train, its stacked one, their settling), on a thread
    of its own. (Stage 371) The highest priority queued alone. (Stage 318) An error is tried again once; the same
    twice running ends its branches' waits ("stopped": STOPS counts them). ERRORS: each lane's last."""
    kept = proven_taken(which, entries)  # (Stage 887)
    if kept is not entries:
        entries = kept
    elif len(lane(entries)) < len(entries):  # (Stage 371) the highest priority queued: a train of their own
        entries = lane(entries)
        log(f"priority {priority_of(entries[0])}: {', '.join(e['branch'] for e in entries)} first, a train of their own"
            if BATCH != "1" else f"{', '.join(e['branch'] for e in entries)}: a train of {TRAIN_MOST} at most, the "
            "highest priority first")
    for e in entries:  # (a branch's tip moved on after its sign-off: it lands as signed off; a newer one queues again)
        if L.git("cat-file", "-e", e["tip"], check=False).returncode != 0:
            with Queue() as q:
                q.items = dequeued(q.items, {e["branch"]})
            outcome(e["branch"], "failed", train_hint=f"its tip {e['tip'][:9]} is gone: make land again")
    if which == "tools":
        log(f"the tooling lane: {', '.join(e['branch'] for e in entries)}")
    elif "-" in which:  # (Stage 743)
        log(f"the {which} lane (beside the {kind_of(which)} lane's train): {', '.join(e['branch'] for e in entries)} alone")
    try:
        (globals()["conduct_once"])(entries, which)
        errors[which] = ""
    except (Exception, SystemExit) as err:  # (Stage 318) once, the train again; the same twice running, told
        # (Stage 1093) SystemExit too: L.git's, else the thread ends unsaid and the round comes round again
        import traceback
        said = f"{type(err).__name__}: {err}"
        log(f"the conductor met an error on the train of {', '.join(e['branch'] for e in entries)}: {said}\n"
            + traceback.format_exc())
        if said == errors.get(which):
            stopped(entries, said)
            stops.append(which)
            errors[which] = ""
            return
        errors[which] = said
        time.sleep(STOP_RETRY_S)


# (Stage 854, docs/TDD_854_LOST_JOBS.md; Gate's find, the inbox's word 2026-12-22 23:58) main's own runs freed from a
# job GitHub lost: verify-main's run 51002711444 held its concurrency group from 07:41 to 20:51, one ASan shard "in
# progress" 11 hours past its 120-minute timeout; each later dispatch replaced the one waiting (33 cancelled), so main
# went unverified from 09:33. The conductor looks every LOST_EVERY_S: a run of LOST_WORKFLOWS with a job in progress
# past the largest timeout-minutes of its workflow and the workflows it calls, plus LOST_GRACE_MIN, is cancelled and said.
# (LAND_LOST=0: never)
LOST_WORKFLOWS = ("verify-main.yml", "main.yml")
LOST_EVERY_S = 600.0
LOST_GRACE_MIN = 30
LOST = os.environ.get("LAND_LOST", "1")
LOST_SAID = set()


def workflow_limit_min(name, root=None, seen=None):
    """(Stage 854) The largest timeout-minutes of workflow NAME and the local workflows it calls; GitHub's 360 where
    none is given or the file is not read."""
    root = root or L.ROOT
    seen = set() if seen is None else seen
    seen.add(name)
    try:
        text = open(os.path.join(root, ".github", "workflows", name)).read()
    except OSError:
        return 360
    got = [int(m) for m in re.findall(r"^\s*timeout-minutes:\s*(\d+)", text, re.M)]
    for callee in re.findall(r"uses:\s*\./\.github/workflows/([\w.-]+)", text):
        if callee not in seen:
            got.append(workflow_limit_min(callee, root, seen))
    return max(got) if got else 360


def lost_jobs(runs, jobs_of, limit_of, now):
    """(Stage 854) [(run id, workflow, job, minutes in progress)] of RUNS (API runs, with 'path') whose job is in
    progress past its workflow's limit plus LOST_GRACE_MIN."""
    import calendar
    t = lambda x: calendar.timegm(time.strptime(x, "%Y-%m-%dT%H:%M:%SZ")) if x else None
    out = []
    for r in runs:
        name = os.path.basename(r.get("path") or "")
        limit = limit_of(name) + LOST_GRACE_MIN
        for j in jobs_of(r["id"]):
            at = t(j.get("started_at"))
            if j.get("status") == "in_progress" and at and (now - at) / 60 > limit:
                out.append((r["id"], name, j.get("name", ""), int((now - at) / 60)))
                break
    return out


def free_lost(now=None, read=None, cancel=None, limit_of=None):
    """(Stage 854) Cancel main's runs that a lost job holds; the ones cancelled."""
    if LOST == "0" or DRY:
        return []
    now = time.time() if now is None else now
    read = read or (lambda path: json.loads(ci.gh("api", path, fresh=True) or "{}"))
    cancel = cancel or (lambda rid: ci.gh("run", "cancel", str(rid)))
    repo = os.environ.get("GITHUB_REPOSITORY") or ci.repo()
    runs = []
    for wf in LOST_WORKFLOWS:
        runs += read(f"repos/{repo}/actions/workflows/{wf}/runs?status=in_progress&per_page=10").get("workflow_runs", [])
    jobs_of = lambda rid: read(f"repos/{repo}/actions/runs/{rid}/jobs?per_page=100").get("jobs", [])
    done = []
    for rid, wf, job, mins in lost_jobs(runs, jobs_of, limit_of or workflow_limit_min, now):
        if rid in LOST_SAID:
            continue
        LOST_SAID.add(rid)
        try:
            cancel(rid)
            log(f"{wf} run {rid}: its job '{job}' in progress {mins} min, past its timeout: cancelled, its group freed "
                f"(Stage 854) https://github.com/{repo}/actions/runs/{rid}")
            done.append(rid)
        except (ci.Offline, OSError, ValueError, RuntimeError) as e:
            log(f"{wf} run {rid}: its job '{job}' lost ({mins} min) but not cancelled ({str(e)[:80]})")
    return done


def lost_watch(stop):
    """(Stage 854) free_lost every LOST_EVERY_S, on a thread of its own: GitHub's slowness never holds a train."""
    while not stop.wait(LOST_EVERY_S):
        try:
            free_lost()
        except Exception as e:  # (a guard: never the conductor's end)
            log(f"lost jobs not looked for ({str(e)[:80]})")


def conduct(args=None, restart=None, poll_s=None, lane_of=None, hand=None):
    """The land train's conductor: (Stage 375) each lane's trains on a thread of their own, the game's and the
    tooling's side by side, one push of main at a time (PUSH_LOCK). (Stage 334) Where main's tools changed under it,
    no new train: it starts again on them, at once where no lane's runs; (Stage 506) else it hands over: a new conductor
    (HAND) starts on them at once and takes the free lanes, and this one ends with the train it has, its lane held until
    then (lane_taken). 0 once the queue is empty; 1 where a lane stopped on
    an error twice running (Stage 318)."""
    started = tools_print()
    lock = open(os.path.join(L.cache_dir(), "conductor.lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        print("train: a conductor is running already")
        return 0
    poll_s = CONDUCT_POLL_S if poll_s is None else poll_s
    workers, errors, stops, rounds = {}, {}, [], 0
    lost_stop = threading.Event()  # (Stage 854)
    if restart is None and hand is None:
        threading.Thread(target=lost_watch, args=(lost_stop,), daemon=True).start()
    while rounds < 400:
        alive = {w for w, t in workers.items() if t.is_alive()}
        # (Stage 855, docs/TDD_855_READ_LANES_FIRST.md; Watch, 2026-12-23) The queue is read after the lanes (alive,
        # held elsewhere, claimed): a round dequeues its branches before it lets its lane go, so a lane seen free has left the queue read after. Read before, another conductor's train
        # ending in between was trained again. The tools are looked at after the queue, never older than it.
        main = main_now()
        elsewhere = {w: bs for w in LANES if w not in alive and (bs := lane_elsewhere(w)) is not None}  # (Stage 506)
        busy = {e["branch"] for w in alive for e in workers[w].entries} | {b for bs in elsewhere.values() for b in bs}
        busy |= claimed_elsewhere("")  # (Stage 743) the stacked trains' too
        with Queue() as q:
            items = list(q.items)
        items = follow_queued(items, busy)  # (Stage 1198)
        dead_dropped({e["branch"]: e.get("tip") for e in items})  # (Stage 1194)
        moved = tools_moved(started, tools_print())
        if moved and not alive:  # (Stage 334) main's tools changed under it (a land, its own or another's)
            log(f"main's {', '.join(moved)} changed: the conductor starts again on them")
            lock.close()  # (the lock let go: the new process takes it)
            (restart or again)()
            return 0
        if moved:  # (Stage 506) a lane's train runs: a tooling land waited here for a game train, 45 and 131 minutes
            log(f"main's {', '.join(moved)} changed: a new conductor starts on them; this one ends with the "
                f"{' and '.join(sorted(alive))} lane's train")
            HANDED.set()  # (Stage 821) no new train here: the new conductor makes them
            lock.close()
            for _ in range(5):  # (False: the lock still seen held, by a command just started here, or one started by a waiter)
                if (hand or start_conductor)():
                    break
                time.sleep(1)
            for t in workers.values():
                t.join()
            log(f"the {' and '.join(sorted(alive))} lane's train over: the conductor before ends")
            return 1 if stops else 0
        if not items and not alive:
            log("the queue is empty")
            return 1 if stops else 0
        started_any = False
        if main and ON_MAIN_DROP == "1":  # (Stage 869) a tip main has already: dequeued, never landed again
            landed_ = {e["branch"] for e in already_on_main([e for e in items if e["branch"] not in busy], main)}
            items = [e for e in items if e["branch"] not in landed_]
        if main:
            items = behind_looked_at(items, main)  # (Stage 967) a "behind" now clean dropped
        queued_now = {e["branch"] for e in items}
        held_b = {e["branch"] for e in behind_said(items, queued_now)}  # (Stage 1043) said
        items = [e for e in items if e["branch"] not in held_b]  # (Stage 859) behind a branch still queued
        if DIRECT == "1" and main and "direct" not in alive:  # (Stage 771) one branch its own gate passed, landed alone
            kinds = {e["branch"]: (lane_of or (lambda x: lane_of_entry(x, main)))(e) for e in items}
            tried = [(e, kinds[e["branch"]]) for e in items if e["branch"] not in busy and not e.get("red")
                     and (kinds[e["branch"]] != "game" or DIRECT_GAME == "1")]
            on_game = {e["branch"] for w in alive if kind_of(w) == "game" for e in workers[w].entries} | {
                b for w, bs in elsewhere.items() if kind_of(w) == "game" for b in bs}  # (Stage 840)
            theirs = [e for e in items if e["branch"] in on_game]
            fit = {e["branch"] for e in remade_apart("direct", [e for e, _ in tried], {e["branch"] for e in items})}
            tried = [(e, k) for e, k in tried if e["branch"] in fit]  # (Stage 1122)
            if tried:
                t = threading.Thread(target=direct_round, args=(tried, errors, theirs, main), daemon=True)
                t.entries = []  # (its branch claimed while it is tried: the lanes leave it)
                workers["direct"] = t
                t.start()
        for which in LANES:
            entries = in_lane([e for e in items if e["branch"] not in busy], which,
                              lane_of or (lambda e: lane_of_entry(e, main) if main else "game"))
            if which in alive or which in elsewhere:
                ask_waiting(entries)  # (Stage 489) their gates beside the train under way
                continue
            if lane_off(which):  # (Stage 1392; one an older conductor still runs is ELSEWHERE, its branches left to it)
                continue
            # (Stage 447) a branch whose own gate failed: out; one whose gate runs: held for it
            if "-" in which and kind_of(which) not in alive and kind_of(which) not in elsewhere:
                continue  # (Stage 743) a second lane only beside its first's train: a free first lane takes them all
            entries = boarded(entries, idle=True)  # (Stage 736: the lane is free)
            entries = remade_apart(which, entries, {e["branch"] for e in items})  # (Stage 1122)
            if "-" in which:  # (Stage 743) one branch, the oldest boarding, none its first lane's stacked train carries
                entries = [e for e in entries if e["branch"] not in claimed_elsewhere(which)]
                if kind_of(which) == "game" and SECOND_APART == "1" and main:
                    first = kind_of(which)
                    names = {e["branch"] for e in workers[first].entries} if first in alive else set(elsewhere.get(first) or [])
                    theirs = [e for e in items if e["branch"] in names]
                    try:
                        entries = apart_from(entries, theirs, main) if theirs else entries
                        apart_known = True
                    except Exception as err:  # (a branch not to be read: the oldest, as before)
                        log(f"the {which} lane: what is apart not told ({err})")
                        apart_known = False
                    # (Stage 848) a train of those apart, the highest priority first, up to TRAIN_MOST
                    entries = lane(entries) if SECOND_BATCH == "1" and apart_known else entries[:1]
                elif kind_of(which) == "game" and SECOND_BATCH == "1":
                    entries = lane(entries)  # (Stage 872) a train of the next, apart or not
                else:
                    entries = entries[:1]
            entries = [e for e in entries if e["branch"] in claim(which, [e["branch"] for e in entries])]
            entries = still_queued(entries, which)  # (Stage 1064) the queue as it is now, not as the round read it
            if not entries:
                unclaim(which)
                continue
            held = lane_taken(which, [e["branch"] for e in entries])
            if held is None:
                unclaim(which)
                continue
            record_moves(which, [e["branch"] for e in entries])  # (Stage 1194)
            rounds += 1
            t = threading.Thread(target=lane_round, args=(which, entries, errors, stops, held), daemon=True)
            t.entries = entries
            workers[which] = t
            t.start()
            started_any = True
            busy |= {e["branch"] for e in entries}
        for t in list(workers.values()):
            if t.is_alive():
                t.join(poll_s)
                break
        else:  # (Stage 447: nothing started, every branch held for its own gate: the poll's wait, not a busy loop)
            time.sleep((min(poll_s, 0.05) if started_any else poll_s) if items else 0)
    return 0


STOP_RETRY_S = 30


def stopped(entries, said):
    """(Stage 318) The conductor met the same error twice running on ENTRIES' train: each out of the queue with it as
    its outcome (its waiter returns 1 and says so), the conductor ends; the next make land starts another."""
    with Queue() as q:
        q.items = dequeued(q.items, {e["branch"] for e in entries})
    for e in entries:
        outcome(e["branch"], "stopped", train_hint=f"the conductor stopped on this train twice: {said[:300]} "
                f"(train.log); make land again once it is fixed (the queue is the conductor's alone: nothing else stops it)")
    log(f"stopped: {', '.join(e['branch'] for e in entries)} out of the queue ({said[:200]})")


def start_conductor():
    """The conductor in the background, from the main checkout's tools (the newest), unless one runs."""
    lock = open(os.path.join(L.cache_dir(), "conductor.lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        fcntl.flock(lock, fcntl.LOCK_UN)
    except OSError:
        return False
    _, primary = L.worktrees()
    script = os.path.join(primary, "tools", "train.py")
    if not os.path.exists(script):
        script = os.path.abspath(__file__)
    logf = open(os.path.join(L.cache_dir(), "train.log"), "a")
    subprocess.Popen([sys.executable, "-I", script, "conduct"], cwd=primary, stdout=logf, stderr=subprocess.STDOUT,
                     stdin=subprocess.DEVNULL, start_new_session=True)
    return True


def landed_tip(tip):
    """(Stage 296) Main's commit when TIP is in main (fetched or local), else None."""
    for ref in ("main", "origin/main"):
        if tip and L.git("merge-base", "--is-ancestor", tip, ref, check=False).returncode == 0:
            return L.git("rev-parse", ref, check=False).stdout.strip() or ref
    return None


def conductor_runs():
    """(Stage 296) Whether a conductor holds conductor.lock."""
    lock = open(os.path.join(L.cache_dir(), "conductor.lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        fcntl.flock(lock, fcntl.LOCK_UN)
        return False
    except OSError:
        return True
    finally:
        lock.close()


# (Stage 1064; Flow, 2026-12-23 20:36: stage-1063 landed alone (the direct path) at 20:36:37, and the tooling lane,
# boarding from the round's earlier read of the queue, made train 05300b806 of it at 20:36:51: a CI run for a stage on
# main) a lane's boarding is checked against the queue as it is just before its train is made: a branch no longer
# queued, or queued now at another tip, is left to the next round. LAND_STILL_QUEUED=0: as read, as before
STILL_QUEUED = os.environ.get("LAND_STILL_QUEUED", "1")


def still_queued(entries, which="", items=None):
    """(Stage 1064) ENTRIES still in the queue at their tip now (ITEMS: the queue's, read now where None)."""
    if STILL_QUEUED == "0" or not entries:
        return entries
    if items is None:
        with Queue() as q:
            items = list(q.items)
    now = {it["branch"]: it.get("tip") for it in items}
    kept = [e for e in entries if e["branch"] in now and now[e["branch"]] == e.get("tip")]
    gone = [e["branch"] for e in entries if e not in kept]
    if gone:
        log(f"the {which or 'a'} lane: {', '.join(gone)} left the queue or moved while it boarded: left to the next round")
    return kept


def in_queue(b):
    with Queue() as q:
        return any(it["branch"] == b for it in q.items)


RESTARTS_MOST = 3  # (Stage 318) conductors a waiter starts before it gives up and says why


def last_lines(n=3):
    try:
        return [line for line in open(os.path.join(L.cache_dir(), "train.log")).read().splitlines() if line.strip()][-n:]
    except OSError:
        return []


def wait_for(b, since, tip=None, poll_s=15, landed=landed_tip, queued=in_queue, conducting=conductor_runs,
             start=start_conductor):
    """Until B's outcome is final: printed as it changes; 0 when it landed. (Stage 296) A record gone or older than
    the wait while TIP is in main is a land too: the refresh after a land once forgot a merged branch's record before
    its waiter read it, and every make land that found a conductor running waited for ever. A branch out of the queue
    with no conductor running and no outcome, twice running, is lost (Stage 288's train once was): said, and 1.
    (Stage 318) A branch in the queue with no conductor, twice running, starts one (2026-12-08: the conductor ended on
    one branch's CHANGELOG and three stages' waiters waited 40 minutes); after RESTARTS_MOST, said with the log's last
    lines, and 1."""
    said, lost, idle, restarts = "", 0, 0, 0
    while True:
        s = L.load_state(b)
        final = s.get("train_at", 0) >= since and s.get("train") in FINAL
        if not final and (on := landed(tip)):
            print(f"land: Stage {L.stage_of(b)} on main at {on[:9]} (its record was gone; the tip {tip[:9]} is in main)")
            return 0
        lost = lost + 1 if not final and not queued(b) and not conducting() else 0
        if lost >= 2:
            print(f"land: {b} is out of the queue with no outcome and no conductor running: its train was lost "
                  "(tools/train.py queue; queue.log says who took it out); make land again")
            return 1
        idle = idle + 1 if not final and queued(b) and not conducting() else 0
        if idle >= 2:
            if restarts >= RESTARTS_MOST:
                print(f"land: {b} is queued but the conductor keeps ending ({restarts} started): its log's last lines:\n"
                      + "\n".join(f"    {line[:300]}" for line in last_lines()) + "\n   fix what it says, then make land again")
                return 1
            restarts, idle = restarts + 1, 0
            started = start()
            print(f"{time.strftime('%H:%M:%S')} land: the queue had no conductor"
                  + (": one started" if started else ": one is starting") + f" ({L.cache_dir()}/train.log)", flush=True)
        train = s.get("train", "")
        line = f"land: {b}: {train}" + (f" with {', '.join(s['train_with'])}" if train == "on its way" and s.get("train_with") else "")
        line += f" ({s['train_partly']})" if train == "queued" and s.get("train_partly") else ""
        if line != said and s.get("train_at", 0) >= since:
            print(f"{time.strftime('%H:%M:%S')} {line}", flush=True)
            said = line
        if s.get("train_at", 0) >= since and train in FINAL:
            if train == "landed":
                print(f"land: Stage {L.stage_of(b)} on main at {s.get('train_main', '')[:9]} {s.get('train_url', '')}")
                if s.get("train_hint"):  # (Stage 355: its remote moved on while the train ran)
                    print(f"   {s['train_hint']}")
                return 0
            print(f"   {s.get('train_hint', '')}" + (f" {s.get('train_url')}" if s.get("train_url") else ""))
            return 1
        time.sleep(poll_s)


def show_queue(args=None):
    with Queue() as q:
        items = list(q.items)
    print(f"train: {len(items)} queued" + (":" if items else ""))
    for i, it in enumerate(items, 1):
        s = L.load_state(it["branch"])
        print(f"  {i}. {it['branch']} at {it['tip'][:9]}, signed off {time.strftime('%H:%M', time.localtime(it['at']))}"
              + (f", priority {priority_of(it)}" if priority_of(it) else "")
              + (", the tooling lane" if lane_of_entry(it) == "tools" else "") + f": {s.get('train', 'queued')}"
              + (f" (held since {time.strftime('%H:%M', time.localtime(s.get('train_held_at', 0)))}: {s['train_held']})"
                 if s.get("train_held") else ""))  # (Stage 915)
    logf = os.path.join(L.cache_dir(), "train.log")
    if items and os.path.exists(logf):  # (Stage 277) where the train on its way is
        print("  the conductor's last lines:")
        for line in open(logf).read().splitlines()[-4:]:
            print(f"    {line[:200]}")
    # (Stage 337) main's known failures: a train lands past them (LAND_KNOWN_MOST_H from main's first failing them)
    if LAND_KNOWN != "0" and "--offline" not in (args or []):
        known = main_known(known=lambda sha: ci.known_failures(sha)) or {}
        for n, info in sorted(known.items()):
            print(f"  main's known failure: {known_said(n, info)}" + (": past its hours, trains fail on it again"
                                                                        if info.get("expired") else ""))
    # (Stage 346) the last day's flakes: failed, then passed when run once more; said against their tests' stages
    try:
        flakes = [json.loads(l) for l in open(flaky_path())]
    except (OSError, ValueError):
        flakes = []
    for f in [f for f in flakes if f.get("at", 0) > time.time() - 86400][-10:]:
        print(f"  {time.strftime('%H:%M', time.localtime(f['at']))} flaky: {f['entry']}"
              + (f" (its test last changed by Stage {f['owner']})" if f.get("owner") else ""))
    # (Stage 348) the last day's trains' cost on CI: their medians, their waits for runners, other shard counts
    try:
        day = [c for c in (json.loads(l) for l in open(costs_path())) if c.get("noted", 0) > time.time() - 86400]
    except (OSError, ValueError):
        day = []
    if day:
        for line in ci.costs_report(day)[len(day):]:
            print(f"  CI: {line.strip()}")
    # the outcomes of the last day's trains, the branches out of the queue (landed, left out, failed)
    queued = {it["branch"] for it in items}
    done = []
    for f in glob.glob(os.path.join(L.cache_dir(), "*.json")):
        b = os.path.basename(f)[:-5]
        s = L.load_state(b) if b not in queued and b != "queue" else {}
        if not isinstance(s, dict):  # (Stage 790) a list of the conductor's own (timeouts.json), not a branch's state
            continue
        if s.get("train") and s.get("train_at", 0) > time.time() - 86400:
            done.append((s["train_at"], b, s))
    for at, b, s in sorted(done, reverse=True):
        print(f"  {time.strftime('%H:%M', time.localtime(at))} {b}: {s['train']}"
              + (f" ({s['train_url']})" if s.get("train_url") else "")
              + (f": {s['train_hint']}" if s.get("train_hint") and s["train"] != "landed" else ""))
    return 0


def banner(args=None, branch=None, head=None, state=None, now=None):
    """(Stage 277) At every make in a worktree: its branch's train outcome, the session told without asking. A land
    once (then marked said); a conflict, a records' move or a failure while the branch stands where it was queued."""
    if branch is None:
        try:  # (Stage 682) remote runs held on this Mac outlive the session that asked, and a restart
            import remote_hold
            remote_hold.alive()
            remote_hold.banner()
            import pace_daily  # (Stage 678) the long experiments' instructions, once a day when this Mac is quiet
            pace_daily.banner()
        except OSError:
            pass
        stalled_banner()
        if not os.environ.get("GITHUB_ACTIONS"):
            try:  # (Stage 628) what waited too long, put to the Inbox and its owner (once in ten minutes on the machine)
                import alarms
                alarms.check(known_reader=lambda: main_known(), smooth_reader=alarms.read_smooth)  # (Stage 657)
            except Exception as e:  # never a make's failure
                print(f"alarms: not checked ({str(e)[:120]})", file=sys.stderr)
        try:  # (Stage 448) the lands since this worktree's last make (tools/peers.py)
            import peers
            peers.banner()
        except (OSError, ValueError):
            pass
        r = subprocess.run(["git", "symbolic-ref", "--short", "-q", "HEAD"], cwd=ROOT, capture_output=True, text=True)
        branch = r.stdout.strip()
        if not branch or branch == "main":
            return 0
        tools_banner()
        try:
            import alarms
            alarms.banner(branch)
        except Exception:
            pass
    s = L.load_state(branch) if state is None else state
    what, at = s.get("train"), s.get("train_at", 0)
    now = time.time() if now is None else now
    if what not in FINAL or at < now - 3 * 86400:
        return pre_banner(branch, s, head, now)
    when = time.strftime("%H:%M", time.localtime(at))
    if what == "landed":
        if s.get("train_said"):
            return 0
        kept = str(s.get("train_tree", "")).startswith("kept")
        print(f"!! land: {branch} landed at {when} (main at {s.get('train_main', '')[:9]}, with "
              f"{', '.join(s.get('train_with') or [branch])}): the worktree can go"
              + (f"; its files were not brought to the landed branch, as its own changes were in the way: commit or "
                 f"set them aside, then git merge --ff-only {str(s.get('train_commit', ''))[:9]} "
                 f"({s['train_tree'][6:]})" if kept else ""), file=sys.stderr)
        if state is None:
            L.save_state(branch, dict(s, train_said=int(now)))
        return 0
    if head is None:
        head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    if head != s.get("train_tip"):
        return 0  # (the branch moved on: its fix is under way)
    print(f"!! land: {branch} not landed ({what}, {when}): {s.get('train_hint', '')}"
          + (f" [{', '.join(s.get('train_files') or [])[:160]}]" if s.get("train_files") else ""), file=sys.stderr)
    return 0


# (Stage 292) the tools every worktree shares a state with (the slots, the queues, the lands, the gate cache, the
# verifier, the GPU's snapshots): a worktree on older ones plays by older rules beside the others (2026-12-07: two
# worktrees on tools from before Stage 283 waited five minutes for each refusal, 12 times in three hours)
SHARED_TOOLS = ("tools/slots.py", "tools/land.py", "tools/train.py", "tools/gate_queue.sh", "tools/gate_cache.py",
                "tools/verify_main.py", "tools/gpu_snapshot.py", "tools/worktrees.py")
TOOLS_GRACE_S = 3600  # (a change on main an hour old: a session merging main often never sees the line)


STALL_GRACE_S = 120  # (Stage 318) a queue just joined: its conductor is starting


# (Stage 1422, docs/TDD_1422_STARTED_AGAIN.md) once a while: a conductor that keeps ending is not started at every make
START_AGAIN_S = 600


def started_again(now=None, start=None, path=None):
    """(Stage 1422) A conductor started for a queue nobody works, once in START_AGAIN_S on this machine: whether it was."""
    now = time.time() if now is None else now
    path = path or os.path.join(L.cache_dir(), "conductor_started_again")
    with open(path + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        try:
            if 0 <= now - float(open(path).read()) < START_AGAIN_S:
                return False
        except (OSError, ValueError):
            pass
        if not (start or start_conductor)():
            return False
        with open(path, "w") as f:
            f.write(f"{now}\n")
    return True


def stalled_banner(now=None, items=None, conducting=None, lines=None, again=None):
    """(Stage 318) At every make, in every worktree: a queue whose oldest entry is over STALL_GRACE_S old with no
    conductor running, said with the conductor's last line (2026-12-08: it ended on one branch's CHANGELOG, said in its
    log alone, and three stages waited 40 minutes). Returns the line said, or "". (Stage 1422) And one is started
    (AGAIN): on 2026-12-25 this Mac's restart ended it, and 24 branches waited until a person saw it."""
    again = again or (started_again if items is None and not os.environ.get("GITHUB_ACTIONS") else lambda: False)
    if items is None:
        with Queue() as q:
            items = list(q.items)
    now = time.time() if now is None else now
    if not items or now - min(it.get("at", now) for it in items) < STALL_GRACE_S:
        return ""
    if (conductor_runs() if conducting is None else conducting):
        return ""
    last = (last_lines(1) if lines is None else lines) or [""]
    line = (f"!! the land train is stopped: {len(items)} queued ({', '.join(it['branch'] for it in items)[:120]}), no "
            f"conductor running; its log's last line: {last[-1][:200]} -- "
            + ("one is started now (Stage 1422)" if again() else "make land (any queued branch's) starts one"))
    print(line, file=sys.stderr)
    return line


def tools_banner(now=None, changes=None):
    """(Stage 292) At every make on a branch: main's changes to the shared tools that the branch lacks, an hour after
    the first; merge main. CHANGES: [(commit time, subject)], newest first (git log HEAD..main)."""
    if changes is None:
        r = subprocess.run(["git", "log", "--format=%ct %s", f"HEAD..{L.MAIN}", "--", *SHARED_TOOLS], cwd=ROOT,
                           capture_output=True, text=True)
        changes = [(int(t), sub) for t, _, sub in (line.partition(" ") for line in r.stdout.splitlines()) if t.isdigit()]
    now = time.time() if now is None else now
    if not changes or now - changes[-1][0] < TOOLS_GRACE_S:
        return 0
    stages = sorted({int(m) for _, sub in changes for m in re.findall(r"^Stage (\d+)", sub)})
    print(f"!! the shared tools on main changed since this branch's ({len(changes)} commits"
          + (f", Stages {', '.join(map(str, stages[-4:]))}" if stages else "") + "): merge main, so this worktree's "
          "slots, gates and lands play by the others' rules", file=sys.stderr)
    return 0


def pre_banner(branch, s, head, now):
    """(Stage 284) A failed pre-land said at every make while the branch stands where it was tested (2026-12-07: a
    failed CI gate read as passed, the branch merged on; 37 minutes lost): its verdict line (tools/land.py)."""
    result, ended = s.get("result"), s.get("ended", 0)
    if result in (None, "ok", "running") or ended < now - 3 * 86400 or s.get("train") in ("queued", "on its way"):
        return 0
    if head is None:
        head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    if head != s.get("branch_tip"):
        return 0
    print(f"!! {L.verdict_line(branch, s, 1)} at {time.strftime('%H:%M', time.localtime(ended))}: fix it on the "
          "branch, then make pre-land", file=sys.stderr)
    return 0


def self_test(cases=None):
    os.environ["LAND_UNDER_SLOTS"] = "0"  # (Stage 1586: the machine's slots are not the tests')
    # (Stage 424) the whole suite in a land state of its own: a case that forgot its own (397's prepare did) wrote
    # "stage-1: on its way" and an empty queue into the real one at every gate. A case that lets LAND_STATE_DIR go,
    # as the restores do, still writes into a folder of the suite's, and the suite fails naming what it wrote.
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        saved_env, real = os.environ.get("LAND_STATE_DIR"), L.cache_dir
        os.environ["LAND_STATE_DIR"] = os.path.join(d, "state")
        stray = os.path.join(d, "stray")

        def kept():
            if os.environ.get("LAND_STATE_DIR"):
                return real()
            os.makedirs(stray, exist_ok=True)
            return stray
        L.cache_dir = kept
        # (Stage 774) the cases before it as they were written: the highest priority alone, two lanes a kind
        before = {k: globals()[k] for k in ("BATCH", "LAND_LANES", "LANES")}
        globals().update(BATCH="0", LAND_LANES=2, LANES=KINDS + tuple(f"{k}-2" for k in KINDS))
        try:
            done = (cases or self_tests)()
        finally:
            globals().update(before)
            L.cache_dir = real
            if saved_env is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = saved_env
        strays = sorted(os.listdir(stray)) if os.path.isdir(stray) else []
        assert not strays, f"train: the self-test wrote into the real land state (424): {strays}"
    if cases is None:
        self_test_424()
        print("train: self-test ok")
    return done


def self_test_424():
    # a case that writes a state with no LAND_STATE_DIR of its own is caught, its file named, and nothing reaches the
    # real land state; one that keeps its own passes
    real = L.cache_dir()
    before = os.path.exists(L.state_path("stage-424-probe"))

    def careless():
        saved = os.environ.pop("LAND_STATE_DIR")
        try:
            L.save_state("stage-424-probe", {"train": "on its way"})
        finally:
            os.environ["LAND_STATE_DIR"] = saved
        return 0
    try:
        self_test(careless)
        raise RuntimeError("a careless case went unseen")
    except AssertionError as e:
        assert "stage-424-probe.json" in str(e), e
    assert os.path.exists(L.state_path("stage-424-probe")) == before and L.cache_dir() == real
    assert self_test(lambda: L.save_state("stage-424-probe", {}) or 0) == 0
    assert os.path.exists(L.state_path("stage-424-probe")) == before


def self_tests():
    globals()["MOVED_KEEP"] = "0"  # (Stage 917: the cases below never write this machine's file)
    self_test_917()
    globals()["ON_MAIN_DROP"] = "0"  # (Stage 869: the cases below queue this tree's HEAD, which main has)
    items = enqueued([], {"branch": "stage-1", "tip": "a", "at": 1})
    items = enqueued(items, {"branch": "stage-2", "tip": "b", "at": 2})
    items = enqueued(items, {"branch": "stage-1", "tip": "c", "at": 3})
    assert [(i["branch"], i["tip"], i["at"]) for i in items] == [("stage-1", "c", 1), ("stage-2", "b", 2)], items
    assert [i["branch"] for i in dequeued(items, {"stage-1"})] == ["stage-2"]
    assert [halves(n) for n in (1, 2, 3, 4, 5, 8)] == [1, 1, 1, 2, 2, 4]
    self_test_371()  # (Stage 371) priorities
    self_test_375()  # (Stage 375) lanes
    self_test_656()  # (Stage 656) a tooling train's verdict over a game land
    self_test_397()
    # (Stage 285) each change of the queue noted in queue.log, who made it; a write that changes nothing is not
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        saved_dir = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        try:
            with Queue() as q:
                q.items = enqueued(q.items, {"branch": "stage-1", "tip": "abcdef1234", "at": 1})
            with Queue() as q:
                pass
            with Queue() as q:
                q.items = dequeued(q.items, {"stage-1"})
            notes = [json.loads(l) for l in open(os.path.join(d, "queue.log"))]
            assert [(n["before"], n["after"]) for n in notes] == [([], ["stage-1@abcdef123"]), (["stage-1"], [])], notes
            assert all(n["pid"] == os.getpid() for n in notes)
        finally:
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR")
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir
    # (Stage 296) the waiter: a record gone with the tip in main is a land; an old record while the tip is not waits on
    import contextlib, io
    saved = L.load_state
    try:
        seq = iter([{}, {"train": "landed", "train_at": 1}, {"train": "on its way", "train_at": 10},
                    {"train": "landed", "train_at": 10, "train_main": "m" * 40}])
        L.load_state = lambda b: next(seq)
        with contextlib.redirect_stdout(io.StringIO()) as said:
            assert wait_for("stage-7", 5, "t" * 40, poll_s=0, landed=lambda tip: None, queued=lambda b: True,
                            conducting=lambda: True) == 0
        assert "Stage 7 on main at mmmmmmmmm" in said.getvalue() and next(seq, None) is None, said.getvalue()
        L.load_state = lambda b: {}
        with contextlib.redirect_stdout(io.StringIO()) as said:
            assert wait_for("stage-7", 5, "t" * 40, poll_s=0, landed=lambda tip: "n" * 40) == 0
        assert "on main at nnnnnnnnn" in said.getvalue(), said.getvalue()
        # a train lost: out of the queue, no conductor, no outcome, twice running; once is a land on its way out
        L.load_state = lambda b: {"train": "on its way", "train_at": 9}
        with contextlib.redirect_stdout(io.StringIO()) as said:
            assert wait_for("stage-7", 5, "t" * 40, poll_s=0, landed=lambda tip: None, queued=lambda b: False,
                            conducting=lambda: False) == 1
        assert "its train was lost" in said.getvalue(), said.getvalue()
        runs = iter([False, True, False])
        seq = iter([{"train": "on its way", "train_at": 9}] * 3 + [{"train": "landed", "train_at": 9}])
        L.load_state = lambda b: next(seq)
        with contextlib.redirect_stdout(io.StringIO()):
            assert wait_for("stage-7", 5, "t" * 40, poll_s=0, landed=lambda tip: None, queued=lambda b: False,
                            conducting=lambda: next(runs)) == 0
        L.load_state = lambda b: {"train": "failed", "train_at": 9, "train_hint": "h"}
        with contextlib.redirect_stdout(io.StringIO()):
            assert wait_for("stage-7", 5, "t" * 40, poll_s=0, landed=lambda tip: "n" * 40) == 1  # its own outcome first
        # (Stage 318) queued with no conductor, twice running: one started, and the train goes on
        started = []
        seq = iter([{"train": "queued", "train_at": 9}] * 3 + [{"train": "landed", "train_at": 9, "train_main": "m" * 40}])
        L.load_state = lambda b: next(seq)
        with contextlib.redirect_stdout(io.StringIO()) as said:
            assert wait_for("stage-7", 5, "t" * 40, poll_s=0, landed=lambda tip: None, queued=lambda b: True,
                            conducting=lambda: False, start=lambda: started.append(1) or True) == 0
        assert started == [1] and "the queue had no conductor: one started" in said.getvalue(), (started, said.getvalue())
        # one that keeps ending: RESTARTS_MOST started, then said with the log's lines, and 1
        started.clear()
        L.load_state = lambda b: {"train": "queued", "train_at": 9}
        with contextlib.redirect_stdout(io.StringIO()) as said:
            assert wait_for("stage-7", 5, "t" * 40, poll_s=0, landed=lambda tip: None, queued=lambda b: True,
                            conducting=lambda: False, start=lambda: started.append(1) or True) == 1
        assert len(started) == RESTARTS_MOST and "keeps ending" in said.getvalue(), (started, said.getvalue())
        # the new outcomes end a wait
        for what in ("version", "stopped"):
            L.load_state = lambda b, what=what: {"train": what, "train_at": 9, "train_hint": "h"}
            with contextlib.redirect_stdout(io.StringIO()):
                assert wait_for("stage-7", 5, "t" * 40, poll_s=0, landed=lambda tip: None, queued=lambda b: False,
                                conducting=lambda: False) == 1
    finally:
        L.load_state = saved
    # (Stage 306) the local tier beside CI's gate: both passed, CI's verdict; the local tier failed while CI ran, CI's
    # wait ended and its run cancelled; failed after CI passed, failed and nothing cancelled
    def ci_waits(tip, entries, stop):
        while not stop():
            time.sleep(0.01)
        return "stopped", "https://x/actions/runs/77"
    cancelled = []
    none = lambda s, t, e: None
    assert gates("s", "t", [], lambda s, t: ("ok", "log"), lambda t, e, stop: ("ok", "u"), cancelled.append, none) == ("ok", "ok", "u")
    assert gates("s", "t", [], lambda s, t: ("fail", "log"), ci_waits, cancelled.append, none) == ("fail", "failed", "log")
    assert cancelled == ["https://x/actions/runs/77"], cancelled
    assert gates("s", "t", [], lambda s, t: (time.sleep(0.05), ("fail", "log"))[1], lambda t, e, stop: ("ok", "u"),
                 cancelled.append, none) == ("fail", "failed", "log") and len(cancelled) == 1
    def broken(s, t):
        raise OSError("no gates.sh")
    assert gates("s", "t", [], broken, ci_waits, cancelled.append, none)[:2] == ("fail", "failed")
    # (Stage 307) gated here: its verdict, CI never asked; not here: CI's
    def no_ci(t, e, stop):
        raise AssertionError("CI asked")
    assert gates("s", "t", [], broken, no_ci, cancelled.append, lambda s, t, e: ("ok", "ok", "this Mac")) == ("ok", "ok", "this Mac")
    assert gates("s", "t", [], broken, no_ci, cancelled.append, lambda s, t, e: ("fail", "failed", "log"))[:2] == ("fail", "failed")
    # (Stage 307) where: here only within LOCAL_MOST_S and before CI's finish; CI's finish from its parts
    est = {"entries": 40, "here_s": 60.0, "ci_shard_s": 20.0}
    assert ci_finish(est, False, 0) == CI_BUILD_S + 60.0 + CI_TAIL_S
    assert ci_finish(est, True, 2) == 2 * CI_QUEUE_RUN_S + CI_BUILD_NATIVE_S + 60.0 + CI_TAIL_S
    assert choose(est, 30.0, 600.0, 300.0)[0] == "here"
    assert choose(est, 250.0, 600.0, 300.0)[0] == "ci"                     # its wait and run over five minutes
    assert choose(est, 30.0, 80.0, 300.0)[0] == "ci"                       # CI sooner
    assert choose({"entries": 0, "here_s": 0.0}, 0.0, 200.0, 300.0)[0] == "here"
    assert "over 300 s here" in choose(est, 250.0, 600.0, 300.0)[1]
    # (Stage 309) a stacked train: the branches queued while a train is gated are made a train on its tip and gated at
    # once (land/train2); landed after it where both pass, main's tip its base; halted, its CI run cancelled and its
    # branches queued again where the first fails or does not land
    import threading as th
    names_of = lambda c: [e["branch"] for e, _ in c]
    saved = {k: globals()[k] for k in ("prepare", "gates", "settle", "cancel_run", "outcome", "newer_entries",
                                        "scratch_dir", "STACK_POLL_S", "LAND_STACK", "boarded", "STACK_KEEP")}
    saved_out = L.out
    try:
        for a_state, a_lands, keep in (("ok", True, "0"), ("failed", False, "0"), ("ok", False, "0"), ("ok", False, "1"),
                                       ("failed", False, "1")):
            b_made, said, settled, cancelled = th.Event(), [], [], []

            def fake_prepare(entries, base, scratch, on=None, ref=None, rebase=False):
                assert ref == (train_ref(1) if on else train_ref(0)), ref  # ((Stage 397) pushed early to its own)
                tip = "B" * 40 if on else "A" * 40
                return tip, [(e, "c") for e in entries]

            def fake_gates(scratch, tip, entries, ref=None, halt=None):
                if ref == train_ref(1):
                    b_made.set()
                    halted = halt.wait(1 if a_state != "ok" or (not a_lands and keep == "0") else 0)
                    return ("ok", "stopped", "https://x/actions/runs/88") if halted else ("ok", "ok", "u2")
                b_made.wait(2)
                return "ok", a_state, "u1"

            def fake_settle(tip, main_tip, carried, names, local, state, url, ref, **_):
                settled.append((tip[0], main_tip[:1], state, ref))
                return names if state == "ok" and (tip[0] == "B" or a_lands) else []
            globals().update(prepare=fake_prepare, gates=fake_gates, settle=fake_settle, cancel_run=cancelled.append,
                             outcome=lambda b, train, **more: said.append((b, train)), STACK_POLL_S=0.01, LAND_STACK="1",
                             STACK_KEEP=keep,
                             newer_entries=lambda names, which="game": [{"branch": "stage-3"}], boarded=lambda es, aboard=(): es,
                             scratch_dir=lambda n=0, which="game": f"s{n}")
            L.out = lambda *a: "m" * 40
            with contextlib.redirect_stdout(io.StringIO()):
                got = conduct_once([{"branch": "stage-1"}, {"branch": "stage-2"}])
            if a_lands:
                assert got == ["stage-1", "stage-2", "stage-3"], got
                assert settled == [("A", "m", "ok", "land/train"), ("B", "A", "ok", "land/train2")], settled
                assert not cancelled and ("stage-3", "queued") not in said, (cancelled, said)
            elif a_state == "ok" and keep == "1":  # (Stage 791) A passed, did not land: B's own verdict settled over main
                assert got == ["stage-3"] and settled == [("A", "m", "ok", "land/train"), ("B", "A", "ok", "land/train2")], (got, settled)
                assert not cancelled and ("stage-3", "queued") not in said, (cancelled, said)
            else:
                assert got == [] and [t for t, *_ in settled] == ["A"], (got, settled)
                assert cancelled == ["https://x/actions/runs/88"] and ("stage-3", "queued") in said, (cancelled, said)
    finally:
        globals().update(saved)
        L.out = saved_out
    # (Stage 334) the conductor's own tools by their content: a change of one is a change
    with tempfile.TemporaryDirectory() as d:
        for n in ("train.py", "land.py", "ci.py", "shares.py"):
            open(os.path.join(d, n), "w").write(n)
        first = tools_print(d)
        assert tools_moved(first, tools_print(d)) == []
        open(os.path.join(d, "land.py"), "w").write("changed")
        assert tools_moved(first, tools_print(d)) == ["land.py"]
        # (Stage 678) a module it has loaded is its own (ci.py), one it has not is not
        assert {"train.py", "land.py", "ci.py"} <= own_tools() and "smooth_record.py" not in own_tools(), own_tools()
        open(os.path.join(d, "ci.py"), "w").write("changed")
        open(os.path.join(d, "shares.py"), "w").write("changed")
        assert tools_moved(first, tools_print(d), {"train.py", "land.py", "ci.py"}) == ["ci.py", "land.py"]
        open(os.path.join(d, "ci.py"), "w").write("ci.py")
        os.unlink(os.path.join(d, "train.py"))
        assert tools_moved(first, tools_print(d), {"train.py", "land.py"}) == ["train.py", "land.py"]
    # (Stage 687) a stage made on one not landed: behind it in its train, else held for it, by its CHANGELOG's Unreleased
    log_of = {"a": "## Unreleased (2026-12-21, Stage 668; x of Stage 9)\n\n- a\n\n## 0.667.0 (2026-12-21, Stage 667; y)\n",
              "b": "## Unreleased (2026-12-21, Stage 676; z)\n\n## Unreleased (2026-12-21, Stage 668; x)\n\n## 0.667.0 (2026-12-21, Stage 667; y)\n",
              "c": "# h\n\n## Unreleased (2026-12-21, Stage 685; w)\n\n## 0.660.2 (2026-12-21, Stage 657; v)\n"}
    assert stages_in("a", UNRELEASED, log_of.get) == {"668"} and stages_in("b", RELEASED, log_of.get) == {"667"}
    assert stages_in("b", UNRELEASED, log_of.get) == {"676", "668"} and stages_in("gone", UNRELEASED, log_of.get) == set()
    at = {n: {"branch": f"stage-{n}", "stage": n, "tip": t} for n, t in ((668, "a"), (676, "b"), (685, "c"))}
    below = lambda tip: stages_in(tip, UNRELEASED, log_of.get)
    assert by_below([at[676], at[685]], {"667"}, unreleased=below) == ([at[685]], [(at[676], ["668"])]), "held, the one beside it rides"
    assert by_below([at[676], at[668]], {"667"}, unreleased=below) == ([at[668], at[676]], []), "behind the one it is made on"
    assert by_below([at[676]], {"667", "668"}, unreleased=below) == ([at[676]], []), "landed: it rides"
    assert by_below([at[676]], {"667"}, [668], unreleased=below) == ([at[676]], []), "on the train it is stacked on"
    assert on_main("a", lambda r, p: stages_in(r, p, log_of.get)) == {"667", "668"}, "(Stage 823) unreleased on main: landed"
    assert by_below([at[676]], on_main("a", lambda r, p: stages_in(r, p, log_of.get)) | {"667"},
                    unreleased=below) == ([at[676]], []), "(Stage 823) 668's entry on main: 676 rides"
    ran = []
    again("/x/train.py", execv=lambda exe, argv: ran.append(argv))
    assert ran == [[sys.executable, "-I", "/x/train.py", "conduct"]], ran
    # (Stage 821) a conductor that handed over to one on newer tools makes no train (prepare never asked)
    real_prepare = globals()["prepare"]
    globals()["prepare"] = lambda *a, **k: 1 / 0
    HANDED.set()
    try:
        assert conduct_once([{"branch": "stage-665", "tip": "t"}], "game") == [], "handed over: no new train"
    finally:
        HANDED.clear()
        globals()["prepare"] = real_prepare
    # (Stage 318) a stopped train said at every make: an old queue with no conductor; not a young one, not one conducted
    with contextlib.redirect_stderr(io.StringIO()):
        q = [{"branch": "stage-299", "at": 1000}]
        assert "the land train is stopped: 1 queued (stage-299)" in stalled_banner(2000, q, False, ["x: does not lint"])
        assert stalled_banner(1000 + STALL_GRACE_S - 1, q, False, []) == ""
        assert stalled_banner(2000, q, True, []) == "" and stalled_banner(2000, [], False, []) == ""
    # (Stage 318) the conductor: one branch's refused CHANGELOG is that branch's; an error twice running ends the train's
    # waits ("stopped"), once is tried again; a queue in a dry run's own state
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, "scratch"))
        open(os.path.join(d, "scratch", "CHANGELOG.md"), "w").write(
            "# h\n\n## Unreleased (2026-12-08, Stage 297; k)\n\n- k\n\n## 0.303.1 (2026-12-08, Stage 299; t)\n\n- a\n\n"
            "## Unreleased (2026-12-08, Stage 297; k)\n\n- k, edited on both sides of a merge\n")  # (Stage 798: its own)
        open(os.path.join(d, "scratch", "GAME_SPEC.md"), "w").write("# s\n\nVersion 0.303.1\n")
        # (Stage 306: a copy, or the stage's own entry put low, is settled; a second entry not a copy is refused)
        version, refused = versioned(os.path.join(d, "scratch"), 297)
        assert version is None and refused and any("Stage 297" in r for r in refused), (version, refused)
        assert "## Unreleased (2026-12-08, Stage 297" in open(os.path.join(d, "scratch", "CHANGELOG.md")).read()
        saved_dir, saved_once, saved_retry = os.environ.get("LAND_STATE_DIR"), globals()["conduct_once"], globals()["STOP_RETRY_S"]
        saved_own, saved_below = globals()["LAND_OWN_GATE"], globals()["LAND_BELOW"]
        os.environ["LAND_STATE_DIR"] = d
        try:
            globals()["STOP_RETRY_S"] = 0
            # (Stage 456) the conductor's cases queue this tree's own HEAD: its own gate never asked of GitHub (Stage
            # 447's boarding took the entry out where that commit's gate had failed, and the case failed with it)
            globals()["LAND_OWN_GATE"] = globals()["LAND_BELOW"] = "0"  # (Stage 687: nor held for a stage this branch is made on)
            saved_direct = globals()["DIRECT"]
            globals()["DIRECT"] = "0"  # (Stage 1119) this HEAD never landed alone, in a real scratch or any
            with Queue() as q:
                q.items = enqueued([], {"branch": "stage-9", "tip": L.out("rev-parse", "HEAD"), "at": 1})
            calls = []

            def failing(entries, which="game"):
                calls.append(len(entries))
                raise RuntimeError("the scratch is gone")
            globals()["conduct_once"] = failing
            with contextlib.redirect_stdout(io.StringIO()) as said:
                assert conduct() == 1
            assert calls == [1, 1] and "met an error" in said.getvalue(), (calls, said.getvalue())
            assert L.load_state("stage-9")["train"] == "stopped" and not in_queue("stage-9")
            errs = iter([RuntimeError("a"), RuntimeError("b"), None])

            def flaky(entries, which="game"):
                e = next(errs)
                if e:
                    raise e
                with Queue() as q:
                    q.items = []
                return ["stage-9"]
            globals()["conduct_once"] = flaky
            with Queue() as q:
                q.items = enqueued([], {"branch": "stage-9", "tip": L.out("rev-parse", "HEAD"), "at": 1})
            with contextlib.redirect_stdout(io.StringIO()):
                assert conduct() == 0  # (two different errors: each tried again)
            # (Stage 334) main's tools changed by a train: the conductor starts again on them, its lock let go; not
            # where they did not
            del flaky, errs  # (their raised errors' tracebacks hold that conductor's frame, and its lock)
            import gc
            gc.collect()
            prints = iter([{"train.py": "a", "land.py": "b"}, {"train.py": "a2", "land.py": "b"}])
            saved_print = globals()["tools_print"]
            globals()["tools_print"] = lambda root=None: next(prints)
            globals()["conduct_once"] = lambda entries, which="game": ["stage-9"]
            with Queue() as q:
                q.items = enqueued([], {"branch": "stage-9", "tip": L.out("rev-parse", "HEAD"), "at": 1})
            restarted = []
            try:
                with contextlib.redirect_stdout(io.StringIO()) as said:
                    assert conduct(restart=lambda: restarted.append(1)) == 0
            finally:
                globals()["tools_print"] = saved_print
            assert restarted == [1] and "train.py changed" in said.getvalue(), (restarted, said.getvalue())
            lock = open(os.path.join(L.cache_dir(), "conductor.lock"), "w")
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)  # (let go: a new conductor takes it)
            lock.close()
        finally:
            globals()["conduct_once"], globals()["STOP_RETRY_S"] = saved_once, saved_retry
            globals()["LAND_OWN_GATE"], globals()["LAND_BELOW"] = saved_own, saved_below
            globals()["DIRECT"] = saved_direct
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR")
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir
    # a passed run on the same tree but the versions' lines stands; one that changed code does not
    saved = L.load_state
    L.load_state = lambda b: {"ci_shas": ["m1", "m2"]}
    real_git = L.git
    L.git = lambda *a, **k: subprocess.CompletedProcess(a, 0, "", "")
    try:
        assert passed_before("t", [{"branch": "b"}], diff=lambda a, b: ["CHANGELOG.md", "GAME_SPEC.md"],
                             state=lambda sha: "ok") == "m2"
        assert passed_before("t", [{"branch": "b"}], diff=lambda a, b: ["GAME_SPEC.md", "tools/x.py"],
                             state=lambda sha: "ok") is None
        assert passed_before("t", [{"branch": "b"}], diff=lambda a, b: ["docs/TDD_9_X.md"],
                             state=lambda sha: "failed") is None
    finally:
        L.load_state, L.git = saved, real_git
    import io
    import contextlib
    day = 86400
    for st, head, now, said in ((dict(train="landed", train_at=100, train_main="abc"), "x", 100, True),
                                (dict(train="landed", train_at=100, train_said=1), "x", 100, False),
                                (dict(train="conflict", train_at=100, train_tip="t", train_hint="h"), "t", 100, True),
                                (dict(train="conflict", train_at=100, train_tip="t", train_hint="h"), "u", 100, False),
                                (dict(train="failed", train_at=100, train_tip="t"), "t", 100, True),
                                (dict(train="failed", train_at=100, train_tip="t"), "t", 100 + 4 * day, False),
                                (dict(train="on its way", train_at=100, train_tip="t"), "t", 100, False)):
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            banner(branch="stage-1", head=head, state=st, now=now)
        assert bool(err.getvalue()) == said, (st, head, err.getvalue())
    # (Stage 284) a failed pre-land: said while the branch stands at the tip it tested; not a passed or running one
    for st, head, said in ((dict(result="ci-failed", ended=100, branch_tip="t", ci_url="u"), "t", True),
                           (dict(result="ci-failed", ended=100, branch_tip="t"), "u", False),
                           (dict(result="fail", ended=100, branch_tip="t", log="/nonexistent"), "t", True),
                           (dict(result="ok", ended=100, branch_tip="t"), "t", False),
                           (dict(result="running", ended=100, branch_tip="t"), "t", False)):
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            banner(branch="stage-1", head=head, state=st, now=100)
        assert bool(err.getvalue()) == said and (not said or "PRE-LAND FAILED" in err.getvalue()), (st, err.getvalue())
    # (Stage 292) main's shared tools ahead of the branch: said an hour after the first change, not before
    hour = 3600
    for changes, now, said in (([], 10 * hour, False), ([(9 * hour, "Stage 283: slots at once")], 10 * hour, True), ([(9 * hour, "Stage 283: z")], 10 * hour - 1, False),
                               ([(10 * hour - 60, "Stage 292: x")], 10 * hour, False),
                               ([(10 * hour - 60, "Stage 292: x"), (8 * hour, "Stage 283: y")], 10 * hour, True)):
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            tools_banner(now=now, changes=changes)
        assert bool(err.getvalue()) == said and (not said or "Stages 283" in err.getvalue() and "merge main" in err.getvalue()), (changes, err.getvalue())
    self_test_337()
    self_test_346()
    self_test_409()
    self_test_415()
    self_test_416()
    self_test_447()
    self_test_492()
    self_test_1422()
    self_test_493()
    self_test_499()
    self_test_618()
    self_test_630()
    self_test_632()
    self_test_506()
    self_test_743()
    self_test_796()
    self_test_807()
    self_test_1927()
    self_test_1927_beside()
    self_test_811()
    self_test_845()
    self_test_854()
    self_test_852()
    self_test_869()
    self_test_873()
    self_test_886()
    self_test_859()
    self_test_887()
    self_test_904()
    self_test_979()
    for test in BESIDE:  # (Stage 1123) each stage's own, beside its code: none is added above
        test()
    self_test_1067()
    self_test_1122()
    self_test_1116()
    self_test_1108()
    self_test_1089()
    self_test_1090()
    self_test_1093()
    self_test_1092()
    self_test_1103()
    self_test_1106()
    self_test_1099()
    self_test_1084()
    self_test_1078()
    self_test_1076()
    self_test_1062()
    self_test_1064()
    self_test_1060()
    self_test_1043()
    self_test_1057()
    self_test_1036()
    self_test_1038()
    self_test_1035()
    self_test_1008()
    self_test_1003()
    self_test_1004_bisect()
    self_test_1004()
    self_test_987()
    self_test_1010()  # (apart from the list's head, where each stage adds its own)
    self_test_1012()
    self_test_981()
    self_test_976()
    self_test_972()
    self_test_932()
    self_test_918()
    self_test_906()
    self_test_920()
    self_test_915()
    self_test_892()
    self_test_814()
    self_test_835()
    self_test_841()
    self_test_840()
    self_test_794()
    self_test_771()
    self_test_765()
    now = time.time()
    assert priority_of({"priority": None, "at": now - 3 * 3600}) == 1, "(Stage 767) queued three hours: priority 1"
    assert priority_of({"priority": None, "at": now - 600}) == 0 and priority_of({"priority": 2, "at": now - 9 * 3600}) == 2
    assert [e["b"] for e in lane([{"b": "old", "at": now - 3 * 3600}, {"b": "p", "priority": 1, "at": now}, {"b": "new", "at": now}])] == ["old", "p"]
    self_test_348()
    self_test_355()
    self_test_358()
    self_test_367()
    return 0


def self_test_397():
    """(Stage 397) CI's run started on a train's merged tip while its points are checked."""
    import contextlib
    import io
    saved = {k: globals()[k] for k in ("make_train", "passed_before", "cancel_run", "LAND_EARLY")}
    saved_git, saved_ci, saved_state = L.git, L.LAND_CI, L.ci_state
    pushes = []

    class R:
        def __init__(self, code=0, out="origin\n", err=""):
            self.returncode, self.stdout, self.stderr = code, out, err

    def git(*a, **k):
        if a[0] == "push":
            pushes.append(a[-1])
            return R(1 if "fail" in a[-1] else 0, "", "refused")
        return R()
    try:
        L.git, L.LAND_CI = git, "1"
        globals().update(passed_before=lambda tip, entries: None, LAND_EARLY="1")
        with contextlib.redirect_stdout(io.StringIO()):
            # push_early: pushed and noted; not where a passed run will be taken, CI is off, or the push fails
            EARLY.clear()
            assert push_early("a" * 40, [], "land/train") and EARLY == {"a" * 40: "land/train"}
            assert pushes == ["a" * 40 + ":refs/heads/land/train"], pushes
            globals()["passed_before"] = lambda tip, entries: "p" * 40
            assert not push_early("b" * 40, [], "land/train")
            globals()["passed_before"] = lambda tip, entries: None
            L.LAND_CI = "0"
            assert not push_early("c" * 40, [], "land/train")
            L.LAND_CI = "1"
            assert not push_early("fail", [], "land/train") and "fail" not in EARLY
            globals()["LAND_EARLY"] = "0"
            assert not push_early("d" * 40, [], "land/train")
            globals()["LAND_EARLY"] = "1"
            # cancel_early: once GitHub shows the run; a finished run left alone; none shown: None
            cancelled, shown = [], iter([("none", ""), ("queued", "https://x/actions/runs/5")])
            assert cancel_early("a", lambda t: next(shown), cancelled.append, wait_s=0) == "https://x/actions/runs/5"
            assert cancelled == ["https://x/actions/runs/5"]
            assert cancel_early("a", lambda t: ("ok", "https://x/actions/runs/6"), cancelled.append, wait_s=0)
            assert cancelled == ["https://x/actions/runs/5"]
            assert cancel_early("a", lambda t: ("none", ""), cancelled.append, tries=2, wait_s=0) is None
            # prepare: the early push given the merged tip; a tip that moved forgets it; none carried cancels its run
            globals().update(cancel_run=cancelled.append)
            L.ci_state = lambda t: ("queued", "https://x/actions/runs/7")
            for moved_to, carried_n in (("m" * 40, 1), ("n" * 40, 1), ("o" * 40, 0)):
                EARLY.clear()
                cancelled.clear()

                def fake_make(entries, base, scratch, early=None, to=moved_to, n=carried_n):
                    early("m" * 40, [({"branch": "stage-1", "stage": 1}, "c")])
                    return to, [({"branch": "stage-1", "stage": 1}, "c")][:n], []
                globals()["make_train"] = fake_make
                got = prepare([{"branch": "stage-1"}], "base", "s", ref="land/train",
                              push=lambda tip, entries, ref: EARLY.__setitem__(tip, ref) or True)
                if moved_to == "m" * 40:
                    assert got[0] == "m" * 40 and EARLY == {"m" * 40: "land/train"} and not cancelled
                elif carried_n:
                    assert got[0] == "n" * 40 and EARLY == {} and not cancelled  # (the next push cancels it)
                else:
                    assert got is None and EARLY == {} and cancelled == ["https://x/actions/runs/7"], (got, cancelled)
            # ci_gate: a tip pushed early is not pushed again, its run waited on
            EARLY.clear()
            EARLY["e" * 40] = "land/train"
            pushes.clear()
            L.ci_state = lambda t: ("ok", "https://x/actions/runs/8")
            note = globals()["note_cost"]
            globals()["note_cost"] = lambda tip, url: None
            try:
                assert ci_gate("e" * 40, [], ref="land/train") == ("ok", "https://x/actions/runs/8") and pushes == []
                assert ci_gate("f" * 40, [], ref="land/train")[0] == "ok" and pushes == ["f" * 40 + ":refs/heads/land/train"]
            finally:
                globals()["note_cost"] = note
    finally:
        globals().update(saved)
        L.git, L.LAND_CI, L.ci_state = saved_git, saved_ci, saved_state
        EARLY.clear()


def self_test_656():
    """(Stage 656) A tooling train's verdict over a game land: what an entry reaches; the entries both changes reach; a
    verdict held where they are apart, the scripts both reach run again here, gated again where a binary is reached, a
    script is long, the entries cannot be listed, a file both changed is code; the shares left to the game's trains."""
    import contextlib
    import io
    import tempfile
    root, build = "/r", "/r/native/build-listing"
    py = lambda *a: {"command": ["/usr/bin/python3", "-I", *a]}
    def entry(name, cmd, reads=()):
        return {"name": name, "command": cmd,
                "properties": [{"name": "LABELS", "value": [f"reads:{r}" for r in reads]}] if reads else []}
    src = {"tools/a.py": "import b\n", "tools/b.py": "import os\n", "tools/c.py": "", "tools/lint.py": "",
           "tools/test_x.sh": ""}
    read = src.get
    listing = [
        entry("a_self_test", py("/r/tools/a.py", "--self-test")["command"]),            # a.py, b.py by its import
        entry("c_labelled", py("/r/tools/c.py")["command"], ["tools/c.py", "data/x"]),  # its reads
        entry("x_test", ["/bin/bash", "/r/tools/test_x.sh"]),                           # a shell script: tools/
        entry("lint", py("/r/tools/lint.py")["command"]),                               # reads not known
        entry("game_check", ["/r/native/build-listing/chem_tool", "check"], ["docs/RULES.md"]),
        entry("layer", ["cmake", "-DDIR=/r/native/core", "-P", "/r/native/tools/check.cmake"]),
        entry("bench", ["/r/native/build-listing/lab_tests", "-tc=x"]),
    ]
    reach = {t["name"]: entry_reach(t, root, build, {"bench": {"data": ["data/benches/a.json"]}}, read) for t in listing}
    assert reach["a_self_test"] == (["tools/a.py", "tools/b.py"], False, False), reach["a_self_test"]
    assert reach["c_labelled"] == (["data/x", "tools/c.py"], False, False), reach["c_labelled"]
    assert reach["x_test"] == (["tools", "tools/test_x.sh"], False, False), reach["x_test"]
    assert reach["lint"] == (["tools/lint.py"], False, True), reach["lint"]  # (what it reads is not known)
    assert reach["game_check"] == (["docs/RULES.md"], True, False), reach["game_check"]
    assert reach["layer"] == (["native/core", "native/tools/check.cmake"], False, False), reach["layer"]
    assert reach["bench"] == (["data/benches/a.json"], True, False), reach["bench"]
    both = lambda own, moved: reached_both(listing, root, build, own, moved, {}, read)
    # a game land apart from what the train's change reaches: none
    assert both(["tools/c.py", "tools/a.py"], ["native/game/src/lab.cpp", "data/y.json"]) == ([], [])
    # (the inbox's ask) a game land that does reach an entry the train gated: it is named
    assert both(["tools/c.py"], ["data/x/1.json"]) == (["c_labelled"], [])
    assert both(["docs/RULES.md"], ["native/game/src/lab.cpp"]) == ([], ["game_check"])  # (a binary the game's change moved)
    assert both(["tools/lint.py"], ["engines/godot/x.gd"]) == (["lint"], [])  # (reads not known: anything)
    assert both(["tools/b.py"], ["data/y.json"]) == ([], [])  # (a.py imports b: a_self_test is its; data/y.json none)
    assert both(["tools/b.py"], ["tools/test_x.sh"]) == (["x_test"], [])  # (a shell script unlabelled: all of tools/)
    assert both(["tools/b.py", "tools/test_x.sh"], ["tools/a.py"]) == (["a_self_test", "x_test"], [])
    # the verdict
    files = {("M", "U"): ["tools/c.py", "CHANGELOG.md", "docs/TDD_9.md"], ("M", "G"): ["native/game/src/lab.cpp", "GAME_SPEC.md"]}
    ch = lambda a, b: files[(a, b)]
    apart = lambda tip, own, moved: ([], [])
    cases = []
    def over(gated, same=lambda *a: False):
        RECHECK.clear()
        return carried_over("tools", "U", "M", "G", ch, gated_of=lambda tip, own, moved: (cases.append((own, moved)), gated(tip, own, moved))[1],
                            same_of=same)
    assert over(apart) == (True, "main moved by 1 files no entry the train's change reaches reads")
    assert cases[-1] == (["docs/TDD_9.md", "tools/c.py"], ["native/game/src/lab.cpp"]), cases[-1]
    held, why = over(lambda *a: ([], ["game_check"]))
    assert not held and "1 entries the train's change reaches read: game_check" in why, why
    held, why = over(lambda *a: (["c_labelled"], []))
    assert held and RECHECK == {"U": ["c_labelled"]} and "run again here" in why, why  # (c_labelled: 60 s unmeasured)
    saved = globals()["RECHECK_MOST_S"]
    globals()["RECHECK_MOST_S"] = 30.0
    try:
        held, why = over(lambda *a: (["c_labelled"], []))
        assert not held and "one of 60 s" in why and not RECHECK, why
    finally:
        globals()["RECHECK_MOST_S"] = saved
    assert not over(lambda *a: None)[0]
    files[("M", "G")] = ["native/game/src/lab.cpp", "tools/c.py"]
    globals()["TOOLS_BOTH"] = "0"  # (Stage 771: with it, a tooling file both changed is one main moved)
    try:
        held, why = over(apart)
        assert not held and why == "main and the train both changed tools/c.py", why
        assert over(apart, same=lambda a, b, f: f == "tools/c.py")[0]
    finally:
        globals()["TOOLS_BOTH"] = "1"
    assert over(apart)[0], "(Stage 771) a tooling file both changed: its readers checked, as any main moved"  # (both made it the same: the shares the train writes)
    files[("M", "G")] = ["native/game/src/lab.cpp", "docs/TDD_9.md", "native/CMakeLists.txt"]
    files[("M", "U")] = ["tools/c.py", "docs/TDD_9.md", "native/CMakeLists.txt"]
    assert over(apart)[0] and cases[-1] == (["docs/TDD_9.md", "tools/c.py"],
                                           ["docs/TDD_9.md", "native/CMakeLists.txt", "native/game/src/lab.cpp"]), cases[-1]
    files[("M", "G")] = ["Makefile"]
    files[("M", "U")] = ["Makefile", "tools/c.py"]
    assert over(apart)[1] == "main and the train both changed Makefile"  # (it drives every gate: gated again)
    saved = globals()["TOOLS_CARRY"]
    globals()["TOOLS_CARRY"] = "0"
    try:
        files[("M", "G")] = ["native/game/src/lab.cpp"]
        assert over(apart) == (False, "a tooling train over 1 files main changed")  # (as before Stage 656)
    finally:
        globals()["TOOLS_CARRY"] = saved
    # the scripts run again here: passed, failed; a scratch and a tip
    assert tooling_scratch("/x/.claude/worktrees/train-tools") and tooling_scratch("/x/train-tools2/")
    assert not tooling_scratch("/x/train") and not tooling_scratch("/x/train2")
    with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()) as said:
        os.makedirs(os.path.join(d, "native", LISTING_DIR))
        ran = []
        ok = lambda args, **kw: (ran.append((args, kw.get("env", {}).get("SLOTS_FIRST"))), subprocess.CompletedProcess(args, 0))[1]
        bad = lambda args, **kw: subprocess.CompletedProcess(args, 8)
        saved_cache = L.cache_dir
        L.cache_dir = lambda: d
        try:
            assert recheck_here(d, "T" * 40, ["a_self_test", "x_test"], run=ok)
            assert ran and ran[-1][1] == "1", "(Stage 795) the slots first"
            assert recheck_slots(["a"] * 22) == min(2, jobs()) and recheck_slots(["a"]) == 1, "(Stage 756) two slots, not six"
            assert not recheck_here(d, "T" * 40, ["a_self_test"], run=bad)
        finally:
            L.cache_dir = saved_cache
        assert "^(a_self_test|x_test)$" in ran[0][0] and "slots.py" in " ".join(ran[0][0]), ran[0]
        assert "run again here: passed" in said.getvalue() and "failed" in said.getvalue()
    # (the shares measured after a land) written in by the game's trains alone
    wrote = []
    saved_apply = globals()["shares_applied"]
    saved_merged = globals()["merged_train"]
    globals()["shares_applied"] = lambda scratch, tip: (wrote.append(scratch), "S")[1]
    globals()["merged_train"] = lambda entries, main_tip, scratch, per_entry, run, hold: ("T", [(e, "c") for e in entries], [], [], [])
    try:
        assert make_train([{"branch": "stage-1"}], "M", "/x/train-tools", per_entry=False)[0] == "T"
        assert make_train([{"branch": "stage-1"}], "M", "/x/train", per_entry=False)[0] == "S"
    finally:
        globals()["shares_applied"] = saved_apply
        globals()["merged_train"] = saved_merged
    assert wrote == ["/x/train"], wrote


def self_test_375():
    """(Stage 375) The tooling lane: what is the tooling's; a verdict carried over another lane's land, or not; a train
    made again on the new main; a tooling train landed while a game train is gated; its gate CI's alone."""
    import contextlib
    import io
    import tempfile
    # what is the tooling's
    st = "    add_test(NAME x_self_test COMMAND Python3::Interpreter -I ${CHEM_REPO_ROOT}/tools/x.py --self-test)"
    cm = lambda *lines: "--- a\n+++ b\n@@ -1 +1 @@\n" + "\n".join(lines) + "\n"
    assert lane_of_change(["tools/train.py", ".github/workflows/gate.yml", "docs/TDD_375.md", "Makefile",
                           "CHANGELOG.md", "GAME_SPEC.md"]) == "tools"
    assert lane_of_change(["tools/train.py", "native/core/src/sim.cpp"]) == "game"
    assert lane_of_change([".claude/settings.json", "tools/session_hooks.py"]) == "tools"  # (Stage 749)
    assert lane_of_change(["data/benches/a.json"]) == "game" and lane_of_change(["engines/godot/x.gd"]) == "game"
    assert lane_of_change(["run_tests_parallel.sh"]) == "game" and lane_of_change([]) == "tools"
    assert lane_of_change(["native/CMakeLists.txt"], lambda: cm("+" + st, "+    # (Stage 375) a note", "+")) == "tools"
    assert lane_of_change(["native/CMakeLists.txt"], lambda: cm(
        "+    set_property(TEST x_self_test APPEND PROPERTY LABELS \"reads:tools/x.py\")", "-" + st)) == "tools"
    assert lane_of_change(["native/CMakeLists.txt"], lambda: cm("+" + st, "+add_subdirectory(core)")) == "game"
    assert lane_of_change(["native/CMakeLists.txt"], lambda: cm(
        "+    add_test(NAME sim_self_test COMMAND chem_tool --self-test)")) == "game"  # (a binary's: the game's)
    assert lane_of_entry({"tip": "not-a-commit"}, main="also-not") == "game"
    assert lane_of_entry({"tip": "x", "lane": "game"}) == "game"
    saved_env = os.environ.get("LAND_LANE")
    os.environ["LAND_LANE"] = "game"
    try:
        assert lane_of_entry({"tip": "x", "lane": "tools"}) == "game"  # (LAND_LANE=game: as before Stage 375)
    finally:
        os.environ.pop("LAND_LANE") if saved_env is None else os.environ.__setitem__("LAND_LANE", saved_env)
    assert in_lane([{"b": 1, "l": "tools"}, {"b": 2, "l": "game"}], "tools", lambda e: e["l"]) == [{"b": 1, "l": "tools"}]
    assert train_ref(0, "tools") == TRAIN_REF + "-tools" and train_ref(1, "tools") == TRAIN_REF + "-tools2"
    assert lane_of_ref(train_ref(1, "tools")) == ("tools", 1) and lane_of_ref(train_ref(1)) == ("game", 1)
    assert lane_of_ref(train_ref(0)) == ("game", 0) and lane_of_ref(None) == ("game", 0)
    assert scratch_dir(1, "tools").endswith("-tools2") and not scratch_dir(0).endswith("-tools")
    # a verdict over another lane's land
    files = {("M", "N"): ["tools/train.py", "CHANGELOG.md"], ("M", "T"): ["native/core/src/sim.cpp", "CHANGELOG.md"],
             ("M", "V"): ["GAME_SPEC.md", "CHANGELOG.md"], ("M", "G"): ["native/game/src/lab.cpp"],
             ("M", "U"): ["tools/train.py"]}
    ch = lambda a, b: files[(a, b)]
    ln = lambda a, b: lane_of_change(files[(a, b)])
    assert carried_over("game", "T", "M", "N", ch, ln) == (True, "main moved by the tooling lane's 1 files alone, none the train's")
    assert carried_over("game", "T", "M", "V", ch, ln)[0]  # (versions alone)
    assert carried_over("tools", "U", "M", "V", ch, ln)[0]
    assert not carried_over("game", "T", "M", "G", ch, ln, reached_of=lambda o, m: ["lab_tests.lab.1"])[0]  # (a game train landed, an entry reaching both: gated again)
    # (Stage 746) a game train over a game land: holds where no entry reaches both; not known: gated again
    assert carried_over("game", "T", "M", "G", ch, ln, reached_of=lambda o, m: (o, m) == (["native/core/src/sim.cpp"], ["native/game/src/lab.cpp"]) and [])[0]
    assert not carried_over("game", "T", "M", "G", ch, ln, reached_of=lambda o, m: None)[0]
    imap = {"chem_tests.sim.1": {"sources": ["native/core/src/sim.cpp", "gen:builtin_tables.cpp"], "test_file": "native/tests/test_sim.cpp"},
            "lab_tests.lab.1": {"sources": ["native/game/src/lab.cpp", "native/core/src/world.cpp"], "data": ["bench/x.json"],
                                "test_file": "native/tests/game/test_lab.cpp"}}
    assert game_reached(["native/core/src/sim.cpp"], ["native/game/src/lab.cpp"], imap) == []
    assert game_reached(["native/core/src/world.cpp"], ["native/game/src/lab.cpp"], imap) == ["lab_tests.lab.1"]
    assert game_reached(["native/core/src/sim.cpp"], ["bench/x.json", "native/tests/test_sim.cpp"], imap) == ["chem_tests.sim.1"]
    assert game_reached(["native/core/include/chem/world.hpp"], ["native/game/src/lab.cpp"], imap) is None  # (a header)
    assert game_reached(["native/core/src/sim.cpp"], ["data/species.json"], imap) is None  # (data: the tables)
    assert game_reached(["native/tests/test_new.cpp"], ["native/game/src/lab.cpp"], imap) is None  # (a test not mapped)
    assert game_reached(["native/core/src/sim.cpp"], ["native/game/src/lab.cpp"], {}) is None
    assert game_reached([], ["native/game/src/lab.cpp"], imap) == []
    assert not carried_over("tools", "U", "M", "G", ch, ln, gated_of=lambda *a: None)[0]  # (Stage 656: not listed)
    assert not carried_over("tools", "U", "M", "N", ch, ln, same_of=lambda *a: False)[0]  # (both changed train.py)
    files[("M", "T")] = ["tools/train.py", "native/core/src/sim.cpp"]
    held, why = carried_over("game", "T", "M", "N", ch, ln)
    assert not held and "both changed tools/train.py" in why, why
    # (Stage 395) both added lines to docs/ARCHITECTURE.md (merged by `added`, read by no gate): the verdict holds
    files[("M", "T")] = ["docs/ARCHITECTURE.md", "native/core/src/sim.cpp", "CHANGELOG.md"]
    files[("M", "N")] = ["tools/train.py", "docs/ARCHITECTURE.md", "CHANGELOG.md"]
    assert carried_over("game", "T", "M", "N", ch, ln) == (True, "main moved by the tooling lane's 2 files alone, none the train's")
    files[("M", "T")] = ["docs/WORKFLOW.md", "native/core/src/sim.cpp"]
    files[("M", "N")] = ["tools/train.py", "docs/WORKFLOW.md"]
    assert carried_over("game", "T", "M", "N", ch, ln)[0]  # (Stage 746: another document both changed: merged apart)
    saved_carry = GAME_CARRY
    globals()["GAME_CARRY"] = "0"
    try:
        assert not carried_over("game", "T", "M", "N", ch, ln)[0]  # (LAND_GAME_CARRY=0: gated again, as before)
    finally:
        globals()["GAME_CARRY"] = saved_carry
    # a train made again on the new main
    e1, e2 = {"branch": "stage-1"}, {"branch": "stage-2"}
    files.update({("T", "T2"): ["tools/train.py", "GAME_SPEC.md"], ("M", "N"): ["tools/train.py"],
                  ("T", "T3"): ["tools/train.py", "bench/sessions/a.json"]})
    with contextlib.redirect_stdout(io.StringIO()) as said:
        got = remade_on(train_ref(0), "T", "M", "N", [(e1, "c1"), (e2, "c2")], "why",
                        make=lambda entries: ("T2", [(e, "d") for e in entries]), changed_of=ch)
        assert got == ("T2", "N", [(e1, "d"), (e2, "d")]), got
        assert remade_on(train_ref(0), "T", "M", "N", [(e1, "c1"), (e2, "c2")], "why",
                         make=lambda entries: ("T2", [(e1, "d")]), changed_of=ch) is None  # (one left out)
        assert remade_on(train_ref(0), "T", "M", "N", [(e1, "c1")], "why", make=lambda entries: None, changed_of=ch) is None
        assert remade_on(train_ref(0), "T", "M", "N", [(e1, "c1")], "why",
                         make=lambda entries: ("T3", [(e1, "d")]), changed_of=ch) is None  # (its merges differ)
    assert "verdict holds on main's N" in said.getvalue() and "differ in bench/sessions/a.json" in said.getvalue()
    # the tooling lane's gate: CI's alone, no local tier (its scratch has no build)
    def no_local(scratch, tip):
        raise AssertionError("a local tier on the tooling lane")
    saved_fast = globals()["fast_tier"]
    globals()["fast_tier"] = no_local
    try:
        got = gates("s", "T", [], ci=lambda tip, entries, stop=None, ref=None: ("ok", "u"), ref=train_ref(0, "tools"))
        assert got == ("ok", "ok", "u"), got
    finally:
        globals()["fast_tier"] = saved_fast
    # the lanes side by side: a tooling train lands while the game's is gated
    with tempfile.TemporaryDirectory() as d:
        saved = {k: globals()[k] for k in ("conduct_once", "tools_print", "STOP_RETRY_S", "LAND_OWN_GATE")}
        saved_dir = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        try:
            with Queue() as q:
                q.items = [{"branch": b, "tip": "x", "at": 1, "stage": b[-3:]} for b in ("stage-401", "stage-402", "stage-403")]
            game_may_end, order, timed_out = threading.Event(), [], []

            def once(entries, which="game"):
                names = [e["branch"] for e in entries]
                order.append((which, "start", names))
                if which == "game" and not game_may_end.wait(3):
                    timed_out.append(names)  # (the tooling train never landed while the game's ran)
                    raise RuntimeError("the game's train waited for the tooling's")
                if which != "game":
                    game_may_end.set()
                order.append((which, "landed", names))
                with Queue() as q:
                    q.items = dequeued(q.items, set(names))
                return names
            globals().update(conduct_once=once, tools_print=lambda root=None: {"train.py": "a"}, STOP_RETRY_S=0,
                             LAND_OWN_GATE="0")  # (Stage 499: GitHub not asked for made-up tips)
            lanes = {"stage-401": "game", "stage-402": "tools", "stage-403": "game"}
            with contextlib.redirect_stdout(io.StringIO()) as said:
                assert conduct(poll_s=0.01, lane_of=lambda e: lanes[e["branch"]]) == 0
            assert not timed_out, (timed_out, order)
            assert ("game", "start", ["stage-401", "stage-403"]) in order and ("tools", "landed", ["stage-402"]) in order
            assert order.index(("tools", "landed", ["stage-402"])) < order.index(("game", "landed", ["stage-401", "stage-403"])), order
            assert "the tooling lane: stage-402" in said.getvalue()
        finally:
            globals().update(saved)
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR")
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


def self_test_506(game_lanes=2):
    """(Stage 506) Main's tools changed while the game lane's train runs: a new conductor takes the tooling lane at
    once, leaves the game's to the one before, and takes it once that ends; one push of main at a time over both."""
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        saved = {k: globals()[k] for k in ("conduct_once", "tools_print", "STOP_RETRY_S", "LAND_OWN_GATE", "DIRECT", "GAME_LANES")}
        saved_dir = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        try:
            # a lane held is another's until let go, its branches read
            assert lane_elsewhere("game") is None
            held = lane_taken("game", ["stage-9"])
            assert lane_elsewhere("game") == ["stage-9"] and lane_taken("game", ["stage-8"]) is None
            held.close()
            assert lane_elsewhere("game") is None
            # one push at a time, held again by its holder, over two conductors' locks
            a, b, order = PushLock(), PushLock(), []
            with a:
                with a:
                    t = threading.Thread(target=lambda: b.__enter__() and None or (order.append("b"), b.__exit__()))
                    t.start()
                time.sleep(0.05)
                order.append("a")
            t.join(5)
            assert order == ["a", "b"], order

            lanes = {"stage-401": "game", "stage-402": "tools", "stage-403": "game"}
            with Queue() as q:
                q.items = [{"branch": "stage-401", "tip": "x", "at": 1, "stage": 401}]
            tools, tooling_landed, over = {"train.py": "old"}, threading.Event(), []
            order, running, seconds, rcs = [], [], [], []

            def once(entries, which="game"):
                names = [e["branch"] for e in entries]
                assert which not in running, (which, running)  # (a lane's train alone on its scratch and refs)
                running.append(which)
                order.append((which, names))
                if names == ["stage-401"]:  # (a tooling train landed meanwhile, two branches queued)
                    tools["train.py"] = "new"  # (first: a queue seen grown is then never ahead of the tools)
                    with Queue() as q:
                        q.items += [{"branch": x, "tip": "x", "at": 2, "stage": int(x[-3:])} for x in ("stage-402", "stage-403")]
                    if not tooling_landed.wait(5):
                        over.append("the tooling branch waited for the game's train")
                    time.sleep(0.05)  # (the new conductor's rounds meanwhile: the game lane not its own)
                with Queue() as q:
                    q.items = dequeued(q.items, set(names))
                running.remove(which)
                if which == "tools":
                    tooling_landed.set()
                return names
            globals().update(conduct_once=once, tools_print=lambda root=None: dict(tools), STOP_RETRY_S=0, LAND_OWN_GATE="0",
                             GAME_LANES=game_lanes, DIRECT="0")  # (its thread may still be alive at the hand over: not this test's)

            def hand():
                t = threading.Thread(target=lambda: rcs.append(conduct(poll_s=0.01, lane_of=lambda e: lanes[e["branch"]],
                                                                       hand=lambda: 1 / 0)))
                seconds.append(t)
                t.start()
                return True
            with contextlib.redirect_stdout(io.StringIO()) as said:
                rcs.append(conduct(poll_s=0.01, lane_of=lambda e: lanes[e["branch"]], hand=hand))
                for t in seconds:
                    t.join(10)
            assert not over and len(seconds) == 1 and rcs == [0, 0], (over, rcs, said.getvalue())
            # (Stage 743) the game lane's held by the conductor before: stage-403 rides the second game lane beside it
            # (Stage 1392: with one game lane, the game lane's own once the conductor before ends)
            third = ("game-2" if game_lanes > 1 else "game", ["stage-403"])
            assert order[0] == ("game", ["stage-401"]) and sorted(order[1:]) == sorted([third, ("tools", ["stage-402"])]), order
            assert "this one ends with the game lane's train" in said.getvalue(), said.getvalue()
            assert all(lane_elsewhere(w) is None for w in LANES) and not CLAIMED
        finally:
            globals().update(saved)
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR")
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


def self_test_765():
    """(Stage 765) A second game lane takes a branch apart from its first lane's train; every lane's scratch is listed."""
    import contextlib
    import io
    none = lambda own, moved: []
    some = lambda own, moved: ["lab_tests.x.1"]
    unknown = lambda own, moved: None
    assert apart(["native/game/src/a.cpp"], ["native/game/src/b.cpp"], none)
    assert not apart(["native/game/src/a.cpp"], ["native/game/src/b.cpp"], some), "an entry both reach"
    assert not apart(["native/game/src/a.cpp"], ["native/game/src/b.cpp"], unknown), "not known: not apart"
    assert not apart(["bench/smooth/alum.json"], ["bench/smooth/alum.json"], none), "a file both change"
    assert apart(["CHANGELOG.md", "native/game/src/a.cpp"], ["CHANGELOG.md", "tools/x.py"], unknown), "documents and tools"
    files = {"t1": ["native/game/src/b.cpp"], "a": ["native/game/src/a.cpp"], "c": ["native/game/src/b.cpp"]}
    got = apart_from([{"branch": "A", "tip": "a"}, {"branch": "C", "tip": "c"}], [{"branch": "T", "tip": "t1"}], "M",
                     changed_of=lambda m, t: files[t], reached_of=none)
    assert [e["branch"] for e in got] == ["A"], got
    seen = []
    globals_saved = globals()["scratch_dir"]
    try:
        globals()["scratch_dir"] = lambda n=0, lane="game": (seen.append((n, lane)), "/nonexistent")[1]
        with contextlib.redirect_stdout(io.StringIO()):
            saved_log = globals()["log"]
            globals()["log"] = lambda *a, **k: None
            try:
                assert gated_reached("T" * 40, [], []) is None
            finally:
                globals()["log"] = saved_log
    finally:
        globals()["scratch_dir"] = globals_saved
    assert (0, "tools-2") in seen and (0, "game-2") in seen, ("every lane's scratch looked at", seen)


def self_test_775():
    """(Stage 775) The commit tier asked only where main's preland.yml reads its line and every branch passed."""
    saved = {k: globals()[k] for k in ("COMMIT_TIER",)}
    git_saved = L.git
    try:
        L.git = lambda *a, **k: subprocess.CompletedProcess(a, 0, f"x: '{COMMIT_TIER_LINE}'\n", "")
        assert commit_tier_read("M")
        L.git = lambda *a, **k: subprocess.CompletedProcess(a, 0, "level: full\n", "")
        assert not commit_tier_read("M"), "main's preland.yml not reading it yet: full"
        L.git = lambda *a, **k: subprocess.CompletedProcess(a, 128, "", "no such path")
        assert not commit_tier_read("M")
        L.git = lambda *a, **k: subprocess.CompletedProcess(a, 0, COMMIT_TIER_LINE, "")
        globals()["COMMIT_TIER"] = "0"
        assert not commit_tier_read("M")
    finally:
        L.git = git_saved
        globals().update(saved)
    assert own_passed({"tip": "a"}, gate=lambda t: ("passed", "a", "u", ""))
    assert own_passed({"tip": "a"}, gate=lambda t: ("main", "a", "u", ""))
    assert not own_passed({"tip": "a"}, gate=lambda t: ("running", None, None, ""))
    assert not own_passed({"tip": "a"}, gate=lambda t: 1 / 0)


def self_test_774():
    """(Stage 774) Every boarded branch in one train, the highest priority first, up to TRAIN_MOST; one lane a kind."""
    q = [{"branch": f"stage-{i}", "priority": 1 if i in (3, 5) else None, "at": time.time()} for i in range(1, 14)]
    want = ["stage-3", "stage-5"] + [f"stage-{i}" for i in range(1, 14) if i not in (3, 5)]
    assert [e["branch"] for e in lane(q)] == want[:TRAIN_MOST]
    assert lane([]) == [] and len(lane(q[:2])) == 2
    if not os.environ.get("LAND_LANES"):
        assert LANES == KINDS + ("game-2", "tools-2"), LANES  # (Stage 848: two lanes a kind)


def self_test_841():
    """(Stage 841) A train's failures kept with its branches, named for the next, cleared by a pass."""
    import tempfile
    assert not L.a_state(owed_path(), {}), "(Stage 851) land's refresh keeps it"
    real = L.cache_dir
    with tempfile.TemporaryDirectory() as d:
        L.cache_dir = lambda: d
        try:
            owe(["stage-1", "stage-2"], ["lab_tests.optics.12.0", "pass_limits"])
            assert owed("stage-1") == ["lab_tests.optics.12.0", "pass_limits"] and owed("stage-3") == []
            parts = owed_parts(owed("stage-1"))
            assert parts == {"^lab_tests\\.optics\\.12\\.0$", "^pass_limits$"}, parts
            line = must_line(parts | {"alum"})
            rx = re.compile(line.split(": ", 1)[1])
            assert rx.search("lab_tests.optics.12.0") and not rx.search("lab_tests.optics.12.01") and rx.search("pass_limits")
            assert rx.search("verify_golden.alum.1") and not rx.search("lab_tests.optics.12.1")
            assert set(line.split(": ", 1)[1]) <= set("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.|()^$\\")
            assert owed_parts(["a b"]) is None, "not in Gate's characters: in full"
            assert doubted([({}, ["alum", "a b"]), ({}, ["ksp"])]) == {"alum", "ksp"} and doubted([]) == set()  # (Stage 1938)
            paid(["stage-1"])
            assert owed("stage-1") == [] and owed("stage-2") == ["lab_tests.optics.12.0", "pass_limits"]
        finally:
            L.cache_dir = real


def self_test_840():
    """(Stage 840) A game branch not apart from the game train gating waits; one apart, and a tooling one, are tried."""
    a, b, c = ({"branch": f"stage-{n}", "tip": n} for n in "abc")
    train_ = [{"branch": "stage-t", "tip": "t"}]
    apart_of = lambda game, theirs, main: [x for x in game if x["branch"] != "stage-a"]
    got = not_voiding([(a, "game"), (b, "game"), (c, "tools")], train_, "M", apart_of, files_of=lambda x: [x["branch"]])
    assert [e["branch"] for e, _ in got] == ["stage-b", "stage-c"], got
    assert not_voiding([(a, "game")], [], "M", apart_of) == [(a, "game")], "no train gating: tried"
    assert not_voiding([(a, "game")], train_, "M", lambda *x: 1 / 0 if False else (_ for _ in ()).throw(ValueError())) == [], \
        "not known: it waits"


def self_test_835():
    """(Stage 835) A commit on top of a tier train's last merge carries its lines; the records it makes again join."""
    import tempfile
    merge = "Merge Stage 9: x\n\nGate-Level: commit\nGate-Must: ^(verify_golden\\.|pace_)(alum)(\\.|$)\n"
    assert tier_tail(None, message=merge) == "\n\nGate-Level: commit\nGate-Must: ^(verify_golden\\.|pace_)(alum)(\\.|$)"
    got = tier_tail(None, ["ksp"], message=merge)
    assert got.endswith("(alum)(\\.|$)|^(verify_golden\\.|pace_)(ksp)(\\.|$)"), got
    assert tier_tail(None, ["ksp"], message="Merge Stage 9: x\n\nGate-Level: commit\n") == \
        "\n\nGate-Level: commit\nGate-Must: ^(verify_golden\\.|pace_)(ksp)(\\.|$)"
    assert tier_tail(None, message="Merge Stage 9: x\n") == "", "no tier under it: none"
    assert tier_tail(None, ["bad id"], message=merge) == "", "an id not to be named: in full"
    with tempfile.TemporaryDirectory() as d:  # a shares commit on a tier train's merge keeps both lines at its head
        g = lambda *a: subprocess.run(["git", *a], cwd=d, check=True, capture_output=True, text=True).stdout
        g("init", "-q")
        g("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-q", "--allow-empty", "-m", merge)
        os.makedirs(os.path.join(d, "data"))
        open(os.path.join(d, "data", "shares.json"), "w").write("{}\n")
        real = L.committed
        L.committed = lambda scratch, paths, subject: (g("add", "-A"), g("-c", "user.email=t@t", "-c", "user.name=t",
                                                                          "commit", "-q", "-m", subject)) and True
        try:
            shares_applied(d, "T", apply=lambda scratch: ["dumas"])
        finally:
            L.committed = real
        head = g("log", "-1", "--format=%B")
        assert head.startswith(TRAIN_SUBJECT) and "Gate-Level: commit" in head and "(alum)" in head, head


def self_test_845():
    """(Stage 845) One branch alone, or tooling alone, takes the tier with no gate of its own."""
    a, b = {"branch": "stage-a", "tip": "a"}, {"branch": "stage-b", "tip": "b"}
    files = {"a": ["tools/train.py", "docs/TDD_1.md"], "b": ["native/game/src/x.cpp"]}
    assert gateless_tier([b], "M", lambda e: files[e["tip"]]), "one branch alone"
    assert gateless_tier([a, dict(a, branch="stage-c")], "M", lambda e: files[e["tip"]]), "tooling alone"
    assert not gateless_tier([a, b], "M", lambda e: files[e["tip"]]), "a game branch beside: its own gate"
    assert not gateless_tier([a, b], "M", lambda e: (_ for _ in ()).throw(ValueError())), "not read: no"


def self_test_854():
    """(Stage 854) A job in progress past its workflow's limit has its run cancelled, once; one within it not."""
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, ".github", "workflows"))
        w = lambda n, t: open(os.path.join(d, ".github", "workflows", n), "w").write(t)
        w("verify-main.yml", "jobs:\n  a:\n    uses: ./.github/workflows/gate.yml\n  b:\n    uses: ./.github/workflows/smoke.yml\n")
        w("gate.yml", "jobs:\n  s:\n    timeout-minutes: 120\n")
        w("smoke.yml", "jobs:\n  s:\n    timeout-minutes: 150\n    uses: ./.github/workflows/verify-main.yml\n")
        assert workflow_limit_min("verify-main.yml", d) == 150
        assert workflow_limit_min("none.yml", d) == 360
    iso = lambda s_: time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(s_))
    now = 100000.0
    runs = [{"id": 1, "path": ".github/workflows/verify-main.yml"}, {"id": 2, "path": ".github/workflows/main.yml"}]
    jobs = {1: [{"status": "completed", "started_at": iso(now - 99999)}, {"name": "asan (9)", "status": "in_progress", "started_at": iso(now - 181 * 60)}],
            2: [{"name": "x", "status": "in_progress", "started_at": iso(now - 179 * 60)}]}
    got = lost_jobs(runs, jobs.get, lambda n: 150, now)
    assert got == [(1, "verify-main.yml", "asan (9)", 181)], got
    cancelled = []
    read = lambda path: {"workflow_runs": runs[:1]} if "verify-main" in path else {"workflow_runs": runs[1:]} if "workflows/" in path else {"jobs": jobs[int(path.split("/runs/")[1].split("/")[0])]}
    saved = globals()["DRY"], os.environ.get("GITHUB_REPOSITORY")
    globals()["DRY"] = False
    os.environ["GITHUB_REPOSITORY"] = "o/r"
    try:
        LOST_SAID.clear()
        with contextlib.redirect_stdout(io.StringIO()):
            assert free_lost(now, read, cancelled.append, lambda n: 150) == [1] and cancelled == [1]
            assert free_lost(now, read, cancelled.append, lambda n: 150) == [] and cancelled == [1], "once"
    finally:
        LOST_SAID.clear()
        globals()["DRY"] = saved[0]
        if saved[1] is None:
            os.environ.pop("GITHUB_REPOSITORY", None)
        else:
            os.environ["GITHUB_REPOSITORY"] = saved[1]


def self_test_852():
    """(Stage 852) A tip's gate asked once across conductors: the second asks nothing."""
    import tempfile
    saved = dict(OWN_GATE_ASKED), globals()["LAND_OWN_GATE"], globals()["DRY"]
    globals().update(LAND_OWN_GATE="1", DRY=False)
    try:
        with tempfile.TemporaryDirectory() as d:
            path, asked = os.path.join(d, "asked.json"), []
            fake = lambda api, b, tip, wait=False: (asked.append(tip), ("asked", None, None, "asked"))[1]
            OWN_GATE_ASKED.clear()
            assert ask_gate("stage-1", "t1", api=object(), ask=fake, now=1000.0, path=path) and asked == ["t1"]
            OWN_GATE_ASKED.clear()  # (a new conductor)
            assert ask_gate("stage-1", "t1", api=object(), ask=fake, now=1060.0, path=path) and asked == ["t1"], asked
            assert OWN_GATE_ASKED["t1"] == 1000.0
            OWN_GATE_ASKED.clear()  # (past OWN_GATE_WAIT_S: asked again)
            assert ask_gate("stage-1", "t1", api=object(), ask=fake, now=1000.0 + OWN_GATE_WAIT_S + 1, path=path)
            assert asked == ["t1", "t1"], asked
            # (Stage 1330) as the conductor calls it, no path and no ask given: kept on disk; and B queued at t2, its gate
            # asked: t1's, asked by a conductor, is cancelled; none where t2 is judged already, or LAND_CANCEL_REPLACED=0
            import commit_gate
            real, gone = (commit_gate.ask, globals()["asked_path"], globals()["CANCEL_REPLACED"]), []
            cancel = lambda b, tip, tips: (gone.append((b, tip, tips)), sorted(tips))[1]
            OWN_GATE_ASKED.clear()
            try:
                commit_gate.ask, globals()["asked_path"] = fake, lambda: os.path.join(d, "real.json")
                assert ask_gate("stage-1", "t1", api=object(), now=1000.0, cancel=cancel) and not gone
                assert asked_on_disk(None, 1001.0) == {"t1": 1000.0}, asked_on_disk(None, 1001.0)
                assert ask_gate("stage-1", "t2", api=object(), now=1010.0, cancel=cancel)
                assert gone == [("stage-1", "t2", {"t1"})], gone
                # and where the branch moved on by its sign-off alone: the tip it is asked at is kept, and a new conductor asks nothing
                moved, globals()["signed_on"] = globals()["signed_on"], lambda b, tip, said: "t6" if tip == "t5" else None
                try:
                    commit_gate.ask = lambda api, b, tip, wait=False: (None, None, None, "is at t6, not t5") if tip == "t5" else fake(api, b, tip)
                    asked.clear()
                    assert ask_gate("stage-5", "t5", api=object(), now=1015.0, cancel=lambda b, tip, tips: []) and asked == ["t6"], asked
                    OWN_GATE_ASKED.clear()
                    assert ask_gate("stage-5", "t6", api=object(), now=1016.0, cancel=cancel) and asked == ["t6"], asked
                finally:
                    globals()["signed_on"] = moved
                commit_gate.ask = lambda api, b, tip, wait=False: ("running", tip, None, "its gate runs")
                assert ask_gate("stage-1", "t3", api=object(), now=1020.0, cancel=cancel) and len(gone) == 1, gone
                globals()["CANCEL_REPLACED"] = "0"
                assert replaced_cancelled("stage-1", "t4", {"t1": 1.0}, cancel) == [] and len(gone) == 1, gone
            finally:
                commit_gate.ask, globals()["asked_path"], globals()["CANCEL_REPLACED"] = real
    finally:
        OWN_GATE_ASKED.clear()
        OWN_GATE_ASKED.update(saved[0])
        globals().update(LAND_OWN_GATE=saved[1], DRY=saved[2])


def self_test_859():
    """(Stage 859) A branch queued behind another waits until that one has left the queue."""
    a, b = {"branch": "stage-a"}, {"branch": "stage-b", "behind": ["stage-a"]}
    assert held_behind(b, {"stage-a", "stage-b"}) and not held_behind(b, {"stage-a", "stage-b"} - {"stage-a"}) and not held_behind(a, {"stage-a"})
    self_test_967()


def self_test_869():
    """(Stage 869) A queued tip main has already: out of the queue, landed; another stays."""
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        saved = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        try:
            items = [{"branch": "stage-1", "tip": "a" * 40}, {"branch": "stage-2", "tip": "b" * 40}]
            with Queue() as q:
                q.items = list(items)
            TIP_ON_MAIN.clear()
            with contextlib.redirect_stdout(io.StringIO()):
                gone = already_on_main(items, "M", is_ancestor=lambda tip: tip == "a" * 40)
            assert [e["branch"] for e in gone] == ["stage-1"], gone
            with Queue() as q:
                assert [e["branch"] for e in q.items] == ["stage-2"], q.items
            assert L.load_state("stage-1").get("train") == "landed"
            assert already_on_main(items, "", is_ancestor=lambda tip: 1 / 0) == [], "no main: nothing told"
            # (Stage 877) 859's tip that only merged main in (dc60ac0f4) changes nothing on 50d61e233; 859's own did
            have = lambda c: L.git("cat-file", "-e", f"{c}^{{commit}}", check=False).returncode == 0
            if all(have(c) for c in ("dc60ac0f4", "50d61e233", "720eafcc8", "283ae8661")):  # (not in a shallow checkout)
                assert merges_nothing("dc60ac0f4", "50d61e233") and not merges_nothing("283ae8661", "720eafcc8")
        finally:
            TIP_ON_MAIN.clear()
            if saved is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = saved


def self_test_886():
    parts = "alum, solubility: pace's parts not made: of the record's; part 1: at 100x: work_all 1.38 of the record's"
    assert records_hint([parts]) == PARTS_HINT and "APPROVED=1" not in PARTS_HINT  # (786's and 800's, 2026-12-23)
    assert records_hint(["alum: the golden record moved"]) == MOVED_HINT
    assert records_hint([]) == MOVED_HINT
    both = records_hint([parts, "alum: the golden record moved"])
    assert both.startswith(MOVED_HINT) and PARTS_HINT in both


def self_test_873():
    """(Stage 873) A train's refused pace parts checked again beside main's own tip's; main's own told once a text."""
    import contextlib
    import io
    moved = ["alum, solubility: pace's parts not made: of the record's; part 1: at 100x: work_all 1.38 of the record's"]
    asked = []
    with contextlib.redirect_stdout(io.StringIO()):
        L.PARTS_BESIDE.clear()
        assert main_beside("S", "M", moved, measure=lambda m, ids, run: asked.append(sorted(ids)) or "f.json")
        assert L.PARTS_BESIDE == {"S": "f.json"} and asked == [["alum", "solubility"]]
        assert not main_beside("S", "M", moved, measure=lambda *a: "g.json"), "once a scratch"
        L.PARTS_BESIDE.clear()
        assert not main_beside("S", "M", moved, measure=lambda *a: None) and not L.PARTS_BESIDE, "not known: as before"
        assert not main_beside("S", "M", moved + ["x: the golden record moved"], measure=lambda *a: "f.json")
        assert not main_beside("S", "M", [], measure=lambda *a: "f.json")
        assert L.parts_argv("T", "tool", ["alum"])[-1] == "alum"
        L.PARTS_BESIDE["T"] = "f.json"
        assert L.parts_argv("T", "tool", ["alum"])[-2:] == ["--beside", "f.json"]
        L.parts_said("T", "check_pace: main's own: alum part 1: work_all 1.38 of the record's (x)\ncheck_pace: alum: 4 parts")
        told = []
        assert main_owes_told("T", "M", told.append) == ["alum"] and told == [
            "main: alum: pace over the record's (a train's check, Stages 873 and 974)"], told
        assert main_owes_told("T", "M", told.append) == [] and len(told) == 1
        L.PARTS_BESIDE.clear()
    assert cut_files(["alum"]) == ["bench/verify/parts.json", "bench/verify/alum.points.jsonl"]
    # (Stage 974) a floor: records_remade asks main's tip for those over alone; main's own floor told as a part's is
    asked = []
    floors_beside("S", "M", measure=lambda m, ids, run: asked.append((m, ids)) or "f.json")
    assert L.PACE_MAIN["S"](["battery"]) == "f.json" and asked == [("M", ["battery"])]
    L.PACE_MAIN.pop("S")
    with contextlib.redirect_stdout(io.StringIO()):
        L.parts_said("T", "check_pace: main's own: battery: at 100x: work_most 1.64 of the record's (x): its ceiling kept")
        told = []
        assert main_owes_told("T", "M", told.append) == ["battery"] and "battery: pace over" in told[0], told
    floor = "battery, vapour: the pace floor not made: battery: at 100x: work_most 1.64 of the record's"
    assert records_hint([floor]) == FLOOR_HINT and "APPROVED=1" not in FLOOR_HINT
    assert records_hint([floor, "alum: pace's parts not made: x"]) == PARTS_HINT + "; and " + FLOOR_HINT
    assert records_hint([floor, "alum: the golden record moved"]) == MOVED_HINT + "; and " + FLOOR_HINT
    MAIN_FLOORS.clear()
    calls = []

    def runs(argv, cwd):
        calls.append(argv[1] if argv[0] != sys.executable else argv[2])
        if "tools/pace_survey.py" in argv:
            open(argv[argv.index("--out") + 1], "w").write("[]")
        return 0, ""
    import tempfile
    with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
        real, was_cache = L.git, L.cache_dir
        L.git, L.cache_dir = (lambda *a, **k: None), (lambda: d)
        try:
            got = main_floors("abc", ["vapour", "battery"], runs, where=d)
            assert got and got.endswith("main-floors.abc.battery-vapour.json") and calls == ["-s", "tools/pace_survey.py"], calls
            assert main_floors("abc", ["battery", "vapour"], runs, where=d) == got and len(calls) == 2, "kept by tip"
            assert main_floors("abd", ["battery"], lambda argv, cwd: (2, "no"), where=d) is None
        finally:
            L.git, L.cache_dir = real, was_cache
    MAIN_FLOORS.clear()


def self_test_892():
    """(Stage 892) A remade train's files are landed over by no other lane until it lands or leaves the queue."""
    global PROTECT_ALL
    saved_all, PROTECT_ALL = PROTECT_ALL, "0"
    try:
        self_test_892_files()
    finally:
        PROTECT_ALL = saved_all
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "train.protected.json")
        protect("game", ["stage-683"], "T", "M", path, now=1000.0)
        PROTECT_ALL = "1"
        try:
            assert protected_against("tools", {"docs/x.md"}, {"stage-683"}, path, 1001.0, lambda a, b: 1 / 0) == (
                "game", [EVERY_LAND]), "the Inbox's hold: every land"
        finally:
            PROTECT_ALL = saved_all


def self_test_892_files():
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
        path = os.path.join(d, "train.protected.json")
        files = {("M", "T"): ["native/game/include/lab/lab.hpp", "data/sources.json", "CHANGELOG.md", "docs/ARCHITECTURE.md",
                              "data/CREDITS.md"], ("M", "S"): ["lab.hpp"]}
        ch = lambda a, b: files.get((a, b), [])
        assert protected_against("game-2", {"native/game/include/lab/lab.hpp"}, {"stage-683"}, path, changed_of=ch) is None
        protect("game", ["stage-683", "stage-665"], "T", "M", path, now=1000.0)
        q = {"stage-683", "stage-665", "stage-803"}
        assert protected_against("game-2", {"native/game/include/lab/lab.hpp", "x"}, q, path, 1001.0, ch) == (
            "game", ["native/game/include/lab/lab.hpp"])
        assert protected_against("game", {"native/game/include/lab/lab.hpp"}, q, path, 1001.0, ch) is None, "its own lane"
        assert protected_against("tools", {"tools/x.py"}, q, path, 1001.0, ch) is None, "apart: lands"
        assert protected_against("tools", {"CHANGELOG.md"}, q, path, 1001.0, ch) is None, "versions: not the train's"
        assert protected_against("tools", {"docs/ARCHITECTURE.md", "data/CREDITS.md"}, q, path, 1001.0, ch) is None, (
            "(Stage 993) the documents merge apart: not held")
        assert protected_against("game-2", {"data/sources.json"}, {"stage-683"}, path, 1001.0, ch) is None, "one landed"
        # (Stage 963; Watch, 2026-12-23 11:58: 957's train remade in tools-2, boarded in tools, held by its own record 40 min)
        assert protected_against("game-2", {"native/game/include/lab/lab.hpp", "x"}, q, path, 1001.0, ch,
                                 carried=["stage-683"]) is None, "its own branches' record: never held by it"
        assert protected_against("game-2", {"native/game/include/lab/lab.hpp", "x"}, q, path, 1001.0, ch,
                                 carried=["stage-960"]) is not None, "another's: held"
        assert protected_against("game-2", {"data/sources.json"}, q, path, 1000.0 + PROTECT_MOST_S + 1, ch) is None
        saved = protected_path
        globals()["protected_path"] = lambda: path
        try:
            protect("game", ["stage-683", "stage-665"], "T", "M", path)  # (now)
            slept, gone = [], iter([q, q, {"stage-803"}])
            protected_wait("game-2", "S", "M", sleep=slept.append, queued_of=lambda: next(gone),
                           changed_of=lambda a, b: ["native/game/include/lab/lab.hpp"] if b == "S" else ch(a, b))
            assert slept == [60, 60], slept
            assert protected_wait("game-2", "S", "M", sleep=lambda s: 1 / 0, queued_of=lambda: q, most_s=-1,
                                  changed_of=lambda a, b: ["native/game/include/lab/lab.hpp"] if b == "S" else ch(a, b)) >= 0
        finally:
            globals()["protected_path"] = saved


def self_test_920():
    """(Stage 920) A land cancels its branches' gates at once, on a thread of its own; an error there is said, not raised."""
    import contextlib
    import io
    asked = []
    assert gates_cancelled("T", cancel=asked.append, start=lambda f: f()) and asked == ["T"]
    with contextlib.redirect_stdout(io.StringIO()) as out:
        gates_cancelled("T", cancel=lambda t: 1 / 0, start=lambda f: f())
    assert "not cancelled here" in out.getvalue()


def self_test_906():
    """(Stage 906) A stacked train's branches in its lane's lock; a train whose branches all landed lands nothing."""
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        f = open(os.path.join(d, "lane-tools.lock"), "a+")
        f.write(json.dumps(["stage-892"]))
        f.flush()
        lane_noted("tools", ["stage-893"], f)
        f.seek(0)
        assert json.loads(f.read()) == ["stage-892", "stage-893"]
        lane_noted("tools", ["stage-893"], f)
        f.seek(0)
        assert json.loads(f.read()) == ["stage-892", "stage-893"], "once each"
        f.close()
        saved = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        try:
            e1, e2 = {"branch": "stage-893", "tip": "a" * 40}, {"branch": "stage-894", "tip": "b" * 40}
            with Queue() as q:
                q.items = [e1, e2]
            TIP_ON_MAIN.clear()
            with contextlib.redirect_stdout(io.StringIO()):
                assert landed_meanwhile("T", [(e1, "c")], "M", lambda t: t == "a" * 40) == ["stage-893"]
                assert landed_meanwhile("T", [(e1, "c"), (e2, "d")], "M", lambda t: t == "a" * 40) is None, "one new"
            with Queue() as q:
                assert [e["branch"] for e in q.items] == ["stage-894"]
        finally:
            TIP_ON_MAIN.clear()
            if saved is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = saved
def self_test_915():
    """(Stage 915) A branch held below is said held in its state, and the hold cleared when it boards."""
    states = {"stage-882": {"train": "queued", "train_held": "made on Stage 785, Stage 785 not queued: make land on it"},
              "stage-9": {"train": "queued"}}
    saved = []
    held_cleared([{"branch": "stage-882"}, {"branch": "stage-9"}], load=lambda b: dict(states[b]),
                 save=lambda b, s: saved.append((b, s)))
    assert saved == [("stage-882", {"train": "queued"})], saved


def self_test_918():
    """(Stage 918) A golden entry failed on its pace alone is not made again as a record."""
    log_text = ("x  11/45 Test #3196: verify_golden.torricelli .........***Failed    1.81 sec\n"
                "x golden     torricelli: the same, digest for digest\n"
                "x   !! all_steps 629, the record's 568 and a 10% margin\n"
                "x  12/45 Test #3197: verify_golden.alum ....... Passed\n")
    assert paced_alone(["torricelli"], "u", lambda u: log_text) == ["torricelli: all_steps 629, the record's 568 and a 10% margin"]
    moved = log_text.replace("the same, digest for digest", "digests moved at step 12")
    assert paced_alone(["torricelli"], "u", lambda u: moved) == [], "a record moved: made again"
    assert paced_alone(["torricelli", "alum"], "u", lambda u: log_text) == [], "alum's not said"
    assert paced_alone(["torricelli"], "u", lambda u: 1 / 0) == [], "not read: as before"
    assert paced_alone(["torricelli"], "u", lambda u: log_text.replace("  !! all_steps", "  ok all_steps")) == []
def self_test_917():
    """(Stage 917) A train made again for its records once, said so on disk: a conductor after it does not again."""
    import tempfile
    global MOVED_KEEP
    saved = MOVED_KEEP
    MOVED_KEEP = "1"
    key = (("stage-780", "f" * 40),)
    try:
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "train.moved_alone.json")
            assert moved_alone(key, path) == []
            moved_noted(key, ["torricelli"], path, now=1000.0)
            assert moved_alone(key, path, now=1001.0) == ["torricelli"], "a conductor after it reads it"
            assert moved_alone(key, path, now=1000.0 + MOVED_KEEP_S + 1) == [], "a day at most"
            assert moved_alone((("stage-780", "e" * 40),), path, now=1001.0) == [], "another tip: its own"
    finally:
        MOVED_KEEP = saved


def self_test_932():
    """(Stage 932) An entry said main's by hand forgives a train's failure of it alone; not past its hours, not others."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "k.json")
        known_hand_said("lab_tests.freezing_lab.4", "Screen's fix owed", path, seen="3abc4bf63", who="Watch")
        got = known_by_hand(path)
        assert set(got) == {"lab_tests.freezing_lab.4"} and got["lab_tests.freezing_lab.4"]["by_hand"] == "Watch: Screen's fix owed"
        assert hand_refused("lab_tests.freezing_lab.*", "3abc4bf63", lambda c: True), "no patterns"
        assert hand_refused("freezing_lab", "3abc4bf63", lambda c: True), "a full name"
        # (Stage 1580) a name with no dot: only where a test of that very name is added
        assert one_entry("shares_drift") and hand_refused("shares_drift", "3abc4bf63", lambda c: True) is None
        assert not one_entry("shares", "add_test(NAME shares_drift COMMAND x)") and not one_entry("shares.*") and not one_entry("")
        # what a search found main alone to fail is kept: those the log names failed, not one cut at its time, nor another's
        logf, kept = os.path.join(os.path.dirname(path), "culprit.log"), os.path.join(os.path.dirname(path), "kept.json")
        open(logf, "w").write("The following tests FAILED:\n\t4278 - shares_drift (Failed)    reads:data\n\t9 - x.1 (Timeout)\n\t10 - y.2 (Failed)\n")
        main_fails_told("m" * 40, ["shares_drift", "x.1", "z.3"], logf, os.path.join(os.path.dirname(path), "fails.jsonl"), kept)
        assert set(known_by_hand(kept)) == {"shares_drift"} and known_by_hand(kept)["shares_drift"]["seen"] == "m" * 40
        os.unlink(kept)
        main_fails_told("m" * 40, ["shares_drift"], logf + ".none", os.path.join(os.path.dirname(path), "fails.jsonl"), kept)
        assert not os.path.exists(kept), "no log, nothing kept"
        assert hand_refused("lab_tests.freezing_lab.4", "3abc4bf63", lambda c: False), "on main"
        assert hand_refused("lab_tests.freezing_lab.4", "3abc4bf63", lambda c: True) is None
        ran = {"r1": {"ran": {"release": ["lab_tests.freezing_lab.4"]}, "entries": {}},
               "r2": {"ran": {"release": ["lab_tests.freezing_lab.4"]}, "entries": {"release": ["lab_tests.freezing_lab.4"]}},
               "r3": {"ran": {"release": ["x.1"]}, "entries": {}}}
        assert hand_passed("lab_tests.freezing_lab.4", "s", runs=[{"id": "r1"}], failures=ran.get)
        assert not hand_passed("lab_tests.freezing_lab.4", "s", runs=[{"id": "r2"}], failures=ran.get), "still fails"
        assert not hand_passed("lab_tests.freezing_lab.4", "s", runs=[{"id": "r3"}], failures=ran.get), "not run"
        saved = globals()["known_by_hand"]
        globals()["known_by_hand"] = lambda path=None: got
        try:
            k = main_known("m", known=lambda sha: {})
        finally:
            globals()["known_by_hand"] = saved
        assert forgiven(["lab_tests.freezing_lab.4"], True, k).endswith("said by hand: Watch: Screen's fix owed)")
        assert forgiven(["lab_tests.freezing_lab.4", "lab_tests.other.1"], True, k) is None, "others stay the train's"
        old = {"lab_tests.freezing_lab.4": dict(got["lab_tests.freezing_lab.4"], since_at="2026-01-01T00:00:00Z")}
        globals()["known_by_hand"] = lambda path=None: old
        try:
            assert forgiven(["lab_tests.freezing_lab.4"], True, main_known("m", known=lambda sha: {})) is None, "expired"
        finally:
            globals()["known_by_hand"] = saved
        # (Stage 1771) main's own record of it past its hours: the hand's word said since counts, in main's own trees, for its own hours
        e, day = "lab_tests.freezing_lab.4", lambda h: time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(time.time() - h * 3600))
        own = lambda h: lambda sha: {e: {"since": "9" * 40, "since_at": day(h), "tree": "core", "trees": ["core"]},
                                     "lab_tests.other.1": {"since": "9" * 40, "since_at": day(h), "tree": "core"}}
        read = lambda own_h, hand_h: main_known("m", known=own(own_h)) if hand_h is None else (
            globals().__setitem__("known_by_hand", lambda path=None: {e: dict(got[e], since_at=day(hand_h))}) or main_known("m", known=own(own_h)))
        try:
            globals()["known_by_hand"] = lambda path=None: {}
            assert forgiven({"core": [e]}, True, read(KNOWN_MOST_H + 1, None)) is None, "past its hours, no hand"
            k = read(KNOWN_MOST_H + 1, 1)
            assert "said by hand: Watch" in (forgiven({"core": [e]}, True, k) or ""), "said again by hand: holds past main's own hours"
            assert k[e]["since"] == "9" * 40 and k[e]["since_at"] == day(KNOWN_MOST_H + 1), "main's first failing it is kept: the alarms' age of it"
            assert forgiven({"asan": [e]}, True, k) is None, "main's own trees alone"
            assert forgiven({"core": [e, "lab_tests.other.1"]}, True, k) is None, "that entry alone"
            assert forgiven({"core": [e]}, True, read(KNOWN_MOST_H + 9, KNOWN_MOST_H + 1)) is None, "the hand's own hours over too"
            assert "by_hand" not in read(2, 1)[e], "main's own record, within its hours, stands as it is"
            got[e]["by_hand"] = f"{CONDUCTOR}: main alone fails it"
            assert forgiven({"core": [e]}, True, read(KNOWN_MOST_H + 1, 1)) is None, "the conductor's own word renews nothing: a person's alone"
            # a train's search leaves a person's word that is within its hours, and takes the place of one that is past them
            globals()["known_by_hand"] = saved
            log1 = os.path.join(d, "search.log")
            open(log1, "w").write(f"The following tests FAILED:\n\t4278 - {e} (Failed)    reads:data\n")
            for h, who in ((1, "Watch"), (KNOWN_MOST_H + 1, CONDUCTOR)):
                known_hand_said(e, "owed", path, now=time.time() - h * 3600, seen="3abc4bf63", who="Watch")
                main_fails_told("m" * 40, [e], log1, os.path.join(d, "fails.jsonl"), path)
                assert saved(path)[e]["by_hand"].startswith(who + ":"), (h, who)
        finally:
            globals()["known_by_hand"] = saved
        assert known_hand_said("lab_tests.freezing_lab.4", None, path) == {}


def self_test_967():
    """(Stage 967) 827 behind 800 (worked out at 09:17), clean now: dropped; 675 behind 827, still conflicting: kept."""
    import tempfile
    saved = (globals()["Queue"], globals()["outcome"], globals()["log"], dict(BEHIND_SEEN))
    items = [{"branch": "stage-800", "tip": "a8"}, {"branch": "stage-827", "tip": "b8", "behind": ["stage-800"]},
             {"branch": "stage-675", "tip": "c6", "behind": ["stage-827"]}, {"branch": "stage-9", "tip": "d9", "behind": ["stage-1"]}]

    class Q:
        def __enter__(self):
            self.items = [dict(e) for e in items]
            Q.last = self
            return self

        def __exit__(self, *a):
            return False
    said = []
    try:
        globals().update(Queue=Q, outcome=lambda *a, **k: None, log=said.append)
        BEHIND_SEEN.clear()
        clash = {("b8", "a8"): [], ("c6", "b8"): [("stage-827", ["demo.results.txt"])]}
        got = behind_looked_at(items, "M", lambda tip, o: clash[(tip, o["tip"])])
        assert [e.get("behind") for e in got] == [None, [], ["stage-827"], ["stage-1"]], got
        assert [e.get("behind") for e in Q.last.items] == [None, [], ["stage-827"], ["stage-1"]], "queue.json too"
        assert any("stage-827: merges cleanly with stage-800" in t for t in said), said
        asked = []
        behind_looked_at(items, "M", lambda tip, o: asked.append(tip) or clash[(tip, o["tip"])])
        assert asked == [], "once a tip pair and main"
    finally:
        globals().update(Queue=saved[0], outcome=saved[1], log=saved[2])
        BEHIND_SEEN.clear()
        BEHIND_SEEN.update(saved[3])


def self_test_972():
    """(Stage 972) A branch left out of a train being made is said at once, in the log and its state."""
    saved = (globals()["log"], L.load_state, L.save_state)
    said, state = [], {}
    try:
        globals()["log"] = said.append
        L.load_state, L.save_state = (lambda b: dict(state.get(b, {}))), (lambda b, s: state.__setitem__(b, s))
        left = LeftSaid()
        left.append(({"branch": "stage-800"}, "records", ["alum: pace's parts not made: part 2: at 100x: work_all 1.26"]))
        assert len(left) == 1 and left[0][1] == "records"
        assert said and "stage-800: left out of the train being made (records): alum" in said[0], said
        assert state["stage-800"]["train_left"] == "records" and "1.26" in state["stage-800"]["train_left_why"]
    finally:
        globals()["log"], L.load_state, L.save_state = saved


def self_test_976():
    """(Stage 976) A train made again at each merge starts from main as it is then: main moved between the forming and
    the making again, and the second base is the new main; one stacked (not behind main) keeps its base."""
    assert rebased("A", now="B", ancestor=lambda a, b: True) == "B", "main moved on: the new main"
    assert rebased("A", now="A", ancestor=lambda a, b: True) == "A"
    assert rebased("T", now="B", ancestor=lambda a, b: False) == "T", "a train below, not on main: kept"
    saved = (globals()["merged_train"], globals()["points_once"], globals()["rebased"], globals()["log"], globals()["shares_applied"])
    bases = []
    try:
        def merged(entries, main_tip, scratch, per_entry, run=None, hold=None):
            bases.append(main_tip)
            return "T" + main_tip, [(e, None) for e in entries], [], [] if per_entry else [(entries[0], ["alum"])], []
        globals().update(merged_train=merged, points_once=lambda *a: ("X", ["alum's records beyond"]),
                         rebased=lambda m: "NEW", log=lambda t: None, shares_applied=lambda s, t: t)
        REBASED.clear()
        make_train([{"branch": "stage-800"}], "OLD", "/x/train", rebase=True)
        assert bases == ["OLD", "NEW"] and REBASED.pop("/x/train") == "NEW", bases
        bases.clear()
        make_train([{"branch": "stage-800"}], "OLD", "/x/train")
        assert bases == ["OLD", "OLD"] and not REBASED, "not asked: as before"
    finally:
        globals().update(merged_train=saved[0], points_once=saved[1], rebased=saved[2], log=saved[3], shares_applied=saved[4])


def self_test_981():
    """(Stage 981) main's build kept over a move by tooling and docs alone; made again where a kernel or data file moved."""
    assert unbuilt("tools/train.py") and unbuilt("docs/TDD_1.md") and unbuilt("GAME_SPEC.md") and unbuilt("bench/x.jsonl")
    assert not unbuilt("native/core/a.cpp") and not unbuilt("data/x.json") and not unbuilt("tools/catalogue_names.py")
    import tempfile
    saved = (L.git, L.out, globals()["log"])
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, "native", "build-core"))
        open(os.path.join(d, "native", "build-core", "chem_tool"), "w").close()
        open(os.path.join(d, ".main-tool-built"), "w").write("OLD\n")
        made = []
        moved = {"T1": "tools/train.py\ndocs/TDD_1.md\n", "K1": "tools/train.py\nnative/core/a.cpp\n"}
        try:
            # (Stage 1050) git faked with land.git's own result, out left as it is: its signature takes no check
            import types
            L.git = lambda *a, **k: types.SimpleNamespace(stdout=moved.get(a[-1], "") if a[:1] == ("diff",) else "",
                                                          returncode=0, stderr="")
            globals()["log"] = lambda t: None
            run = lambda argv, cwd: (made.append(argv) or (0, ""))
            assert main_tool("T1", run, d, "x") == (0, "") and not made, "a tooling move: kept"
            assert main_tool("K1", run, d, "x") == (0, "") and made, "a kernel move: made"
            assert open(os.path.join(d, ".main-tool-built")).read().strip() == "K1"
        finally:
            L.git, L.out, globals()["log"] = saved


def self_test_987():
    """(Stage 987) A queued branch taken out: out of the queue, its state stopped with the why; one not queued: None."""
    saved = (globals()["Queue"], globals()["outcome"], globals()["log"])
    items = [{"branch": "stage-827"}, {"branch": "stage-939"}]
    states, said = {}, []

    class Q:
        def __enter__(self):
            self.items = list(items)
            return self

        def __exit__(self, *a):
            items[:] = self.items
            return False
    try:
        globals().update(Queue=Q, outcome=lambda b, t, **k: states.__setitem__(b, (t, k)), log=said.append)
        got = taken_out("stage-939", "Chem", "waits for 986", riding=["stage-827", "stage-939"])
        assert items == [{"branch": "stage-827"}] and states["stage-939"][0] == "stopped", (items, states)
        assert "Chem: waits for 986" in states["stage-939"][1]["train_hint"] and "still carries it" in got, got
        assert taken_out("stage-1", "x", "y", riding=[]) is None and "stage-1" not in states
    finally:
        globals().update(Queue=saved[0], outcome=saved[1], log=saved[2])


def self_test_1003():
    """(Stage 1003) A hold said again for the same keeps its first time; another hold starts its own."""
    saved = L.load_state
    try:
        L.load_state = lambda b: {"train_held": "made on Stage 827, Stage 827 not queued: make land on it", "train_held_at": 100}
        assert held_since("stage-880", "made on Stage 827, Stage 827 not queued: make land on it", now=900) == 100
        assert held_since("stage-880", "made on Stage 827, not landed: waits for it", now=900) == 900
        L.load_state = lambda b: {}
        assert held_since("stage-880", "x", now=900) == 900
    finally:
        L.load_state = saved


def self_test_1004():
    """(Stage 1004) The one branch whose change alone reaches the failing entries is the culprit; several, none, or one by
    a header: searched."""
    m = {"verify_golden.beer": {"sources": ["native/game/src/beer.cpp"], "data": []},
         "lab_tests.kc.1": {"sources": ["native/game/src/kc.cpp"], "data": [], "test_file": "native/tests/game/test_kc.cpp"}}
    a, b, c = {"branch": "stage-827"}, {"branch": "stage-936"}, {"branch": "stage-9"}
    own = {"stage-827": ["native/game/src/beer.cpp", "native/game/src/kc.cpp"], "stage-936": ["docs/x.md"],
           "stage-9": ["native/game/src/kc.cpp"]}
    ch = lambda e: own[e["branch"]]
    got = impact_culprit("M", [(a, 0), (b, 0)], ["verify_golden.beer.2", "lab_tests.kc.1"], m, ch)
    assert got and got[0] is a, got
    assert impact_culprit("M", [(a, 0), (c, 0)], ["lab_tests.kc.1"], m, ch) is None, "two reach it: searched"
    assert impact_culprit("M", [(b, 0)], ["lab_tests.kc.1"], m, ch) is None, "none: searched"
    assert impact_culprit("M", [(a, 0)], ["lab_tests.unmapped.1"], m, ch) is None, "an entry not in the map: searched"
    own["stage-827"] = ["native/game/include/lab/lab.hpp"]
    assert impact_culprit("M", [(a, 0), (b, 0)], ["lab_tests.kc.1"], m, ch) is None, "by a header: searched"


def self_test_1004_bisect():
    """(Stage 1004) A failing train bisected to the merge that brings it, in about log2(N) checks; a prefix with a
    conflict: searched merge by merge."""
    es = [{"branch": f"stage-{i}"} for i in range(8)]
    for bad in range(8):
        checks = []
        def merged(entries, main_tip, scratch, per_entry, run=None, hold=None):
            return "T", [(e, None) for e in entries], [], [(e, ["alum"]) for e in entries], []
        def check(c, d, m):
            checks.append(len(c))
            return ["alum's points"] if any(e is es[bad] for e, _ in c) else []
        saved = globals()["log"]
        globals()["log"] = lambda t: None
        try:
            got = bisect_whose(es, "M", "s", merged=merged, check=check)
        finally:
            globals()["log"] = saved
        assert got is es[bad] and len(checks) == 3, (bad, got, checks)
    # (Stage 1270) 2026-12-24: separate alone failed, 1167's, and 1167 was taken out while the search went on
    seen, gone = [], set()
    def merged(entries, main_tip, scratch, per_entry, run=None, hold=None):
        c = [(e, None) for e in entries if e["branch"] not in gone]
        return "T", c, [], [(e, ["alum"]) for e, _ in c], [(e, ["yield", "separate"]) for e, _ in c[1:]]
    def check(c, d, m):
        seen.append((ids_of(d, c), ids_of(m, c)))
        if len(seen) == leave_at:
            gone.add("stage-6")
        return ["separate: x"] if any(e is es[6] for e, _ in c) else []
    saved = globals()["log"]
    globals()["log"] = lambda t: None
    try:
        for leave_at, checks in ((9, 3), (1, 1), (3, 3)):
            seen, gone = [], set()
            got = bisect_whose(es, "M", "s", merged=merged, check=check, only=["separate"], is_out=lambda b: b in gone)
            assert got is es[6] and len(seen) == checks and all(d == [] and m == ["separate"] for d, m in seen), (got, seen)
    finally:
        globals()["log"] = saved
    marks = ["separate", "alum", "yield"]
    assert failed_ids(["separate: the pace floor not made: separate: work_most 1.58"], marks) == ["separate"]
    assert failed_ids(["alum, yield: pace over: x", "alum: y"], marks) == ["alum", "yield"]
    assert failed_ids([f"{L.BUILD_FAILED}: x: y"], marks) is None and failed_ids(["kc: z"], marks) is None and failed_ids([], marks) is None
    saved = globals()["log"]
    globals()["log"] = lambda t: None
    try:
        assert bisect_whose(es, "M", "s", merged=lambda e, *a, **k: ("T", [], [(e[0], "conflict", [])], [], []),
                            check=lambda *a: []) is None
    finally:
        globals()["log"] = saved


def self_test_1012():
    """(Stage 1012) A moved tip's early run is cancelled once the moved run has planned, once; not before."""
    import contextlib
    import io
    jobs = {"jobs": [{"name": "gate (full) / build-linux"}]}
    look = lambda path: jobs
    assert planned(1, look) is False
    jobs["jobs"].append({"name": "gate (full) / shard-linux (3)"})
    assert planned(1, look) is True
    cancelled = []
    MOVED_FROM["t" * 40] = "e" * 40
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            u = "https://github.com/o/r/actions/runs/7"
            assert not early_ended("t" * 40, u, is_planned=lambda run: False, cancel=cancelled.append) and not cancelled
            assert early_ended("t" * 40, u, is_planned=lambda run: True, cancel=cancelled.append)
            assert cancelled == ["e" * 40] and "t" * 40 not in MOVED_FROM
            assert not early_ended("t" * 40, u, is_planned=lambda run: True, cancel=cancelled.append)
    finally:
        MOVED_FROM.pop("t" * 40, None)


def self_test_1010():
    """(Stage 1010) A game train's tip its records moved is pushed at once to its moved ref, and gated by that run; a
    tooling lane's, or with LAND_MOVED_AT_ONCE=0, is not."""
    import contextlib
    import io
    assert moved_ref("land/train") == "land/train-moved" and moved_ref("land/train2") == "land/train-moved2"
    assert moved_ref("land/train-2") == "land/train-moved-2" and moved_ref(None) == "land/train-moved"
    pushed, saved_git, saved = [], L.git, LAND_MOVED_AT_ONCE
    try:
        L.git = lambda *a, **k: pushed.append(a) or subprocess.CompletedProcess(a, 0, "", "")
        with contextlib.redirect_stdout(io.StringIO()):
            assert moved_at_once("t" * 40, [], "land/train-2", "e" * 40)
            assert EARLY["t" * 40] == "land/train-moved-2" and early_on("t" * 40, "land/train-2")
            assert not early_on("t" * 40, "land/train") and pushed[-1][-1] == f"{'t' * 40}:refs/heads/land/train-moved-2"
            assert not moved_at_once("u" * 40, [], "land/train-tools", "e" * 40) and "u" * 40 not in EARLY
            globals()["LAND_MOVED_AT_ONCE"] = "0"
            assert not moved_at_once("v" * 40, [], "land/train", "e" * 40) and len(pushed) == 1
    finally:
        L.git = saved_git
        globals()["LAND_MOVED_AT_ONCE"] = saved
        EARLY.pop("t" * 40, None)


def self_test_1008():
    """(Stage 1008) A branch's own digests are the train's to make where main moved a game file since its base; not where
    main moved only tooling or the records' own data; those already marked not twice."""
    files = {("B", "T"): ["native/game/src/lab.cpp", "tools/x.py"], ("B", "U"): ["tools/x.py", "data/pace.json"],
             ("B", "S"): ["bench/verify/alum.jsonl", "bench/verify/alum.points.jsonl", "bench/verify/kc.jsonl",
                          "bench/verify/kc.readings.jsonl", "native/game/src/kc.cpp"]}
    saved = L.out
    try:
        L.out = lambda *a, **k: "B"
        d = lambda a, b: files[(a, b)]
        assert main_moved_records("s", "T", "S", diff=d) == ["alum", "kc"]
        assert main_moved_records("s", "T", "S", already=["kc"], diff=d) == ["alum"]
        assert main_moved_records("s", "U", "S", diff=d) == [], "main moved no game file: the branch's records stand"
    finally:
        L.out = saved


def self_test_1036():
    """(Stage 1036) A branch boarded on its gate's 'records' has those experiments marked at its merge."""
    of = {"t": ["quota", "vacuum", "vapour"], "big": [f"x{i}" for i in range(RECORDS_MAIN_MOVED_MOST + 1)]}
    assert boarded_records("t", of=of) == ["quota", "vacuum", "vapour"]
    assert boarded_records("t", already=["vapour"], of=of) == ["quota", "vacuum"]
    assert boarded_records("u", of=of) == [] and boarded_records("big", of=of) == []
    # (Stage 1056) left out of a train on golden records at this tip: kept; at another tip: not
    st = {"stage-827": {"train_records": {"tip": "t827", "ids": ["alum", "quota"]}}}
    assert boarded_records("t827", of={}, branch="stage-827", load=st.get) == ["alum", "quota"]
    assert boarded_records("t827b", of={}, branch="stage-827", load=st.get) == []
    assert boarded_records("t", of=of, branch="stage-827", load=st.get) == ["quota", "vacuum", "vapour"]


def self_test_1035():
    """(Stage 1035) A branch taken out while its train rides is not landed by it; the rest queued again; all out: the
    wait for CI ends."""
    import contextlib
    import io
    states = {"stage-1": {"train": "stopped", "train_hint": OUT_HINT + "Sep: a known fault; queued again by its land"},
              "stage-2": {"train": "on its way"}, "stage-3": {"train": "stopped", "train_hint": "the conductor stopped"}}
    assert carried_out(["stage-1", "stage-2", "stage-3"], states.get) == ["stage-1"]
    saved = {k: globals()[k] for k in ("outcome", "cancel_run", "LAND_OUT_LEAVES")}
    saved_state = L.load_state
    said, cancelled = [], []
    try:
        L.load_state = lambda b: states.get(b, {})
        globals().update(outcome=lambda b, train, **more: said.append((b, train)), cancel_run=cancelled.append)
        carried = [({"branch": "stage-1"}, "c"), ({"branch": "stage-2"}, "c")]
        with contextlib.redirect_stdout(io.StringIO()):
            got = settle("T" * 40, "M" * 40, carried, ["stage-1", "stage-2"], "ok", "running",
                         "https://x/actions/runs/9", "land/train")
        assert got == [] and said == [("stage-2", "queued")] and cancelled == ["https://x/actions/runs/9"], (got, said)
        globals()["LAND_OUT_LEAVES"] = "0"
        assert carried_out(["stage-1"], states.get) == []
    finally:
        globals().update(saved)
        L.load_state = saved_state


def self_test_1038():
    """(Stage 1038) A stage queued with its top boards only beside it."""
    import contextlib
    import io
    es = [{"branch": "stage-721", "with": "stage-783"}, {"branch": "stage-753", "with": "stage-783"},
          {"branch": "stage-783"}, {"branch": "stage-9"}]
    with contextlib.redirect_stdout(io.StringIO()):
        kept, held = with_tops(es)
        assert [e["branch"] for e in kept] == ["stage-721", "stage-753", "stage-783", "stage-9"] and not held
        apart = [es[0], es[1], es[3]]
        kept, held = with_tops(apart, landed=set)
        assert [e["branch"] for e in kept] == ["stage-9"] and [e["branch"] for e in held] == ["stage-721", "stage-753"]
        # (Stage 1126) the top on main: met; another stage there: not
        assert with_tops(apart, landed=lambda: {"783"}) == (apart, []) and with_tops(apart, landed=lambda: {"78"})[1] == held
        said = {}
        tell = lambda b, train, **more: said.update({b: more["train_held"]})
        tops_told(held[:1], {"783"}, tell)
        assert "not queued" not in said["stage-721"] and "beside it" in said["stage-721"], said
        tops_told(held[1:], {"9"}, tell)
        assert "stage-783 not queued" in said["stage-753"], said


def self_test_1057():
    """(Stage 1057) A branch is behind only one queued ahead of it: 780 and 880, each behind the other, both freed of
    the one queued after; 911 behind 880 (queued again after it) freed."""
    import contextlib
    import io
    e780 = {"branch": "stage-780", "stage": "780", "tip": "a", "at": 1457, "behind": ["stage-880", "stage-914"]}
    e880 = {"branch": "stage-880", "stage": "880", "tip": "b", "at": 1957, "behind": ["stage-780", "stage-939"]}
    e911 = {"branch": "stage-911", "stage": "911", "tip": "c", "at": 1828, "behind": ["stage-880"]}
    e914 = {"branch": "stage-914", "stage": "914", "tip": "d", "at": 1000}
    e939 = {"branch": "stage-939", "stage": "939", "tip": "e", "at": 1500}
    saved = {k: globals()[k] for k in ("Queue", "outcome")}

    class FakeQ:
        items = [dict(x) for x in (e780, e880, e911, e914, e939)]

        def __enter__(self):
            return self

        def __exit__(self, *x):
            return False
    try:
        globals().update(Queue=FakeQ, outcome=lambda *a, **k: None)
        with contextlib.redirect_stdout(io.StringIO()) as out:
            got = {e["branch"]: e.get("behind") for e in behind_looked_at(
                [e780, e880, e911, e914, e939], "M1057", lambda tip, o: [("x", ["f"])], lambda o: set())}
        assert got["stage-780"] == ["stage-914"] and got["stage-880"] == ["stage-780", "stage-939"], got
        assert got["stage-911"] == [] and "queued after it" in out.getvalue(), got
    finally:
        globals().update(saved)


def self_test_1043():
    """(Stage 1043) A branch is never behind one made on it; one held behind is said."""
    import contextlib
    import io
    a = {"branch": "stage-827", "stage": "827", "tip": "a1", "behind": ["stage-880", "stage-9"], "at": 100}
    b = {"branch": "stage-880", "stage": "880", "tip": "b1", "at": 50}
    c = {"branch": "stage-9", "stage": "9", "tip": "c1", "at": 60}
    under = lambda o: {"stage-880": {"827"}, "stage-9": set()}.get(o["branch"], set())
    saved = {k: globals()[k] for k in ("Queue", "outcome")}
    said = []

    class FakeQ:
        items = [dict(a), dict(b), dict(c)]

        def __enter__(self):
            return self

        def __exit__(self, *x):
            return False
    try:
        globals().update(Queue=FakeQ, outcome=lambda br, st, **more: said.append((br, more.get("train_held"))))
        with contextlib.redirect_stdout(io.StringIO()) as out:
            got = behind_looked_at([a, b, c], "M1043", lambda tip, o: [("x", ["CHANGELOG.md"])], under)
            assert got[0]["behind"] == ["stage-9"], got[0]
            assert "made on it" in out.getvalue()
            held = behind_said(got, {"stage-827", "stage-880", "stage-9"})
            assert [e["branch"] for e in held] == ["stage-827"] and "!! stage-827: behind stage-9" in out.getvalue()
            assert said and said[-1][0] == "stage-827" and "stage-9" in said[-1][1], said
            n = len(said)
            behind_said(got, {"stage-827", "stage-880", "stage-9"})
            assert len(said) == n, "(said once a tip)"
    finally:
        globals().update(saved)


def self_test_1062():
    """(Stage 1062) A game train's verdict carries over registries both changed, their checks asked here; not over code."""
    ch = lambda a, b: {("M", "T"): ["data/sources.json", "native/core/src/a.cpp", "native/CMakeLists.txt"],
                       ("M", "N"): ["data/sources.json", "data/CREDITS.md", "native/CMakeLists.txt"]}[(a, b)]
    tests = lambda a, b, f: (["    add_test(NAME x COMMAND y)", ""], [])
    RECHECK.pop("T", None)
    held, why = carried_over("game", "T", "M", "N", ch, lambda a, b: "game", same_of=lambda *x: False, lines_of=tests)
    assert held and "registries alone" in why and set(RECHECK.pop("T")) == set(REGISTRY_CHECKS), (held, why)
    build = lambda a, b, f: (["target_link_libraries(x y)"], [])
    held, why = carried_over("game", "T", "M", "N", ch, lambda a, b: "game", same_of=lambda *x: False, lines_of=build)
    assert not held and "native/CMakeLists.txt" in why and "T" not in RECHECK, (held, why)
    ch2 = lambda a, b: {("M", "T"): ["data/sources.json", "native/core/src/a.cpp"],
                        ("M", "N"): ["data/sources.json", "native/core/src/a.cpp"]}[(a, b)]
    held, why = carried_over("game", "T", "M", "N", ch2, lambda a, b: "game", same_of=lambda *x: False, lines_of=tests)
    assert not held and "a.cpp" in why, (held, why)
    global REGISTRY_CARRY
    saved, REGISTRY_CARRY = REGISTRY_CARRY, "0"
    try:
        held, _ = carried_over("game", "T", "M", "N", ch, lambda a, b: "game", same_of=lambda *x: False, lines_of=tests)
        assert not held, "off: gated again"
    finally:
        REGISTRY_CARRY = saved
        RECHECK.pop("T", None)


def self_test_1060():
    """(Stage 1060) A signed stage below that left by conflict is carried by the branch holding its tip whole."""
    saved = globals()["UNDER_OF"].copy()
    try:
        UNDER_OF.update({"t959": {"956", "965"}, "t1011": {"956"}})
        board = [{"branch": "stage-959", "tip": "t959"}, {"branch": "stage-1011", "tip": "t1011"}]
        st = {"stage-956": {"train": "conflict", "train_tip": "a956"}, "stage-965": {"train": "queued", "train_left": "conflict",
              "train_tip": "a965"}}
        holds = lambda low, high: (low, high) in {("a956", "t959"), ("a965", "t959")}
        got = carried_below(board, set(), st.get, lambda: {"stage-956", "stage-965"}, holds)
        assert got == {"956": "stage-959", "965": "stage-959"}, got
        assert carried_below(board, set(), st.get, lambda: {"stage-965"}, holds) == {"965": "stage-959"}, "unsigned: held"
        assert carried_below(board, {"956", "965"}, st.get, lambda: {"stage-956": "", "stage-965": ""}, holds) == {}, "queued, no head"
        # (Stage 1073) queued, not boarding, its signed head held whole: carried; boarding itself: not
        heads = lambda: {"stage-956": "h956", "stage-965": "h965"}
        holds2 = lambda low, high: (low, high) in {("h956", "t959"), ("h965", "t959"), ("h956", "t1011")}
        assert carried_below(board, {"956"}, st.get, heads, holds2) == {"956": "stage-959"}
        with_956 = board + [{"branch": "stage-956", "tip": "q956", "stage": "956"}]
        UNDER_OF["q956"] = set()
        assert carried_below(with_956, {"956"}, st.get, heads, holds2) == {}, "956 boards itself"
        assert carried_below(board, set(), st.get, lambda: {"stage-956"}, lambda l, h: False) == {}, "not held whole"
    finally:
        UNDER_OF.clear()
        UNDER_OF.update(saved)


def self_test_1064():
    """(Stage 1064) A lane boards only branches still queued at their tip."""
    import contextlib
    import io
    es = [{"branch": "stage-1063", "tip": "a"}, {"branch": "stage-9", "tip": "b"}, {"branch": "stage-8", "tip": "c"}]
    with contextlib.redirect_stdout(io.StringIO()) as out:
        got = still_queued(es, "tools", [{"branch": "stage-9", "tip": "b"}, {"branch": "stage-8", "tip": "c2"}])
    assert [e["branch"] for e in got] == ["stage-9"] and "stage-1063, stage-8" in out.getvalue(), got


def self_test_1078():
    """(Stage 1078) A failed branch out of the queue at the tip that rode; queued again at another tip since: left in."""
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        saved = L.cache_dir
        L.cache_dir = lambda: d
        try:
            with Queue() as q:
                q.items = [{"branch": "stage-1", "tip": "a" * 40}, {"branch": "stage-2", "tip": "n" * 40}]
            with contextlib.redirect_stdout(io.StringIO()) as out:
                assert failed_out({"branch": "stage-1", "tip": "a" * 40}, "failed alone")
                assert not failed_out({"branch": "stage-2", "tip": "o" * 40}, "failed alone")
            with Queue() as q:
                assert [it["branch"] for it in q.items] == ["stage-2"], q.items
            assert "left in" in out.getvalue(), out.getvalue()
        finally:
            L.cache_dir = saved


def self_test_1076():
    """(Stage 1076) A train main moved past is made again before CI's verdict: asked once a main tip; not where its
    verdict carries over, main did not move, or its branches landed meanwhile; gates end CI's wait with "moved"."""
    import contextlib
    import io
    asked = []
    over = lambda which, tip, a, b: (asked.append(b) or (b != "M3", "main and the train both changed bench/verify/boyle.jsonl"))
    gone = lambda tip, carried, now: None
    MOVED_SEEN.clear()
    RECHECK["T"] = ["x"]
    assert doomed("game", "T", "M1", [], lambda: "M1", over, gone) is None, "main not moved"
    assert doomed("game", "T", "M1", [], lambda: "M2", over, gone) is None, "carries over"
    assert doomed("game", "T", "M1", [], lambda: "M3", over, gone).startswith("main and the train")
    assert doomed("game", "T", "M1", [], lambda: "M3", over, gone) and asked == ["M2", "M3"], "once a main tip"
    assert RECHECK.pop("T") == ["x"], "RECHECK as it was"
    assert doomed("game", "U", "M1", [], lambda: "M3", over, lambda t, c, n: ["stage-1"]) is None, "landed meanwhile"
    MOVED_SEEN.clear()
    seen = []

    def ci(tip, entries, stop=None, ref=None):
        seen.append(stop())
        return ("stopped", "https://x/actions/runs/9") if seen[-1] else ("ok", "u")
    slow = lambda scratch, tip: time.sleep(0.2) or ("ok", "log")
    with contextlib.redirect_stdout(io.StringIO()):
        got = gates("s", "V", [], local_tier=slow, ci=ci, ref=train_ref(1, "game"), moved=lambda: "main moved by x")
        assert got[1] == "moved" and MOVED_WHY.pop("V") == "main moved by x", got
        got = gates("s", "W", [], local_tier=slow, ci=ci, ref=train_ref(1, "game"), moved=lambda: None)
        assert got == ("ok", "ok", "u") and "W" not in MOVED_WHY, got
        cancelled, saved, kept = [], cancel_run, (protect, proven_kept)
        globals()["cancel_run"] = cancelled.append
        globals()["protect"] = lambda *a, **k: None
        globals()["proven_kept"] = lambda *a, **k: None
        try:
            MOVED_WHY["X"] = "main moved by y"
            assert settle("X", "M", [], [], "ok", "moved", "https://x/actions/runs/10", train_ref(0, "game")) is None
        finally:
            globals()["cancel_run"] = saved
            globals()["protect"], globals()["proven_kept"] = kept
    assert cancelled == ["https://x/actions/runs/10"] and "X" not in MOVED_WHY, cancelled


def self_test_1108():
    """(Stage 1108) A stacked train asks doomed only once the train below is main's and main moved past it."""
    asked = []
    d = lambda w, t, m, c: asked.append((w, t, m)) or "both changed alum"
    assert stacked_doomed("game", "S", "B", [], lambda: "B", lambda a, b: True, d) is None, "main at the train below"
    assert stacked_doomed("game", "S", "B", [], lambda: "M0", lambda a, b: False, d) is None, "the train below not in"
    assert stacked_doomed("game", "S", "B", [], lambda: "M1", lambda a, b: (a, b) == ("B", "M1"), d) == "both changed alum"
    assert asked == [("game", "S", "B")], asked
    global STACKED_MOVED
    was, STACKED_MOVED = STACKED_MOVED, "0"
    try:
        assert stacked_doomed("game", "S", "B", [], lambda: "M1", lambda a, b: True, d) is None
    finally:
        STACKED_MOVED = was


@beside
def self_test_1291():
    """(Stage 1291) A train made on one that ended starts no early run and stops its records, also where the stop came
    before they began; one made on a train still under way, or on main, is made as before."""
    import contextlib
    import io
    import tempfile
    saved_dir, saved_make, saved_watch = L.cache_dir, make_train, early_fatal_watch
    pushes, stopped = [], []

    def make(entries, base, scratch, early=None, **k):
        carried = [(e, "c") for e in entries]
        early("T" * 40, carried)
        stopped.append(L.stopped(scratch))
        return "T" * 40, carried, []
    with tempfile.TemporaryDirectory() as d:
        L.cache_dir = lambda: d
        globals()["make_train"], globals()["early_fatal_watch"] = make, lambda *a, **k: None
        try:
            LET_GONE.add("B" * 40)
            with contextlib.redirect_stdout(io.StringIO()):
                for on, ends in (("B" * 40, False), ("C" * 40, False), (None, False), ("D" * 40, True)):
                    def push(tip, entries, ref):
                        pushes.append(on)
                        if ends:  # (the train below ends just as the run is pushed)
                            LET_GONE.add(on)
                        return True
                    prepare([{"branch": "stage-1", "tip": "a" * 40}], on or "M" * 40, d, on=on, ref="land/x", push=push)
        finally:
            L.cache_dir = saved_dir
            globals()["make_train"], globals()["early_fatal_watch"] = saved_make, saved_watch
            LET_GONE.difference_update({"B" * 40, "D" * 40})
    assert pushes == ["C" * 40, None, "D" * 40] and stopped == [True, False, False, True], (pushes, stopped)


def self_test_1090():
    """(Stage 1090) A branch taken out stops a train's records at the next look, and its CI wait."""
    import contextlib
    import io
    done = threading.Event()
    L.STOPS["scr2"] = threading.Event()
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            early_fatal_watch("V" * 40, "M", "scr2", done, state_of=lambda t: 1 / 0, look_s=0.001,
                              names=["stage-1", "stage-2"], out_of=lambda names: ["stage-2"])
        assert L.stopped("scr2")
    finally:
        L.STOPS.pop("scr2", None)
    saved = carried_out
    globals()["carried_out"] = lambda names: ["stage-2"]
    seen = []

    def ci(tip, entries, stop=None, ref=None):
        seen.append(stop())
        return "stopped", ""
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            got = gates("s", "W", [{"branch": "stage-1"}, {"branch": "stage-2"}], local_tier=lambda s, t: ("ok", "log"),
                        ci=ci, ref=train_ref(1, "game"))
    finally:
        globals()["carried_out"] = saved
    assert seen == [True] and got[1] == "stopped", (seen, got)
    # a failed train made again (halved, its culprit out): only the branches still queued at the tip that rode
    items = [{"branch": "stage-1", "tip": "a"}, {"branch": "stage-3", "tip": "new"}]
    with contextlib.redirect_stdout(io.StringIO()):
        got = remade_from([{"branch": "stage-1", "tip": "a"}, {"branch": "stage-2", "tip": "b"}, {"branch": "stage-3", "tip": "c"}],
                          "game", items)
    assert [e["branch"] for e in got] == ["stage-1"], got
    # prepare: a branch taken out while the train was made keeps its "stopped" (settle then makes it again without it)
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        saved_dir, saved_make, saved_out = L.cache_dir, make_train, carried_out
        L.cache_dir = lambda: d
        globals()["make_train"] = lambda entries, base, scratch, **k: ("T" * 40, [(e, "c") for e in entries], [])
        globals()["carried_out"] = lambda names: ["stage-2"]
        try:
            L.save_state("stage-2", {"train": "stopped", "train_hint": OUT_HINT + "Flow: x"})
            with contextlib.redirect_stdout(io.StringIO()):
                prepare([{"branch": "stage-1", "tip": "a" * 40}, {"branch": "stage-2", "tip": "b" * 40}], "M" * 40, d)
            assert L.load_state("stage-2")["train"] == "stopped" and L.load_state("stage-1")["train"] == "on its way"
        finally:
            L.cache_dir = saved_dir
            globals()["make_train"], globals()["carried_out"] = saved_make, saved_out


def self_test_1089():
    """(Stage 1089) An early run's failure no record explains stops the records; a golden's, a session's or main's
    known failure does not; nothing read before a job has failed; the fanned runs not started once stopped."""
    import contextlib
    import io
    assert early_fatal(["verify_golden.alum", "verify_golden.alum.2", "session_record", "pressure_session",
                        "pace_points", "shares_drift"]) == []
    # (Stage 1244) dd36b7bdf's early run: the demo's time, which its records make again, is no reason to stop them; the schema is
    assert early_fatal(["lab_tests.times.2", "lab_tests.demo_record.1", "verify_golden.demo"]) == []
    assert early_fatal(["lab_tests.times.2", "lab_tests.schema.4", "lab_tests.timestep.1"]) == ["lab_tests.schema.4", "lab_tests.timestep.1"]
    assert early_fatal(["lab_tests.phase_family.1", "verify_golden.kc", "chem_tests.x.1"], {"chem_tests.x.1": {}}) == [
        "lab_tests.phase_family.1"]
    done, asked = threading.Event(), []
    L.STOPS["scr"] = threading.Event()
    fails = iter([0, 1, 2])
    reads = iter([{"entries": {"core": ["verify_golden.kc"]}}, {"entries": {"core": ["verify_golden.kc", "lab_tests.phase_family.1"]}}])
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            early_fatal_watch("T" * 40, "M", "scr", done, state_of=lambda t: ("running", "https://x/actions/runs/7"),
                              failed_of=lambda run: next(fails), failures_of=lambda run: asked.append(run) or next(reads),
                              known_of=lambda: {}, look_s=0.001)
        assert L.stopped("scr") and EARLY_FATAL.pop("T" * 40) == ["lab_tests.phase_family.1"] and asked == ["7", "7"], asked
        ran = []
        got = L.fanned(["a", "b"], lambda i: ran.append(i) or (0, ""), jobs=1, scratch="scr")
        assert ran == [] and got == {"a": None, "b": None}, (ran, got)
    finally:
        L.STOPS.pop("scr", None)
    # (Stage 1395) by tree: main's known failure under the sanitizers forgives none in release; one said by hand (no tree) does
    known = {"a": {"tree": "asan"}, "b": {"tree": "core"}, "c": {"expired": False, "by": "hand"}}
    assert early_fatal({"core": ["a", "b", "c", "verify_golden.kc"], "asan": []}, known) == ["a"]
    # (Stage 1395) a job that may fail is no failure; a shard's is
    jobs = lambda *names_: (lambda path: {"jobs": [{"name": f"gate (full) / {n}", "conclusion": "failure"} for n in names_]})
    assert failed_jobs(7, jobs("compile (1)", "compile (2)", "compile (3)")) == 0
    assert failed_jobs(7, jobs("compile (1)", "shard-linux (4)")) == 1
    # (Stage 1395) its branches are still asked after once an entry has failed (their names were the entries' from then on)
    asked_of, L.STOPS["scr"] = [], threading.Event()
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            early_fatal_watch("V" * 40, "M", "scr", done, state_of=lambda t: ("running", "https://x/actions/runs/7"),
                              failed_of=lambda run: 1, failures_of=lambda run: {"entries": {"core": ["verify_golden.kc"]}},
                              known_of=lambda: {}, look_s=0.001, names=["stage-7"],
                              out_of=lambda bs: asked_of.append(bs) or (["stage-7"] if len(asked_of) == 3 else []))
    finally:
        L.STOPS.pop("scr", None)
    assert asked_of == [["stage-7"]] * 3 and "V" * 40 not in EARLY_FATAL, asked_of
    done.set()  # (ended: nothing more looked at)
    with contextlib.redirect_stdout(io.StringIO()):
        early_fatal_watch("U" * 40, "M", "scr", done, state_of=lambda t: 1 / 0, look_s=0.001)
    assert "U" * 40 not in EARLY_FATAL


def self_test_1093():
    """(Stage 1093) The sessions committed only where they changed; a SystemExit in a lane's round is said."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        run = lambda *a: subprocess.run(["git", *a], cwd=d, capture_output=True, check=True)
        run("init", "-q"); run("config", "user.email", "t@t"); run("config", "user.name", "t")
        os.makedirs(os.path.join(d, "bench", "sessions"))
        open(os.path.join(d, "bench", "sessions", "demo.jsonl"), "w").write("1\n")
        run("add", "-A"); run("commit", "-qm", "x")
        open(os.path.join(d, "bench", "sessions", "demo.jsonl"), "w").write("1\n")
        run("add", "bench/sessions")
        assert not sessions_changed(d)
        open(os.path.join(d, "bench", "sessions", "demo.jsonl"), "w").write("2\n")
        run("add", "bench/sessions")
        assert sessions_changed(d)
    said, errors = [], {}
    real = globals()["conduct_once"], globals()["log"], STOP_RETRY_S
    try:
        globals()["conduct_once"] = lambda entries, which: (_ for _ in ()).throw(SystemExit("land: git commit: nothing"))
        globals()["log"] = lambda m: said.append(m)
        globals()["STOP_RETRY_S"] = 0
        lane_trains("game", [{"branch": "stage-x", "stage": "x", "tip": "HEAD"}], errors, [])
    finally:
        globals()["conduct_once"], globals()["log"], globals()["STOP_RETRY_S"] = real
    assert any("met an error" in m and "SystemExit" in m for m in said), said
    assert errors["game"] == "SystemExit: land: git commit: nothing", errors


def self_test_1103():
    """(Stage 1103) A failed shard's log with a pace ceiling: hit; a golden reading's alone, or the logs unread: not."""
    jobs = [{"id": 1, "name": "gate (commit) / shard-linux (2)", "conclusion": "failure"},
            {"id": 2, "name": "gate (commit) / verdict", "conclusion": "failure"}]
    url = "https://github.com/o/r/actions/runs/51/job/7"
    ceiling = "2026-12-23T22:49:33.788Z   !! at 100x's cap: most_steps 70, the record's 17 and a 10% margin\n"
    assert ceilings_hit(url, jobs, lambda j: {1: "x\n" + ceiling, 2: ""}[j]) is True
    assert ceilings_hit(url, jobs, lambda j: "!! verify: alum: a reading moved\n") is False
    assert ceilings_hit(url, [{**jobs[1], "id": 1}], lambda j: ceiling) is False  # (the verdict job's alone: not a shard)
    def silent(j):
        raise ci.Offline("no answer")
    assert ceilings_hit(url, jobs, silent) is None
    assert ceilings_hit("", jobs, lambda j: ceiling) is False


def self_test_1092():
    """(Stage 1092) pace_points alone, or with golden records, boards on 'records' with the parted experiments marked;
    beside another entry, or with no parts to read, it does not."""
    show = lambda rev, f: '{"alum": 4, "solubility": 2, "kc": 1}'
    assert records_failed(["pace_points"], "T", show) == ["alum", "solubility"]
    assert records_failed(["pace_points", "verify_golden.kc", "verify_golden.alum.2"], "T", show) == ["kc", "alum", "solubility"]
    assert records_failed(["pace_points", "changelog_form"], "T", show) == []
    assert records_failed(["pace_points"], "T", lambda rev, f: "") == []
    assert records_failed(["verify_golden.kc"], "T", show) == ["kc"]
    assert records_failed(["changelog_form"], "T", show) == []





def self_test_1106():
    """(Stage 1106) Known in asan alone, failed in release: not forgiven; known in release, or said by hand: forgiven."""
    known = {"ui.3": {"tree": "asan", "workflow": "verify-main.yml", "since": "s" * 40},
             "k.1": {"tree": "core", "workflow": "main.yml", "since": "s" * 40},
             "h.1": {"since": "s" * 40, "by_hand": "Watch"}}
    assert forgiven({"core": ["ui.3"]}, True, known) is None
    assert forgiven({"core": ["k.1", "ui.3"]}, True, known) is None
    assert forgiven({"asan": ["ui.3"]}, True, known)
    assert forgiven({"core": ["k.1"]}, True, known) and forgiven({"core": ["h.1"]}, True, known)
    assert forgiven({"core": ["k.1"], "asan": ["ui.3"]}, True, known)
    assert forgiven(["ui.3"], True, known), "names alone: as before"
    assert forgiven({"core": []}, True, known) is None


def self_test_1099():
    """(Stage 1099) A branch taken out since it boarded is not merged; one queued again, or never out, is."""
    states = {"stage-1": {"train": "stopped", "train_hint": f"{OUT_HINT}Chem: 693 first; queued again by its land"},
              "stage-2": {"train": "queued"}, "stage-3": {"train": "stopped", "train_hint": "the conductor stopped"}}
    assert out_since_boarded("stage-1", states.get)
    assert not out_since_boarded("stage-2", states.get) and not out_since_boarded("stage-3", states.get)
    assert not out_since_boarded("stage-4", states.get)


def self_test_1084():
    """(Stage 1084) No scratch at a tooling train's tip: listed from a tree of its own, removed after; none where it
    cannot be made; a scratch at the tip still used first."""
    import contextlib
    import io
    made, listed, saved = [], [], (listed_reached, apart_gone)
    globals()["listed_reached"] = lambda tip, own, moved, scratch: listed.append(scratch) or ([], [])
    globals()["apart_gone"] = lambda path: made.append(("gone", path))
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            assert gated_reached("T" * 40, ["tools/x.py"], ["tools/y.py"], scratches=[],
                                 apart=lambda tip: made.append(tip) or "/tmp/apart") == ([], [])
            assert listed == ["/tmp/apart"] and made == ["T" * 40, ("gone", "/tmp/apart")], (listed, made)
            assert gated_reached("T" * 40, [], [], scratches=[], apart=lambda tip: None) is None
    finally:
        globals()["listed_reached"], globals()["apart_gone"] = saved


def self_test_1122():
    """(Stage 1122) Another lane boards only what is apart from a remade set; its own branches, and all once it is gone."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "p.json")
        protect("game", ["stage-1", "stage-2"], "T", "M", path, now=1000.0)
        files = {("M", "T"): ["native/a.cpp"], ("M", "x"): ["native/a.cpp"], ("M", "y"): ["tools/z.py"], ("M", "w"): ["docs/q.md"]}
        ch = lambda a, b: files[(a, b)]
        ap = lambda own, theirs: not (set(own) & set(theirs))
        es = [{"branch": "stage-3", "tip": "x"}, {"branch": "stage-4", "tip": "y"}, {"branch": "stage-1", "tip": "x"},
              {"branch": "stage-5", "tip": "unread"}]
        q = {"stage-1", "stage-2", "stage-3", "stage-4", "stage-5"}
        real_log = globals()["log"]
        globals()["log"] = lambda m: None
        try:
            got = [e["branch"] for e in remade_apart("tools", es, q, path, 1010.0, ch, ap, "M")]
            assert got == ["stage-4", "stage-1"], got
            assert remade_apart("game", es, q, path, 1010.0, ch, ap, "M") == es, "its own lane: not held by itself"
            assert remade_apart("tools", es, q - {"stage-2"}, path, 1010.0, ch, ap, "M") == es, "a branch of it gone: no set"
            assert remade_apart("tools", es, q, path, 1000.0 + PROTECT_MOST_S + 1, ch, ap, "M") == es, "past its hours"
            global REMADE_FIRST
            saved, REMADE_FIRST = REMADE_FIRST, "0"
            try:
                assert remade_apart("tools", es, q, path, 1010.0, ch, ap, "M") == es
            finally:
                REMADE_FIRST = saved
        finally:
            globals()["log"] = real_log


def self_test_1116():
    """(Stage 1116) A queued tip its branch moved on from by an empty commit is moved to the head; another is not."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        was = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        real_log = globals()["log"]
        globals()["log"] = lambda m: None
        try:
            with Queue() as q:
                q.items = [{"branch": "stage-7", "tip": "b" * 40}, {"branch": "stage-8", "tip": "c" * 40}]
            said = f"origin/stage-7 is at {'a' * 9}, not {'b' * 9}: push it, then ask"
            head = lambda b: "a" * 40
            assert signed_on("stage-7", "b" * 40, said, head, lambda s: None, lambda a, h: True) == "a" * 40
            with Queue() as q:
                assert [it["tip"][0] for it in q.items] == ["a", "c"], q.items
            assert signed_on("stage-8", "c" * 40, said.replace("b", "c"), head, lambda s: None, lambda a, h: False) is None
            assert signed_on("stage-8", "c" * 40, "its gate failed", head, lambda s: None, lambda a, h: True) is None
            assert signed_on("stage-9", "d" * 40, f"is at {'a' * 9}, not d", head, lambda s: None, lambda a, h: True) is None
        finally:
            globals()["log"] = real_log
            if was is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = was


def self_test_1119():
    """(Stage 1119) In a self-test no scratch is the real primary's; one made under patched worktrees still is theirs."""
    real = os.path.join(REAL_WORKTREES()[1], ".claude")
    assert not scratch_dir(0, "tools-3").startswith(real), scratch_dir(0, "tools-3")
    assert scratch_dir(0, "tools-3").startswith(SELF_TEST_PRIMARY)
    saved = L.worktrees
    L.worktrees = lambda: ([], "/elsewhere")
    try:
        assert scratch_dir(1, "tools").startswith("/elsewhere/.claude/worktrees/")
    finally:
        L.worktrees = saved


def self_test_1067():
    """(Stage 1067) A failed train's run is cancelled once it is made again."""
    import contextlib
    import io
    asked = []
    with contextlib.redirect_stdout(io.StringIO()):
        assert failed_run_ends("T" * 9, "https://x/actions/runs/51428736552", "ok", asked.append)
        assert not failed_run_ends("T" * 9, "/tmp/train.log", "fail", asked.append), "a local failure: no run"
    assert asked == ["https://x/actions/runs/51428736552"], asked


def self_test_979():
    """(Stage 979) A passed train's own records commit carried onto its merge over a main moved by tooling alone; none
    carried where main changed one of its files, or where it has no commit of its own after its merges."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        g = lambda *a: subprocess.run(["git", "-c", "user.email=t@t", "-c", "user.name=t", *a], cwd=d, capture_output=True,
                                      text=True, check=True).stdout.strip()
        g("init", "-q", "-b", "main")
        os.makedirs(os.path.join(d, "bench"))
        os.makedirs(os.path.join(d, "tools"))
        for f, t in (("bench/r.json", "old\n"), ("tools/x.py", "1\n"), ("data.txt", "d\n")):
            open(os.path.join(d, f), "w").write(t)
        g("add", "-A")
        g("commit", "-q", "-m", "main")
        old_main = g("rev-parse", "HEAD")
        g("checkout", "-q", "-b", "stage-1")
        open(os.path.join(d, "data.txt"), "w").write("d1\n")
        g("commit", "-q", "-am", "Stage 1")
        g("checkout", "-q", "--detach", old_main)
        g("merge", "-q", "--no-ff", "-m", "Stage 1: merged", "stage-1")
        open(os.path.join(d, "bench/r.json"), "w").write("made\n")
        g("commit", "-q", "-am", "The train: records made again")
        old_tip = g("rev-parse", "HEAD")
        g("checkout", "-q", "main")
        open(os.path.join(d, "tools/x.py"), "w").write("2\n")
        g("commit", "-q", "-am", "Merge Stage 2 (tooling)")
        new_main = g("rev-parse", "HEAD")
        L_git = lambda *a, cwd=None: g(*a)
        L_out = lambda *a, cwd=None: g(*a)
        g("checkout", "-q", "--detach", new_main)
        g("merge", "-q", "--no-ff", "-m", "Stage 1: merged", "stage-1")
        assert records_carried(d, old_tip, old_main, new_main, L_git, L_out) is True
        assert open(os.path.join(d, "bench/r.json")).read() == "made\n" and open(os.path.join(d, "tools/x.py")).read() == "2\n"
        assert "carried from" in g("log", "-1", "--format=%s")
        # main changed the records' own file: not carried
        g("checkout", "-q", "main")
        open(os.path.join(d, "bench/r.json"), "w").write("main's\n")
        g("commit", "-q", "-am", "Merge Stage 3 (records)")
        assert records_carried(d, old_tip, old_main, g("rev-parse", "HEAD"), L_git, L_out) is False
        # no commit of its own after its merges: not carried
        merged = g("rev-parse", f"{old_tip}^")
        assert records_carried(d, merged, old_main, new_main, L_git, L_out) is False


def self_test_904():
    """(Stage 904) A lone branch made again for records CI failed on, whose records come out the same: out, no CI."""
    import contextlib
    import io
    e = {"branch": "stage-780", "tip": "f" * 40, "stage": 780}
    saved = {k: globals()[k] for k in ("merged_train", "points_once", "shares_applied")}
    pushed = []
    try:
        globals()["merged_train"] = lambda es, m, sc, pe, run=None, hold=None: ("T", [(e, "c")], [], [], [])
        globals()["shares_applied"] = lambda sc, tip, apply=None: tip
        MOVED_ALONE[moved_key([e])] = ["torricelli"]
        with contextlib.redirect_stdout(io.StringIO()):
            globals()["points_once"] = lambda *a, **k: ("T", [])  # (held: nothing made)
            tip, carried, left = make_train([e], "M", "s", early=lambda t, c: pushed.append(t))
            assert tip == "T" and carried == [] and left[0][:2] == (e, "records") and "pace or time" in left[0][2][0]
            assert not pushed, "no early run"
            globals()["points_once"] = lambda *a, **k: ("T2", [])  # (made again: a new tip goes to CI)
            tip, carried, left = make_train([e], "M", "s", early=lambda t, c: pushed.append(t))
            assert tip == "T2" and carried and not left
            MOVED_ALONE.clear()
            globals()["points_once"] = lambda *a, **k: ("T", [])
            tip, carried, left = make_train([e], "M", "s", early=lambda t, c: pushed.append(t))
            assert carried and pushed == ["T"], "not made again for records: as before"
    finally:
        MOVED_ALONE.clear()
        globals().update(saved)


def self_test_887():
    """(Stage 887) A passed train's set, kept when main moved, is its lane's next train once, where all still queued."""
    import contextlib
    import io
    import tempfile
    with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
        path = os.path.join(d, "train.proven.json")
        q = [{"branch": b} for b in ("stage-739", "stage-665", "stage-683", "stage-766", "stage-741")]
        assert proven_taken("game", q, path) is q, "none kept: as the queue gives"
        proven_kept("game", ["stage-665", "stage-683"], path)
        assert [e["branch"] for e in proven_taken("game-2", q, path)] == [e["branch"] for e in q], "another lane's"
        assert [e["branch"] for e in proven_taken("game", q, path)] == ["stage-665", "stage-683"]
        assert proven_taken("game", q, path) is q, "used once"
        proven_kept("game", ["stage-665", "stage-800"], path)
        assert proven_taken("game", q, path) is q and proven_taken("game", q, path) is q, "one gone: forgotten"


def self_test_814():
    """(Stage 814) The records a change names, and the line."""
    pace = {"a": '{"experiments": {"alum": {"x": 1}, "ksp": {"x": 2}}}', "b": '{"experiments": {"alum": {"x": 3}, "ksp": {"x": 2}}}'}
    show = lambda rev, path: pace[rev]
    assert record_ids(["bench/verify/solubility.points.jsonl", "data/pace.json", "tools/x.py"], "a", "b", show) == {"alum", "solubility"}
    assert record_ids(["bench/sessions/other.jsonl"], "a", "b", show) is None, "a session's record not named: in full"
    assert record_ids(["bench/smooth/alum.json", "bench/carry/carried_gpu.json", "bench/o4/screenshots.json",
                       "bench/sessions/demo.results.txt", "bench/sessions/demo.readings.jsonl"], "a", "b", show) == set(), \
        "(Stage 826) no test checks them at either tier"
    got = record_ids(["bench/sessions/demo.jsonl", "bench/sessions/pressure.jsonl", "bench/carry/carried.json",
                      "data/pace.json"], "a", "b", show)
    line = must_line(got)
    assert line == ("Gate-Must: ^(verify_golden\\.|pace_)(alum)(\\.|$)|^(carry_record|carry_record_over)$|"
                    "^(pressure_session|chem_tool_tables_in_play|chemsim_run)$|^lab_tests\\.(demo_record|table_set)\\.|"
                    "^lab_tests\\.(record|table_set|tables)\\."), line
    rx = re.compile(line.split(": ", 1)[1])
    assert rx.search("lab_tests.demo_record.1") and rx.search("carry_record_over") and rx.search("pressure_session")
    assert not rx.search("carry_record_x") and not rx.search("lab_tests.ghost.1") and not rx.search("verify_golden.ksp.0")
    assert set(line.split(": ", 1)[1]) <= set("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.|()^$\\")
    assert record_ids(["tools/x.py"], "a", "b", show) == set()
    line = must_line({"solubility", "alum"})
    assert line == "Gate-Must: ^(verify_golden\\.|pace_)(alum|solubility)(\\.|$)", line
    rx = re.compile(line.split(": ", 1)[1])
    assert rx.search("verify_golden.alum.3") and rx.search("pace_alum") and rx.search("pace_solubility.1")
    assert not rx.search("verify_goldenalum") and not rx.search("verify_golden.alumx") and must_line(set()) == ""
    assert set(line.split(": ", 1)[1]) <= set("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.|()^$\\"), "Gate's characters"


def self_test_811():
    """(Stage 811) A tooling branch with no gate yet: landed on the scripts it reaches, run here, said "self-tested";
    one reaching a game binary, or not tooling, waits; one changing a record never lands alone."""
    saved = {k: globals()[k] for k in ("log", "outcome", "RECHECK")}
    out_saved, trees_saved, said, landed, ran = L.out, L.worktrees, [], [], []
    L.worktrees = lambda: ([], "/nonexistent")
    try:
        globals().update(log=said.append, outcome=lambda b, what, **k: None, RECHECK={})
        L.out = lambda *a, **k: "M" if a[:2] == ("rev-parse", L.MAIN) else ("B" if a[0] == "merge-base" else "")
        e = {"branch": "stage-9", "tip": "J"}
        running = lambda t: ("running", None, None, "")
        settle_ = lambda tip, main, carried, names, local, state, url, ref: (landed.append(tip), names)[1]
        make = lambda es: ("T", [(es[0], "T")])
        common = dict(gate=running, carry=lambda *a: (True, "apart"), make=make, settle_=settle_,
                      recheck=lambda scratch, tip, scripts: (ran.append(list(scripts)), True)[1])
        DIRECT_SAID.clear()
        assert direct_land(e, "tools", own_of=lambda t: ["tools/x.py", "docs/a.md"], reach=lambda *a: (["x_self_test"], []), **common)
        assert landed == ["T"] and ran == [["x_self_test"]] and any("self-tested (tooling)" in x for x in said), said
        DIRECT_SAID.clear()
        assert not direct_land(e, "tools", own_of=lambda t: ["tools/x.py"], reach=lambda *a: (["a"], ["lab_tests.x"]), **common)
        assert any("reaches the game's binaries" in x for x in said), said
        DIRECT_SAID.clear()
        assert not direct_land(e, "tools", own_of=lambda t: ["native/CMakeLists.txt", "tools/x.py"], **common), "not tooling"
        assert not self_testable([".github/workflows/gate.yml"]) and not self_testable(["tools/gate_cache.py", "docs/a.md"])
        assert self_testable(["tools/train.py", ".github/CODEOWNERS"]), "(Stage 816) the gate's own files alone wait"
        assert not direct_land(e, "game", own_of=lambda t: ["docs/a.md"], **common), "a game lane's: its real gate"
        passed = lambda t: ("passed", "J", "u", "")
        assert not direct_land(e, "game", **dict(common, gate=passed), own_of=lambda t: ["native/x.cpp", "bench/verify/alum.points.jsonl"])
        assert any("changes records" in x for x in said), said
        assert records_changed(["data/pace.json", "data/sources.json", "bench/sessions/a.jsonl"]) == ["bench/sessions/a.jsonl", "data/pace.json"]
    finally:
        L.out, L.worktrees = out_saved, trees_saved
        DIRECT_SAID.clear()
        globals().update(saved)


def self_test_771():
    """(Stage 771) A branch its own gate passed lands alone where the verdict holds; else it waits for a train."""
    saved = {k: globals()[k] for k in ("log", "outcome")}
    out_saved, trees_saved = L.out, L.worktrees
    L.worktrees = lambda: ([], "/nonexistent")
    told, landed = [], []
    try:
        globals().update(log=lambda *a, **k: None, outcome=lambda b, what, **k: told.append((b, what)))
        files = {("B", "M"): ["tools/x.py"], ("J", "T"): ["tools/x.py", "GAME_SPEC.md"], ("B", "MM"): ["tools/x.py"]}

        def out(*a, **k):
            if a[:2] == ("rev-parse", L.MAIN):
                return "M"
            if a[0] == "merge-base":
                return "B"
            if a[0] == "diff":
                x, y = a[2].split("..")
                return "\n".join(files.get((x, y.lstrip(".")), []))
            return ""
        L.out = out
        e = {"branch": "stage-9", "tip": "J"}
        passed = lambda tip: ("passed", "J", "https://x/runs/1", "")
        settle_ = lambda tip, main, carried, names, local, state, url, ref: (landed.append((tip, main, ref)), names)[1]
        make = lambda es: ("T", [(es[0], "T")])
        assert direct_land(e, "tools", gate=passed, carry=lambda *a: (True, "apart"), make=make, settle_=settle_)
        assert landed == [("T", "M", TRAIN_REF + "-tools-3")], landed
        assert not direct_land(e, "tools", gate=lambda t: ("running", None, None, ""), carry=lambda *a: (True, ""), make=make, settle_=settle_)
        assert not direct_land(e, "tools", gate=lambda t: ("failed", "J", "u", "x"), carry=lambda *a: (True, ""), make=make, settle_=settle_)
        assert not direct_land(e, "game", gate=passed, carry=lambda *a: (False, "an entry both reach"), make=make, settle_=settle_)
        DIRECT_SAID.clear()
        RECHECK["J"] = ["a_self_test"]
        assert not direct_land(e, "tools", gate=passed, carry=lambda *a: (True, ""), make=make, settle_=settle_,
                               recheck=lambda scratch, tip, names: False), "a script that fails here: by a train"
        files[("J", "T")] = ["tools/x.py", "data/shares.json", "bench/verify/shares_pending.txt"]
        DIRECT_SAID.clear()
        RECHECK.pop("J", None)
        assert direct_land(e, "tools", gate=passed, carry=lambda *a: (True, ""), make=make, settle_=settle_), \
            "(Stage 819) the shares' follow-up is the train's own: lands"
        files[("J", "T")] = ["tools/x.py", "native/game/src/y.cpp"]
        DIRECT_SAID.clear()
        assert not direct_land(e, "tools", gate=passed, carry=lambda *a: (True, ""), make=make, settle_=settle_), "a stray file"
        assert len(landed) == 2 and ("stage-9", "queued") in told
        assert not direct_land(e, "tools", gate=passed, carry=lambda *a: 1 / 0, make=make, settle_=settle_), \
            "told on this main already: not tried again"
        assert not CLAIMED, CLAIMED
        assert direct_lane("game") == "game-3" and scratch_dir(0, "game-3").endswith("train-3")
    finally:
        L.out, L.worktrees = out_saved, trees_saved
        globals().update(saved)


def self_test_794():
    """(Stage 794) A branch held for a stage below that left the queue is said so, loudly, with what to do."""
    saved = {k: globals()[k] for k in ("by_below", "stages_in", "queued_stages", "log", "outcome", "LAND_BELOW")}
    out_saved = L.out
    said, told = [], []
    try:
        e = {"branch": "stage-9", "tip": "t9", "stage": 9}
        globals().update(by_below=lambda board, landed, aboard=(): ([], [(e, ["7", "8"])]), stages_in=lambda *a: set(),
                         queued_stages=lambda: {"8", "9"}, log=said.append, LAND_BELOW="1",
                         outcome=lambda b, what, **k: told.append(k.get("train_hint", "")))
        L.out = lambda *a, **k: "m"
        BELOW_SAID.pop("stage-9", None)
        assert hold_stacked([e]) == []
        assert said and said[-1].startswith("!! stage-9") and "Stage 7 not queued" in said[-1], said
        assert "out of the queue" in told[-1], told
        globals()["queued_stages"] = lambda: {"7", "8", "9"}
        hold_stacked([e])
        assert not said[-1].startswith("!!") and "held until they do" in said[-1], said
        n = len(said)
        hold_stacked([e])
        assert len(said) == n, "said once a tip and state"
    finally:
        L.out = out_saved
        globals().update(saved)
        BELOW_SAID.pop("stage-9", None)


def self_test_796():
    """(Stage 796) Bases queued behind the branch made on them take its place and priority."""
    q = [{"branch": f"stage-{n}", "stage": n, "priority": p} for n, p in ((1, None), (4, 1), (2, None), (3, None), (5, None))]
    deps = {"stage-4": {"2", "3"}, "stage-3": {"5"}}
    rank = inherited(q, under=lambda e: deps.get(e["branch"], set()))
    order = [e["branch"] for e in sorted(q, key=lambda e: rank[e["branch"]])]
    assert order == ["stage-5", "stage-2", "stage-3", "stage-4", "stage-1"], order
    assert inherited(q, under=lambda e: set())["stage-2"] == (0, 2.0)


def self_test_1927_beside():
    """(Stage 1927) 1919 beside 74e1b827c: a tooling branch waits for the game train whose file it changes; a passed game train lands over a tool both
    changed where the scripts that read it pass on the merge, and is made again where a test of the game reads it."""
    global log
    live, said = log, []
    log = said.append
    try:
        files = {"t": ["tools/train.py", "docs/x.md", "CHANGELOG.md"], "d": ["docs/x.md", "CHANGELOG.md"], "w": [".github/workflows/gate.yml"], "g": ["native/game/src/lab.cpp", "tools/train.py", "docs/x.md", ".github/workflows/gate.yml"]}
        e = lambda b: {"branch": b, "tip": f"{b}-1927"}
        go = lambda *bs: [x["branch"] for x, _ in not_voiding([(e(b), "tools") for b in bs], [e("g")], "M", files_of=lambda x: files[x["branch"]])]
        assert go("t", "d", "w") == ["d"] and "both change tools/train.py" in said[0] and len(said) == 2, said
        assert go("t") == [] and len(said) == 2, "said once"
        assert [x["branch"] for x, _ in not_voiding([(e("t"), "tools")], [], "M")] == ["t"], "no game train gates: at once"
    finally:
        log = live
        for b in "tdw":
            VOID_SAID.pop(b, None)
    ch = lambda a, b: {"T": ["native/game/src/lab.cpp", "tools/train.py"], "N": ["tools/train.py", "tools/inbox.py"], "W": ["tools/train.py", "tools/x.sh"]}[b]
    carry = lambda gated, new="N", lane="tools", own="T": carried_over("game", own, "M", new, ch, lambda a, b: lane, gated_of=lambda tip, o, m: gated, same_of=lambda *a: False, reached_of=lambda o, m: None)
    RECHECK.pop("T", None)
    held, why = carry((["train_self_test"], []))
    assert held and RECHECK.pop("T") == ["train_self_test"] and "run again here" in why, (held, why)
    for gated, lane, what in (((["train_self_test"], ["lab_tests.x"]), "tools", "a test of the game reads it"), (None, "tools", "not listed"), ((["train_self_test"], []), "game", "the game lane moved main")):
        held, why = carry(gated, lane=lane)
        assert not held and "T" not in RECHECK, (what, held, why)


def self_test_1927():
    """(Stage 1927) No gate asked while a train's job waits for a runner, GIVE_WAY_S at most over conductors, priority 1 at once."""
    import tempfile
    saved, was = dict(OWN_GATE_ASKED), set(GIVING_WAY)
    try:
        OWN_GATE_ASKED.clear()
        with tempfile.TemporaryDirectory() as d:
            path, on_disk, asked, want = os.path.join(d, "held.json"), os.path.join(d, "asked.json"), [], [3]
            none = lambda t: (None, None, None, None)
            fake = lambda b, tip: (asked.append(b), True)[1]
            way = lambda b, t, n: gives_way(b, t, n, lambda n: want[0], lambda b: b == "first", path, on_disk)
            go = lambda b, tip, at: capped_ask(b, tip, none, fake, at, {tip}, way)
            assert go("a", "A", 1000.0) == CAPPED and not asked and "A" in GIVING_WAY and "A" in CAPPED_NOW, asked
            assert go("first", "F", 1000.0) is True and asked == ["first"], "priority 1 waits for no train"
            want[0] = 0
            assert go("b", "B", 1000.0) is True and asked == ["first", "b"], "no train waits: at once"
            want[0] = 3
            GIVING_WAY.clear()  # (a new conductor: what is on disk stands)
            assert go("a", "A", 1000.0 + GIVE_WAY_S - 1) == CAPPED and asked == ["first", "b"], asked
            assert go("a", "A", 1000.0 + GIVE_WAY_S) is True and asked == ["first", "b", "a"] and "A" not in GIVING_WAY, "it has an end"
            asked_kept("C", 1000.0, on_disk)
            assert go("c", "C", 1001.0) is True, "asked by another conductor: not said to be held"
    finally:
        OWN_GATE_ASKED.clear()
        OWN_GATE_ASKED.update(saved)
        GIVING_WAY.clear()
        GIVING_WAY.update(was)


def self_test_807():
    """(Stage 807) The gates capped: none asked past GATES_MOST in flight, the capped entry held; ask_waiting asks only
    the first GATES_AHEAD by priority."""
    saved = dict(OWN_GATE_ASKED), globals()["GATES_MOST"], globals()["GATES_AHEAD"]
    try:
        OWN_GATE_ASKED.clear()
        globals()["GATES_MOST"], globals()["GATES_AHEAD"] = 2, 2
        asked = []
        running = lambda t: ("running", None, None, None) if t in OWN_GATE_ASKED else (None, None, None, None)
        fake_ask = lambda b, tip: (asked.append(b), OWN_GATE_ASKED.__setitem__(tip, time.time()), True)[2]
        tips = {"A", "B", "C", "T1", "T2", "T3"}
        assert capped_ask("a", "A", running, fake_ask, tips=tips) is True and capped_ask("b", "B", running, fake_ask, tips=tips) is True
        assert capped_ask("c", "C", running, fake_ask, tips=tips) == CAPPED and asked == ["a", "b"], asked
        q = [{"branch": f"stage-{n}", "stage": n, "tip": f"T{n}", "at": time.time() + n} for n in (1, 2, 3)]
        board, held, out = boarding(q, gate=running, asker=lambda b, tip: capped_ask(b, tip, running, fake_ask, tips=tips))
        assert not board and len(held) == 3 and asked == ["a", "b"], (board, held, asked)
        # (Stage 1325) a's branch is out of the queue, or queued at a newer tip: its gate, running still, counts no more
        assert "C" in CAPPED_NOW and capped_ask("c", "C", running, fake_ask, tips=tips - {"A"}) is True, asked
        assert asked == ["a", "b", "c"] and "C" not in CAPPED_NOW and gates_in_flight(running, tips={"B"}) == ["B"], asked
        OWN_GATE_ASKED.clear()
        asked.clear()
        q[2]["priority"] = 1
        globals()["GATES_MOST"] = 9
        ask_waiting(q, gate=running, asker=fake_ask)
        assert asked == ["stage-3", "stage-1"], asked
    finally:
        OWN_GATE_ASKED.clear()
        OWN_GATE_ASKED.update(saved[0])
        globals()["GATES_MOST"], globals()["GATES_AHEAD"] = saved[1], saved[2]


def self_test_743():
    """(Stage 743) A second lane of each kind: its refs and scratch apart; one branch alone beside its first lane's
    train, never while that lane is free; a branch one lane's at a time."""
    import contextlib
    import io
    import tempfile
    assert LANES == ("game", "tools", "game-2", "tools-2"), LANES
    for w in LANES:
        for n in (0, 1):  # (Stage 1347: a second lane's stacked one too)
            assert lane_of_ref(train_ref(n, w)) == (w, n), (w, n, train_ref(n, w))
    assert [train_ref(0, w) for w in LANES] == [TRAIN_REF, TRAIN_REF + "-tools", TRAIN_REF + "-2", TRAIN_REF + "-tools-2"]
    assert train_ref(1, "tools") == TRAIN_REF + "-tools2" and lane_of_ref(TRAIN_REF + "2") == ("game", 1)
    assert tooling_scratch(scratch_dir(0, "tools-2")) and not tooling_scratch(scratch_dir(0, "game-2"))
    assert len({scratch_dir(0, w) for w in LANES}) == 4 and kind_of("tools-2") == "tools"
    assert carried_over("game-2", "T", "M", "V", lambda a, b: ["GAME_SPEC.md"] if b == "V" else ["x.cpp"])[0]
    assert claim("game", ["a", "b"]) == ["a", "b"] and claim("game-2", ["b", "c"]) == ["c"] and claimed_elsewhere("game") == {"c"}
    unclaim("game"), unclaim("game-2")
    assert not CLAIMED
    with tempfile.TemporaryDirectory() as d:
        saved = {k: globals()[k] for k in ("conduct_once", "tools_print", "STOP_RETRY_S", "LAND_OWN_GATE", "main_now",
                                           "apart_from", "DIRECT", "GAME_LANES")}
        saved_dir = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        try:
            # (Stage 862) main and what is apart given: a runner's shallow checkout has no main (main_now ""), and the
            # second lane then takes its oldest alone; 848's check passed on the Mac and failed on every runner
            globals().update(main_now=lambda: "M", apart_from=lambda entries, theirs, main: entries, DIRECT="0", GAME_LANES=2)
            with Queue() as q:
                q.items = [{"branch": f"stage-{n}", "tip": "x", "at": n, "stage": n} for n in (501, 502, 503)]
            order, running, second = [], [], threading.Event()

            def once(entries, which="game"):
                names = [e["branch"] for e in entries]
                assert which not in running
                running.append(which)
                order.append((which, names))
                if which == "game" and len(order) == 1:  # (the first train: two more queued meanwhile, one rides beside)
                    with Queue() as q:
                        q.items += [{"branch": f"stage-{n}", "tip": "x", "at": n, "stage": n} for n in (504, 505)]
                    second.wait(5)
                    time.sleep(0.05)
                if which == "game-2":
                    second.set()
                with Queue() as q:
                    q.items = dequeued(q.items, set(names))
                running.remove(which)
                return names
            globals().update(conduct_once=once, tools_print=lambda root=None: {}, STOP_RETRY_S=0, LAND_OWN_GATE="0")
            with contextlib.redirect_stdout(io.StringIO()):
                assert conduct(poll_s=0.01, lane_of=lambda e: "game") == 0
            # the first lane free: all three its train's; then (Stage 848) stage-504 and stage-505 beside it, one train
            assert order[0] == ("game", ["stage-501", "stage-502", "stage-503"]), order
            assert order[1] == ("game-2", ["stage-504", "stage-505"]) and len(order) == 2, order
            assert all(lane_elsewhere(w) is None for w in LANES) and not CLAIMED
        finally:
            globals().update(saved)
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR")
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


def self_test_371():
    """(Stage 371) Priorities: the highest queued alone, in the queue's order; a branch queued again keeps its
    priority unless it gives one; set after queueing; a train under way's branches not counted."""
    q = [{"branch": "stage-1"}, {"branch": "stage-2", "priority": 1}, {"branch": "stage-3"}, {"branch": "stage-4", "priority": 1}]
    assert [e["branch"] for e in lane(q)] == ["stage-2", "stage-4"]
    assert [e["branch"] for e in lane([q[0], q[2]])] == ["stage-1", "stage-3"] and lane([]) == []
    assert [e["branch"] for e in lane([{"branch": "a", "priority": "x"}, {"branch": "b", "priority": -1}])] == ["a"]
    items = enqueued([], {"branch": "stage-5", "tip": "a", "at": 1, "priority": None})
    assert "priority" not in items[0]
    items = enqueued(items, {"branch": "stage-5", "tip": "b", "at": 2, "priority": 2})
    items = enqueued(items, {"branch": "stage-5", "tip": "c", "at": 3, "priority": None})
    assert items == [{"branch": "stage-5", "tip": "c", "at": 1, "priority": 2}], items
    items = enqueued(items, {"branch": "stage-5", "tip": "d", "at": 4, "priority": 0})
    assert items[0]["priority"] == 0
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        saved_dir = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        try:
            with Queue() as qq:
                qq.items = [{"branch": "stage-1", "tip": "a"}, {"branch": "stage-2", "tip": "b"}, {"branch": "stage-3", "tip": "c"}]
            assert prioritised("stage-3", "2") == 3 and prioritised("stage-9", 1) is None
            assert [e["branch"] for e in newer_entries({"stage-1"})] == ["stage-3"]
            assert [e["branch"] for e in newer_entries({"stage-3"})] == ["stage-1", "stage-2"]
            assert main(["priority", "stage-2", "2"]) == 0 and main(["priority", "stage-2", "x"]) == 2
            assert [e["branch"] for e in newer_entries(set())] == ["stage-2", "stage-3"]
        finally:
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


def self_test_355():
    """(Stage 355) A train whose branch moved on its remote while the train ran: main and the other branches land,
    the moved one is left out of the push; a branch queued again at a newer tip stays queued (on a scratch remote)."""
    import tempfile
    # the pure rules first
    e1, e2 = {"branch": "stage-1", "tip": "a1"}, {"branch": "stage-2", "tip": "b1"}
    carried = [(e1, "m1"), (e2, "m2")]
    assert held_back(carried, {"stage-1": "a1", "stage-2": "b1"}, lambda a, c: False) == []
    assert held_back(carried, {"stage-1": "a1", "stage-2": "b2"}, lambda a, c: False) == ["stage-2"]
    assert held_back(carried, {"stage-1": "a1", "stage-2": "b2"}, lambda a, c: (a, c) == ("b2", "m2")) == []  # (in its merge)
    assert held_back(carried, {"stage-1": "a1"}, lambda a, c: False) == []  # (not on the remote: pushed new)
    assert queued_again([{"branch": "stage-1", "tip": "a1"}, {"branch": "stage-2", "tip": "b2"}], carried) == {"stage-2": "b2"}
    assert queued_again([{"branch": "stage-1", "tip": "a1"}], carried) == {}
    # then on a scratch remote: stage-2 pushed again after the train took it
    saved = (L.git, L.out, L.worktrees, L.advance, L.MAIN)
    with tempfile.TemporaryDirectory() as d:
        bare, work = os.path.join(d, "remote.git"), os.path.join(d, "work")
        run = lambda *a, cwd=work: subprocess.run(["git", *a], cwd=cwd, check=True, capture_output=True, text=True).stdout.strip()
        subprocess.run(["git", "init", "-q", "--bare", "-b", "main", bare], check=True)
        subprocess.run(["git", "clone", "-q", bare, work], check=True, capture_output=True)
        run("config", "user.email", "t@t")
        run("config", "user.name", "t")
        commit = lambda name: (open(os.path.join(work, name), "w").write(name), run("add", name), run("commit", "-qm", name), run("rev-parse", "HEAD"))[-1]
        run("checkout", "-qb", "main")
        main_tip = commit("base")
        run("push", "-q", "origin", "main")
        tips = {}
        for b in ("stage-1", "stage-2"):
            run("checkout", "-qb", b, main_tip)
            tips[b] = commit(b)
            run("push", "-q", "origin", b)
        # the train: main with both merged, each branch's merge
        run("checkout", "-q", "main")
        run("merge", "-q", "--no-ff", "-m", "m1", "stage-1")
        m1 = run("rev-parse", "HEAD")
        run("merge", "-q", "--no-ff", "-m", "m2", "stage-2")
        tip = run("rev-parse", "HEAD")
        run("reset", "-q", "--hard", main_tip)
        # while it ran, stage-2 moved on its remote
        run("checkout", "-q", "stage-2")
        newer = commit("stage-2-more")
        run("push", "-q", "origin", "stage-2")
        run("checkout", "-q", "main")
        try:
            L.git = lambda *a, cwd=None, check=True, env=None: saved[0](*a, cwd=work, check=check, env=env)
            L.out = lambda *a, cwd=None: saved[1](*a, cwd=work)
            L.worktrees = lambda: ({}, work)
            L.advance = lambda b, new, old, trees=None, cwd=None: "ref"
            L.MAIN = "main"
            global DRY
            dry = DRY
            DRY = False
            held = []
            err = land_train(tip, main_tip, [({"branch": "stage-1", "tip": tips["stage-1"]}, m1),
                                             ({"branch": "stage-2", "tip": tips["stage-2"]}, tip)], {}, "land/train", held)
            DRY = dry
            assert err == "", err
            assert held == ["stage-2"], held
            remote = lambda r: subprocess.run(["git", "rev-parse", r], cwd=bare, check=True, capture_output=True, text=True).stdout.strip()
            assert remote("main") == tip, "main landed"
            assert remote("stage-1") == m1, "stage-1 at its merge"
            assert remote("stage-2") == newer, "stage-2 left as its session pushed it"
            assert run("rev-parse", "main") == tip, "the main checkout brought to the train"
        finally:
            L.git, L.out, L.worktrees, L.advance, L.MAIN = saved


def self_test_367():
    """(Stage 367) A train's points checked once on its tip: every merge in doubt, one build and each id's parts once;
    one that does not hold made again in one commit after the last merge; one beyond its resolution, the train made
    again with them at each merge, the branch that moved it left out; none in doubt, nothing built. The records its
    merges marked made again once, with the points, on the same build."""
    import tempfile
    names = ("GIT_AUTHOR_NAME", "GIT_AUTHOR_EMAIL", "GIT_COMMITTER_NAME", "GIT_COMMITTER_EMAIL")
    saved_env, saved_log, saved_out = {k: os.environ.get(k) for k in names}, globals()["log"], L.out
    said = []
    os.environ.update({k: ("t@t" if "EMAIL" in k else "t") for k in names})
    globals()["log"] = said.append
    saved_reuse = globals()["RECORDS_REUSE"]
    globals()["RECORDS_REUSE"] = "0"  # (Stage 461) the cases below each make their records ((f): kept and reused)
    try:
        with tempfile.TemporaryDirectory() as d:
            g = lambda *a: subprocess.run(["git", *a], cwd=d, check=True, capture_output=True, text=True).stdout.strip()

            def put(path, text):
                os.makedirs(os.path.dirname(os.path.join(d, path)), exist_ok=True)
                open(os.path.join(d, path), "w").write(text)
                g("add", path)
            g("init", "-q", "-b", "m")
            put("tools/setup_git.sh", "#!/bin/sh\n")
            os.chmod(os.path.join(d, "tools", "setup_git.sh"), 0o755)
            g("add", "tools/setup_git.sh")
            put("CHANGELOG.md", "# h\n"); put("GAME_SPEC.md", "# s\n\nVersion 0.1.0\n")
            put("bench/verify/parts.json", '{"alum": 4, "ksp": 2, "one": 1}')
            put("bench/verify/alum.points.jsonl", "a\n"); put("bench/verify/ksp.points.jsonl", "k\n")
            put("data/tables.json", "1"); put("data/experiments.json", '{"experiments": [{"id": "ksp"}, {"id": "dry"}]}')
            g("commit", "-qm", "base")
            base = g("rev-parse", "HEAD")

            def branches(where):
                """stage-1..3 from base, each changing WHERE (data: the lab; docs: not), and main moved the same way."""
                out = []
                for k in (1, 2, 3):
                    g("checkout", "-q", "-B", f"stage-{k}", base)
                    put(f"{where}/b{k}.json", str(k)); g("commit", "-qm", f"Stage {k}: b{k}")
                    out.append({"branch": f"stage-{k}", "stage": k, "tip": g("rev-parse", "HEAD")})
                g("checkout", "-q", "-B", "m", base)
                put(f"{where}/main.json", "2"); g("commit", "-qm", "main moved")
                return out, g("rev-parse", "HEAD")

            def fakes(stale=(), beyond=lambda cwd: False, kept=False):
                """RUN and HOLD: STALE's parts do not hold; BEYOND(cwd): the record moves beyond its resolution
                ((Stage 597) KEPT: said as chem_tool says it, and made with --approved)."""
                calls = []

                def run(argv, cwd):
                    calls.append(" ".join(os.path.basename(a) if a.startswith(d) or a == sys.executable else a for a in argv))
                    if argv[1:2] == ["verify"]:
                        if beyond(cwd) and not (kept and "--approved" in argv):
                            return 1, ("MOVED      alum: its yield 61.2 g (kept 60.1 g)\n"
                                       "           (kept: --approved, only after the user approved the change)\n"
                                       if kept else "MOVED")
                        for i in argv[2:argv.index("--record")] if "--record" in argv else ():
                            open(os.path.join(cwd, "bench", "verify", f"{i}.points.jsonl"), "w").write(i + " again\n")
                    return 0, ""

                def hold(scratch, i, n, tool):
                    calls.append(f"hold {i} {n}")
                    return [f"{i} part 0"] if i in stale or beyond(scratch) and i == "alum" else []
                return run, hold, calls
            subjects = lambda tip, main_tip: L.git("log", "--first-parent", "--format=%s", f"{main_tip}..{tip}", cwd=d).stdout.split("\n")[:-1]
            # (a) every merge in doubt, every part holds: one build, each id's parts once, no commit after the last merge
            entries, main_tip = branches("data")
            run, hold, calls = fakes()
            early = lambda tip, carried: calls.append(f"early {tip} {len(carried)}")
            tip, carried, left = make_train(entries, main_tip, d, run=run, hold=hold, early=early)
            assert [e["branch"] for e, _ in carried] == ["stage-1", "stage-2", "stage-3"] and not left, (carried, left)
            # ((Stage 397) the merged tip given to EARLY before its points' check: held, the tip it gave)
            assert calls == [f"early {tip} 3", "make -s core", "hold alum 4", "hold ksp 2"], calls
            assert subjects(tip, main_tip)[0].startswith("Merge Stage 3:"), subjects(tip, main_tip)
            assert sum("points in doubt" in x for x in said) == 3, said
            # (Stage 1938) at the commit tier those in doubt are named on the tip, though no branch changed a record: no limit leaves them out
            tier_was = {k: globals()[k] for k in ("commit_tier_read", "must_read", "own_passed", "changed")}
            try:
                globals().update(commit_tier_read=lambda m: True, must_read=lambda m: True, own_passed=lambda e: True, changed=lambda *a, **k: ["data/a.json"])
                run, hold, _ = fakes()
                at, _, _ = make_train(entries, main_tip, d, run=run, hold=hold)
                message = L.git("log", "-1", "--format=%B", at, cwd=d).stdout
                assert "\n" + must_line({"alum", "ksp"}) + "\n" in message and COMMIT_TIER_LINE in message, message
            finally:
                globals().update(tier_was)
            del said[3:]
            # (b) alum does not hold, within its resolution: made again once, one commit after the last merge
            run, hold, calls = fakes(stale=("alum",))
            early = lambda tip, carried: calls.append(f"early {tip} {len(carried)}")
            tip, carried, left = make_train(entries, main_tip, d, run=run, hold=hold, early=early)
            assert len(carried) == 3 and not left, (carried, left)
            # ((Stage 397) EARLY was given the merges' tip, the points' commit after it is the train's)
            assert calls.pop(0) == f"early {L.git('rev-parse', tip + '^', cwd=d).stdout.strip()} 3", calls
            assert calls == ["make -s core", "hold alum 4", "hold ksp 2", "chem_tool verify alum --record bench/verify",
                             f"{os.path.basename(sys.executable)} -I tools/check_pace.py --make-parts chem_tool alum"], calls
            got = subjects(tip, main_tip)
            assert got[0] == ("The train: alum's points and pace parts made again on the merged build (each record within its "
                              "readings' resolutions)") and got[1].startswith("Merge Stage 3:"), got
            assert L.git("show", f"{tip}:bench/verify/alum.points.jsonl", cwd=d).stdout == "alum again\n"
            # (b') (Stage 799) the last branch left out (its CHANGELOG refused): the points' commit on the train's own
            # tip, not on that branch's merge
            saved_versioned = globals()["versioned"]
            globals()["versioned"] = lambda scratch, n: (None, ["refused"]) if n == 3 else saved_versioned(scratch, n)
            try:
                run, hold, calls = fakes(stale=("alum",))
                tip3, carried3, left3 = make_train(entries, main_tip, d, run=run, hold=hold)
            finally:
                globals()["versioned"] = saved_versioned
            assert [(e["branch"], why) for e, why, _ in left3] == [("stage-3", "version")] and len(carried3) == 2, left3
            assert L.git("cat-file", "-e", f"{tip3}:data/b3.json", cwd=d, check=False).returncode != 0, "stage-3 rode unnamed"
            assert subjects(tip3, main_tip)[1].startswith("Merge Stage 2:"), subjects(tip3, main_tip)
            git_d = lambda *a: L.git(*a, cwd=d).stdout.strip()
            assert stowaways(tip3, main_tip, carried3, git_d) is None
            assert "rides it" in stowaways(tip3, main_tip, carried3[:1], git_d), "a merge of a branch not carried"
            g("checkout", "-q", "--detach", entries[2]["tip"]); g("merge", "-q", "--no-ff", "-m", "Stage 3: main merged", tip3)
            assert "rides it" in stowaways(g("rev-parse", "HEAD"), main_tip, carried3, git_d), "built on a branch's merge"
            assert ci.train_stages(reversed(got)) == [1, 2, 3]  # (the trailing commit is not a stage)
            L.out = lambda *a, cwd=None: saved_out(*a, cwd=d)
            heads = prefixes(main_tip, tip, carried)
            assert heads[-1] == tip and heads[1] == L.git("rev-parse", f"{tip}^1^1", cwd=d).stdout.strip(), heads
            L.out = saved_out
            # (c) beyond its resolution where stage-2's merge is in: the train made again with the points at each
            # merge, stage-2 left out with what moved, the others carried
            said.clear()
            run, hold, calls = fakes(beyond=lambda cwd: os.path.exists(os.path.join(cwd, "data", "b2.json")))
            tip, carried, left = make_train(entries, main_tip, d, run=run, hold=hold)
            assert [e["branch"] for e, _ in carried] == ["stage-1", "stage-3"], carried
            assert [(e["branch"], why) for e, why, _ in left] == [("stage-2", "records")] and "beyond" in left[0][2][0], left
            assert sum("made again with its points and records checked at each stage's merge" in x for x in said) == 1, said
            assert calls.count("make -s core") == 4, calls  # (once on the tip, then at each of the three merges)
            assert not any(x.startswith("The train:") for x in subjects(tip, main_tip))
            # (c') (Stage 597) the same move, said as chem_tool says it: made with --approved on the train's tip and
            # listed for the user by the train's branches; none left out
            import approvals
            run, hold, calls = fakes(beyond=lambda cwd: os.path.exists(os.path.join(cwd, "data", "b2.json")), kept=True)
            tip, carried, left = make_train(entries, main_tip, d, run=run, hold=hold)
            assert [e["branch"] for e, _ in carried] == ["stage-1", "stage-2", "stage-3"] and not left, (carried, left)
            assert "chem_tool verify alum --record bench/verify --approved" in calls, calls
            assert [e["who"] for _, _, e in approvals.pending()] == ["the train of stage-1, stage-2, stage-3"], \
                approvals.pending()
            approvals.done("all")
            # (LAND_POINTS_ONCE=0: at each merge, as before)
            run, hold, calls = fakes()
            make_train(entries, main_tip, d, per_entry=True, run=run, hold=hold,
                       early=lambda tip, carried: calls.append("early"))
            assert calls.count("make -s core") == 3 and "early" not in calls, calls
            # (d) none in doubt (the lab untouched): nothing built, nothing checked
            entries, main_tip = branches("docs")
            run, hold, calls = fakes()
            tip, carried, left = make_train(entries, main_tip, d, run=run, hold=hold)
            assert len(carried) == 3 and not left and calls == [], calls
            # (e) the records two merges marked, with a point in doubt: one build, the records made once (sides: main's
            # tip and each carried branch's), the point checked; one commit for both. A branch not carried: not made.
            g("checkout", "-q", "--detach", tip)
            run, hold, calls = fakes(stale=("alum",))
            e1, e2, e9 = carried[0][0], carried[1][0], {"branch": "stage-9", "tip": base}

            def run_records(argv, cwd):
                if argv[1:2] == ["verify"] and "--record" in argv:
                    calls.append(" ".join(argv[1:]))
                    open(os.path.join(cwd, "bench", "verify", "ksp.jsonl"), "w").write("k2\n")
                    return 0, ""
                return run(argv, cwd)
            top, moved = points_once(d, main_tip, carried, [(e1, ["alum", "ksp"])], [(e1, ["ksp"]), (e2, ["ksp", "dry"]), (e9, ["one"])],
                                     run_records, hold)
            # (Stage 1082) each record its own run, side by side
            assert not moved and calls[0] == "make -s core" and {"verify ksp --record bench/verify",
                                                                  "verify dry --record bench/verify"} <= set(calls), calls
            assert "chem_tool verify ksp dry --times data/times.json" in calls and calls[4] == "hold alum 4", calls
            assert L.git("log", "-1", "--format=%s", top, cwd=d).stdout.startswith("The train: ksp, dry's records and alum's points"), top
            assert L.git("rev-parse", f"{top}^", cwd=d).stdout.strip() == tip
            # (Stage 503) the marked ones the build gives digest for digest: not made again, nor their points looked at,
            # and the tip stays (CI's run on it goes on)
            g("checkout", "-q", "--detach", tip)
            put("bench/verify/alum.jsonl", "r\n"); g("commit", "-qm", "alum's record"); tip_r = g("rev-parse", "HEAD")
            run, hold, calls = fakes(stale=("alum",))
            top, moved = points_once(d, tip_r, carried, [(e1, ["alum"])], [(e1, ["alum"])], run, hold,
                                     check=lambda s, i, n, tool: calls.append(f"check {i} {n}") or [0] * n)
            assert (top, moved) == (tip_r, []) and calls == ["make -s core", "check alum 4"], (calls, said[-2:])
            assert "digest for digest" in said[-2] and said[-1].endswith(": held"), said[-2:]
            # its build failed: nothing committed, said
            g("checkout", "-q", "--detach", tip)
            top, moved = points_once(d, main_tip, carried, [(e1, ["alum"])], [], lambda argv, cwd: (2, "no cmake"), hold)
            assert top == tip and L.build_failed(moved) and g("rev-parse", "HEAD") == tip, moved
            # (f) (Stage 461) the records made once, kept by what they are made from: the train made again on a main
            # moved by a tool's file takes them as they were made (nothing run): the same files, the same subject
            globals()["RECORDS_REUSE"] = "1"
            if os.path.exists(remade_path()):
                os.remove(remade_path())
            g("checkout", "-q", "--detach", tip)
            run, hold, calls = fakes(stale=("alum",))
            top, moved = points_once(d, main_tip, carried, [(e1, ["alum"])], [], run, hold)
            assert not moved and top != tip and calls[:2] == ["make -s core", "hold alum 4"], calls
            g("checkout", "-q", "--detach", tip)
            put("tools/other.py", "x"); put("docs/n.md", "n"); g("commit", "-qm", "main's tools")
            tip2 = g("rev-parse", "HEAD")
            run, hold, calls = fakes(stale=("alum",))
            top2, moved = points_once(d, main_tip, carried, [(e1, ["alum"])], [], run, hold)
            assert not moved and calls == [] and g("rev-parse", f"{top2}^") == tip2, (calls, said[-1])
            assert g("diff", top, top2, "--", "bench", "data") == "" and g("show", "-s", "--format=%B", top2) == g("show", "-s", "--format=%B", top)
            assert "taken as the train" in said[-1], said[-1]
            # one that held: held again, nothing run; a lab's file changed (or one of the records' own tools): made again
            g("checkout", "-q", "--detach", top2)
            run, hold, calls = fakes()
            assert points_once(d, main_tip, carried, [(e1, ["alum"])], [], run, hold) == (top2, []) and calls, calls
            put("docs/m.md", "m"); g("commit", "-qm", "docs"); tip3 = g("rev-parse", "HEAD")
            run, hold, calls = fakes()
            assert points_once(d, main_tip, carried, [(e1, ["alum"])], [], run, hold) == (tip3, []) and not calls, calls
            assert "held, as on the train" in said[-1], said[-1]
            for path in ("data/tables.json", "tools/check_pace.py"):
                g("checkout", "-q", "--detach", tip3)
                put(path, "changed"); g("commit", "-qm", path)
                run, hold, calls = fakes()
                points_once(d, main_tip, carried, [(e1, ["alum"])], [], run, hold)
                assert calls[:1] == ["make -s core"], (path, calls)
    finally:
        globals()["log"], L.out = saved_log, saved_out
        globals()["RECORDS_REUSE"] = saved_reuse
        for k, v in saved_env.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v


def self_test_358():
    """(Stage 358) The shader's budgets written again on a merged source and committed; a writer that fails said."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@t", GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@t")
        g = lambda *a: subprocess.run(["git", *a], cwd=d, env=env, check=True, capture_output=True, text=True).stdout.strip()
        g("init", "-q", "-b", "m")
        os.makedirs(os.path.join(d, "tools"))
        for f in ("shader_budget.json", "pass_budget.json"):
            open(os.path.join(d, "tools", f), "w").write("{}\n")
        open(os.path.join(d, "tools", "w.py"), "w").write(
            "import sys\nopen('tools/' + sys.argv[1], 'w').write('{\"merged\": 1}\\n')\n")
        open(os.path.join(d, "tools", "bad.py"), "w").write("import sys\nprint('no glslang'); sys.exit(3)\n")
        g("add", "-A"); g("commit", "-qm", "base")
        saved = {k: os.environ.get(k) for k in ("GIT_AUTHOR_NAME", "GIT_AUTHOR_EMAIL", "GIT_COMMITTER_NAME", "GIT_COMMITTER_EMAIL")}
        os.environ.update({k: env[k] for k in saved})
        try:
            writers = (("tools/w.py", "shader_budget.json"), ("tools/w.py", "pass_budget.json"))
            assert budgets_rewritten(d, 7, writers) == ""
            assert g("log", "-1", "--format=%s") == ("Stage 7: the files written from source (budgets, credits) written again "
                                                     "on the merged source")
            assert writers_of(["data/CREDITS.md"]) == (("tools/credits.py", "--write"),)
            assert writers_of(["tools/pass_budget.json", "data/CREDITS.md"]) == (("tools/pass_compile.py", "--write"),
                                                                                 ("tools/credits.py", "--write"))
            assert writers_of(["docs/roadmap/PUZZLE_PLACES.md"]) == (("tools/puzzle_places.py", "--write"),)  # (Stage 1919)
            assert writers_of(["tools/new.json"]) == BUDGET_WRITERS
            # (Stage 1097) the credits among them: written on the merged data and committed with the budgets
            open(os.path.join(d, "tools", "c.py"), "w").write(
                "import os\nos.makedirs('data', exist_ok=True)\nopen('data/CREDITS.md', 'w').write('# merged\\n')\n")
            assert budgets_rewritten(d, 8, writers + (("tools/c.py",),)) == ""
            assert g("show", "--format=", "--name-only", "HEAD").split() == ["data/CREDITS.md"], g("show", "--name-only", "HEAD")
            assert "merged" in open(os.path.join(d, "tools", "pass_budget.json")).read()
            assert budgets_rewritten(d, 7, writers) == "" and g("rev-list", "--count", "HEAD") == "3"  # (nothing new: no commit)
            why = budgets_rewritten(d, 7, (("tools/bad.py",),))
            assert "tools/bad.py --write failed" in why and "no glslang" in why, why
        finally:
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v


def self_test_348():
    """(Stage 348) A train's CI run's cost noted and logged; make land-status's lines of the last day's."""
    import contextlib
    import io
    import tempfile
    cost = {"run": 7, "sha": "a" * 40, "at": "2026-12-09T02:00:00Z", "conclusion": "success", "wall_min": 40.0,
            "waited_min": 12.0, "runner_min": 48.0, "by_kind": {"build": 18.0, "shard": 15.0},
            "shards": {"n": 2, "tests_min": 13.0, "median_min": 6.5, "max_min": 8.0, "slowest": 0, "setup_min": 1.0,
                       "waited_max_min": 10.0, "waited_min": 10.0}, "path": []}
    with tempfile.TemporaryDirectory() as d:
        saved_dir, saved_log = os.environ.get("LAND_STATE_DIR"), globals()["log"]
        os.environ["LAND_STATE_DIR"] = d
        said = []
        globals()["log"] = said.append
        try:
            assert note_cost("f" * 40, "(LAND_CI=0: the local fast tier alone)", cost_of=lambda r: 1 / 0) is None
            asked = []
            got = note_cost("f" * 40, "https://x/actions/runs/7", cost_of=lambda r: asked.append(r) or cost)
            assert got == cost and asked == ["7"] and "40 min, 12 of them waiting for runners" in said[-1], said
            assert note_cost("f" * 40, "https://x/actions/runs/8", cost_of=lambda r: 1 / 0) is None  # (never in the way)
            kept = [json.loads(l) for l in open(costs_path())]
            assert len(kept) == 1 and kept[0]["tip"] == "f" * 40 and kept[0]["run"] == 7, kept
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                show_queue(["--offline"])
            assert "CI: 1 trains: 40 min each" in out.getvalue() and "with  2 shards" in out.getvalue(), out.getvalue()
        finally:
            globals()["log"] = saved_log
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR")
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


def self_test_492():
    """(Stage 492) A merge whose only conflict is GAME_SPEC.md's Version line is settled to the train's line (its
    other edits kept); one with any other conflict is not."""
    assert version_hunks_settled("a\n<<<<<<< b\nVersion 0.489.0 (h).\n=======\nVersion 0.482.0 (h).\n>>>>>>> t\nc") == \
        "a\nVersion 0.482.0 (h).\nc"
    assert version_hunks_settled("<<<<<<< b\nVersion 0.2.0\n||||||| base\nVersion 0.1.0\n=======\nVersion 0.3.0\n"
                                 ">>>>>>> t") == "Version 0.3.0"
    assert version_hunks_settled("<<<<<<< b\nVersion 0.2.0\nmore\n=======\nVersion 0.3.0\n>>>>>>> t") is None
    assert version_hunks_settled("no conflict") is None
    import shutil
    import tempfile
    d = tempfile.mkdtemp()
    try:
        g = lambda *a: subprocess.run(["git", "-C", d, *a], capture_output=True, text=True)
        g("init", "-q", "-b", "main")
        g("config", "user.email", "t@t"); g("config", "user.name", "t")
        put = lambda text: open(os.path.join(d, "GAME_SPEC.md"), "w").write(text)
        put("# s\n\nVersion 0.1.0 (h).\n\n" + "x\n" * 20 + "end\n")
        g("add", "-A"); g("commit", "-qm", "base")
        g("checkout", "-qb", "train"); put("# s\n\nVersion 0.3.0 (h).\n\n" + "x\n" * 20 + "end\n")
        g("commit", "-qam", "train")
        g("checkout", "-q", "main"); g("checkout", "-qb", "branch")
        put("# s\n\nVersion 0.2.0 (h).\n\n" + "x\n" * 20 + "end, edited\n")
        g("commit", "-qam", "branch")
        # (Stage 1415) where git keeps the answers to conflicts (rerere), and the train is made again: each time the same
        os.makedirs(os.path.join(d, ".git", "rr-cache"))
        for again in range(3):
            g("checkout", "-q", "--detach", "branch")
            assert g(*MERGE, "--no-ff", "--no-edit", "-m", "m", "train").returncode != 0
            assert versions_settled(d), f"a Version line alone: not settled, time {again + 1}"
            assert g("commit", "-q", "--no-edit").returncode == 0
            got = open(os.path.join(d, "GAME_SPEC.md")).read()
            assert "Version 0.3.0" in got and "end, edited" in got and "<<<" not in got, got
        g("checkout", "-q", "main"); g("checkout", "-qb", "both")
        put("# s\n\nVersion 0.2.0 (h).\n\n" + "x\n" * 20 + "end, mine\n")
        g("commit", "-qam", "both")
        g("checkout", "-q", "train"); put("# s\n\nVersion 0.3.0 (h).\n\n" + "x\n" * 20 + "end, theirs\n")
        g("commit", "-qam", "train 2"); g("checkout", "-q", "both")
        assert g(*MERGE, "--no-ff", "--no-edit", "-m", "m", "train").returncode != 0
        assert not versions_settled(d), "another conflict beside the Version line: settled"
        g("merge", "--abort")
    finally:
        shutil.rmtree(d, ignore_errors=True)


def self_test_493():
    """(Stage 493) A train that failed on its build: the one branch whose merge changed the files its compiler errors
    name is the culprit; none named, or more than one branch (or none) changed them: halved (None)."""
    godot = ("gate (full) / godot\tUNKNOWN STEP\t2026-12-14T21:23:57Z ../core/src/world.cpp:825:28: error: no member "
             "named 'fabs' in namespace 'std'\n/home/runner/work/r/r/native/game/src/ui.cpp:12: fatal error: 'x.hpp' "
             "file not found\nwarning: unused\nsrc/a.cpp:3:1: warning: not an error\nld: error: undefined symbol: f")
    assert compile_errors(godot) == ["../core/src/world.cpp", "/home/runner/work/r/r/native/game/src/ui.cpp"], \
        compile_errors(godot)
    assert named("../core/src/world.cpp", "native/core/src/world.cpp")
    assert named("/home/runner/work/r/r/native/game/src/ui.cpp", "native/game/src/ui.cpp")
    assert not named("../core/src/world.cpp", "native/core/src/other_world.cpp")
    assert not named("../core/src/world.cpp", "native/game/src/world.cpp.bak")
    import tempfile
    saved = {n: globals()[n] for n in ("prefixes", "log")}
    said = []
    saved_dir = os.environ.get("LAND_STATE_DIR")
    with tempfile.TemporaryDirectory() as d:
        os.environ["LAND_STATE_DIR"] = d
        try:
            globals()["log"] = said.append
            globals()["prefixes"] = lambda main_tip, tip, carried: ["h1", "h2", "h3"]
            carried = [({"branch": f"stage-{i}", "stage": i}, "c") for i in (1, 2, 3)]
            built = {"only_tests": False, "why": ["gate (full) / godot: failure (Build)"]}
            changes = {("M", "h1"): ["native/game/src/lab.cpp"], ("h1", "h2"): ["native/core/src/world.cpp", "docs/x.md"],
                       ("h2", "h3"): ["tools/x.py"]}
            diff = lambda a, b: changes[(a, b)]
            url = "https://x/actions/runs/9/job/1"
            got = build_culprit("T", "M", carried, url, failures=lambda run: built,
                                logs=lambda run, why: {"gate (full) / godot": godot}, diff=diff)
            assert got and got[0]["branch"] == "stage-2" and got[1] == ["native/core/src/world.cpp"], got
            assert os.path.exists(got[2]) and "fabs" in open(got[2]).read()
            # a file two branches changed: the lines in error, by whose commits wrote them (git blame); not one: halved
            changes[("M", "h1")] = ["native/core/src/world.cpp"]
            blames = []
            got = build_culprit("T", "M", carried, url, failures=lambda run: built, logs=lambda run, why: {"g": godot},
                                diff=diff, blamed=lambda tip, m, heads, c, lines: blames.append(lines) or c[1][0])
            assert got and got[0]["branch"] == "stage-2" and blames == [[("native/core/src/world.cpp", 825)]], (got, blames)
            assert build_culprit("T", "M", carried, url, failures=lambda run: built,
                                 logs=lambda run, why: {"g": godot}, diff=diff, blamed=lambda *a: None) is None
            assert any("stage-1, stage-2: halved" in t for t in said), said
            # no compiler error naming a file (a link's error): halved
            assert build_culprit("T", "M", carried, url, failures=lambda run: built,
                                 logs=lambda run, why: {"g": "ld: error: undefined symbol: f"}, diff=diff) is None
            # failed on its entries alone: Stage 337's search, not this
            assert build_culprit("T", "M", carried, url, failures=lambda run: {"only_tests": True},
                                 logs=lambda run, why: 1 / 0, diff=diff) is None
            # build_logs: only the failed build and Godot jobs' logs, by their ids
            asked = []
            jobs = {"jobs": [{"name": "gate (full) / godot", "id": 5}, {"name": "gate (full) / build-linux", "id": 6},
                             {"name": "gate (full) / shard-linux (2)", "id": 7}]}
            got = build_logs("9", ["gate (full) / godot: failure (Build)", "gate (full) / shard-linux (2): failure (x)",
                                   "gate (full) / build-linux: cancelled"],
                             lookup=lambda p: jobs, fetch=lambda i: asked.append(i) or f"log {i}")
            assert got == {"gate (full) / godot": "log 5"} and asked == [5], (got, asked)
        finally:
            globals().update(saved)
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


@beside
def self_test_1318():
    """(Stage 1318) A stacked train takes no branch of a train another conductor holds: written in its lane's lock."""
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        saved = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        try:
            with Queue() as q:
                q.items = [{"branch": f"stage-{n}", "tip": "x"} for n in (1, 2, 3)]
            names = lambda: [e["branch"] for e in newer_entries({"stage-1"}, "game", lambda e: "game")]
            held = lane_taken("game-2", ["stage-2"])
            assert not CLAIMED and names() == ["stage-3"], names()
            held.close()  # (its train over: what the lock says still is nobody's)
            assert names() == ["stage-2", "stage-3"], names()
            own = lane_taken("game", ["stage-1", "stage-2"])  # (its own lane's lock says nothing of another's)
            assert names() == ["stage-2", "stage-3"], names()
            own.close()
        finally:
            if saved is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = saved


@beside
def self_test_1311():
    """(Stage 1311) A train's run cancelled from outside is run once more on the same tip and its verdict taken; not twice,
    not for a branch taken out, not where its ref has moved on; settled cancelled, its branches are queued as they were.
    Its early run ends, and its failed build is seen, while GitHub calls the run queued."""
    url, ref = "https://x/actions/runs/9/job/1", "land/train2"
    names = ("log", "note_cost", "passed_before", "early_on", "early_ended", "build_failed", "end_run", "remote_heads",
             "run_again", "carried_out", "outcome", "note_flakes", "RERUN_LEAVE_S")
    saved = {n: globals()[n] for n in names}
    saved_l, saved_time = (L.git, L.LAND_CI, L.ci_state, L.CI_POLL_S), time.time
    clock, reruns, outs, ended, said = [1000.0], [], [], [], []
    a, b, c, d = ("a" * 40, "b" * 40, "c" * 40, "d" * 40)
    entries = [{"branch": "stage-1", "tip": "x"}, {"branch": "stage-2", "tip": "y"}]
    try:
        time.time = lambda: clock[0]
        L.git = lambda *a, **k: subprocess.CompletedProcess(a, 0, "origin\n", "")
        L.LAND_CI, L.CI_POLL_S = "1", 0

        def states(*seq):
            it = iter(seq)

            def state(t):
                clock[0] += 60.0
                return next(it), url
            return state
        globals().update(log=said.append, note_cost=lambda *a: None, passed_before=lambda *a: None, early_on=lambda *a: True,
                         early_ended=lambda tip, url: ended.append(tip), build_failed=lambda run: None,
                         remote_heads=lambda refs: {moved: a, ref: d}, run_again=lambda u: reruns.append(u) or True,
                         carried_out=lambda names: [], outcome=lambda b, o, **k: outs.append((b, o)),
                         note_flakes=lambda *a: 1 / 0, RERUN_LEAVE_S=100.0)
        moved = moved_ref(ref)  # (as a tip its records moved: land/train-moved2)
        EARLY.update({t: moved for t in (a, b, c, d)})
        # cancelled, read so once more until GitHub shows the re-run, then its own verdict; the look is made while queued
        L.ci_state = states("queued", "cancelled", "cancelled", "queued", "ok")
        assert ci_gate(a, entries, ref=ref) == ("ok", url) and reruns == [url] and ended == [a, a], (reruns, ended, said)
        # cancelled again: given back so, never a third run
        L.ci_state = states("cancelled")
        assert ci_gate(a, entries, ref=ref) == ("cancelled", url) and reruns == [url], reruns
        # stopped by the conductor itself (it failed here, as 43432bbe0 at 03:29:38): never run once more
        CANCELLED_AGAIN.discard(a)
        L.ci_state = states("cancelled")
        assert ci_gate(a, entries, stop=lambda: True, ref=ref) == ("cancelled", url) and reruns == [url], reruns
        said.clear()
        got = gates("s", a, entries, lambda s, t: ("fail", "its log"), lambda t, e, stop, ref: ("stopped", url), ended.append, ref=ref)
        assert got == ("fail", "failed", "its log") and ended[-1] == url and "failed here (its log)" in said[-1], (got, said)
        # its ref holds a newer tip: that push cancelled it
        L.ci_state = states("cancelled")
        assert ci_gate(b, entries, ref=ref) == ("cancelled", url) and reruns == [url], reruns
        # a branch taken out: made again without it, this tip not run
        globals().update(remote_heads=lambda refs: {moved: c}, carried_out=lambda names: ["stage-2"])
        L.ci_state = states("cancelled")
        assert ci_gate(c, entries, ref=ref) == ("cancelled", url) and reruns == [url], reruns
        # GitHub calls it queued, its build has failed: ended now
        globals().update(carried_out=lambda names: [], build_failed=lambda run: "build-linux", end_run=lambda u: True)
        L.ci_state = states("queued")
        assert ci_gate(d, entries, ref=ref) == ("failed", url)
        # settled cancelled: every branch queued as it was, nothing halved
        assert settle(a, "M", [(entries[0], "x"), (entries[1], "y")], ["stage-1", "stage-2"], "ok", "cancelled", url, ref) == []
        assert outs == [("stage-1", "queued"), ("stage-2", "queued")], outs
    finally:
        time.time = saved_time
        globals().update(saved)
        L.git, L.LAND_CI, L.ci_state, L.CI_POLL_S = saved_l
        for t in (a, b, c, d):
            EARLY.pop(t, None)
            CANCELLED_AGAIN.discard(t)


def self_test_632():
    """(Stage 632) A train's run still running at the wait's end is waited for while its jobs finish, then (stalled,
    or past the hard limit) "timeout": its branches queued again as they were, never failed; a second timeout asks the
    inbox; a failed run whose failures were not read is read again before the train is failed."""
    url = "https://x/actions/runs/9/job/1"
    names = ("log", "note_cost", "passed_before", "build_failed", "jobs_done", "ci_forgiven", "outcome", "cancel_run",
             "timed_out", "note_flakes", "flakes_of", "WAIT_S", "CI_STALL_S", "CI_HARD_S", "JOBS_LOOK_S")
    saved = {n: globals()[n] for n in names}
    saved_l = (L.git, L.LAND_CI, L.ci_state, L.CI_POLL_S)
    clock = [1000.0]
    saved_time = time.time
    said, outs, cancelled = [], [], []
    try:
        time.time = lambda: clock[0]
        L.git = lambda *a, **k: subprocess.CompletedProcess(a, 0, "origin\n", "")
        L.LAND_CI, L.CI_POLL_S = "1", 0
        globals().update(log=said.append, note_cost=lambda tip, url: None, passed_before=lambda tip, entries: None,
                         build_failed=lambda run: None, WAIT_S=100.0, CI_STALL_S=50.0, CI_HARD_S=400.0,
                         JOBS_LOOK_S=0.0)

        def polls(states, step=20.0):
            it = iter(states)

            def state(t):
                clock[0] += step
                return next(it)
            return state
        # running past the wait, its jobs finishing each look: waited for, then ok (the old way: failed at 100 s)
        done = iter(range(1, 100))
        globals()["jobs_done"] = lambda run: next(done)
        L.ci_state = polls([("running", url)] * 12 + [("ok", url)])
        assert ci_gate("a" * 40, [], ref="land/train") == ("ok", url), said
        assert any("waited for" in l for l in said), said
        # running, no job finished in CI_STALL_S: timeout, not failed
        globals()["jobs_done"] = lambda run: 3
        L.ci_state = polls([("running", url)] * 40)
        said.clear()
        assert ci_gate("b" * 40, [], ref="land/train") == ("timeout", url), said
        assert any("no job finished" in l for l in said), said
        # jobs keep finishing, but past the hard limit: timeout
        done = iter(range(1, 1000))
        globals()["jobs_done"] = lambda run: next(done)
        clock[0] = 1000.0
        L.ci_state = polls([("queued", url)] * 100)
        assert ci_gate("c" * 40, [], ref="land/train") == ("timeout", url)
        assert clock[0] - 1000.0 >= 400.0
        # GitHub cannot say the jobs: the first look counts as no progress past the stall
        globals()["jobs_done"] = lambda run: None
        L.ci_state = polls([("running", url)] * 40)
        assert ci_gate("d" * 40, [], ref="land/train") == ("timeout", url)
        # a failed run whose failures were not read: read again; the second read forgives (main's known failure)
        reads = iter([None, "lab_tests.rest.8 (main fails it)"])

        def forgiving(tip, url):
            note = next(reads)
            (UNREAD.add if note is None else UNREAD.discard)(tip)
            return note
        globals()["ci_forgiven"] = forgiving
        L.ci_state = polls([("failed", url), ("failed", url)])
        assert ci_gate("e" * 40, [], ref="land/train") == ("ok", url)
        # read and not forgiven at once: failed at once (the train's own failure)
        globals()["ci_forgiven"] = lambda tip, url: UNREAD.discard(tip)
        L.ci_state = polls([("failed", url)])
        assert ci_gate("f" * 40, [], ref="land/train") == ("failed", url)
        # never read: failed after FORGIVE_TRIES more reads
        n = [0]

        def unread(tip, url):
            n[0] += 1
            UNREAD.add(tip)
        globals()["ci_forgiven"] = unread
        L.ci_state = polls([("failed", url)] * 10)
        assert ci_gate("g" * 40, [], ref="land/train") == ("failed", url) and n[0] == FORGIVE_TRIES + 1, n
        UNREAD.clear()
        # settle on a timeout: the run cancelled, every branch queued again as it was, none out of the queue
        timeouts = []
        globals().update(outcome=lambda b, o, **k: outs.append((b, o)), cancel_run=cancelled.append,
                         timed_out=lambda tip, names, url: timeouts.append(names),
                         note_flakes=lambda *a: 1 / 0, flakes_of=lambda *a: 1 / 0)
        carried = [({"branch": "stage-1", "tip": "a"}, "c1"), ({"branch": "stage-2", "tip": "b"}, "c2")]
        assert settle("T", "M", carried, ["stage-1", "stage-2"], "ok", "timeout", url, train_ref(0)) == []
        assert outs == [("stage-1", "queued"), ("stage-2", "queued")] and cancelled == [url], (outs, cancelled)
        assert timeouts == [["stage-1", "stage-2"]]
    finally:
        time.time = saved_time
        globals().update(saved)
        L.git, L.LAND_CI, L.ci_state, L.CI_POLL_S = saved_l
    # timed_out: the first noted, a second within the day asks the inbox, one a day later does not
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        saved_c, saved_m, saved_w = L.cache_dir, L.MAIN, L.worktrees
        saved_log = globals()["log"]
        try:
            L.cache_dir, L.MAIN, L.worktrees = (lambda: d), "main", (lambda: ([], d))
            globals()["log"] = lambda *a: None
            asked = []
            ask = lambda summary, **k: asked.append((summary, k))
            gh = os.environ.pop("GITHUB_ACTIONS", None)
            assert not timed_out("t1", ["stage-1"], url, now=1000.0, ask=ask) and asked == []
            assert timed_out("t2", ["stage-2"], url, now=2000.0, ask=ask) and asked[0][1]["kind"] == "question"
            assert "2 trains" in asked[0][0] and "stage-2" in asked[0][0], asked
            assert not timed_out("t3", ["stage-3"], url, now=2000.0 + 25 * 3600, ask=ask) and len(asked) == 1
            if gh is not None:
                os.environ["GITHUB_ACTIONS"] = gh
        finally:
            L.cache_dir, L.MAIN, L.worktrees = saved_c, saved_m, saved_w
            globals()["log"] = saved_log
    print("train: self-test 632 ok")


def self_test_630():
    """(Stage 630) Records do not hold the train: (A) a tip moved by its records alone keeps its early run to its end,
    any other move does not; (B) a stacked train made beside the lane: the train below settles first, the stacked one
    gated once made and settled after it, never two at once; the train below failing while it is made: its branches
    queued again, its early run cancelled, nothing of it settled."""
    import contextlib
    import io
    import threading as th
    # (A) what moved
    assert records_only(["bench/verify/alum.jsonl", "data/times.json", "data/pace.json", "bench/sessions/demo.jsonl"])
    assert not records_only(["bench/verify/alum.jsonl", "native/core/src/sim.cpp"]) and not records_only([])
    assert not records_only(["data/experiments.json"])                                  # data, but not a record
    # (A) what CI's gate on the moved tip runs again is the result cache's own keying (tools/gate_cache.py): an entry
    # whose reads are unknown (no map, no `reads:` labels) is keyed by its binary and all of DATA, so a record made
    # again runs it again; one labelled with what it reads runs again where that moved, and stands where it did not
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import gate_cache
    import subprocess as sp
    import tempfile
    assert all(any(f.startswith(d + "/") or f.startswith(d) for d in gate_cache.DATA) for f in RECORD_FILES), gate_cache.DATA
    with tempfile.TemporaryDirectory() as root:
        def write(path, text):
            os.makedirs(os.path.dirname(os.path.join(root, path)), exist_ok=True)
            open(os.path.join(root, path), "w").write(text)
        for f in ("bench/verify/alum.jsonl", "data/times.json", "data/experiments.json"):
            write(f, "1\n")
        sp.run(["git", "-C", root, "init", "-q"], check=True)
        sp.run(["git", "-C", root, "add", "-A"], check=True)
        sp.run(["git", "-C", root, "-c", "user.name=t", "-c", "user.email=t@example.invalid", "-c", "commit.gpgsign=false",
                "commit", "-q", "-m", "a"], check=True)
        prints = lambda: (gate_cache.fingerprint(gate_cache.DATA, root=root), gate_cache.fingerprint(["bench/verify"], root=root),
                          gate_cache.fingerprint(["data/experiments.json"], root=root))
        before = prints()
        write("bench/verify/alum.jsonl", "2\n")                                       # the train made a record again
        after = prints()
        assert after[0] != before[0], "an entry of unknown reads not run again"
        assert after[1] != before[1], "a reader of bench/verify not run again"
        assert after[2] == before[2], "an entry that reads no record run again"
    states = iter(["running", "running", "failed"])
    slept = []
    assert early_kept("e", state_of=lambda sha: (next(states), "u"), most_s=999, poll_s=1, sleep=slept.append) == "failed"
    assert slept == [1, 1]
    clock = [0.0]
    assert early_kept("e", state_of=lambda sha: ("running", "u"), most_s=10, poll_s=4, sleep=lambda s: clock.__setitem__(
        0, clock[0] + s), now=lambda: clock[0]) == "running" and clock[0] >= 10            # waited MOST_S at most
    saved = {k: globals()[k] for k in ("make_train", "early_kept", "cancel_early", "push_early", "outcome", "LAND_EARLY_KEEP")}
    saved_out = L.out
    try:
        for moved, keep in ((["bench/verify/alum.jsonl", "data/times.json"], True), (["native/x.cpp", "bench/verify/a"], False)):
            kept, cancelled = [], []

            def fake_make(entries, base, scratch, early=None):
                early("T0" * 20, [({"branch": "stage-1"}, "c")])
                return "T1" * 20, [({"branch": "stage-1"}, "c")], []
            globals().update(make_train=fake_make, early_kept=lambda sha: kept.append(sha) or "ok",
                             cancel_early=cancelled.append, push_early=lambda tip, es, ref: True,
                             outcome=lambda *a, **k: None, LAND_EARLY_KEEP="1")
            L.out = lambda *a, **k: "\n".join(moved)
            with contextlib.redirect_stdout(io.StringIO()):
                got = prepare([{"branch": "stage-1"}], "m" * 40, "s", ref="land/train")
            assert got[0] == "T1" * 20 and (kept == ["T0" * 20]) == keep and not cancelled, (moved, kept)
    finally:
        globals().update(saved)
        L.out = saved_out
    # (B) the stacked train made on a thread: the train below settles while it is made
    saved = {k: globals()[k] for k in ("prepare", "gates", "settle", "cancel_run", "cancel_early", "outcome",
                                        "newer_entries", "scratch_dir", "STACK_POLL_S", "LAND_STACK", "boarded")}
    saved_out = L.out
    try:
        for a_state in ("ok", "failed"):
            making, a_done, b_started, order, said, cancelled = th.Event(), th.Event(), th.Event(), [], [], []
            busy = th.Lock()

            def fake_prepare(entries, base, scratch, on=None, ref=None, rebase=False):
                if not on:
                    return "A" * 40, [(e, "c") for e in entries]
                order.append("B made from")
                b_started.set()
                a_done.wait(2)                       # its records still made after the train below settled
                making.wait(2)
                order.append("B made")
                EARLY["B" * 40] = ref
                return "B" * 40, [(e, "c") for e in entries]

            def fake_gates(scratch, tip, entries, ref=None, halt=None):
                if tip[0] == "B":
                    order.append("B gated")
                    return "ok", "ok", "u2"
                b_started.wait(2)                        # its gates end while the stacked train is being made
                return "ok", a_state, "u1"

            def fake_settle(tip, main_tip, carried, names, local, state, url, ref, **_):
                assert busy.acquire(blocking=False), "two trains settled at once"
                try:
                    order.append(f"{tip[0]} settled on {main_tip[0]}")
                    if tip[0] == "A":
                        a_done.set()
                        th.Timer(0.05, making.set).start()
                    return names if state == "ok" else []
                finally:
                    busy.release()
            globals().update(prepare=fake_prepare, gates=fake_gates, settle=fake_settle, cancel_run=cancelled.append,
                             cancel_early=cancelled.append, outcome=lambda b, train, **more: said.append((b, train)),
                             STACK_POLL_S=0.01, LAND_STACK="1", boarded=lambda es, aboard=(): es, scratch_dir=lambda n=0, which="game": f"s{n}",
                             newer_entries=lambda names, which="game": [{"branch": "stage-3"}])
            L.out = lambda *a, **k: "m" * 40
            with contextlib.redirect_stdout(io.StringIO()):
                got = conduct_once([{"branch": "stage-1"}])
            if a_state == "ok":
                assert got == ["stage-1", "stage-3"], (got, order, said)
                assert order == ["B made from", "A settled on m", "B made", "B gated", "B settled on A"], order
            else:
                for t in LET_GO:  # (Stage 1090: let go on a thread once made)
                    t.join(10)
                assert got == [] and order == ["B made from", "A settled on m", "B made"], order    # B never gated
                assert ("stage-3", "queued") in said and cancelled == ["B" * 40], (said, cancelled)
            EARLY.pop("B" * 40, None)
    finally:
        globals().update(saved)
        L.out = saved_out
    print("train: self-test 630 ok")


def self_test_618():
    """(Stage 618) A train failed on golden records alone, which no merge marked, is made again once with them marked;
    not where anything else failed, a known failure of main's alone, a local tier, or the same train a second time."""
    said, again, owing, owe_ = [], [], [], owe
    saved = (globals()["log"], dict(MOVED_ALONE))
    try:
        globals().update(log=said.append, owe=lambda branches, entries: owing.append((branches, sorted(entries))))
        MOVED_ALONE.clear()
        e1, e2 = {"branch": "stage-1", "tip": "a1"}, {"branch": "stage-2", "tip": "b2"}
        carried = [(e1, "c1"), (e2, "c2")]
        fails = lambda *names, only=True: (lambda tip, local, url: (set(names), only))
        run = lambda es: again.append([e["branch"] for e in es]) or "made again"
        assert moved_ids(["verify_golden.extraction", "verify_golden.alum.2"]) == ["extraction", "alum"]
        assert moved_ids(["verify_golden.alum", "lab_tests.ui.3"]) == [] and moved_ids([]) == []
        # something else failed beside, or a shard: the old ways
        assert records_moved("t", "m", carried, "ok", "u", fails("verify_golden.x", "lab_tests.ui.3"), {}, run) is None
        assert records_moved("t", "m", carried, "ok", "u", fails("verify_golden.x", only=False), {}, run) is None
        # main's known failure alone (not expired), or a local tier's: the old ways
        assert records_moved("t", "m", carried, "ok", "u", fails("verify_golden.x"), {"verify_golden.x": {}}, run) is None
        assert records_moved("t", "m", carried, "fail", "u", fails("verify_golden.x"), {}, run) is None
        assert not again and not MOVED_ALONE
        # the records alone: made again, marked on the next make of the same branches at the same tips
        got = records_moved("t", "m", carried, "ok", "u", fails("verify_golden.extraction", "verify_golden.x"),
                            {"verify_golden.x": {"expired": True}}, run)
        assert got == "made again" and again == [["stage-1", "stage-2"]], (got, again)
        assert owing == [(["stage-1", "stage-2"], ["verify_golden.extraction", "verify_golden.x"])], owing  # (Stage 1938)
        assert marked_moved([(e2, ["alum"])], carried) == [(e2, ["alum"]), (e1, ["extraction", "x"])]
        assert marked_moved([], [(e2, "c2"), (e1, "c1")]) == [(e2, ["extraction", "x"])], "the same tips, any order"
        assert marked_moved([], [({"branch": "stage-1", "tip": "a9"}, "c")]) == [], "a newer tip: not marked"
        assert any("extraction" in s_ and "Stage 597" in s_ for s_ in said), said
        # the same train failed on them again: no third ride, the old ways
        assert records_moved("t", "m", carried, "ok", "u", fails("verify_golden.extraction"), {}, run) is None
        assert len(again) == 1
        # LAND_MOVED_RECORDS=0: as before
        globals()["MOVED_RECORDS"] = "0"
        MOVED_ALONE.clear()
        assert records_moved("t", "m", carried, "ok", "u", fails("verify_golden.extraction"), {}, run) is None
    finally:
        globals()["MOVED_RECORDS"] = "1"
        globals().update(log=saved[0], owe=owe_)
        MOVED_ALONE.clear()
        MOVED_ALONE.update(saved[1])
    print("train: self-test 618 ok")


def self_test_499():
    """(Stage 499) One way aboard, and a failed build ends a train: a stacked train takes what `boarding` boards; a
    failed train's branches whose own gates are red by now are out before any search; a train's run whose build or
    Godot job failed is ended and its verdict given, not one whose shard failed, nor one whose runner was not ready."""
    job = lambda name, conclusion, *steps: {"name": f"gate (full) / {name}", "conclusion": conclusion, "steps": [
        {"name": n, "conclusion": c} for n, c in steps]}
    built = lambda *jobs: (lambda p: {"jobs": list(jobs)})
    assert build_failed("9", built(job("build-linux", "success"), job("godot", "failure", ("extension", "failure")),
                                   job("shard-linux (2)", None))) == "gate (full) / godot"
    assert build_failed("9", built(job("build-linux", "failure", ("Set up job", "success"), ("build", "failure")))) \
        == "gate (full) / build-linux"
    assert build_failed("9", built(job("godot", "failure", ("Run ./.github/actions/setup-linux", "failure")))) is None
    assert build_failed("9", built(job("godot", "failure", ("Godot", "failure")))) is None  # (Stage 596: its download)
    assert build_failed("9", built(job("shard-linux (2)", "failure", ("run", "failure")))) is None
    assert build_failed("9", built(job("godot", "cancelled"), job("build-linux", None))) is None

    def down(p):
        raise ci.Offline("503")
    assert build_failed("9", down) is None
    # a run ended: cancelled, then waited for; GitHub silent: given up at the limit
    states, ended = iter(["in_progress", "completed"]), []
    url = "https://x/actions/runs/9"
    assert end_run(url, cancel=ended.append, lookup=lambda p: {"status": next(states)}, poll_s=0) and ended == [url]
    assert not end_run(url, cancel=ended.append, lookup=down, most=0, poll_s=0)

    import tempfile
    names = ("build_failed", "end_run", "note_cost", "passed_before", "log", "own_gate", "conduct_once", "outcome",
             "newer_entries", "prepare", "gates", "settle", "ask_gate", "scratch_dir", "STACK_POLL_S", "LAND_STACK",
             "culprit_search", "build_culprit", "flakes_of", "infra_failed")
    saved = {n: globals()[n] for n in names}
    saved_l = (L.git, L.LAND_CI, L.ci_state, L.CI_POLL_S, L.out)
    saved_dir = os.environ.get("LAND_STATE_DIR")
    said = []
    with tempfile.TemporaryDirectory() as d:
        os.environ["LAND_STATE_DIR"] = d
        try:
            globals().update(log=said.append, note_cost=lambda tip, url: None, passed_before=lambda tip, entries: None)
            # ci_gate: a running train whose build failed is failed at once, its run ended
            L.git = lambda *a, **k: subprocess.CompletedProcess(a, 0, "origin\n", "")
            L.LAND_CI, L.CI_POLL_S = "1", 0
            polls = iter([("running", url), ("ok", url)])
            L.ci_state = lambda t: next(polls)
            ended.clear()
            globals().update(build_failed=lambda run: "gate (full) / godot", end_run=ended.append)
            assert ci_gate("e" * 40, [], ref="land/train") == ("failed", url) and ended == [url], ended
            polls = iter([("running", url), ("ok", url)])
            globals().update(build_failed=lambda run: None)
            assert ci_gate("f" * 40, [], ref="land/train") == ("ok", url) and ended == [url], ended

            # a stacked train: the red is out, the one whose gate runs held, the passed ones stacked
            verdicts = {"t3": ("passed", "t3", "", ""), "t4": ("failed", "t4", "u", "x"), "t5": ("running", "t5", "", ""),
                        "t6": ("passed", "t6", "", "")}
            items = [{"branch": f"stage-{i}", "tip": f"t{i}", "at": time.time()} for i in (3, 4, 5, 6)]
            outs, stacks, made2 = [], [], threading.Event()

            def fake_prepare(entries, base, scratch, on=None, ref=None, rebase=False):
                if on:
                    stacks.append([e["branch"] for e in entries])
                return ("B" if on else "A") * 40, [(e, "c") for e in entries]

            def fake_gates(scratch, tip, entries, ref=None, halt=None):
                made2.set() if ref == train_ref(1) else made2.wait(5)
                return "ok", "ok", "u1"
            L.out = lambda *a: "m" * 40
            globals().update(own_gate=lambda tip: verdicts[tip], outcome=lambda b, train, **more: outs.append((b, train)),
                             newer_entries=lambda names, which="game": [] if stacks else list(items),
                             prepare=fake_prepare, gates=fake_gates, scratch_dir=lambda n=0, which="game": f"s{n}",
                             settle=lambda tip, m, carried, names, *a, **_: names, STACK_POLL_S=0.01, LAND_STACK="1")
            got = conduct_once([{"branch": "stage-1", "tip": "t1"}])
            assert stacks == [["stage-3", "stage-6"]] and got == ["stage-1", "stage-3", "stage-6"], (stacks, got)
            assert outs == [("stage-4", "failed")] and any(t.startswith("stage-5: its own gate runs") for t in said), (outs, said)

            # a failed train: the branch red by now is out and the rest ride again, nothing searched
            again = []
            settle_ = saved["settle"]
            globals().update(settle=settle_, flakes_of=lambda *a: [], infra_failed=lambda url: False,
                             conduct_once=lambda entries, which="game": again.append([e["branch"] for e in entries]) or ["x"],
                             culprit_search=lambda *a: 1 / 0, build_culprit=lambda *a: 1 / 0)
            carried = [({"branch": f"stage-{i}", "tip": f"t{i}"}, "c") for i in (3, 4, 6)]
            with Queue() as q:
                q.items = [dict(e) for e, _ in carried]
            outs.clear()
            assert settle_("T" * 40, "M", carried, [], "ok", "failed", url, train_ref(0)) == ["x"]
            assert again == [["stage-3", "stage-6"]] and outs == [("stage-4", "failed")], (again, outs)
            with Queue() as q:
                assert [e["branch"] for e in q.items] == ["stage-3", "stage-6"], q.items
            # fixed and queued again at a newer tip meanwhile: it stays queued, the rest ride
            again.clear(), outs.clear()
            with Queue() as q:
                q.items = [dict(e) for e, _ in carried]
                q.items[1]["tip"] = "t9"
            assert settle_("T" * 40, "M", carried, [], "ok", "failed", url, train_ref(0)) == ["x"]
            assert again == [["stage-3", "stage-6"]] and outs == [], (again, outs)
            with Queue() as q:
                assert [e["tip"] for e in q.items] == ["t3", "t9", "t6"], q.items
            # GitHub silent: those that would share a train wait for its answer, an hour at most; alone, or with no CI
            # asked (LAND_CI=0), aboard
            silent = lambda tip: (None, None, None, f"{NOT_ANSWERING} (HTTP 403: API rate limit exceeded)")
            two = [{"branch": "stage-7", "tip": "t7"}, {"branch": "stage-8", "tip": "t8"}]
            assert boarding(two, gate=silent, now=1000.0) == ([], two, [])
            assert boarding(two, gate=silent, now=1000.0 + OWN_GATE_SILENT_S) == (two, [], [])
            assert boarding(two, gate=lambda tip: ("passed", tip, "", ""), now=1001.0) == (two, [], [])
            assert not {"t7", "t8"} & set(OWN_GATE_SILENT)
            assert boarding(two[:1], gate=silent, now=1000.0) == (two[:1], [], [])
            L.LAND_CI = "0"
            assert boarding(two, gate=silent, now=1000.0) == (two, [], [])
            L.LAND_CI = "1"
            # what GitHub said, told apart: the limit spent is a silence; a commit it does not know is an answer
            dry, globals()["DRY"], globals()["own_gate"] = DRY, False, saved["own_gate"]
            try:
                for tip, err, note in (("s1", "gh: API rate limit exceeded (HTTP 403)", NOT_ANSWERING),
                                       ("s2", "gh: No commit found for SHA: s2 (HTTP 422)", "no such commit")):
                    def refuses(path, err=err):
                        raise RuntimeError(err)
                    assert own_gate(tip, api=refuses)[3].startswith(note), (tip, own_gate(tip, api=refuses))
            finally:
                globals().update(DRY=dry, own_gate=lambda tip: verdicts[tip])
            # queued past its red gate: not looked at; none red: the searches as before
            assert red_aboard([({"branch": "stage-4", "tip": "t4", "red": True}, "c"), carried[0]]) == []
        finally:
            globals().update(saved)
            L.git, L.LAND_CI, L.ci_state, L.CI_POLL_S, L.out = saved_l
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR", None)
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


def self_test_447():
    """(Stage 447) A branch whose own gate failed boards no train; one whose gate runs is held, OWN_GATE_WAIT_S at
    most; one queued past its red gate boards; a failure on main's known failures alone is not the branch's."""
    verdicts = {"a": ("failed", "a0", "https://x/actions/runs/5/job/1", "lab_tests.x.1"), "b": ("running", "b", "u", ""),
                "c": ("passed", "c", "u", ""), "d": (None, None, None, "no such commit on GitHub (HTTP 422)"),
                "e": ("failed", "e", "u", ""), "f": ("main", "f", "u", "")}
    now = 10000.0
    entries = [{"branch": "stage-1", "tip": "a", "at": now - 60}, {"branch": "stage-2", "tip": "b", "at": 1, "tip_at": now - 60},
               {"branch": "stage-3", "tip": "c"}, {"branch": "stage-4", "tip": "d"},
               {"branch": "stage-5", "tip": "e", "red": True}, {"branch": "stage-6", "tip": "f"},
               {"branch": "stage-7", "tip": "b", "tip_at": now - OWN_GATE_WAIT_S - 1}]
    board, held, out = boarding(entries, gate=lambda tip: verdicts[tip], now=now)
    assert [e["branch"] for e in board] == ["stage-3", "stage-4", "stage-5", "stage-6", "stage-7"], board
    assert [e["branch"] for e in held] == ["stage-2"], held
    assert [(e["branch"], said) for e, said in out] == [
        ("stage-1", "stage-1: its own gate failed on a0 (lab_tests.x.1) https://x/actions/runs/5/job/1")], out
    # (Stage 477) no gate judges a tip: its gate asked once and the branch held; a refused ask, or the asked gate not
    # seen in OWN_GATE_ASKED_S, boards
    asked = []
    unjudged = {"g": (None, None, None, ""), "h": (None, None, None, ""), "i": (None, None, None, "")}
    OWN_GATE_ASKED.clear()
    OWN_GATE_ASKED["i"] = now - OWN_GATE_ASKED_S - 1

    def asker(b, tip):
        asked.append(b)
        if tip == "g":
            OWN_GATE_ASKED[tip] = now
        return tip == "g"
    entries = [{"branch": "stage-8", "tip": "g"}, {"branch": "stage-9", "tip": "h"}, {"branch": "stage-10", "tip": "i"}]
    for _ in range(2):
        board, held, out = boarding(entries, gate=lambda tip: unjudged[tip], now=now, asker=asker)
        assert [e["branch"] for e in held] == ["stage-8"] and [e["branch"] for e in board] == ["stage-9", "stage-10"], \
            (board, held)
    assert asked == ["stage-8", "stage-9", "stage-9"], asked
    OWN_GATE_ASKED.clear()
    # (Stage 489) the only entry whose gate has not failed boards at once, nothing asked, its gate running or not;
    # beside one that boards, or another unjudged, each asked and held; while a train runs, the waiting ones asked
    asked.clear()
    always = lambda b, tip: asked.append(b) or True
    one = [{"branch": "stage-11", "tip": "g"}]
    both = {**unjudged, **verdicts}
    board, held, out = boarding(one, gate=lambda tip: both[tip], now=now, asker=always)
    assert [e["branch"] for e in board] == ["stage-11"] and not held and not asked, (board, held, asked)
    running_alone = [{"branch": "stage-2", "tip": "b", "tip_at": now - 60}, {"branch": "stage-1", "tip": "a"}]
    board, held, out = boarding(running_alone, gate=lambda tip: both[tip], now=now, asker=always)
    assert [e["branch"] for e in board] == ["stage-2"] and not held and [e["branch"] for e, _ in out] == ["stage-1"]
    with_held = one + [{"branch": "stage-2", "tip": "b", "tip_at": now - 60}]
    board, held, out = boarding(with_held, gate=lambda tip: both[tip], now=now, asker=always)
    assert not board and [e["branch"] for e in held] == ["stage-11", "stage-2"], (board, held)
    beside = one + [{"branch": "stage-3", "tip": "c"}]
    board, held, out = boarding(beside, gate=lambda tip: both[tip], now=now, asker=always)
    assert [e["branch"] for e in board] == ["stage-3"] and [e["branch"] for e in held] == ["stage-11"], (board, held)
    assert asked == ["stage-11", "stage-11"], asked
    # (Stage 736) the lane idle: the oldest queued of them boards alone, the other held
    aged = [dict(one[0], at=now - 60), {"branch": "stage-2", "tip": "b", "tip_at": now - 60, "at": now - 600}]
    board, held, out = boarding(aged, gate=lambda tip: both[tip], now=now, asker=always, idle=True)
    assert [e["branch"] for e in board] == ["stage-2"] and [e["branch"] for e in held] == ["stage-11"], (board, held)
    board, held, out = boarding(aged, gate=lambda tip: both[tip], now=now, asker=always)  # (a train runs: both held)
    assert not board and len(held) == 2, (board, held)
    ALONE_SAID.clear()
    asked.clear()
    asked.clear()
    ask_waiting(one + [{"branch": "stage-3", "tip": "c"}, {"branch": "stage-13", "tip": "h", "red": True}],
                gate=lambda tip: both[tip], asker=always)
    assert asked == ["stage-11"], asked
    ALONE_SAID.clear()
    # own_gate: a failure every entry of which is main's known one is 'main'; another is 'failed' with its entries
    import commit_gate
    real = commit_gate.judged
    try:
        commit_gate.judged = lambda api, tip: ("failed", tip, "https://x/actions/runs/9/job/2")
        known = {"lab_tests.k.1": {"since": "abc", "expired": False}}
        mains = lambda run: {"entries": {"shard": ["lab_tests.k.1"]}, "only_tests": True}
        mine = lambda run: {"entries": {"shard": ["lab_tests.k.1", "lab_tests.y.2"]}, "only_tests": True}
        global DRY
        dry, DRY = DRY, False
        try:
            got = own_gate("t1", api=lambda p: {}, failures=mains, known=known)
            assert got[0] == "main", got
            # (Stage 1360) main's when the gate ran, mended since: main's still; another entry beside it, or none kept: out
            then = lambda api, run: {"lab_tests.k.1": {"since": "abc", "tree": None}} if run == "9" else {}
            assert own_gate("m1", api=lambda p: {}, failures=mains, known={}, mended=then)[0] == "main"
            assert own_gate("m2", api=lambda p: {}, failures=mine, known={}, mended=then)[0] == "failed"
            assert own_gate("m3", api=lambda p: {}, failures=mains, known={}, mended=lambda api, run: {})[0] == "failed"
            # (Stage 1596) lay.10, 2026-12-26: mended in the ordinary run, main's still under the sanitizer: 1582 was put out
            core = lambda run: {"entries": {"core": ["lab_tests.k.1"]}, "only_tests": True}
            asan_now = lambda **k: {"lab_tests.k.1": {"since": "abc", "tree": "asan", "trees": ["asan"], **k}}
            was_core = lambda api, run: {"lab_tests.k.1": {"since": "abc", "tree": None, "trees": ["core"]}}
            assert own_gate("m4", api=lambda p: {}, failures=core, known=asan_now(), mended=was_core)[0] == "main"
            assert own_gate("m5", api=lambda p: {}, failures=core, known=asan_now(), mended=lambda api, run: {})[0] == "failed"
            assert own_gate("m6", api=lambda p: {}, failures=core, known=asan_now(expired=True), mended=was_core)[0] == "failed"
            got = own_gate("t2", api=lambda p: {}, failures=mine, known=known)
            assert got[0] == "failed" and got[3] == "lab_tests.k.1, lab_tests.y.2", got
            golden = lambda run: {"entries": {"shard": ["verify_golden.charles", "verify_golden.alum.2"]}, "only_tests": True}
            got = own_gate("t4", api=lambda p: {}, failures=golden, known={}, ceilings=lambda u: False)
            assert got[0] == "records", ("(Stage 757) golden records alone board", got)
            got = own_gate("t7", api=lambda p: {}, failures=golden, known={}, ceilings=lambda u: True)
            assert got[0] == "failed" and "pace ceiling" in got[3], ("(Stage 1103) over a ceiling: out", got)
            got = own_gate("t8", api=lambda p: {}, failures=golden, known={}, ceilings=lambda u: None)
            assert got[0] == "records", ("(Stage 1103) logs unread: as before", got)
            mixed = lambda run: {"entries": {"shard": ["verify_golden.charles", "lab_tests.y.2"]}, "only_tests": True}
            assert own_gate("t5", api=lambda p: {}, failures=mixed, known={})[0] == "failed"
            built = lambda run: {"entries": {"shard": ["verify_golden.charles"]}, "only_tests": False}
            assert own_gate("t6", api=lambda p: {}, failures=built, known={})[0] == "failed", "a build's failure too: out"
            board, held, out = boarding([{"branch": "b1", "tip": "t4"}, {"branch": "b2", "tip": "t2"}],
                                        gate=lambda tip: {"t4": ("records", tip, "u", "x"), "t2": ("failed", tip, "u", "y")}[tip])
            assert [e["branch"] for e in board] == ["b1"] and [e["branch"] for e, _ in out] == ["b2"], (board, out)
            def down(api, tip):
                raise RuntimeError("503")
            commit_gate.judged = down
            got = own_gate("t3", api=lambda p: {})
            assert got[0] is None and "not answering" in got[3], got
        finally:
            DRY = dry
    finally:
        commit_gate.judged = real


def self_test_409():
    """(Stage 409) A train's gates here hold pace's steps, not its CPU: the floor a note, whatever the caller's."""
    old = os.environ.get("CHEM_PACE_CPU")
    try:
        os.environ["CHEM_PACE_CPU"] = "on"
        env = local_env(LEVEL="commit")
        assert env["CHEM_PACE_CPU"] == "off" and env["LEVEL"] == "commit", env.get("CHEM_PACE_CPU")
    finally:
        if old is None:
            os.environ.pop("CHEM_PACE_CPU", None)
        else:
            os.environ["CHEM_PACE_CPU"] = old
    src = open(os.path.abspath(__file__)).read()
    for fn in ("fast_tier", "full_here"):
        body = src.split(f"def {fn}(")[1].split("\ndef ")[0]
        assert "local_env(" in body and "dict(os.environ" not in body, f"{fn}: its environment not local_env's"


def self_test_416():
    """(Stage 416) The shares measured after a land: written into the train's tip as one commit where any is ready,
    the tip as it was where none is or apply fails; the follow-up started after a land where main names any pending
    and none is under way."""
    import tempfile
    said = []
    saved_log = globals()["log"]
    globals()["log"] = said.append
    try:
        with tempfile.TemporaryDirectory() as d:
            run = lambda *a: subprocess.run(["git", *a], cwd=d, check=True, capture_output=True)
            run("init", "-q")
            run("config", "user.name", "t")
            run("config", "user.email", "t@t")
            os.makedirs(os.path.join(d, "data"))
            with open(os.path.join(d, "data", "shares.json"), "w") as f:
                f.write("{}\n")
            run("add", "-A")
            run("commit", "-qm", "x")
            tip = L.out("rev-parse", "HEAD", cwd=d)
            assert shares_applied(d, tip, apply=lambda root: []) == tip
            assert shares_applied(d, tip, apply=lambda root: (_ for _ in ()).throw(OSError("gone"))) == tip
            assert any("not written in" in t for t in said), said

            def wrote(root):
                with open(os.path.join(root, "data", "shares.json"), "w") as f:
                    f.write('{"a": 1}\n')
                return ["a"]
            top = shares_applied(d, tip, apply=wrote)
            assert top != tip and L.out("log", "-1", "--format=%s", cwd=d).startswith(TRAIN_SUBJECT + "a's shares"), top
        started = []
        start = started.append
        assert not start_follow("m", pending=lambda t: "# none\n", running=lambda: None, start=start)
        assert not start_follow("m", pending=lambda t: "a  # x\n", running=lambda: 42, start=start)
        assert start_follow("m", pending=lambda t: "a  # x\n", running=lambda: None, start=start) and started == ["m"]
    finally:
        globals()["log"] = saved_log


def self_test_415():
    """(Stage 415) A train whose run failed on its runners alone: its failed jobs re-run once on the same run and
    waited for, the train neither made again nor halved; a failure of its tests is not re-run."""
    import tempfile
    # the wait: the old attempt's "failed" until the re-run is under way, then its own verdict
    RERUNS.clear()
    seen = iter([("failed", "u1"), ("queued", "u2"), ("running", "u2"), ("ok", "u2")])
    assert rerun_wait("t1", "u1", rerun=lambda url: True, state_of=lambda tip: next(seen), poll_s=0) == ("ok", "u2")
    assert rerun_wait("t1", "u1", rerun=lambda url: True, state_of=lambda tip: ("ok", "u"), poll_s=0) is None  # once a tip
    assert rerun_wait("t2", "u", rerun=lambda url: False, state_of=lambda tip: ("ok", "u"), poll_s=0) is None  # refused
    assert "t2" not in RERUNS
    # a re-run GitHub never shows under way: its old verdict, once the leave has passed
    assert rerun_wait("t3", "u", rerun=lambda url: True, state_of=lambda tip: ("failed", "u"), poll_s=0,
                      leave_s=0) == ("failed", "u")
    with tempfile.TemporaryDirectory() as d:
        saved_dir = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        saved = {n: globals()[n] for n in ("conduct_once", "log", "flakes_of", "infra_failed", "rerun_wait", "land_train", "red_aboard",
                                           "cancel_run")}
        globals()["cancel_run"] = lambda url: None  # (Stage 1067: no real run cancelled by a self-test)
        try:
            globals()["red_aboard"] = lambda carried: []  # (Stage 499: its own test)
            said = []
            globals()["log"] = said.append
            globals()["flakes_of"] = lambda *a, **k: []
            carried = [({"branch": f"stage-{i}", "tip": "b" * 40, "stage": i}, "c") for i in (1, 2)]
            with Queue() as q:
                for e, _ in carried:
                    q.items = enqueued(q.items, {**e, "at": e["stage"]})
            made = []
            globals()["conduct_once"] = lambda entries, which="game": made.append([e["branch"] for e in entries]) or []
            # the runners' failure, then the re-run's: the train settles on its second verdict (here, failed again on
            # its tests: halved as before, one re-run only)
            infra = iter([True])
            globals()["infra_failed"] = lambda url: next(infra, False)
            waits = []
            globals()["rerun_wait"] = lambda tip, url: waits.append(tip) or RERUNS.add(tip) or ("failed", "u2")
            RERUNS.clear()
            settle("T", "M", carried, ["stage-1", "stage-2"], "ok", "failed", "https://x/actions/runs/5/job/1",
                   train_ref(0), search=lambda *a: None)
            assert waits == ["T"] and made == [["stage-1"]], (waits, made)
            assert any("making its runners ready" in t for t in said), said
            # a test's failure: no re-run; a train of one is out of the queue at once (its shards ran each failed
            # entry once more already, Stage 346)
            made.clear(), waits.clear()
            globals()["infra_failed"] = lambda url: False
            RERUNS.clear()
            settle("T2", "M", carried[:1], ["stage-1"], "ok", "failed", "https://x/actions/runs/6/job/1", train_ref(0))
            assert waits == [] and made == [] and L.load_state("stage-1")["train"] == "failed", (waits, made)
            with Queue() as q:
                assert [i["branch"] for i in q.items] == ["stage-2"], q.items
            # a local tier's failure is never the runners'
            globals()["infra_failed"] = lambda url: True
            settle("T3", "M", [({"branch": "stage-2", "tip": "b" * 40, "stage": 2}, "c")], ["stage-2"], "fail", "failed",
                   "log", train_ref(0))
            assert waits == [], waits
        finally:
            globals().update(saved)
            RERUNS.clear()
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR")
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


def self_test_346():
    """(Stage 346) A flake's test and its stage; a train's flakes read and noted."""
    import tempfile
    assert test_source("lab_tests.view.8") == "native/tests/game/test_view.cpp"
    assert test_source("chem_tests.sweeps.2") == "native/tests/test_sweeps.cpp" and test_source("verify_keys.demo") is None
    assert owner_of("lab_tests.view.8", log_of=lambda f: "Merge Stage 333: the room past the screen") == "333"
    assert owner_of("lab_tests.view.8", log_of=lambda f: "a commit") is None and owner_of("data_sources") is None
    with tempfile.TemporaryDirectory() as d:
        saved_dir, saved_log = os.environ.get("LAND_STATE_DIR"), globals()["log"]
        os.environ["LAND_STATE_DIR"] = d
        said = []
        globals()["log"] = said.append
        try:
            tip = "f" * 40
            json.dump({"ran": ["a.1", "b.1"], "ok": ["a.1", "b.1"], "flaky": ["b.1"]}, open(results_path(tip), "w"))
            got = flakes_of(tip, "ok", "https://x/actions/runs/7/job/1", failures=lambda run: {"flaky": ["c.1"]})
            assert got == ["b.1", "c.1"], got
            assert flakes_of(tip, "fail", "log", failures=lambda run: 1 / 0) == ["b.1"]  # (a local failure: CI not asked)
            note_flakes(tip, "u", ["stage-1"], ["b.1"], owner=lambda n: "333")
            kept = [json.loads(l) for l in open(flaky_path())]
            assert kept[0]["entry"] == "b.1" and kept[0]["owner"] == "333" and "Stage 333" in said[0], (kept, said)
        finally:
            globals()["log"] = saved_log
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR")
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


def self_test_337():
    """(Stage 337) Main's known failures let past, a culprit found and left out, a records' build told apart."""
    import contextlib
    import io
    import tempfile
    k = {"a.1": {"since": "s" * 40, "stages": ["313", "330"], "expired": False}, "b.1": {"since": "s" * 40, "expired": True}}
    note = forgiven({"a.1"}, True, k)
    assert note and "a.1" in note and "Stages 313, 330" in note, note
    assert forgiven({"a.1"}, False, k) is None                      # more than entries failed
    assert forgiven({"a.1", "c.1"}, True, k) is None                # one new to main
    assert forgiven({"b.1"}, True, k) is None                       # known too long: its fix is owed
    assert forgiven(set(), True, k) is None and forgiven({"a.1"}, True, None) is None
    # expiry from when main first failed it
    stamp = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    got = main_known("m", known=lambda sha: {"old": {"since_at": "2026-01-01T00:00:00Z"}, "new": {"since_at": stamp}})
    assert got["old"]["expired"] and not got["new"]["expired"], got
    assert L.build_failed([f"{L.BUILD_FAILED}: make[1]: *** [core] Error 75"]) and not L.build_failed(["sessions: moved"])
    with tempfile.TemporaryDirectory() as d:
        saved_dir = os.environ.get("LAND_STATE_DIR")
        os.environ["LAND_STATE_DIR"] = d
        saved = {n: globals()[n] for n in ("conduct_once", "prefixes", "main_known", "log", "flakes_of", "infra_failed",
                                              "red_aboard")}
        saved["cancel_run"] = globals()["cancel_run"]
        globals()["cancel_run"] = lambda url: None  # (Stage 1067: no real run cancelled by a self-test)
        try:
            globals()["log"] = lambda text: None
            globals()["flakes_of"] = lambda *a, **k: []
            globals()["infra_failed"] = lambda url: False  # (Stage 415: its own test, self_test_415)
            globals()["red_aboard"] = lambda carried: []  # (Stage 499: its own test)
            # a local gate's failures: its ctest entries, and whether ctest's was its only failed gate
            tip = "t" * 40
            json.dump({"kind": "build-core", "ran": ["x.1", "x.2", "k.1"], "ok": ["x.2"]}, open(results_path(tip), "w"))
            logf = os.path.join(d, "gate.log")
            open(logf, "w").write("gate        secs  result\ncore          40  ok\nctest         90  FAIL\ngodot         20  ok\n")
            assert local_failures(logf, results_path(tip)) == ({"x.1", "k.1"}, True)
            open(logf, "w").write("core          40  ok\nctest         90  FAIL\ngodot         20  FAIL\n")
            assert local_failures(logf, results_path(tip))[1] is False
            json.dump({"kind": "build-core", "ran": ["k.1"], "ok": []}, open(results_path(tip), "w"))
            open(logf, "w").write("core          40  ok\nctest         90  FAIL\n")
            assert local_forgiven(logf, tip, {"k.1": {"since": "s" * 40}}) and tip in FORGIVEN
            # CI's failed run let past where it failed on main's alone
            assert ci_forgiven("u" * 40, "https://x/actions/runs/5/job/1", failures=lambda run: {
                "entries": {"core": ["k.1"]}, "only_tests": True}, known={"k.1": {"since": "s" * 40}})
            assert not ci_forgiven("u" * 40, "https://x/actions/runs/5/job/1", failures=lambda run: {
                "entries": {"core": ["k.1"]}, "only_tests": False, "why": ["build"]}, known={"k.1": {"since": "s" * 40}})
            # the culprit: the first merge its entries fail on, bisected
            carried = [({"branch": f"stage-{i}", "stage": i, "tip": f"b{i}"}, f"c{i}") for i in (1, 2, 3, 4)]
            globals()["prefixes"] = lambda main_tip, tip_, c: ["p1", "p2", "p3", tip_][:len(c) - 1] + [tip_]
            saved_told = globals()["main_fails_told"]
            globals()["main_fails_told"] = lambda *a, **k: None
            # ((Stage 1021) the first merge blamed: main asked alone first, "M"; failing there too, none blamed)
            for failing, want, runs in ((("p3", "T"), "stage-3", ["T", "p2", "p3"]), (("p1", "p2", "p3", "T"), "stage-1", ["T", "p2", "p1", "M"]),
                                        (("T",), "stage-4", ["T", "p2", "p3"]), ((), None, ["T"]),
                                        (("M", "p1", "p2", "p3", "T"), None, ["T", "p2", "p1", "M"])):
                ran = []

                def run(scratch, commit, entries, failing=failing):
                    ran.append(commit)
                    return ("fail" if commit in failing else "pass"), 10.0, f"log.{commit}"
                got = culprit_of("s", "T", "M", carried, ["x.1"], run)
                assert (got[0]["branch"] if got else None) == want and ran == runs, (failing, got, ran)
            globals()["main_fails_told"] = saved_told
            # (Stage 366) the entries a build has, by its listing; one a later merge adds is not looked for there
            listing = "Test project /x\n  Test  #586: lab_tests.a11y_colour.6\n  Test #1989: lab_tests.ui.3\n\nTotal Tests: 2\n"
            assert present(["lab_tests.ui.39", "lab_tests.a11y_colour.6", "lab_tests.ui.3"], listing) == [
                "lab_tests.a11y_colour.6", "lab_tests.ui.3"]
            assert present(["lab_tests.ui.39"], listing) == [] and present([], listing) == []
            assert culprit_of("s", "T", "M", carried, ["x.1"], lambda *a: ("fail", CULPRIT_MOST_S, "l")) is None  # too long
            assert culprit_of("s", "T", "M", carried, ["x.1"], lambda sc, c, e: ("error" if c == "p2" else "fail", 1.0, "l")) is None
            # the search: only what is new to main is looked for; more than entries failed: halved
            looked = []
            globals()["main_known"] = lambda main_tip=None, known=None: {"k.1": {"since": "s" * 40}}

            def run2(scratch, commit, entries):
                looked.append(list(entries))
                return ("fail" if commit in ("p2", "p3", "T") else "pass"), 1.0, "l"
            got = culprit_search("s", "T", "M", carried, "ok", "u", failures=lambda *a: ({"x.1", "k.1"}, True), run=run2)
            assert got and got[0]["branch"] == "stage-2" and got[1] == ["x.1"] and all(e == ["x.1"] for e in looked), (got, looked)
            assert culprit_search("s", "T", "M", carried, "ok", "u", failures=lambda *a: ({"x.1"}, False), run=run2) is None
            # settled: the culprit out of the queue with what failed, the rest made a train again at once
            with Queue() as q:
                for e, _ in carried:
                    q.items = enqueued(q.items, {**e, "at": e["stage"]})
            again_with = []
            globals()["conduct_once"] = lambda entries, which="game": again_with.append([e["branch"] for e in entries]) or []
            settle("T", "M", carried, [e["branch"] for e, _ in carried], "ok", "failed", "https://x/actions/runs/5/job/1",
                   train_ref(0), search=lambda *a: (carried[1][0], ["x.1"], "log.p2"))
            assert again_with == [["stage-1", "stage-3", "stage-4"]], again_with
            s2 = L.load_state("stage-2")
            assert s2["train"] == "failed" and "x.1" in s2["train_hint"] and "stage-1" in s2["train_hint"], s2
            with Queue() as q:
                assert [i["branch"] for i in q.items] == ["stage-1", "stage-3", "stage-4"], q.items
            # no culprit found: halved as before
            again_with.clear()
            settle("T", "M", carried[:2], ["stage-1", "stage-3"], "ok", "failed", "u", train_ref(0), search=lambda *a: None)
            assert again_with == [["stage-1"]], again_with
        finally:
            globals().update(saved)
            FORGIVEN.clear()
            if saved_dir is None:
                os.environ.pop("LAND_STATE_DIR")
            else:
                os.environ["LAND_STATE_DIR"] = saved_dir


def main(argv):
    if argv[:1] == ["--self-test"]:
        ci.no_github()  # (Stage 626)
        import tempfile  # (Stage 597) never the user's own list of approvals
        os.environ["CHEM_APPROVALS"] = tempfile.mkdtemp(prefix="approvals.")
        # (Stage 687) never this repository's main: a runner's checkout has no branch main (train 3991d3191 failed so);
        # `by_below`'s own cases hold the stacked stages' rule
        globals()["LAND_BELOW"] = "0"
        globals()["REVIEW_LOCK"] = lambda request, tip: ""  # (Stage 1591: tools/review_gate_test.py asks the real one)
        globals()["SELF_TEST_PRIMARY"] = tempfile.mkdtemp(prefix="train-primary.")  # (Stage 1119)
        self_test_1119()
        self_test_775()
        self_test_774()  # (with the defaults: the cases after it run as they were written)
        return self_test()
    if argv[:1] == ["enqueue"] and len(argv) == 4:
        print(f"train: {argv[1]} queued, {enqueue(*argv[1:])} in the queue")
        return 0
    if argv[:1] == ["conduct"]:
        # (Stage 626) the conductor's questions to GitHub come first: near the limit the others wait, not it (its
        # children too: the land's and the gates' tools it runs)
        os.environ["CI_PRIORITY"] = "1"
        ci.PRIORITY = True
        import memory_cap  # (Stage 1586) past its cap it ends itself, said, and a new conductor starts
        memory_cap.guard("the land train's conductor", again=[sys.executable, "-I", os.path.abspath(__file__), "conduct"])
        import slots
        slots.start_play_hold()  # (Stage 1590) the older copies of slots.py keep to the play guard too
        return conduct()
    if argv[:1] == ["queue"]:
        return show_queue()
    if argv[:1] == ["main-parts"] and len(argv) >= 2:
        # (Stage 940; make pace-parts RECUT=1) IDS' pace parts played by main's build on this tree's cut: the JSON's path
        import fcntl
        L.git("fetch", "-q", "origin", L.MAIN, check=False)
        tip = L.out("rev-parse", f"origin/{L.MAIN}")
        import contextlib
        with open(os.path.join(L.cache_dir(), "main-parts-recut.lock"), "a+") as lock, contextlib.redirect_stdout(sys.stderr):
            fcntl.flock(lock, fcntl.LOCK_EX)  # (one session's at a time: one worktree of main, its build kept)
            got = main_parts_figures(tip, set(argv[1:]), cut_from=os.getcwd(),
                                     where=os.path.join(L.cache_dir(), "main-parts-recut"))
        if not got:
            print(f"train: main's {tip[:9]} build's pace parts not made on this cut (said above)", file=sys.stderr)
            return 1
        print(got)
        return 0
    if argv[:1] == ["known"] and (len(argv) == 5 or argv[1:2] == ["--drop"] and len(argv) == 3):
        # (Stage 932) ENTRY MAIN_SHA WHO WHY: ENTRY seen failing on main's MAIN_SHA; --drop ENTRY
        if argv[1] == "--drop":
            got = known_hand_said(argv[2], None)
        else:
            why_not = hand_refused(argv[1], argv[2])
            if why_not:
                print(f"train: refused: {why_not}")
                return 1
            got = known_hand_said(argv[1], argv[4], seen=argv[2], who=argv[3])
        print(f"train: main's known failures said by hand: {', '.join(sorted(got)) or 'none'} "
              f"(held {KNOWN_MOST_H:g} h from when said; the conductor reads them at each gate)")
        return 0
    if argv[:1] == ["out"] and len(argv) == 4:  # (Stage 987) BRANCH WHO WHY
        said = taken_out(argv[1], argv[2], argv[3])
        print(f"train: {said}" if said else f"train: {argv[1]} is not queued, nor out of the queue")
        return 0 if said else 1
    if argv[:1] == ["priority"] and len(argv) == 3 and re.fullmatch(r"-?\d+", argv[2]):  # (Stage 371)
        place = prioritised(argv[1], argv[2])
        print(f"train: {argv[1]} " + (f"at priority {int(argv[2])}, {place} in the queue: the highest priority queued "
                                     "make the next train of their own" if place else "is not queued"))
        return 0 if place else 1
    if argv[:1] == ["banner"]:
        try:
            return banner()
        except Exception:  # (a banner never fails a make)
            return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
