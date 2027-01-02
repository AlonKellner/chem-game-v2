#!/usr/bin/env python3
"""(Stage 849, docs/TDD_849_ERRORS_LEDGER.md; the user, 2026-12-22: "make sure that errors are never gone unnoticed and
unaddressed") One ledger of what is red, stuck or wasting, with its owner, its age and what to do next.

It finds nothing twice: each signal is read where the repository already keeps it (the land's queue, states and news,
tools/alarms.py's alarms, tools/stuck.py's sessions, tools/main_holds.py's holds, tools/slots.py's history, the inbox's
requests, GitHub's runs through tools/ci.py's one cached reader). An error is new once, keeps its first-seen time while
its signal holds, and is closed when the signal is gone from two reads running (a source that could not be read closes
nothing). Kinds:

  gate_failed     a branch's newest finished gate failed, nothing newer under way
  remote_failed   the same of a remote run (make remote), REMOTE_LEFT_S after it failed; not one of named tests or of a
                  probe (Stage 874): a session trying its own unfinished stage, which its gate judges before it lands
  gate_loop       a gate asked and cancelled LOOP_LEAST times or more on one commit
  train_failed    a lane's newest train failed (or one of its jobs has, the run still going); not an early run whose
                  tip moved (Stage 874): the gate on the tip it moved to judges that train; nor one that failed on golden
                  records alone that the train makes again on its tip (Stage 1237)
  run_long        a run under way past its workflow's bound (LONG_MIN), or a job of one past JOB_LONG_MIN
  main_red        a verification of main's failed (its newest finished run, or a job of one still going)
  main_unverified a verification of main's that has finished no run for longer than FINISH_H,
                  or (LAND_FINISH_H) none that judges a land for so long after it
  focus_taken     (Stage 1963) a Godot that is not the person's own game came to the front of this Mac (tools/fronts.py, read once an
                  hour): the run it was in, a row a worktree, for six hours after the last
  main_hold       main's own holds (pace, carry) failed after a land
  main_fails      (Stage 1022) a test entry that failed on main alone when a train's search asked it (Stage 1021's
                  land/main_fails.jsonl): a row does not go when its fault does, so it is closed by hand (errors.py fixed),
                  and a later row opens it again, with the owner it had
  main_entry      (Stage 1271) a test that fails on main now (land/main_known.json), its shards one row, since the commit it
                  first failed on: a run's row (main_red) says one fails, and a new one hid behind a known one's note
  out_of_queue    a branch the train left out, not queued again
  known_wrong     (Stage 1475) a known wrong on main: native/tests/known_wrongs.json's rows of one id (its tests, the user's
                  word, its owner and what ends it), a wait while the user's word stands; gone when its rows are
  puzzle_late     (Stage 1750) a puzzle written and not built, or shipped other than it is written, past the date its owner
                  gave (docs/roadmap/puzzles_written.json): gone when it is built, mended, allowed or given another date
  no_ratio        (Stage 1598) a short experiment of main's data/pace.json with no ratio in tools/ci/pace_arm.json: the gate's
                  ARM job holds it to nothing, so no behaviour stage's ask is complete without a count of it on the Mac
  held_in_queue   a queued branch the conductor holds because a stage under it is not queued itself, for HELD_S
  queued_behind   (Stage 1197) a branch queued at a commit its owner has pushed past, by BEHIND_S: the train takes the older
  hold_cycle      (Stage 1044) queued branches that hold each other, at any depth and by any kinds of hold (behind one it
                  conflicts with, made on one, queued with one): none of them can ever board. An alarm to the Judge too
  signed_idle     a stage signed and neither queued nor landed nor left out, SIGNED_IDLE_S after
                  (SIGNED_REFUSED_S where its own land did not queue it, with why: Stage 1083)
  land_stalled    branches queued and none that changes the game landed for STALL_S
  land_held       a train that passed held before its land for another lane's (Stage 892) longer than PASSED_HELD_S
  conductor_down  branches queued, no conductor's process (conductor.lock free) and its log still for CONDUCTOR_S; with
                  its process, for CONDUCTOR_ALIVE_S (Stage 1117: it says nothing while it makes a tip's records)
  lane_idle       (Stage 1117) branches a kind of lane could board, and none of its lanes carrying a train for LANE_IDLE_S
  alarm_open      an alarm the Judge has not answered in ALARM_OPEN_S
  asks_open       (Stage 1243) a request the Judge has not looked at in ASKS_OPEN_S, a row each (Stage 1343)
  disk_low        less than DISK_LOW_GB free on the disk the worktrees and caches are on
  memory_high     (Stage 1586) a process of our programs over 8 GB, under the slots or not (12-23: one Python, 363 GB)
  checkout_off_main (Stage 1650) the main checkout is not on main: the conductor pushes a train that passed and cannot settle it
  repo_upkeep     (Stage 1131) the shared git repository not tidied (tools/git_upkeep.py), or many maintenances of it at once
  local_overrun   a run that holds the Mac OVERRUN_S past its estimate and OVERRUN_X times it
  local_hung      a run waiting LOCAL_HUNG_S for the Mac's slots, neither queued nor running (2026-12-22: 8 h 39 min)
  gesture_owed    (Stage 1438) gestures of the screen on main no beginner has played for tools/gestures.py's OWED_DAYS, with
                  why where Playtest has said it
  not_played      (Stage 1706) landed changes a player can meet not played within tools/plays.py's OWED_DAYS, each stage by its number
  round_owed      (Stage 1706) a weekly round over its ROUND_DAYS: every puzzle by hand gestures, or the run through all of them
  slots_refused   REFUSED_MOST runs or more refused the Mac's slots in the last hour
  session_stuck   an idle session nothing will wake (tools/stuck.py)
  source_unread   a source of this ledger that could not be read for SOURCE_S
  reported        said by hand (an invariant failure the user reports): errors.py report

Its count is two (Stage 1017): failures (something is wrong) and waits (is_wait: a branch held, signed or left out for
another, known), and beside them what was opened and closed in RATE_S and the failures' median age. What holds the most
landings comes first. A failure FAILURE_OLD_S old goes to the Judge with a proposal (a new owner, a split, or why it can
wait), whatever its owner last answered; its owner is not asked again.

  errors.py list [--all]          (make errors) read the sources, print the open errors
  errors.py wait [--most S]       until an error asks for something not yet said (exit 0), or S seconds (exit 3): a
                                  background command's loop, no model in it
  errors.py told KEY [WHO]        its owner has it, with the evidence
  errors.py ack KEY NOTE [--hours H]   the owner answered, or it progressed: the two hours start again (H: what it
                                  waits on is known and takes that long)
  errors.py escalated KEY         the Judge has it
  errors.py proposed KEY NOTE [--hours H]   an old failure's proposal is with the Judge: not due again for H (12) hours
  errors.py holds KEY N           how many landings it holds, where the queue does not say
  errors.py owner KEY WHO         whose it is, where the ledger does not know
  errors.py report WHAT OWNER [--blocks]    one said by hand (the same WHAT while open: the same error, seen again);
                                  errors.py fixed KEY [NOTE]  closes one
  errors.py measures [--hours H]  the time to detect, to an owner and to fixed
KEY: the whole key, or any part of it that names one open error.
"""
import argparse
import calendar
import concurrent.futures
import contextlib
import fcntl
import glob
import io
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import alarms  # noqa: E402  (Stage 1596)
import ci  # noqa: E402  (Stage 1596)
import memory_cap  # noqa: E402  (Stage 1586)

MIN, HOUR = 60.0, 3600.0
RUNS_READ = 200
RUN_OLD_S = 12 * HOUR        # a finished run's failure older than this is not news
TOLD_S = 10 * MIN            # make land and the gate's own wait tell the owner of these first: due after it
REMOTE_LEFT_S = 1 * HOUR     # a remote run's failure is a session's daily work until left this long
LOOP_LEAST = 4
LONG_MIN = {"stage": 90, "preland": 75, "main": 90, "remote": 120, "impact": 360, "verify-main": 360, "smooth": 240, "platforms": 240}
JOB_LONG_MIN = {"stage": 45, "preland": 45, "main": 45}   # a job itself (the Godot suite's hangs, 2026-12-22)
JOBS_READ = 12               # runs whose jobs one read asks for, at most
FINISH_H = {"verify-main": 12, "smooth": 30, "impact": 60, "platforms": 14, "smooth-blame": 30}  # (Stage 1268: seven of its runs cancelled at their limit, 60 h unseen)
LAND_FINISH_H = {"main": 2}  # (Stage 935) a workflow each land starts: a land no finished run judges for longer than this
HELD_S = 0.5 * HOUR          # (Stage 916) a branch held in the queue for a stage under it that nobody has queued
SIGNED_IDLE_S = 1 * HOUR
SIGNED_REFUSED_S = 5 * MIN   # (Stage 1083) a signed stage whose own land did not queue it: why is in queued/ID.log
SIGNED_OLD_S = 24 * HOUR
OUT_OLD_S = 72 * HOUR
STALL_S = 2 * HOUR
PASSED_HELD_S = 20 * MIN     # (Stage 964) a passed train held for another lane's
CONDUCTOR_S = 15 * MIN
CONDUCTOR_ALIVE_S = HOUR     # (Stage 1117) of 12-22 to 12-24 its longest silence with its process alive was 57 min
LANE_IDLE_S = 15 * MIN       # (Stage 1117)
ALARM_OPEN_S = 30 * MIN
ASKS_OPEN_S = 20 * MIN       # (Stage 1243) signed in a few minutes where the Judge is awake
REFUSED_MOST = 100
BEHIND_S = 5 * MIN           # (Stage 1197) from the pushed commit's own time: a land under way queues it itself
COMES_BACK = ("held_in_queue",)  # (Stage 954) kinds whose mark goes and comes with the conductor's own rounds
LOCAL_HUNG_S = 30 * MIN
OVERRUN_S = 15 * MIN          # (Stage 943) past its estimate by so much, and
OVERRUN_X = 5                 # so many times it
REPOSITORY = "chem-game-v2"  # (Stage 885) the main checkout's folder
REPO_LOOSE_MOST = 20000      # (Stage 1131) three times git's own bound, past which each land's refresh tidies the repository
REPO_AT_ONCE = 3             # git maintenances of it at once: one is meant; 110 on 2026-12-24 starved the Mac for half an hour
DISK_LOW_GB = 50             # (Stage 874; the inbox, 2026-12-23: 2.4 GB of 927 were left, seen by chance)
SOURCE_S = 30 * MIN
RATE_S = 6 * HOUR            # (Stage 1017; the inbox) what was opened and closed in so long is said with the count
FAILURE_OLD_S = 12 * HOUR
WAITS = ("held_in_queue", "signed_idle", "land_held", "known_wrong")   # and out_of_queue once acknowledged: it waits for a train
ANSWER_S = 30 * MIN          # told and no answer: to the Judge
PROGRESS_S = 2 * HOUR        # answered and still open: to the Judge
READ_EVERY_S = 150.0
GONE_READS = 2
JUDGE = ("Judge", "Inbox")      # (Stage 1661) the signing session's name, and the one before, which rows already kept may have
BY_HAND = ("reported", "main_fails")   # (Stage 1022) closed by errors.py fixed alone
BLOCKS = ("land_stalled", "conductor_down", "main_red", "main_fails", "main_hold", "disk_low", "memory_high", "hold_cycle", "lane_idle", "checkout_off_main")   # the Judge is told at once
# (Stage 1434) the landing tools and this Mac's slots: Watch, their group's lead since 2026-12-25 (inbox/GROUPS.md)
TOOL_OWNER = {"train_failed": "Watch", "land_held": "Watch", "land_stalled": "Watch", "conductor_down": "Watch", "lane_idle": "Watch", "repo_upkeep": "Watch", "checkout_off_main": "Watch", "gesture_owed": "Playtest", "not_played": "Playtest", "round_owed": "Playtest", "gate_loop": "Watch",
              "main_unverified": "Watch", "slots_refused": "Watch", "local_hung": "Watch", "memory_high": "Watch", "local_overrun": "?", "alarm_open": "Judge", "asks_open": "Judge", "source_unread": "Watch"}
MAIN_WORKFLOWS = ("main", "verify-main", "smooth", "platforms", "samples")  # (Stage 893: Windows, Linux, the web)
SHARDED = ("main", "verify-main", "samples")  # (Stage 1659) of them, gate.yml's: their shards' results say what never ran
RENAMED = {"dev-cycle": "Watch", "dev": "Watch", "smooth": "Screen", "mod": "Pack", "haze": "Wall", "dense": "Sep", "plumes": "Torch"}


def cache():
	import land
	return os.path.dirname(land.cache_dir())


def load(path, default):
	try:
		with open(path) as f:
			return json.load(f)
	except (OSError, ValueError):
		return default


def iso_s(t):
	try:
		return calendar.timegm(time.strptime(str(t)[:19], "%Y-%m-%dT%H:%M:%S"))
	except ValueError:
		return 0


def ago(s):
	return f"{s / MIN:.0f} min" if s < 90 * MIN else f"{s / HOUR:.1f} h"


def error(kind, at, what, owner="", url="", causes=()):
	"""CAUSES (Stage 931): what failed in it, by name, where one key stands for many things (main's holds, its runs)."""
	return {"kind": kind, "at": at, "what": what, "owner": owner or TOOL_OWNER.get(kind, "?"), "url": url, "causes": sorted(causes)}


# --- whose it is

def lane_ref(ref):
	"""(Stage 1434) A train's ref by its lane: one its records moved is judged on land/train-moved (train.py's moved_ref), the
	same lane's. On 2026-12-25 a failed train's row came back after the next had passed there and landed."""
	return re.sub(r"^land/train-moved", "land/train", ref or "")


def branch_of(ref):
	"""The stage's branch a run's ref is of (stage-N, gate/stage-N/SHA, run/stage-N/SHA), or ""."""
	m = re.match(r"(?:(?:gate|run|land)/)?(stage-\d+)(?:/|$)", ref or "")
	return m.group(1) if m else ""


def session_named(word, names):
	"""The live session WORD (a claim's or a status line's who: flow-apart, mishap-3, dev-cycle) names, or ""."""
	w = (word or "").lower()
	if w == REPOSITORY:  # (Stage 885) a claim made in the main checkout is signed by its folder: no session's name
		return ""
	head = re.split(r"[-_ ]", w)[0]
	for cand in (RENAMED.get(w), RENAMED.get(head), w, head):
		for n in names:
			if cand and cand.lower() == n.lower():
				return n
	return ""


def owner_of(branch, claims, lines, names):
	"""The session a stage's branch is of: who last said its status on it, else who claimed its number, else ?."""
	said = [s for s in lines if s.get("branch") == branch and s.get("who")]
	m = re.search(r"\d+", branch or "")
	claimed = [c for c in claims if m and c.get("n") == int(m.group())]
	for word in [s["who"] for s in sorted(said, key=lambda s: -s.get("at", 0))] + [c.get("who") for c in claimed]:
		got = session_named(word, names)
		if got:
			return got
	return "?"


# --- the signals: each {key: error} from plain data, so the self-test can hand it any

def trial(title):
	"""(Stage 874) Whether a remote run's TITLE ("remote: check lsf=...") says a session trying its own work: named tests,
	or a command that is no make target. A whole area's check, a make target and a title not known are none."""
	said = re.match(r"remote: (.+)", title or "")
	return bool(said) and (bool(re.search(r"\b(l?tc|lsf|regex)=", said[1])) or not re.match(r"(check|make)\b", said[1]))


def early_runs(lines):
	"""(Stage 874) The tips (nine digits) of the trains' early runs that moved on, by the conductor's log."""
	return {m[1] for line in lines if (m := re.search(r"early run on ([0-9a-f]{9}): its tip moved to", line))}


OWED_S = 10 * MIN  # (Stage 1237) a train's merges and their marks are said within this of its push


def owed_records(lines):
	"""(Stage 1237) {a train's tip (nine digits): the experiments whose records or points its merges put in doubt}, by the
	conductor's log: it is pushed for its early run before they are checked, and made again, on its tip."""
	marks, owed = [], {}
	at = lambda t: calendar.timegm(time.strptime("2000-" + t, "%Y-%m-%d %H:%M:%S"))
	for line in lines:
		m = re.match(r"(\d\d-\d\d \d\d:\d\d:\d\d) train: (?:stage-\S+: (?:its merge (?:marks|puts) (.+?)'s (?:records|points)"
		             r"|its records of ([a-z0-9_, ]+) were made before main's|boarded on its gate's 'records' \(([a-z0-9_, ]+))|([0-9a-f]{9}) pushed to land/)", line)
		if m and not m[5]:  # (Stage 1260) the last two: a branch's own records that the train makes again
			marks.append((at(m[1]), set(re.split(r",\s*", (m[2] or m[3] or m[4]).strip(", ")))))
		elif m:
			owed[m[5]] = set().union(*(ids for t, ids in marks if 0 <= at(m[1]) - t <= OWED_S))
	return owed


KNOWN_OLD_S = 6 * HOUR  # (Stage 1251) main's known failures as the conductor last read them are used while younger than this


def known_now(got, now):
	"""(Stage 1251) {entry: its trees} of main's known failures (land/main_known.json, GOT), those the trains still excuse."""
	if now - got.get("at", 0) > KNOWN_OLD_S or not isinstance(got.get("known"), dict):
		return {}
	return {n: ci.run_kinds(i) or None for n, i in got["known"].items() if not i.get("expired")}


def known_then(got, now):
	"""(Stage 1360) {entry: {its tree ("" any): until when}} of what main mended in the last day (GOT's "mended", tools/alarms.py): a
	run begun before that may have failed by main's own fault, as the conductor judges it too."""
	if now - got.get("at", 0) > KNOWN_OLD_S:
		return {}
	return {n: {t: e[1] for t, e in alarms.ends_of(i).items()} for n, i in (got.get("mended") or {}).items()}


def in_trees(held, tree):
	"""(Stage 1596) Whether an entry HELD to be main's (a tree, several, None: any) is so in TREE."""
	return held is None or tree in ([held] if isinstance(held, str) else held)


def owed_alone(found, ids, known=()):
	"""(Stage 1237) Whether a run FOUND to have failed (ci.py run_failures) did so by golden records of IDS alone, which its
	train makes again (IDS None: a branch's gate, or a train that owes none), or (Stage 1251) by main's KNOWN failures, each in
	its own tree, or by the times and the sessions that a train owing records makes again too (tools/train.py, Stage 1244)."""
	def ok(tree, n):
		if n in known and in_trees(known[n], tree):
			return True
		m = re.match(r"verify_golden\.([a-z0-9_]+?)(\.\d+)?$", n)
		return ids is not None and bool(m[1] in ids if m else re.match(r"lab_tests\.times\.\d+$", n))
	pairs = [(t, n) for t, v in found.get("entries", {}).items() for n in v]
	return bool(pairs) and not found.get("why") and all(ok(t, n) for t, n in pairs)


KNOWN_ALONE = "main's known failures alone"
WALK_STOOD = "only what stood in main's earlier walks"  # (Stage 1896) the cause of a red walk with nothing new in it


def of_runs(runs, jobs_of, now, own, landed=(), early=(), owed=None, fails_of=None, known=None, mended=None):
	"""GitHub's runs, the newest first as gh gives them. JOBS_OF(id) a run's jobs. EARLY: `early_runs`. OWED:
	`owed_records`; FAILS_OF(id, its failed jobs) what a run failed on, asked only where something could excuse it: a train that
	has records owed, or any branch or train while main has KNOWN failures (`known_now`). Main's own runs are never excused."""
	def excused(r, red):
		ids = (owed or {}).get(r["headSha"][:9]) or None
		then = {n: {t for t, until in ends.items() if iso_s(r["createdAt"]) < until} for n, ends in (mended or {}).items()}  # (Stage 1360)
		then = {n: None if "" in ts else ts for n, ts in then.items() if ts}
		for n, held in (known or {}).items():  # (Stage 1596) in the kinds of run of both
			then[n] = None if held is None or then.get(n, ()) is None else {*then.get(n, ()), *([held] if isinstance(held, str) else held)}
		return bool((ids or known or then) and fails_of) and owed_alone(fails_of(r["databaseId"], red), ids, then)
	def causes(r, red, else_):
		"""(Stage 1271) What a red run of main's failed by: one word where main's KNOWN failures alone did it, each of which has its
		own row (main_entry), so the row noted stays noted at the next land's run; else ELSE_, which asks for a new look."""
		return [KNOWN_ALONE] if known and fails_of and owed_alone(fails_of(r["databaseId"], red), None, known) else else_
	def walk_stood(r):
		"""(Stage 1896) Whether a red walk of main's found only what its earlier walks had: its last job (smooth.yml), red where anything is new,
		did not fail, and nothing but the judging did. Such a walk is red by rows that stand, each told when it was first seen."""
		return r["workflowName"] == "smooth" and [j["name"] for j in jobs(r) if j.get("conclusion") in ("failure", "timed_out", "cancelled")] == ["judged"]
	def incomplete(r, red):
		"""(Stage 1659) What a red run of main's never ran, by its shards' results: such a run says nothing of those entries, whatever
		it failed on. (2026-12-27: 1,058 of the sanitizers' 4,750 never started, and the run was read as one known failure.)"""
		found = fails_of(r["databaseId"], red) if fails_of and r["workflowName"] in SHARDED else {}
		n, lost = found.get("unended", 0), [w for w in found.get("why") or [] if "shards left no results" in w]
		return "".join([f"; INCOMPLETE: {n} entries never ended"] * bool(n) + [f"; INCOMPLETE: {w}" for w in lost])
	runs = [r for r in runs if not (r["workflowName"] == "preland" and r["headSha"][:9] in early)]
	out, by, asked = {}, {}, [0]

	def jobs(r):
		asked[0] += 1
		return jobs_of(r["databaseId"]) if asked[0] <= JOBS_READ else []
	for r in sorted(runs, key=lambda r: r["createdAt"], reverse=True):
		by.setdefault((r["workflowName"], lane_ref(r["headBranch"])), []).append(r)
	done = lambda r: r.get("conclusion") in ("success", "failure", "timed_out", "startup_failure")
	newest_gate = {}
	for (wf, ref), rs in by.items():
		if wf in ("stage", "remote") and branch_of(ref):  # a branch's gates run on stage-N or on gate/stage-N/SHA
			newest_gate.setdefault((wf, branch_of(ref)), []).extend(rs)
	for (wf, b), rs in newest_gate.items():
		rs.sort(key=lambda r: r["createdAt"], reverse=True)
		live = [r for r in rs if r.get("conclusion") != "cancelled"]
		if live and done(live[0]) and live[0]["conclusion"] != "success" and b not in landed:
			r, end = live[0], iso_s(live[0]["updatedAt"])
			later = wf == "remote" and any(g["createdAt"] > r["createdAt"] and g["headSha"] != r["headSha"]
			                               for g in newest_gate.get(("stage", b), []))  # (the branch moved on: its gate judges it)
			if now - end < RUN_OLD_S and not later and (wf == "stage" or (now - end > REMOTE_LEFT_S and not trial(r.get("displayTitle")))) \
					and not (wf == "stage" and excused(r, None)):  # (Stage 1251) the conductor boards such a branch (Stage 337)
				kind = "gate_failed" if wf == "stage" else "remote_failed"
				out[f"{kind}:{b}:{r['headSha'][:9]}"] = error(kind, end, f"{b}'s {'gate' if wf == 'stage' else 'remote run'} "
				    f"failed on {r['headSha'][:9]}, nothing newer under way", own(b), r["url"])
	for (wf, ref), rs in by.items():
		if wf == "stage":
			lost = {}
			for r in rs:
				if r.get("conclusion") == "cancelled" and now - iso_s(r["createdAt"]) < RUN_OLD_S:
					lost.setdefault(r["headSha"], []).append(r)
			for sha, c in lost.items():
				ended = any(done(r) for r in rs if r["headSha"] == sha)
				if len(c) >= LOOP_LEAST and not ended and rs[0]["headSha"] == sha:
					out[f"gate_loop:{ref}:{sha[:9]}"] = error("gate_loop", iso_s(c[-1]["createdAt"]), f"{ref}'s gate on "
					    f"{sha[:9]} asked and cancelled {len(c)} times, never finished", url=c[0]["url"])
		if wf in MAIN_WORKFLOWS and ref == "main":
			fin = [r for r in rs if done(r)]
			if fin and fin[0]["conclusion"] != "success":
				out[f"main_red:{wf}"] = error("main_red", iso_s(fin[0]["updatedAt"]), f"main's {wf} failed at "
				    f"{fin[0]['headSha'][:9]}{incomplete(fin[0], None)}", "?", fin[0]["url"], [WALK_STOOD] if walk_stood(fin[0]) else causes(fin[0], None, [fin[0]["url"]]))
		if wf in FINISH_H and ref == "main":
			last = max([iso_s(r["updatedAt"]) for r in rs if done(r)], default=0)
			if now - last > FINISH_H[wf] * HOUR:
				n = sum(1 for r in rs if r.get("conclusion") == "cancelled" and iso_s(r["createdAt"]) > last)
				out[f"main_unverified:{wf}"] = error("main_unverified", last + FINISH_H[wf] * HOUR if last else now,
				    f"main's {wf} has finished no run {'for ' + ago(now - last) if last else 'among those read'} "
				    f"({n} cancelled since)", url=rs[0]["url"])
		if wf in LAND_FINISH_H and ref == "main":  # (Stage 935) by the runs begun since the last that finished, so a night with no land is none
			began = max([iso_s(r["createdAt"]) for r in rs if done(r)], default=0)
			later = [r for r in rs if iso_s(r["createdAt"]) > began]
			first = min([iso_s(r["createdAt"]) for r in later], default=now)
			if now - first > LAND_FINISH_H[wf] * HOUR:
				n = sum(1 for r in later if r.get("conclusion") == "cancelled")
				out[f"main_unverified:{wf}"] = error("main_unverified", first + LAND_FINISH_H[wf] * HOUR, f"main's own gate has judged no "
				    f"land for {ago(now - first)}: {len(later)} runs begun since the last that finished, {n} of them cancelled", "Gate", later[0]["url"])
		if wf == "preland" and ref.startswith("land/train"):
			fin = [r for r in rs if done(r)]
			if fin and fin[0]["conclusion"] != "success" and now - iso_s(fin[0]["updatedAt"]) < RUN_OLD_S and not excused(fin[0], None):
				r = fin[0]
				out[f"train_failed:{r['headSha'][:9]}"] = error("train_failed", iso_s(r["updatedAt"]),
				    f"the train {r['headSha'][:9]} ({ref}) failed, none on its lane passed since", url=r["url"])
		for r in rs:
			if r.get("status") == "completed":
				continue
			age = (now - iso_s(r["createdAt"])) / MIN
			bound = LONG_MIN.get(wf)
			watched = (wf == "preland" and ref.startswith("land/train")) or (wf in MAIN_WORKFLOWS and ref == "main")
			who = own(branch_of(ref)) if branch_of(ref) else "Gate"
			if not bound or r.get("status") == "pending" or not (watched or age > min(bound, JOB_LONG_MIN.get(wf, bound))):
				continue
			js = jobs(r)
			red = [j for j in js if j.get("conclusion") in ("failure", "timed_out")]
			wait = [j for j in js if j.get("status") in ("queued", "waiting", "pending")]
			if red and watched:  # GitHub says "queued" or "in_progress" while one job waits, whatever the others found
				names = ", ".join(sorted(j["name"] for j in red if "verdict" not in j["name"])[:4]) or red[0]["name"]
				first = min(iso_s(j.get("completed_at")) or now for j in red)
				if wf == "preland" and excused(r, len(red)):
					pass
				elif wf == "preland":
					out[f"train_failed:{r['headSha'][:9]}"] = error("train_failed", first, f"the train {r['headSha'][:9]} "
					    f"({ref}) has failed jobs, its run still {r['status']} ({len(wait)} jobs waiting): {names}", url=r["url"])
				else:
					out[f"main_red:{wf}"] = error("main_red", first, f"main's {wf} has failed jobs at "
					    f"{r['headSha'][:9]}, its run still {r['status']}: {names}{incomplete(r, len(red))}", "?", r["url"],
					    [WALK_STOOD] if walk_stood(r) else causes(r, len(red), [r["url"]] + [re.sub(r" \(\d+\)$", "", j["name"]) for j in red if "verdict" not in j["name"]]))
			slow = [j for j in js if j.get("status") == "in_progress" and j.get("started_at")
			        and (now - iso_s(j["started_at"])) / MIN > JOB_LONG_MIN.get(wf, 1e9)]
			if age > bound or slow:
				at = min([iso_s(j["started_at"]) + JOB_LONG_MIN[wf] * MIN for j in slow] + [now])
				if age > bound:
					at = min(at, iso_s(r["createdAt"]) + bound * MIN)
				why = (f"its job {slow[0]['name']} runs for {ago(now - iso_s(slow[0]['started_at']))}" if slow else
				       f"{r['status']} for {ago(age * MIN)} (usually under {bound} min), {len(wait)} of {len(js)} jobs waiting")
				out[f"run_long:{r['databaseId']}"] = error("run_long", at, f"{wf} on {ref}: {why}", who, r["url"])
	return out


HELD_LINE = re.compile(r"^(\d\d-\d\d \d\d:\d\d:\d\d) train: the train ([0-9a-f]{9}): (?:passed; held until the (\S+) lane's|held \d+ s for)")


def held_trains(lines, now):
	"""(Stage 964) The conductor's log's trains that passed and are held for another lane's still: {tip: (since, that lane)}."""
	out = {}
	for line in lines:
		m = HELD_LINE.match(line)
		if m and m[3]:
			at = time.mktime(time.strptime(f"{time.localtime(now).tm_year}-{m[1]}", "%Y-%m-%d %H:%M:%S"))
			out[m[2]] = (at if at <= now + HOUR else at - 365 * 24 * HOUR, m[3])
		elif m:
			out.pop(m[2], None)
	return {t: h for t, h in out.items() if now - h[0] < 3 * HOUR}  # (a conductor ended says no end)


def made_on(entry):
	"""The stages (numbers, as text) queued ENTRY's tip is made on, as the conductor reads them (Stage 687)."""
	import train
	return train.stages_in(entry["tip"], train.UNRELEASED)


def hold_cycles(queue, on=made_on):
	"""(Stage 1044) The circles in the holds of QUEUE's entries: [([branches], [(one, how, the other)])]. Read from what the
	conductor holds by, not from what it says. Branches queued to board together ("with") are one: a hold inside is none.
	(Stage 1058) Nor is "behind" one made on the branch itself: the conductor drops it at its next round (Stage 1043)."""
	names, by_stage, group = {e["branch"] for e in queue}, {}, {e["branch"]: e["branch"] for e in queue}
	for e in queue:
		by_stage[(re.search(r"\d+", e["branch"]) or ["?"])[0]] = e["branch"]

	def top(b):
		while group[b] != b:
			b = group[b]
		return b
	said, to = [], {}
	for e in queue:
		if e.get("with") in names:
			group[top(e["branch"])] = top(e["with"])
	under = {e["branch"]: {by_stage[n] for n in on(e) if n in by_stage} - {e["branch"]} for e in queue}
	for e in queue:
		b = e["branch"]
		said += [(b, "behind", x) for x in e.get("behind") or () if x in names and b not in under[x]]
		said += [(b, "made on", x) for x in sorted(under[b])]
	for a, _, b in said:
		if top(a) != top(b):
			to.setdefault(top(a), set()).add(top(b))

	def reach(a):
		seen, todo = set(), list(to.get(a, ()))
		while todo:
			x = todo.pop()
			if x not in seen:
				seen.add(x)
				todo += to.get(x, ())
		return seen
	far = {a: reach(a) for a in to}
	out = []
	for ring in sorted({tuple(sorted(x for x in far[a] if a in far.get(x, ()))) for a in far if a in far[a]}):
		out.append((sorted(b for b in names if top(b) in ring), [(a, how, b) for a, how, b in said
		            if top(a) != top(b) and top(a) in ring and top(b) in ring]))
	return out


def cycle_said(ring, why):
	return (f"{', '.join(ring)} hold each other in the queue: " + "; ".join(f"{a} is {how} {b}" for a, how, b in why)
	        + ": none can board until one is taken out (make land-out on it), merged with the other, and queued again")


def cycle_alarms(cycles, owner):
	"""tools/alarms.py's [(key, owner branches, summary, question)] of `hold_cycles`' CYCLES."""
	return [("cycle:" + "+".join(ring), ring, f"ALARM: {cycle_said(ring, why)}. Owners: " + ", ".join(dict.fromkeys(owner(b) for b in ring)) + ".",
	         "Tell the owner to take out the branch that is made on the other, now.") for ring, why in cycles]


def of_cycles(cycles, queue, own):
	at = {e["branch"]: e.get("tip_at") or e.get("at") or 0 for e in queue}  # (since the last of them was queued as it is)
	return {"hold_cycle:" + "+".join(ring): error("hold_cycle", max(at[b] for b in ring), cycle_said(ring, why), own(ring[0]))
	        for ring, why in cycles}


def idle_lanes(queue, states, kind_of, riding, since, now, boards=lambda kind, entries: entries):
	"""(Stage 1117) {kind: [branches]} of the lanes' kinds with branches ready (queued, not held behind another, on no train)
	and no train, and {kind: when it was first seen so}. RIDING {lane: the branches of its train}; SINCE the last look's.
	(Stage 1133) BOARDS: those of a kind's entries its lane may board now; one held for a set made again is not ready."""
	on = {b for bs in riding.values() for b in bs}
	busy = {lane.rsplit("-", 1)[0] if lane[-1:].isdigit() else lane for lane, bs in riding.items() if bs}
	ready = {}
	for e in queue:
		b = e["branch"]
		if b not in on and not (states.get(b) or {}).get("train_held"):
			ready.setdefault(kind_of(e), []).append(e)
	ready = {k: [e["branch"] for e in boards(k, es)] for k, es in ready.items() if k not in busy}
	ready = {k: bs for k, bs in ready.items() if bs}
	return ready, {k: since.get(k, now) for k in ready}


def of_lanes(ready, since, now):
	"""(Stage 1117) On 2026-12-24 the game lane's thread ended without a word at 00:44 and the tools lane's lines hid it: the
	log was never still, and the queue said "queued"."""
	return {f"lane_idle:{k}": error("lane_idle", since[k] + LANE_IDLE_S, f"no train on the {k} lanes for {ago(now - since[k])}, and "
	        f"{len(bs)} branches ready: {', '.join(bs[:6])}") for k, bs in ready.items() if now - since[k] > LANE_IDLE_S}


def lanes_now(d, queue, states, now):
	import train
	riding = {w: train.lane_elsewhere(w) or [] for w in train.LANES}
	path = os.path.join(d, "lanes_idle.json")
	names = {e["branch"] for e in queue}

	def boards(kind, entries):  # (Stage 1133) as the conductor asks it (Stage 1122), its words kept out of the ledger's
		with contextlib.redirect_stdout(io.StringIO()):
			return train.remade_apart(kind, entries, names)
	ready, since = idle_lanes(queue, states, train.lane_of_entry, riding, load(path, {}), now, boards)
	with open(path + f".{os.getpid()}", "w") as f:
		json.dump(since, f)
	os.replace(path + f".{os.getpid()}", path)
	return of_lanes(ready, since, now)


def conductor_alive(d):
	"""(Stage 1117) Whether a process holds conductor.lock (train.py's); asked with a shared lock, let go at once."""
	try:
		with open(os.path.join(d, "conductor.lock")) as f:
			fcntl.flock(f, fcntl.LOCK_SH | fcntl.LOCK_NB)
			return False
	except BlockingIOError:
		return True
	except OSError:
		return False


def of_land(queue, states, news, log_at, now, own, passed_held=(), alive=False):
	"""The land's queue [{branch}], states {branch: state}, news [{at, stages, subjects}], the conductor's log's time; ALIVE:
	whether its process is."""
	out, queued = {}, {e.get("branch") for e in queue}
	for b, s in states.items():
		what, at = s.get("train"), s.get("train_at", 0)
		if what in ("conflict", "records", "failed", "version", "stopped") and b not in queued and now - at < OUT_OLD_S:
			out[f"out_of_queue:{b}:{int(at)}"] = error("out_of_queue", at, f"{b} out of the queue ({what}: "
			    f"{(s.get('train_hint') or '')[:180]})", own(b), s.get("train_url", ""))
		# (Stage 916) land/stage-N.json's train_held (Stage 915): 882 stood 1.3 h so, its list saying "queued"
		held = s.get("train_held") or ""
		if b in queued and "not queued" in held and now - s.get("train_held_at", now) > HELD_S:
			out[f"held_in_queue:{b}"] = error("held_in_queue", s["train_held_at"] + HELD_S, f"{b} is in the queue and held: {held[:200]}", own(b))
	# (Stage 964) 2026-12-23: 957's train waited for its own protection, and three passed trains for 957, 40 minutes unseen
	long = {t: h for t, h in dict(passed_held).items() if now - h[0] > PASSED_HELD_S}
	if queue and long:
		first = min(at for at, _ in long.values())
		out["land_held"] = error("land_held", first + PASSED_HELD_S, f"{len(long)} passed trains held before their land for "
		    f"{ago(now - first)} at most: " + ", ".join(f"{t} for the {l} lane's" for t, (_, l) in sorted(long.items(), key=lambda x: x[1]))
		    + " (does one wait for itself? land/train.protected.json)", causes=sorted(long))
	if queue:
		tooling = re.compile(r"Tooling only|Docs only|A record alone")
		game = [n["at"] for n in news if any(not tooling.search(t) for t in (n.get("subjects") or {"": ""}).values())]
		since = max(max(game, default=0), min(e.get("at") or now for e in queue))
		if now - since > STALL_S:
			out["land_stalled"] = error("land_stalled", since + STALL_S, f"{len(queue)} branches queued and none that changes "
			    f"the game landed for {ago(now - since)}")
		most = CONDUCTOR_ALIVE_S if alive else CONDUCTOR_S
		if log_at and now - log_at > most:
			out["conductor_down"] = error("conductor_down", log_at + most, f"{len(queue)} branches queued and the "
			    f"conductor has written nothing for {ago(now - log_at)}" + (", its process alive" if alive else ", no process of it"))
	return out


def of_behind(pushed, now, own):
	"""(Stage 1197) PUSHED [(branch, queued tip, origin's tip, its time, [the subjects past the queued tip])]: a queued branch
	whose newer commits its train will not take."""
	return {f"queued_behind:{b}:{tip[:9]}": error("queued_behind", at + BEHIND_S, f"{b} is queued at {tip[:9]}, and its branch is at "
	        f"{head[:9]} ({len(more)} on: {'; '.join(more)[:160]}): its train takes the older one: make land again", own(b))
	        for b, tip, head, at, more in pushed if now - at > BEHIND_S}


def pushed_past(queue, git=None):
	"""(Stage 1197) of_behind's rows of the QUEUE, by this repository's origin/ refs: a tip that is not an ancestor of its
	branch's (made anew, or not fetched yet), or whose files are the same (a sign-off's empty commit), is none."""
	here = os.path.dirname(os.path.abspath(__file__))
	git = git or (lambda *a: subprocess.run(["git", *a], cwd=here, capture_output=True, text=True))
	out = []
	for e in queue:
		b, tip = e.get("branch"), e.get("tip")
		head = git("rev-parse", "--verify", "-q", f"refs/remotes/origin/{b}").stdout.strip()
		if not tip or not head or head == tip or git("merge-base", "--is-ancestor", tip, head).returncode:
			continue
		if git("diff", "--quiet", tip, head).returncode == 0:
			continue
		more = git("log", "--first-parent", "--format=%s", f"{tip}..{head}").stdout.splitlines()
		out.append((b, tip, head, float(git("log", "-1", "--format=%ct", head).stdout), more))
	return out


def of_main_fails(rows, closed):
	"""(Stage 1022) Main's own failures, by entry: ROWS [{at, main, entries, log}] later than the entry's last fix in CLOSED."""
	last, by, out = {}, {}, {}
	for h in closed:
		if h.get("kind") == "main_fails" and h["fixed"] >= last.get(h["key"], h)["fixed"]:
			last[h["key"]] = h
	for r in sorted(rows, key=lambda r: r["at"]):
		for e in r.get("entries", []):
			k = f"main_fails:{e}"
			if r["at"] > last.get(k, {"fixed": 0})["fixed"]:
				by.setdefault(k, []).append(r)
	for k, rs in by.items():
		out[k] = error("main_fails", rs[0]["at"], f"{k.split(':', 1)[1]} fails on main alone ({len(rs)} times, last at "
		    f"{str(rs[-1].get('main'))[:9]}; {rs[-1].get('log')})", last.get(k, {}).get("owner", "?"))
	return out


def of_known(got, now):
	"""(Stage 1271) A row for each test of main's known failures (land/main_known.json, GOT), the trains' excuse over or not."""
	if now - got.get("at", 0) > KNOWN_OLD_S or not isinstance(got.get("known"), dict):
		raise ValueError("main_known.json is old or not whole")
	by, out = {}, {}
	for n, i in got["known"].items():
		by.setdefault(re.sub(r"^([a-z_]+\.[a-z_0-9]+\.\d+)\.\d+$", r"\1", n), []).append((n, i))
	for test, es in by.items():
		since = min(iso_s(i["since_at"]) if i.get("since_at") else now for _, i in es)
		trees = sorted({t for _, i in es for t in ci.run_kinds(i) or ["?"]})
		out[f"main_entry:{test}"] = error("main_entry", since, f"{test} fails on main ({', '.join(trees)}; {len(es)} "
		    f"entr{'y' if len(es) == 1 else 'ies'}, first seen at {str(es[0][1].get('since'))[:9]}; the last run {es[0][1].get('run')})"
		    + (": the trains excuse it no longer" if any(i.get("expired") for _, i in es) else ""), causes=trees)
	return out


def of_known_wrongs(rows, now):
	"""(Stage 1475) A row for each id of main's known wrongs (tools/known_wrongs.py's registry, ROWS), with its owner."""
	by, out = {}, {}
	for r in rows:
		by.setdefault(r["id"], []).append(r)
	for i, rs in by.items():
		files = sorted({f"{os.path.basename(r['file'])}:{(r.get('lines') or ['?'])[0]}" for r in rs})
		until = rs[0].get("until") or "kept"
		out[f"known_wrong:{i}"] = error("known_wrong", now, f"{i}: {len(rs)} test case{'s' if len(rs) > 1 else ''} known wrong "
		    f"({', '.join(files)}); until: {until}; {rs[0].get('decided', '?')}"
		    + "".join(f"; follow-up: {f}" for f in sorted({r['follow_up'] for r in rs if r.get('follow_up')})), owner=rs[0].get("owner", ""), causes=files)
	return out


def of_puzzles(rec, today, now):
	"""(Stage 1750) A row for each puzzle past its date at TODAY in REC (docs/roadmap/puzzles_written.json), with its owner."""
	import written_puzzles
	return {f"puzzle_late:{n}": error("puzzle_late", now, f"puzzle {n}, due {until}: {what} (tools/written_puzzles.py show {n})", owner=who)
	        for n, who, until, what in written_puzzles.late(rec, today)}


def puzzles_now(now):
	"""main's own file (none before Stage 1750 is on main: no rows)."""
	import datetime
	here = os.path.dirname(os.path.abspath(__file__))
	got = subprocess.run(["git", "show", "origin/main:docs/roadmap/puzzles_written.json"], cwd=here, capture_output=True, text=True)
	if got.returncode != 0:
		if "does not exist" in got.stderr or "exists on disk, but not in" in got.stderr:
			return {}
		raise OSError(got.stderr.strip()[:200])
	return of_puzzles(json.loads(got.stdout), datetime.datetime.fromtimestamp(now, datetime.timezone.utc).date(), now)


def of_ratios(pace, table, now):
	"""(Stage 1598) A row for the short experiments of PACE (data/pace.json) that TABLE (tools/ci/pace_arm.json) has no ratio of,
	or not of every count (the tap, 2026-12-26: each behaviour stage's ask fell back to the Mac)."""
	import check_pace
	none = sorted(i for i in check_pace.shorts(pace["experiments"])
	              if any(k not in table["ratios"].get(i, {}) for k in ("work_all", "work_most", "x100_work_all", "x100_work_most")))
	return {"no_ratio:pace_arm": error("no_ratio", now, f"{len(none)} short experiment{'s have' if len(none) > 1 else ' has'} no whole ratio in "
	        f"tools/ci/pace_arm.json ({', '.join(none[:8])}): no behaviour stage's gate counts its whole pace; `tools/pace_arm.py ratios --write` "
	        "once three of main's tips have counted it, as a stage", owner="Watch", causes=none)} if none else {}


def ratios_now(now):
	here, got = os.path.dirname(os.path.abspath(__file__)), []
	for path in ("data/pace.json", "tools/ci/pace_arm.json"):
		r = subprocess.run(["git", "show", f"origin/main:{path}"], cwd=here, capture_output=True, text=True)
		if r.returncode != 0:
			raise OSError(r.stderr.strip()[:200])
		got.append(json.loads(r.stdout))
	return of_ratios(*got, now)


def known_wrongs_now(now):
	"""main's registry (none before Stage 1475 is on main: no rows)."""
	here = os.path.dirname(os.path.abspath(__file__))
	got = subprocess.run(["git", "show", "origin/main:native/tests/known_wrongs.json"], cwd=here, capture_output=True, text=True)
	if got.returncode != 0:
		if "does not exist" in got.stderr or "exists on disk, but not in" in got.stderr:
			return {}
		raise OSError(got.stderr.strip()[:200])
	rows = json.loads(got.stdout)["rows"]
	return of_known_wrongs(rows, now)


def land_refused(text):
	"""(Stage 1083) Why a sign-off's own land did not queue its stage (TEXT: inbox/queued/ID.log), or '': its last line."""
	last = (text.strip().splitlines() or [""])[-1]
	return last if re.search(r"conflicts with|make land again|refused|!! ", last) else ""


def queued_logs(folder, ids):
	"""(Stage 1083) {id: why its land refused} of the requests IDS whose log in FOLDER says so."""
	out = {}
	for i in ids:
		try:
			with open(os.path.join(folder, f"{i}.log"), errors="replace") as f:
				out[i] = land_refused(f.read())
		except OSError:
			pass
	return {i: why for i, why in out.items() if why}


def of_inbox(requests, alarms, queue, states, landed, now, own, refused={}):
	"""The inbox's requests and the alarms that hold: a signed stage going nowhere, an alarm not answered."""
	out, queued, signed = {}, {e.get("branch") for e in queue}, {}
	for e in requests:
		b = e.get("branch")
		if e.get("kind", "signoff") == "signoff" and re.match(r"stage-\d+(-[a-z0-9]+)*$", b or ""):
			if b not in signed or e["id"] > signed[b]["id"]:
				signed[b] = e
	for b, e in signed.items():
		at = (e.get("history") or [{}])[-1].get("at", e.get("at", 0))
		why = refused.get(e["id"], "")
		wait = SIGNED_REFUSED_S if why else SIGNED_IDLE_S
		if e.get("status") == "signed" and b not in queued and b not in landed and not (states.get(b) or {}).get("train") \
				and wait < now - at < SIGNED_OLD_S:
			out[f"signed_idle:{b}"] = error("signed_idle", at + wait, f"{b} signed {ago(now - at)} ago (request "
			    f"{e['id']}), neither queued nor landed" + (f": its land did not queue it: {why[:200]}" if why else ""), own(b))
	status = {e["id"]: e.get("status") for e in requests}
	for key, a in alarms.items():
		if not key.startswith("_") and status.get(a.get("id")) == "open" and now - a.get("raised", now) > ALARM_OPEN_S:
			out[f"alarm_open:{key}"] = error("alarm_open", a["raised"] + ALARM_OPEN_S, f"request {a['id']} unanswered: "
			    f"{a.get('what', '')[:160]}")
	late = sorted((e for e in requests if e.get("status") == "open" and now - e.get("at", now) > ASKS_OPEN_S), key=lambda e: e["at"])
	for e in late:  # (Stage 1343) a row each, by when it was asked: a note on one hides no other, nor its next ask
		what = f"stage {e.get('stage')}" if e.get("kind", "signoff") == "signoff" else "a question"
		out[f"asks_open:{e['id']}:{int(e['at'])}"] = error("asks_open", e["at"] + ASKS_OPEN_S, f"request {e['id']} ({what}) not looked "
		    f"at for {ago(now - e['at'])}" + (" (asked again under its id)" if e.get("history") else ""))
	return out


def hung(ps, tickets):
	"""The slots.py runs that wait for slots and stand in no queue: [(pid, seconds, name)] from PS [(pid, parent, seconds,
	command)] and the queue's TICKETS (named by pid). One with a child has its slots and runs."""
	parents = {parent for _, parent, _, _ in ps}
	return [(pid, s, (re.search(r"--name (\S+)", c) or [0, "?"])[1]) for pid, _, s, c in ps
	        if re.match(r"\S*[Pp]ython\S* .*slots\.py run ", c) and pid not in parents and str(pid) not in tickets and s > LOCAL_HUNG_S]


def etime_s(t):
	"""ps's elapsed time ([[DD-]HH:]MM:SS) in seconds."""
	days, _, rest = t.rpartition("-")
	n = 0
	for x in rest.split(":"):
		n = n * 60 + int(x)
	return n + 86400 * int(days or 0)


def overruns(holders, now):
	"""(Stage 943) The runs that hold the Mac's slots far past their estimate: [(holder, seconds held)] of HOLDERS (slots.py's,
	each with its estimate; one with none is not judged)."""
	return [(h, now - h["started"]) for h in holders if h.get("estimate") and h.get("started")
	        and now - h["started"] > max(h["estimate"] + OVERRUN_S, OVERRUN_X * h["estimate"])]


def of_upkeep(loose, at_once, now):
	"""(Stage 1131) The shared repository: LOOSE objects past what its upkeep keeps, or AT_ONCE maintenances of it."""
	why = [f"{at_once} git maintenances run on it at once (one is meant: git config gc.auto 0, maintenance.auto false)"] * (at_once >= REPO_AT_ONCE)
	why += [f"{loose} loose objects: tools/git_upkeep.py does not tidy it (run it by hand and read what it says)"] * (loose >= REPO_LOOSE_MOST)
	return {"repo_upkeep": error("repo_upkeep", now, f"the shared git repository: {'; '.join(why)}")} if why else {}


def of_checkout(path, on, now):
	"""(Stage 1650) The main checkout at PATH, ON the branch it is on ("" where on none). 2026-12-27: detached at 11:28, and the
	train of 12:48 pushed to main and never settled, said in the conductor's log alone."""
	return {} if on == "main" else {"checkout_off_main": error("checkout_off_main", now, f"{path} is on {on or 'no branch'}, not main: a train that "
	    "passes is pushed to main and not settled (where git status is clean there: git switch main)")}


def checkout_now(now):
	git = lambda *a: subprocess.run(["git", *a], cwd=os.path.dirname(os.path.abspath(__file__)), check=True, capture_output=True, text=True).stdout
	path = git("worktree", "list", "--porcelain").splitlines()[0][len("worktree "):]  # (git lists the main one first)
	if os.environ.get("CI") or os.path.basename(path) != REPOSITORY:
		return {}
	return of_checkout(path, git("-C", path, "branch", "--show-current").strip(), now)


def upkeep_now(now):
	said = subprocess.run(["git", "count-objects"], cwd=os.path.dirname(os.path.abspath(__file__)), check=True, capture_output=True, text=True).stdout
	ps = subprocess.run(["ps", "-axo", "command"], capture_output=True, text=True).stdout
	return {**of_upkeep(int(said.split()[0]), len(re.findall(r"^\S*git (?:\S+ )*?maintenance run", ps, re.M)), now), **checkout_now(now)}


def of_fronts(found, own):
	"""(Stage 1963) The focus taken by our Godots: a row a worktree, Watch's where no run has it."""
	import fronts
	out, by = {}, {}
	for t in found:
		by.setdefault(t["worktree"] or "by hand", []).append(t)
	for where, its in by.items():
		out[f"focus_taken:{where}"] = error("focus_taken", min(t["at"] for t in its), f"{len(its)} Godot{'s' if len(its) > 1 else ''} took the focus from the person "
		    f"at this Mac: {'; '.join(fronts.said(t) for t in its[-3:])}: run it through tools/slots.py gpu (docs/WORKFLOW.md)", "Watch" if where == "by hand" else own(where))
	return out


def fronts_now(now, own):
	import fronts
	return of_fronts(fronts.hourly(now), own)


def of_gestures(late, now):
	"""(Stage 1438) One row of the gestures LATE: [(tools/gestures.py's row, since when it is owed)], the oldest first."""
	if not late:
		return {}
	why = sorted({r["owed_why"] for r, _ in late if r.get("owed_why")})
	return {"gesture_owed": error("gesture_owed", late[0][1], f"{len(late)} gestures no beginner has played, the oldest for {(now - late[0][1]) / 24 / HOUR:.1f} days: "
	    f"{', '.join(r['id'] for r, _ in late[:6])}{' ...' if len(late) > 6 else ''} (make gestures)" + (f". Playtest: {'; '.join(why)}" if why else ""))}


def gestures_now(now):
	import gestures
	there, first = gestures.on_main()
	return of_gestures(gestures.late(there, first, now) if there else [], now)


def of_plays(said):
	"""(Stage 1706) The rows of tools/plays.py's alarms SAID: {key: (since when, what)}."""
	return {k: error(k, at, what) for k, (at, what) in said.items()}


def plays_now(now):
	import plays
	return of_plays(plays.on_main(now))


def of_machine(holds, refusals, stuck, now, waits=(), free_gb=None, over=(), large=()):
	"""The Mac: main's holds after a land, the slots' refusals (their times), the sessions nothing will wake."""
	out = {}
	if holds.get("failed"):
		out["main_hold"] = error("main_hold", holds.get("at", now), f"main's {', '.join(holds['failed'])} hold failed at "
		    f"{str(holds.get('sha'))[:9]} (verify/holds.log)", "?", causes=[f"{c} {r:.2f}" if r else c for c, r in
		    ((holds.get("asked") or {}).get("causes") or {}).items()])  # (Stage 868: a figure stays as asked until it is worse)
	recent = [t for t in refusals if now - t < HOUR]
	if len(recent) >= REFUSED_MOST:
		out["slots_refused"] = error("slots_refused", sorted(recent)[REFUSED_MOST - 1], f"{len(recent)} runs refused the Mac's "
		    "slots in the last hour")
	for pid, s, name in waits:
		out[f"local_hung:{pid}"] = error("local_hung", now - s, f"pid {pid} ({name}) waits for the Mac's slots for {ago(s)}, "
		    "in no queue: it never starts (lsof -a -p PID -d cwd: whose)")
	for h, s in over:
		out[f"local_overrun:{h['pid']}"] = error("local_overrun", now - s, f"pid {h['pid']} ({h['name'][:90]}, {h.get('worktree') or 'its worktree: lsof -a -p PID -d cwd'}) "
		    f"holds {h.get('slots') or 'a place beside the'} of the Mac's slots for {ago(s)}, its estimate {ago(h['estimate'])}: is it wanted?")
	if free_gb is not None and free_gb < DISK_LOW_GB:
		out["disk_low"] = error("disk_low", now, f"the Mac's disk has {free_gb:.0f} GB free (under {DISK_LOW_GB}): "
		    "tools/worktrees.py prune --yes (landed trees), then clear --yes (build output untouched for a day), by the Judge's standing rule; tell it how much", "Watch")
	for pid, gb, cmd in large:  # (Stage 1586)
		out[f"memory_high:{pid}"] = error("memory_high", now, f"pid {pid} takes {gb:.0f} GB of the Mac's memory (over {memory_cap.OURS_MOST_GB:g}): "
		    f"{cmd} (whose: lsof -a -p PID -d cwd)")
	for name, why in stuck:
		out[f"session_stuck:{name}"] = error("session_stuck", now, f"{name}: {why}", name)
	return out


# --- the sources themselves

def gh_runs():
	import ci
	fields = "databaseId,workflowName,headBranch,headSha,status,conclusion,createdAt,updatedAt,url,displayTitle"
	got = {}
	asks = [["--limit", str(RUNS_READ)]] + [["--workflow", f"{w}.yml", "--branch", "main", "--limit", "60"] for w in (*FINISH_H, *LAND_FINISH_H)] \
		+ [["--status", s, "--limit", "100"] for s in ("queued", "in_progress")]  # one queued since the morning is past the 200
	with concurrent.futures.ThreadPoolExecutor(len(asks)) as pool:  # (each may wait its turn at the shared reader)
		for rows in pool.map(lambda a: json.loads(ci.gh("run", "list", *a, "--json", fields)), asks):
			got.update((r["databaseId"], r) for r in rows)
	return list(got.values())


def gh_jobs(run):
	import ci
	return json.loads(ci.gh("api", f"repos/{ci.repo()}/actions/runs/{run}/jobs?filter=latest&per_page=100")).get("jobs", [])


def gh_fails(run, red, folder=None, ask=None):
	"""(Stage 1237) What a train's RUN failed on: read again only when RED, the count of its failed jobs, has grown."""
	path = os.path.join(folder or cache(), "train_fails.json")
	kept = load(path, {})
	key = f"{run}:{red}"
	if key not in kept:
		if ask is None:
			import ci
			ask = lambda r: ci.run_failures(r, cache=red is None)
		got = ask(run)
		kept = dict(list(kept.items())[-80:], **{key: {"entries": got.get("entries", {}), "why": got.get("why", []), "unended": got.get("unended", 0)}})
		with open(path + ".new", "w") as f:
			json.dump(kept, f)
		os.replace(path + ".new", path)
	return kept[key]


def lines_of(path, most=4 << 20):
	"""A .jsonl's entries, its last MOST bytes'."""
	with open(path, "rb") as f:
		f.seek(max(0, os.path.getsize(path) - most))
		rows = f.read().decode(errors="replace").splitlines()
	got = []
	for row in rows:
		with contextlib.suppress(ValueError):
			got.append(json.loads(row))
	return got


def local_holders():
	import slots
	got = slots.with_estimates(slots.Slots().holders(), slots.history())
	for h in got:
		cwd = subprocess.run(["lsof", "-a", "-p", str(h["pid"]), "-d", "cwd", "-Fn"], capture_output=True, text=True).stdout
		h["worktree"] = (re.search(r"/worktrees/([^/\n]+)", cwd) or [0, ""])[1]
	return got


def local_waits(c):
	rows = subprocess.run(["ps", "-axo", "pid=,ppid=,etime=,command="], capture_output=True, text=True, check=True).stdout.splitlines()
	ps = [(int(a), int(b), etime_s(t), cmd) for a, b, t, cmd in (l.split(None, 3) for l in rows if len(l.split(None, 3)) == 4)]
	return hung(ps, {n.rpartition("-")[2].split(".")[0] for n in os.listdir(os.path.join(c, "slots", "queue"))})


def one_cause(out, queue=()):
	"""A branch's failed gate said once: by the queue where it left it out, else by the gate, not as a signed stage idle too.
	(Stage 1058) Not at all where QUEUE holds the branch at another tip: its owner has mended it and queued it again."""
	tips = {e["branch"]: e.get("tip") or "" for e in queue}
	for k in [k for k, e in out.items() if e["kind"] == "gate_failed"]:
		tip = tips.get(k.split(":")[1])
		if tip and not tip.startswith(k.split(":")[2]):
			del out[k]
	of = lambda kind: {k.split(":")[1]: k for k, e in out.items() if e["kind"] == kind}
	gates, left, idle = of("gate_failed"), of("out_of_queue"), of("signed_idle")
	for b, g in gates.items():
		if b in left:
			out[left[b]]["url"] = out[left[b]]["url"] or out[g]["url"]
			del out[g]
		elif b in idle:
			out[g]["what"] += "; signed, not queued"
			del out[idle[b]]
	return out


def gather(now):
	"""({key: error}, {source: ""} read or {source: why} not)."""
	import alarms
	import inbox
	import land
	import status
	import stuck
	c, out, read = cache(), {}, {}
	d = land.cache_dir()
	names = [s["name"] for s in stuck.sessions()]
	claims, lines = load(os.path.join(c, "peers", "claims.json"), []), status.lines()
	own = lambda b: owner_of(b, claims, lines, names)
	states = {}
	for p in glob.glob(os.path.join(d, "stage-*.json")):
		s = load(p, None)
		if isinstance(s, dict):
			states[os.path.basename(p)[:-5]] = s

	def source(name, kinds, f):
		try:
			out.update(f())
			read[name] = ""
		except Exception as e:  # a ledger that dies of one source is the silence it is here to end
			read[name] = f"{type(e).__name__}: {e}"[:200]
	queue = load(os.path.join(d, "queue.json"), [])
	news = []
	with contextlib.suppress(OSError):
		news = lines_of(os.path.join(c, "peers", "news.jsonl"))
	landed = {f"stage-{n}" for e in news for n in e.get("stages", [])} | {b for b, s in states.items() if s.get("train") == "landed"}
	signed_ = {b: {} for b, _, _ in alarms.signed_requests(now)}  # (Stage 1614) signed, and no train's record of it
	landed |= alarms.tips_on_main({b: s for b, s in {**signed_, **states}.items() if b not in landed})  # (Stage 1457) within another stage's merge
	log = os.path.join(d, "train.log")
	early, held, owed = set(), {}, {}
	with contextlib.suppress(OSError):
		early = early_runs(open(log, errors="replace"))
		held = held_trains(open(log, errors="replace"), now)
		owed = owed_records(open(log, errors="replace"))
	source("github", None, lambda: of_runs(gh_runs(), gh_jobs, now, own, landed, early, owed, gh_fails, *(f(load(os.path.join(d, "main_known.json"), {}), now) for f in (known_now, known_then))))
	source("land", None, lambda: of_land(queue, {b: s for b, s in states.items() if b not in landed}, news, os.path.getmtime(log), now, own, held, conductor_alive(d)))
	source("lanes", None, lambda: lanes_now(d, queue, states, now))
	source("cycles", None, lambda: of_cycles(hold_cycles(queue), queue, own))
	source("behind", None, lambda: of_behind(pushed_past(queue), now, own))
	source("main_known", None, lambda: of_known(load(os.path.join(d, "main_known.json"), {}), now))
	fails = os.path.join(d, "main_fails.jsonl")
	source("main_fails", None, lambda: of_main_fails(lines_of(fails) if os.path.exists(fails) else [], closed_rows(now, now)))
	source("inbox", None, lambda: of_inbox(asked := inbox.requests(), load(os.path.join(d, "alarms.json"), {}), queue, states, landed,
	       now, own, queued_logs(os.path.join(d, "queued"), [e["id"] for e in asked if e.get("status") == "signed"])))
	source("machine", None, lambda: of_machine(load(os.path.join(c, "verify", "holds.json"), {}),
	       [h["at"] for h in lines_of(os.path.join(c, "slots", "history.jsonl")) if h.get("rc") == 75 and h.get("at")], stuck.stuck(now), now, local_waits(c), shutil.disk_usage(c).free / 2**30,
	       overruns(local_holders(), now), memory_cap.large()))
	source("repo", None, lambda: upkeep_now(now))
	source("known_wrongs", None, lambda: known_wrongs_now(now))
	source("puzzles", None, lambda: puzzles_now(now))
	source("gestures", None, lambda: gestures_now(now))
	source("plays", None, lambda: plays_now(now))
	source("fronts", None, lambda: fronts_now(now, own))
	source("ratios", None, lambda: ratios_now(now))
	return one_cause(out, queue), read


SOURCE_OF = {"gate_failed": "github", "remote_failed": "github", "gate_loop": "github", "train_failed": "github", "run_long": "github",
             "main_red": "github", "main_unverified": "github", "out_of_queue": "land", "held_in_queue": "land", "land_stalled": "land", "land_held": "land",
             "conductor_down": "land", "lane_idle": "lanes", "main_fails": "main_fails", "main_entry": "main_known", "hold_cycle": "cycles", "queued_behind": "behind", "signed_idle": "inbox", "alarm_open": "inbox", "asks_open": "inbox", "main_hold": "machine",
             "repo_upkeep": "repo", "checkout_off_main": "repo", "known_wrong": "known_wrongs", "puzzle_late": "puzzles", "gesture_owed": "gestures", "not_played": "plays", "round_owed": "plays", "no_ratio": "ratios", "focus_taken": "fronts", "slots_refused": "machine", "disk_low": "machine", "memory_high": "machine", "local_hung": "machine", "local_overrun": "machine", "session_stuck": "machine"}


# --- the ledger

def merge(led, found, read, now):
	"""The ledger LED {"open": {key: entry}, "unread": {source: since}} with what was FOUND: the entries closed by it."""
	unread = {s: led.get("unread", {}).get(s, now) for s, why in read.items() if why}
	for s, since in unread.items():
		if now - since > SOURCE_S:
			found = {**found, f"source_unread:{s}": error("source_unread", since, f"the ledger's {s} not read: {read[s]}")}
	op, closed = led.setdefault("open", {}), []
	for k, e in found.items():
		was = led.get("was", {}).pop(k, None)  # (Stage 954) held again, in the same words, within the wait it was acknowledged for
		h = op.setdefault(k, was if was and was["what"] == e["what"] and now < was.get("wait_until", 0) else {"seen": now, "state": "new"})
		owner = h["owner"] if h.get("owner_said") or (e["owner"] == "?" and h.get("owner")) else e["owner"]
		h.update(kind=e["kind"], at=min(e["at"], h.get("at", e["at"])), what=e["what"], url=e["url"], owner=owner, gone=0)
		h["causes"] = e.get("causes", [])
		# (Stage 931) said or acknowledged with the causes it had then: one more is a new error under the same key
		fresh = [c for c in h["causes"] if c not in h.setdefault("known", h["causes"])] if h["state"] != "new" else []
		if fresh:
			h.update(state="new", wait_until=0, note="NEW IN IT: " + ", ".join(fresh)[:200])
			h.pop("escalated", None)
	for k in list(op):
		h = op[k]
		if k in found or h["kind"] in BY_HAND or read.get(SOURCE_OF.get(h["kind"], "")):
			continue
		h["gone"] = h.get("gone", 0) + 1
		if h["gone"] >= GONE_READS:
			if h["kind"] in COMES_BACK and now < h.get("wait_until", 0):
				led.setdefault("was", {})[k] = h
			closed.append(dict(op.pop(k), key=k, fixed=now))
	led["was"] = {k: h for k, h in led.get("was", {}).items() if now < h.get("wait_until", 0)}
	led["unread"], led["read_at"] = unread, now
	return closed


def reported(led, what, owner, blocks, now):
	"""The key of the error said by hand: (Stage 874) the open one of the same words, seen again, else a new one."""
	op = led.setdefault("open", {})
	for k, h in op.items():
		if h["kind"] == "reported" and h["what"] == what:
			h["again"], h["blocks"] = now, h.get("blocks") or blocks
			return k
	n = int(now)
	while f"reported:{n}" in op:
		n += 1
	op[f"reported:{n}"] = dict(error("reported", now, what, owner), seen=now, state="new", blocks=blocks)
	return f"reported:{n}"


def is_wait(h):
	"""(Stage 1017) Whether the entry is a branch's wait, not a failure."""
	return h["kind"] in WAITS or (h["kind"] == "out_of_queue" and h["state"] != "new")


def holds(k, h, op):
	"""How many queued branches cannot land for it: as said (errors.py holds), else those the queue holds for its stage."""
	if "holds" in h:
		return h["holds"]
	m = re.search(r"stage-(\d+)", k)
	if not m or h["kind"] == "held_in_queue":
		return 0
	return sum(e["kind"] == "held_in_queue" and bool(re.search(rf"\b{m[1]}\b", e["what"].split("made on", 1)[-1])) for e in op.values())


def rates(rows, now, span=RATE_S):
	"""Of ROWS (open and closed entries), the failures: (opened in SPAN, closed in it, open now, those's median age)."""
	fails = [h for h in rows if not is_wait(h)]
	left = [now - h["at"] for h in fails if not h.get("fixed")]
	return (sum(now - h["seen"] < span for h in fails), sum(bool(h.get("fixed")) and now - h["fixed"] < span for h in fails), len(left), median(left))


def next_of(h, now):
	"""(what to do now, whether it is due) for an open error."""
	who, state = h.get("owner") or "?", h["state"]
	blocks = h["kind"] in BLOCKS or h.get("blocks")
	if state == "new" and h["kind"] in ("gate_failed", "out_of_queue") and now - h["at"] < TOLD_S:
		return f"{who} is told by its own wait; look again in {ago(h['at'] + TOLD_S - now)}", False
	if state == "new":
		if who == "?":
			return "name its owner (errors.py owner), then tell them" + (" and the Judge at once" if blocks else ""), True
		return f"tell {who}" + (" and the Judge at once" if blocks and who not in JUDGE else ""), True
	if blocks and not h.get("escalated"):
		return "tell the Judge at once", True
	if not is_wait(h) and now - h["at"] > FAILURE_OLD_S:  # (Stage 1017) no acknowledgement puts it off, the Judge's own yes does
		if now < h.get("proposed_until", 0):
			return f"the Judge has its proposal; look again in {ago(h['proposed_until'] - now)}", False
		return "to the Judge with a proposal: a new owner, a split, or why it can wait (then errors.py proposed); not to its owner again", True
	last = max(h.get("told", 0), h.get("acked", 0), h.get("escalated", 0))
	if now < h.get("wait_until", 0):
		return f"{who} has it; look again in {ago(h['wait_until'] - now)}", False
	most = PROGRESS_S if h.get("acked") or h.get("escalated") else ANSWER_S
	if now - last > most:
		return ("tell the Judge: " + ("no progress in " if most == PROGRESS_S else "no answer in ") + ago(now - last)), True
	return f"{who} has it; look again in {ago(last + most - now)}", False


def show(led, now, all_=False, out=None):
	out = out or sys.stdout
	op = led.get("open", {})
	rows = sorted(op.items(), key=lambda x: (not next_of(x[1], now)[1], -holds(*x, op), is_wait(x[1]), x[1]["at"]))
	due = 0
	for k, h in rows:
		do, is_due = next_of(h, now)
		due += is_due
		print(f"{'!!' if is_due else '  '} {k} [{h.get('owner', '?')}] {h['state']}, {ago(now - h['at'])} old{f', holds {holds(k, h, op)} landings' if holds(k, h, op) else ''}, first seen "
		      f"{time.strftime('%H:%M', time.localtime(h['seen']))}: {h['what']}" + (f" {h['url']}" if h.get("url") else "")
		      + (f" ({h['note']})" if h.get("note") else "") + f"\n      next: {do}", file=out)
	opened, closed, fails, age = rates([*op.values(), *closed_rows(now, RATE_S)] if out is sys.stdout else list(op.values()), now)
	print(f"errors: {fails} failures open" + (f" (median age {ago(age)})" if fails else "") + f", {len(rows) - fails} waits; {due} due; in {ago(RATE_S)}: "
	      f"{opened} failures opened, {closed} closed" + "".join(f"; {s} not read" for s in led.get("unread", {})), file=out)
	return due


def closed_rows(now, span):
	"""The entries closed in SPAN (the ledger's closed.jsonl)."""
	with contextlib.suppress(OSError):
		return [h for h in lines_of(os.path.join(cache(), "errors", "closed.jsonl")) if now - h["fixed"] < span]
	return []


def median(xs):
	xs = sorted(xs)
	return xs[len(xs) // 2] if xs else None


def measures(rows):
	"""The medians and the worst, in seconds: from an error's start to seen, seen to told, start to fixed."""
	got = {}
	for name, a, b in (("detect", "at", "seen"), ("owner", "seen", "told"), ("fixed", "at", "fixed")):
		xs = [max(0.0, r[b] - r[a]) for r in rows if r.get(a) and r.get(b)]
		got[name] = (len(xs), median(xs), max(xs, default=None))
	return got


@contextlib.contextmanager
def ledger():
	"""The ledger, held by one process while it is changed; written whole when done."""
	p = os.path.join(cache(), "errors")
	os.makedirs(p, exist_ok=True)
	with open(os.path.join(p, "lock"), "a") as lock:
		fcntl.flock(lock, fcntl.LOCK_EX)
		f = os.path.join(p, "ledger.json")
		led = load(f, {})
		yield led
		for h in led.pop("_closed", []):
			with open(os.path.join(p, "closed.jsonl"), "a") as log:
				log.write(json.dumps(h, sort_keys=True) + "\n")
		with open(f + ".tmp", "w") as g:
			json.dump(led, g, indent=1, sort_keys=True)
		os.replace(f + ".tmp", f)


def refresh():
	now = time.time()
	found, read = gather(now)  # outside the lock: GitHub may take its time
	with ledger() as led:
		if led.get("read_at", 0) < now:
			led["_closed"] = merge(led, found, read, now)
		got = json.loads(json.dumps({k: v for k, v in led.items() if k != "_closed"}))
	return got


def one(led, part):
	op = led.get("open", {})
	got = [part] if part in op else [k for k in op if part in k]
	if len(got) != 1:
		sys.exit(f"errors: {part!r} names {len(got)} open errors" + (": " + ", ".join(got) if got else ""))
	return got[0]


def main(argv):
	a = argparse.ArgumentParser(prog="errors.py")
	a.add_argument("--self-test", action="store_true")
	sub = a.add_subparsers(dest="cmd")
	sub.add_parser("list")
	w = sub.add_parser("wait")
	w.add_argument("--most", type=float, default=6 * HOUR)
	for name, extra in (("told", "who"), ("ack", "note"), ("escalated", None), ("owner", "who"), ("fixed", "note"), ("proposed", "note"), ("holds", "n")):
		p = sub.add_parser(name)
		p.add_argument("key")
		if extra:
			p.add_argument(extra, nargs=None if name in ("owner", "proposed", "holds") else "?", default="")
		if name in ("ack", "proposed"):
			p.add_argument("--hours", type=float, default=0 if name == "ack" else 12)
	r = sub.add_parser("report")
	r.add_argument("what")
	r.add_argument("owner")
	r.add_argument("--blocks", action="store_true")
	m = sub.add_parser("measures")
	m.add_argument("--hours", type=float, default=24)
	args = a.parse_args(argv)
	now = time.time()
	if args.self_test:
		return self_test()
	if args.cmd in (None, "list"):
		show(refresh(), now)
		return 0
	if args.cmd == "wait":
		memory_cap.guard("errors.py wait")  # (Stage 1586)
		end = now + args.most
		while True:
			led = refresh()
			if any(next_of(h, time.time())[1] for h in led.get("open", {}).values()):
				show(led, time.time())
				return 0
			if time.time() + READ_EVERY_S > end:
				print("errors: nothing due")
				return 3
			time.sleep(READ_EVERY_S)
	if args.cmd == "measures":
		rows = closed_rows(now, args.hours * HOUR)
		rows += list(load(os.path.join(cache(), "errors", "ledger.json"), {}).get("open", {}).values())
		for name, (n, mid, worst) in measures(rows).items():
			print(f"{name:7s} {n:4d}" + (f"  median {ago(mid)}, worst {ago(worst)}" if n else ""))
		return 0
	with ledger() as led:
		if args.cmd == "report":
			print(reported(led, args.what, args.owner, args.blocks, now))
			return 0
		k = one(led, args.key)
		h = led["open"][k]
		if args.cmd == "told":
			h.update(told=now, state="told")
			if args.who:
				h.update(owner=args.who, owner_said=True)
		elif args.cmd == "ack":
			h.update(acked=now, state="acked", note=args.note)
			h.setdefault("told", now)
			h["wait_until"] = now + args.hours * HOUR
		elif args.cmd == "escalated":
			h.update(escalated=now, state="escalated")
			h.setdefault("told", now)
		elif args.cmd == "owner":
			h.update(owner=args.who, owner_said=True)
		elif args.cmd == "proposed":
			h.update(escalated=now, state="escalated", note=args.note, proposed_until=now + args.hours * HOUR)
			h.setdefault("told", now)
		elif args.cmd == "holds":
			h["holds"] = int(args.n)
		if args.cmd in ("told", "ack", "escalated", "proposed"):
			h["known"] = sorted({*h.get("known", []), *h.get("causes", [])})  # (Stage 931)
		if args.cmd == "fixed":
			led["_closed"] = [dict(led["open"].pop(k), key=k, fixed=now, note=args.note)]
			led["read_at"] = now  # (Stage 1022) a read begun before the fix does not open it again
		print(f"{k}: {args.cmd}")
	return 0


def self_test():
	"""Every kind fires on its signal and not beside it; the ledger's life: new once, told, late, closed."""
	now = iso_s("2026-12-22T23:50:00Z")
	at = lambda m: time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(now - m * MIN))
	ids = iter(range(1, 1000))

	def run(wf, ref, concl, start, end=None, sha="a" * 40, status="completed"):
		return {"databaseId": next(ids), "workflowName": wf, "headBranch": ref, "headSha": sha, "status": status,
		        "conclusion": concl, "createdAt": at(start), "updatedAt": at(end if end is not None else start), "url": "u"}
	kinds = lambda got: sorted({e["kind"] for e in got.values()})
	fired = set()

	def fires(kind, yes, *nos):
		assert kinds(yes) == [kind], (kind, yes)
		assert all(e["at"] <= now for e in yes.values()), yes
		for no in nos:
			assert no == {}, (kind, no)
		fired.add(kind)
	own = lambda b: "Wall"
	R = lambda runs, jobs=(), **k: of_runs(runs, lambda i: list(jobs), now, own, **k)
	job = lambda name, status, concl=None, start=5, end=5: {"name": name, "status": status, "conclusion": concl,
	                                                        "started_at": at(start), "completed_at": at(end)}
	bad = run("stage", "gate/stage-7/abc", "failure", 60, 20)
	fires("gate_failed", R([bad]), R([bad, run("stage", "stage-7", "", 10, status="queued")]),
	      R([bad, run("stage", "stage-7", "success", 15, 2)]), R([bad], landed={"stage-7"}), R([run("stage", "stage-7", "failure", 900, 800)]))
	assert R([bad, run("stage", "stage-7", "cancelled", 10)]), "a cancelled run after it settles nothing"
	fires("remote_failed", R([run("remote", "run/stage-7/x", "failure", 200, 100)]), R([run("remote", "run/stage-7/x", "failure", 40, 20)]))
	assert R([run("remote", "run/stage-7/x", "failure", 200, 100), run("stage", "stage-7", "success", 50, 10, sha="b" * 40)]) == {}
	# (Stage 874) a session's trial of its own work is none; a whole check and a title not known are
	left = lambda title: R([dict(run("remote", "run/stage-7/x", "failure", 200, 100), displayTitle=title)])
	for title in ("remote: check lsf=test_headspace.cpp", "remote: check area=lab ltc=single*,work:*", "remote: check area=all regex=^pass_limits$",
	              "remote: check asan=True tc=*Stage 847*", "remote: CHEM_PROBE_T2=1 timeout 1500 lab_tests"):
		assert trial(title) and left(title) == {}, title
	for title in ("remote: check area=lab", "remote: check area=all asan=True", "remote: make verify-check", "remote", "", None):
		assert not trial(title) and kinds(left(title)) == ["remote_failed"], title
	loop = [run("stage", "stage-7", "cancelled", 10 * i) for i in range(1, 6)]
	fires("gate_loop", R(loop), R(loop[:3]), R(loop + [run("stage", "stage-7", "success", 70, 60)]))
	tr = run("preland", "land/train", "failure", 60, 30)
	fires("train_failed", R([tr]), R([tr, run("preland", "land/train", "success", 20, 5)]), R([run("preland", "land/stage-7", "success", 20, 5)]))
	# (Stage 1434) 2026-12-25 19:08: the next train's early run left out, its final one passed as land/train-moved
	assert R([tr, run("preland", "land/train-moved", "success", 20, 5)]) == {}, "a pass on the lane's moved ref unseen"
	assert kinds(R([tr, run("preland", "land/train-moved-2", "success", 20, 5)])) == ["train_failed"], "another lane's pass"
	assert kinds(R([run("preland", "land/train-moved", "failure", 60, 30)])) == ["train_failed"]
	# (Stage 874) 2026-12-23 00:19: an early run failed, its train on another tip by then; one whose tip stood is the train's
	log = ["12-23 00:00:19 train: the train's early run on " + "a" * 9 + ": its tip moved to bf3ff0666 by its records alone (4 files)",
	       "12-23 00:19:31 train: the train's early run on " + "b" * 9 + ": failed"]
	assert early_runs(log) == {"a" * 9} and R([tr], early=early_runs(log)) == {}
	assert kinds(R([dict(tr, headSha="b" * 40)], early=early_runs(log))) == ["train_failed"]
	# (Stage 1237) 2026-12-24 17:52: 1168's early run, failed by alum and solubility alone, whose points its train made again
	log = ["12-24 17:29:34 train: stage-1168: its merge marks yield, solubility, alum's records (made on both sides): checked on the train's tip",
	       "12-24 17:29:35 train: stage-1168: its merge puts alum, solubility's points in doubt: checked on the train's tip",
	       "12-24 17:29:37 train: " + "a" * 9 + " pushed to land/train while its points are checked: CI's full gate runs on it",
	       "12-24 17:59:37 train: " + "b" * 9 + " pushed to land/train while its points are checked: CI's full gate runs on it"]
	owed = owed_records(log)
	assert owed == {"a" * 9: {"yield", "solubility", "alum"}, "b" * 9: set()}, owed
	# (Stage 1260) 2026-12-24 19:58: 2da85d6da's oxygen_chlorate, said another way, raised the train
	own_ = ["12-24 19:58:59 train: stage-1091: its records of oxygen_chlorate, job were made before main's game files moved: made on the train's tip",
	        "12-24 19:59:00 train: stage-1092: boarded on its gate's 'records' (quota, vacuum): made on the train's tip before its CI",
	        "12-24 19:59:01 train: stage-1093: its records of 40 experiments were made before main's game files moved: left to CI's gate (over 12 to make on the Mac); those CI finds moved made after",
	        "12-24 19:59:04 train: " + "c" * 9 + " pushed to land/train while its points are checked: CI's full gate runs on it"]
	assert owed_records(own_) == {"c" * 9: {"oxygen_chlorate", "job", "quota", "vacuum", "40 experiments"}}, owed_records(own_)
	went = lambda *names, why=(): lambda i, red: {"entries": {"core": list(names)}, "why": list(why)}
	going = [run("preland", "land/train", "", 40, status="queued")]
	red = [job("shard (9)", "completed", "failure"), job("shard (4)", "queued")]
	assert R(going, red, owed=owed, fails_of=went("verify_golden.alum.1", "verify_golden.solubility.2")) == {} == R([tr], owed=owed, fails_of=went("verify_golden.alum.1"))
	for bad_ in (went("verify_golden.alum.1", "lab_tests.a11y.12"), went("verify_golden.boyle"), went("verify_golden.alum.person"), went(), went("verify_golden.alum.1", why=["build: failure"])):
		assert kinds(R(going, red, owed=owed, fails_of=bad_)) == ["train_failed"] == kinds(R([tr], owed=owed, fails_of=bad_))
	assert kinds(R([dict(going[0], headSha="b" * 40)], red, owed=owed, fails_of=went("verify_golden.alum.1"))) == ["train_failed"], "nothing owed"
	# (Stage 1251) 2026-12-24 18:54: stage-843's gate failed by main's known kept.1 and recorder.1.2 alone, and stayed queued
	info = lambda tree="core", **k: {"tree": tree, **k}
	kf = {"at": now - HOUR, "known": {"lab_tests.kept.1": info(), "lab_tests.recorder.1.2": info(), "chem_tests.x.1": info("asan"),
	                                  "lab_tests.old.1": info(expired=True)}}
	known = known_now(kf, now)
	assert set(known) == {"lab_tests.kept.1", "lab_tests.recorder.1.2", "chem_tests.x.1"} and known_now(dict(kf, at=now - 7 * HOUR), now) == {} == known_now({}, now)
	assert R([bad], known=known, fails_of=went("lab_tests.kept.1", "lab_tests.recorder.1.2")) == {}
	# (Stage 1271) main's own run red by those alone: still a row, but one cause, whichever land's run it is
	mr, rj = run("main", "main", "failure", 60, 30), [job("gate (full) / shard-linux (0)", "completed", "failure")]
	mg = run("main", "main", "", 65, status="in_progress")
	of = lambda *n, **k: [R(rs, js, known=known, fails_of=went(*n, **k))["main_red:main"]["causes"] for rs, js in (([mr], ()), ([mg], rj))]
	assert of("lab_tests.kept.1") == [[KNOWN_ALONE]] * 2
	assert all(KNOWN_ALONE not in c for c in of("lab_tests.kept.1", "lab_tests.new.1") + of("lab_tests.kept.1", why=["build: failure"]) + of())
	# (Stage 1896) main's walk red by what stood in its earlier walks: one cause, whichever run's; anything new, or a shard cut, is a new look
	sw = [run("smooth", "main", "failure", 60, 30), run("smooth", "main", "", 65, status="in_progress")]
	js_ = lambda fresh, walk="success": [job("walk (4)", "completed", walk), job("judged", "completed", "failure"), job("new-since-the-last-walks", "completed", fresh)]
	walk_row = lambda r, js: R([r], js)["main_red:smooth"]["causes"]
	assert [walk_row(r, js_("success")) for r in sw] == [[WALK_STOOD]] * 2
	assert all(WALK_STOOD not in walk_row(r, j) for r in sw for j in (js_("failure"), js_("success", "cancelled"), js_("success", "failure")))
	# (Stage 1659) a run that left entries unstarted says so, and is not its known failures alone (run 52086438507)
	cut = lambda *a: {"entries": {"core": ["lab_tests.kept.1"]}, "why": ["1058 entries never ended (4 shards out of time)"], "unended": 1058}
	dead = lambda *a: {"entries": {}, "why": ["2 of 16 shards left no results"], "unended": 0}
	for rs, js in (([mr], ()), ([mg], rj)):
		row = R(rs, js, known=known, fails_of=cut)["main_red:main"]
		assert "INCOMPLETE: 1058 entries never ended" in row["what"] and KNOWN_ALONE not in row["causes"], row
		assert "INCOMPLETE: 2 of 16 shards left no results" in R(rs, js, known={}, fails_of=dead)["main_red:main"]["what"]
		assert "INCOMPLETE" not in R(rs, js, known=known, fails_of=went("lab_tests.kept.1"))["main_red:main"]["what"]
	for f_ in (went("lab_tests.kept.1", "lab_tests.inspector.3"), went("lab_tests.old.1"), went("chem_tests.x.1"), went(), went("lab_tests.kept.1", why=["build: failure"]),
	           went("lab_tests.times.2"), went("verify_golden.alum.1")):
		assert kinds(R([bad], known=known, fails_of=f_)) == ["gate_failed"], "its own, too old, another tree's, unread, a build's, or no train's to make"
	assert kinds(R([bad], known={}, fails_of=lambda *a: 1 / 0)) == ["gate_failed"], "nothing known: nothing asked"
	early_ = went("lab_tests.recorder.1.2", "lab_tests.times.2", "verify_golden.alum.1")
	assert R(going, red, owed=owed, known=known, fails_of=early_) == {} and kinds(R(going, red, known=known, fails_of=early_)) == ["train_failed"]
	assert R([tr], known=known, fails_of=went("lab_tests.recorder.1.2")) == {}
	# (Stage 1360) what main mended excuses a run begun before, and none begun after
	for ago_s, want in ((-HOUR, []), (3 * HOUR, ["train_failed"])):
		kf_ = {"at": now, "mended": {"lab_tests.kept.1": {"tree": None, "until": iso_s(tr["createdAt"]) - ago_s}}}
		assert kinds(R([tr], known={}, mended=known_then(kf_, now), fails_of=went("lab_tests.kept.1"))) == want, (ago_s, want)
	# (Stage 1596) mended in the ordinary run, main's still under the sanitizer: excused in both; in the ordinary one alone, not after
	for ago_s, want in ((-60, []), (60, ["train_failed"])):
		kf_ = {"at": now, "mended": {"lab_tests.kept.1": {"ends": {"core": [now, iso_s(tr["createdAt"]) - ago_s]}}}, "known": {"lab_tests.kept.1": {"trees": ["asan"]}}}
		assert kinds(R([tr], known=known_now(kf_, now), mended=known_then(kf_, now), fails_of=lambda *a: {"entries": {"core": ["lab_tests.kept.1"]}, "why": [], "ran": {}})) == want, (ago_s, want)
	assert known_then({"at": now - 7 * HOUR, "mended": {"x": {}}}, now) == {}
	assert kinds(R([run("main", "main", "failure", 60, 20)], known=known, fails_of=went("lab_tests.kept.1"))) == ["main_red"], "main's own is never excused"
	with tempfile.TemporaryDirectory() as d_:
		asked_ = []
		ask_ = lambda r: asked_.append(r) or {"entries": {"core": ["x"]}, "why": [], "ran": {}}
		assert [gh_fails(5, k, d_, ask_)["entries"] for k in (1, 1, 2)] == [{"core": ["x"]}] * 3 and asked_ == [5, 5], "asked again only when more has failed"
	# 2026-12-22 22:25: a train whose shards had failed, "queued" while one job waited
	going = run("preland", "land/train", "", 40, status="queued")
	fires("train_failed", R([going], [job("shard (3)", "completed", "failure"), job("shard (4)", "queued")]),
	      R([going], [job("shard (3)", "completed", "success"), job("shard (4)", "queued")]))
	fires("run_long", R([run("stage", "stage-7", "", 100, status="queued")]), R([run("stage", "stage-7", "", 30, status="queued")]),
	      R([run("stage", "stage-7", "", 300, status="pending")]))
	fires("run_long", R([run("stage", "stage-7", "", 80, status="in_progress")], [job("godot", "in_progress", start=70)]),
	      R([run("stage", "stage-7", "", 80, status="in_progress")], [job("godot", "in_progress", start=10)]))
	fires("main_red", R([run("main", "main", "failure", 60, 30)]), R([run("main", "main", "failure", 60, 30), run("main", "main", "success", 20, 5)]))
	vm = [run("verify-main", "main", "success", 200, 100), run("verify-main", "main", "", 90, status="in_progress")]
	fires("main_red", R(vm, [job("long (0)", "completed", "failure"), job("asan (1)", "queued")]), R(vm, [job("asan (1)", "queued")]))
	old = run("verify-main", "main", "success", 1000, 900)
	lands = [run("main", "main", "cancelled", m) for m in (20, 50, 90, 130)]  # (Stage 935) each replaced by the next land's
	going = [run("main", "main", "", 65, status="in_progress")]
	fires("main_unverified", R([run("main", "main", "success", 200, 150)] + lands + going), R([run("main", "main", "success", 200, 150)] + lands[:3] + going),
	      R([run("main", "main", "success", 600, 560)]), R(lands + [run("main", "main", "success", 15, 1)]))
	fires("main_unverified", R([old] + [run("verify-main", "main", "cancelled", 20 * i) for i in range(1, 34)]),
	      R([old, run("verify-main", "main", "success", 300, 100)]))
	# (Stage 1268) a workflow after another's, cancelled at its limit each time; and the samples' weekly check
	fires("main_unverified", R([run("smooth-blame", "main", "cancelled", 400 * i) for i in range(1, 7)] + [run("smooth-blame", "main", "success", 3600, 3500)]),
	      R([run("smooth-blame", "main", "cancelled", 400), run("smooth-blame", "main", "success", 900, 800)]))
	fires("main_red", R([run("samples", "main", "failure", 60, 30)]), R([run("samples", "main", "success", 60, 30)]))
	q = [{"branch": "stage-1", "at": now - 5 * HOUR}]
	tool = {"at": now - 60, "stages": [9], "subjects": {"9": "Tooling only: x"}}
	game = lambda h: {"at": now - h * HOUR, "stages": [8], "subjects": {"8": "a tube"}}
	L = lambda queue=(), states={}, news=(), log=now: of_land(list(queue), states, list(news), log, now, own)
	st = {"stage-3": {"train": "failed", "train_at": now - 60, "train_hint": "h"}}
	under = lambda since, why="made on Stage 2, Stage 2 not queued: make land on it": {"stage-3": {
	    "train": "queued", "train_at": now - 3 * HOUR, "train_held": why, "train_held_at": now - since}}
	Q3 = [{"branch": "stage-3", "at": now}]
	fires("held_in_queue", L(Q3, under(HOUR)), L(Q3, under(600)), L(Q3, under(HOUR, "made on Stage 2, not landed: waits for it")),
	      L([], under(HOUR)), L(Q3, {"stage-3": {"train": "queued", "train_at": now - 3 * HOUR}}))
	fires("queued_behind", of_behind([("stage-3", "a" * 40, "b" * 40, now - HOUR, ["its sessions made again"])], now, own),
	      of_behind([("stage-3", "a" * 40, "b" * 40, now - 60, ["its sessions made again"])], now, own))
	with tempfile.TemporaryDirectory() as r:  # (Stage 1197) by a repository's own refs
		g = lambda *a: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false", *a],
		                              cwd=r, capture_output=True, text=True)
		g("init", "-q")
		tips = {}
		for name in ("old", "signed", "more"):
			if name == "more":
				with open(os.path.join(r, "f"), "w") as f:
					f.write("x")
				g("add", "f")
			g("commit", "-q", "--allow-empty", "-m", name)
			tips[name] = g("rev-parse", "HEAD").stdout.strip()

		def at(head, tip):
			g("update-ref", "refs/remotes/origin/stage-3", tips[head])
			return pushed_past([{"branch": "stage-3", "tip": tips[tip]}], g)
		assert [x[4] for x in at("more", "old")] == [["more", "signed"]], at("more", "old")
		assert at("signed", "old") == [], "an empty commit: the same files"
		assert at("more", "more") == [] and at("old", "more") == [], "at its branch's tip, or not yet fetched"
		assert pushed_past([{"branch": "stage-4", "tip": tips["old"]}], g) == [], "no such branch on origin"
	fires("out_of_queue", L(states=st), L([{"branch": "stage-3", "at": now}], st), L(states={"stage-3": {"train": "landed", "train_at": now}}))
	fires("land_stalled", L(q, news=[game(3), tool]), L(q, news=[game(1), tool]), L((), news=[game(9)]))
	# (Stage 964) one passed and held 40 minutes, one 5, one held 40 whose hold has ended
	stamp = lambda ago_s: time.strftime("%m-%d %H:%M:%S", time.localtime(now - ago_s))
	says = lambda ago_s, tip: f"{stamp(ago_s)} train: the train {tip}: passed; held until the tools-2 lane's train, made again before, lands (both"
	ends = f"{stamp(60)} train: the train {'c' * 9}: held 2340 s for the tools-2 lane's train: lands now"
	log_ = [says(40 * MIN, "a" * 9), says(40 * MIN, "c" * 9), says(5 * MIN, "b" * 9), "land: a line of another", ends]
	h_ = held_trains(log_, now)
	assert set(h_) == {"a" * 9, "b" * 9} and h_["a" * 9][1] == "tools-2" and abs(now - h_["a" * 9][0] - 40 * MIN) < 2, h_
	H = lambda held, queue=q: of_land(list(queue), {}, [game(1)], now, now, own, held)
	fires("land_held", H(h_), H({"b" * 9: h_["b" * 9]}), H({}), H(h_, ()))
	assert H(h_)["land_held"]["causes"] == ["a" * 9] and not held_trains([says(4 * HOUR, "a" * 9)], now)
	A = lambda silent, alive: of_land(list(q), {}, [game(1)], now - silent, now, own, (), alive)
	fires("conductor_down", L(q, news=[game(1)], log=now - 20 * MIN), L((), log=now - 20 * MIN), A(20 * MIN, True))
	fires("conductor_down", A(70 * MIN, True), A(10 * MIN, False))
	with tempfile.TemporaryDirectory() as d_:
		assert not conductor_alive(d_)
		with open(os.path.join(d_, "conductor.lock"), "w") as f_:
			assert not conductor_alive(d_)
			fcntl.flock(f_, fcntl.LOCK_EX)
			assert conductor_alive(d_)
	# (Stage 1117) the night of 12-24: the game lanes with no train and a branch ready, a tools train running beside
	Q2 = [{"branch": "stage-1"}, {"branch": "stage-2"}, {"branch": "stage-3", "tools": 1}]
	kind_ = lambda e: "tools" if e.get("tools") else "game"
	def idle(riding, states={}, since={"game": now - 20 * MIN}, queue=Q2):
		return of_lanes(*idle_lanes(queue, states, kind_, riding, since, now), now)
	fires("lane_idle", idle({"game": [], "game-2": [], "tools": ["stage-3"]}), idle({"game": [], "game-2": ["stage-2"]}),
	      idle({"game": ["stage-1"]}), idle({}, since={}), idle({}, since={"game": now - 5 * MIN}), idle({}, queue=[]),
	      idle({}, {"stage-1": {"train_held": "behind"}, "stage-2": {"train_held": "behind"}}))
	assert idle_lanes(Q2, {}, kind_, {"game-2": ["stage-1"]}, {"game": 5}, now) == ({"tools": ["stage-3"]}, {"tools": now})
	# (Stage 1133) 2026-12-24 06:42: the tools lanes held for the game lane's set made again: no error; one it leaves: ready
	held = lambda left: idle_lanes(Q2, {}, kind_, {"game": ["stage-1"]}, {"tools": 5}, now, lambda k, es: [e for e in es if e["branch"] in left])
	assert held([]) == ({}, {}) and held(["stage-3"]) == ({"tools": ["stage-3"]}, {"tools": 5}), held([])
	req = {"id": 5, "branch": "stage-4", "kind": "signoff", "status": "signed", "at": now - 3 * HOUR, "history": [{"at": now - 2 * HOUR}]}
	I = lambda reqs, alarms={}, queue=(), states={}, landed=(): of_inbox(reqs, alarms, queue, states, landed, now, own)
	fires("signed_idle", I([req]), I([req], queue=[{"branch": "stage-4"}]), I([req], landed={"stage-4"}),
	      I([req], states={"stage-4": {"train": "failed"}}), I([req, dict(req, id=6, status="open", at=now)]))
	R = lambda why, ago_s: of_inbox([dict(req, history=[{"at": now - ago_s}])], {}, (), {}, (), now, own, {5: why} if why else {})
	says_ = "land: stage-4 conflicts with main in tools/train.py: merge main, then make land again"
	fires("signed_idle", R(says_, 10 * MIN), R("", 10 * MIN), R(says_, 2 * MIN))
	assert says_ in R(says_, 10 * MIN)["signed_idle:stage-4"]["what"]
	assert land_refused("a\n" + says_ + "\n") == says_ and not land_refused("")
	assert not land_refused(says_ + "\nland: stage-4 at abc queued, 3 in the queue")
	fires("signed_idle", I([dict(req, branch="stage-4-alone")]), I([dict(req, branch="stage-4-alone")], queue=[{"branch": "stage-4-alone"}]),
	      I([dict(req, branch="main")]))
	al = {"_checked": 1, "out:x": {"id": 9, "raised": now - HOUR, "what": "ALARM"}}
	ask = lambda s: {"id": 9, "branch": "main", "kind": "question", "status": s, "at": now}
	fires("alarm_open", I([ask("open")], al), I([ask("answered")], al))
	# (Stage 1243) 2026-12-24 18:22: eight requests open, the oldest for 28 min, the Inbox idle, nothing said
	late = lambda n, ago_s, s="open", kind="signoff": {"id": n, "branch": f"stage-{n}", "stage": n, "kind": kind, "status": s, "at": now - ago_s}
	fires("asks_open", I([late(8, 28 * MIN), late(9, 25 * MIN, kind="question"), late(10, 5 * MIN)]), I([late(8, 10 * MIN)]),
	      I([late(8, HOUR, "escalated"), late(9, HOUR, "answered"), late(10, HOUR, "withdrawn")]))
	# (Stage 1343) 2026-12-25 07:45: 1329 noted, 1207's and 1225's requests, asked again under their ids, hidden by its row
	said_ = I([late(8, 28 * MIN), late(9, 25 * MIN, kind="question"), late(10, 5 * MIN)])
	assert sorted(k.split(":")[1] for k in said_) == ["8", "9"], said_
	assert "8 (stage 8)" in said_[f"asks_open:8:{int(now - 28 * MIN)}"]["what"] and "9 (a question)" in said_[f"asks_open:9:{int(now - 25 * MIN)}"]["what"], said_
	again = I([dict(late(8, 21 * MIN), history=[{"at": now - 21 * MIN}])])
	assert not set(again) & set(said_) and "asked again" in next(iter(again.values()))["what"], again
	fires("main_hold", of_machine({"failed": ["pace"], "sha": "abc", "at": now}, [], [], now), of_machine({"failed": []}, [], [], now))
	fires("disk_low", of_machine({}, [], [], now, free_gb=2.4), of_machine({}, [], [], now, free_gb=60), of_machine({}, [], [], now))
	fires("memory_high", of_machine({}, [], [], now, large=[(5, 250.2, "python3 -I x.py")]), of_machine({}, [], [], now))
	fires("repo_upkeep", of_upkeep(9000, 110, now), of_upkeep(9000, 1, now), of_upkeep(0, 0, now))
	fires("repo_upkeep", of_upkeep(30000, 0, now), of_upkeep(12000, 2, now))
	fires("checkout_off_main", of_checkout("/x", "", now), of_checkout("/x", "main", now))
	fires("checkout_off_main", of_checkout("/x", "stage-3", now), of_checkout("/x", "main", now))
	took = [{"at": now - 60, "pid": 5, "run": "shot", "worktree": "stage-3"}, {"at": now, "pid": 6, "run": None, "worktree": None}]
	fires("focus_taken", of_fronts(took[:1], lambda b: "Pack"), of_fronts([], None))
	rows = of_fronts(took, lambda b: "Pack")
	assert rows["focus_taken:stage-3"]["owner"] == "Pack" and "'shot' in stage-3" in rows["focus_taken:stage-3"]["what"] and rows["focus_taken:by hand"]["owner"] == "Watch", rows
	due = {"id": "pour_to_a_line", "owed_why": "the plays went to the puzzles"}
	fires("gesture_owed", of_gestures([(due, now - 100 * HOUR)], now), of_gestures([], now))
	for k, what in (("not_played", "1 landed change a player can meet not played in 3 days: Stage 7"), ("round_owed", "a weekly round is overdue")):
		fires(k, of_plays({k: (now - 100 * HOUR, what)}), of_plays({}))
	assert "the plays went to the puzzles" in of_gestures([(due, now - 100 * HOUR)], now)["gesture_owed"]["what"]
	fires("slots_refused", of_machine({}, [now - i for i in range(120)], [], now), of_machine({}, [now - i for i in range(50)], [], now),
	      of_machine({}, [now - 2 * HOUR] * 500, [], now))
	py = "/usr/bin/python3 -I tools/slots.py run --slots 6 --name core -- cmake"
	ps = [(1, 0, 9000, py), (2, 0, 9000, py), (3, 2, 9000, "cmake"), (4, 0, 9000, py), (5, 0, 60, py), (6, 0, 9000, "/bin/sh -c " + py)]
	assert hung(ps, {"4"}) == [(1, 9000, "core")], "not one running (2), queued (4), just asked (5) or a shell's words (6)"
	assert etime_s("08:39:16") == 31156 and etime_s("1-00:00:05") == 86405 and etime_s("02:03") == 123
	fires("local_hung", of_machine({}, [], [], now, [(1, 9000, "core")]), of_machine({}, [], [], now, []))
	# (Stage 943) this day's two filters too wide, for 17 s and for 3 s; a long one within its own, one a little over, one with no estimate
	held = lambda s, e: overruns([{"pid": 7, "name": "lab_tests -tc=*wall*", "slots": 2, "started": now - s, "estimate": e}], now)
	fires("local_overrun", of_machine({}, [], [], now, over=held(6000, 17)), of_machine({}, [], [], now, over=held(6000, 5400)),
	      of_machine({}, [], [], now, over=held(600, 17)), of_machine({}, [], [], now, over=held(6000, None)))
	fires("local_overrun", of_machine({}, [], [], now, over=held(2057, 3)))
	fires("session_stuck", of_machine({}, [], [("Wall", "idle 40 min")], now))

	# whose: the status line first, then the claim, its worktree's name read as its session's
	names = ["Flow", "Wall", "Watch", "Mishap", "Chem"]  # (Stage 885) Chem: the repository's folder is not that session
	who = lambda b, claims=(), lines=(): owner_of(b, claims, lines, names)
	assert who("stage-7", [{"n": 7, "who": "flow-apart"}]) == "Flow" and who("stage-7", [{"n": 7, "who": "mishap-3"}]) == "Mishap"
	assert who("stage-7", [{"n": 7, "who": "chem-game-v2"}], [{"branch": "stage-7", "who": "dev-cycle", "at": 1}]) == "Watch"
	assert who("stage-7", [{"n": 7, "who": "Dev"}]) == "Watch"  # (Stage 1434) retired: its claims are Watch's
	# (Stage 1434) every fixed owner is a session the user keeps open: on 2026-12-25 71 rows were put to Dev, retired
	import efficiency
	open_ = set(efficiency.EXPECTED) | {*JUDGE, "?"}
	assert not (gone := (set(TOOL_OWNER.values()) | set(RENAMED.values())) - open_), f"owners no session has: {gone}"
	assert who("stage-7", [{"n": 7, "who": "chem-2"}]) == "Chem"
	assert who("stage-7", [{"n": 7, "who": "chem-game-v2"}]) == "?" and branch_of("land/train") == ""

	# one cause, one line
	e3 = lambda *kinds_: {f"{k}:stage-7:x": error(k, now, "w", "Wall", "u" if k == "gate_failed" else "") for k in kinds_}
	assert list(one_cause(e3("gate_failed", "out_of_queue"))) == ["out_of_queue:stage-7:x"]
	assert list(one_cause(e3("gate_failed", "signed_idle"))) == ["gate_failed:stage-7:x"] and len(one_cause(e3("signed_idle"))) == 1
	g7 = lambda *q: list(one_cause({"gate_failed:stage-7:abc123def": error("gate_failed", now, "w", "Wall")}, q))
	assert not g7({"branch": "stage-7", "tip": "fff123def0"}), "(Stage 1058) queued again at a newer tip"
	assert g7({"branch": "stage-7", "tip": "abc123def0"}) and g7({"branch": "stage-8", "tip": "fff"}) and g7()

	# the ledger: new once; a source not read closes nothing; closed after two reads without it
	led, f, ok = {}, {"gate_failed:stage-7:a": error("gate_failed", now - 660, "w", "Wall")}, {"github": ""}
	key = "gate_failed:stage-7:a"
	assert merge(led, f, ok, now) == [] and next_of(led["open"][key], now) == ("tell Wall", True)
	assert not next_of(dict(led["open"][key], at=now - 60), now)[1], "its own wait tells it first"
	led["open"][key].update(told=now, state="told")
	merge(led, f, ok, now + 60)
	h = led["open"][key]
	assert h["seen"] == now and not next_of(h, now + 60)[1], "told: not due again at the next read"
	assert next_of(h, now + 31 * MIN)[1] and "no answer" in next_of(h, now + 31 * MIN)[0]
	h.update(acked=now + 20 * MIN, state="acked")
	assert not next_of(h, now + 60 * MIN)[1] and "no progress" in next_of(h, now + 150 * MIN)[0]
	for i in range(4):
		assert merge(led, {}, {"github": "Offline"}, now + 200 + i) == [] and key in led["open"]
	got = merge(led, {}, {"github": "Offline"}, now + SOURCE_S + 300)
	assert led["open"]["source_unread:github"]["kind"] == "source_unread" and got == []
	fired.add("source_unread")
	closed = [c for i, seen in enumerate(({}, f, {}, {})) for c in merge(led, seen, ok, now + 3000 + i)]
	assert [(c["key"], c["fixed"]) for c in closed] == [("source_unread:github", now + 3001), (key, now + 3003)], closed
	assert not led["open"] and measures(closed[1:])["detect"] == (1, 660, 660) and measures(closed[1:])["fixed"][1] == 3663
	held = dict(h, acked=now, wait_until=now + 5 * HOUR)
	assert not next_of(held, now + 4 * HOUR)[1] and next_of(held, now + 6 * HOUR)[1], "ack --hours: not due before"
	# (Stage 931) one key, many causes: acknowledged for hours with one, it is due again with another, and not with the same
	hold = lambda **c: {"main_hold": of_machine({"failed": ["pace"], "sha": "abc", "at": now, "asked": {"causes": c}}, [], [], now)["main_hold"]}
	led, ok2 = {}, {"machine": ""}
	merge(led, hold(vapour=1.63), ok2, now)
	h = led["open"]["main_hold"]
	assert h["causes"] == ["vapour 1.63"]
	h.update(state="acked", acked=now, told=now, escalated=now, wait_until=now + 8 * HOUR, known=h["causes"])
	merge(led, hold(vapour=1.63), ok2, now + 60)
	assert not next_of(h, now + 60)[1], "the same cause: still acknowledged"
	merge(led, hold(vapour=1.63, battery=3.07), ok2, now + 120)
	assert next_of(h, now + 120)[1] and h["state"] == "new" and "battery 3.07" in h["note"] and "vapour" not in h["note"]
	h.update(state="acked", acked=now, escalated=now, wait_until=now + 8 * HOUR, known=["battery 3.07", "vapour 1.63"])
	merge(led, hold(battery=3.07), ok2, now + 180)
	assert not next_of(h, now + 180)[1], "one cause fewer: nothing new"
	led = {"open": {"main_hold": dict(hold(beer=1.4)["main_hold"], seen=now, state="acked", acked=now, escalated=now)}}
	led["open"]["main_hold"].pop("causes")
	merge(led, hold(beer=1.4), ok2, now + 60)
	assert led["open"]["main_hold"]["state"] == "acked", "acknowledged before this stage: its causes now are the known ones"
	# what blocks every land goes to the Judge at once, told or not
	b = dict(error("land_stalled", now, "w"), seen=now, state="told", told=now)
	assert next_of(b, now) == ("tell the Judge at once", True) and not next_of(dict(b, escalated=now), now)[1]
	# (Stage 1017) failures and waits told apart, an old failure to the Judge with a proposal, the rates, what holds most first
	mk = lambda kind, what="w", age=0, state="acked", **more: dict(error(kind, now - age, what, "Pack"), seen=now - age, state=state, told=now, acked=now, **more)
	assert [is_wait(mk(x)) for x in ("held_in_queue", "signed_idle", "land_held", "out_of_queue", "gate_failed", "reported")] == [True] * 4 + [False] * 2
	assert not is_wait(mk("out_of_queue", state="new"))
	old = mk("reported", age=13 * HOUR, wait_until=now + 5 * HOUR)
	assert next_of(old, now)[1] and "proposal" in next_of(old, now)[0], "its owner's word does not put it off"
	assert not next_of(mk("reported", age=11 * HOUR), now)[1] and not next_of(mk("signed_idle", age=40 * HOUR), now)[1]
	assert not next_of(dict(old, proposed_until=now + HOUR), now)[1] and next_of(dict(old, proposed_until=now - 1), now)[1]
	assert next_of(mk("reported", age=13 * HOUR, state="new"), now)[0].startswith("tell Pack"), "new: its owner first"
	op = {"held_in_queue:stage-693": mk("held_in_queue", "stage-693 is held: made on Stage 675, Stage 675 not queued"),
	      "held_in_queue:stage-701": mk("held_in_queue", "stage-701 is held: made on Stage 675, 693, Stage 675 not queued"),
	      "out_of_queue:stage-675:1": mk("out_of_queue"), "gate_failed:stage-693:a": mk("gate_failed"), "gate_failed:stage-75:a": mk("gate_failed"),
	      "reported:5": mk("reported", holds=5)}
	assert [holds(k, h, op) for k, h in op.items()] == [0, 0, 2, 1, 0, 5]
	said = io.StringIO()
	show({"open": op}, now, out=said)
	assert re.findall(r"^   (\S+)", said.getvalue(), re.M)[:3] == ["reported:5", "out_of_queue:stage-675:1", "gate_failed:stage-693:a"], said.getvalue()
	assert "errors: 3 failures open (median age" in said.getvalue() and "3 waits; 0 due" in said.getvalue(), said.getvalue()
	gone = dict(mk("gate_failed", age=8 * HOUR), fixed=now - HOUR)
	assert rates([old, gone, mk("gate_failed", age=HOUR), op["out_of_queue:stage-675:1"], dict(gone, fixed=now - 7 * HOUR)], now) == (1, 1, 2, 13 * HOUR)
	# (Stage 1022) main's own failures: one entry each, open until closed by hand, opened again by a later row alone
	rows = [{"at": now - 50, "main": "a" * 40, "entries": ["verify_golden.kc", "verify_golden.beer"], "log": "x.log"},
	        {"at": now - 20, "main": "b" * 40, "entries": ["verify_golden.kc"], "log": "y.log"}]
	kn = lambda **a: {"tree": "core", "since": "c" * 40, "since_at": "2026-12-24T18:27:36Z", "run": 5, **a}
	ke = of_known({"at": now, "known": {"lab_tests.recorder.1.0": kn(), "lab_tests.recorder.1.7": kn(tree="asan"), "lab_tests.kept.1": kn(),
	               "lab_tests.text_player.13": kn(tree="asan", expired=True), "chem_tests.x": kn(since_at="")}}, now)
	assert sorted(ke) == ["main_entry:chem_tests.x", "main_entry:lab_tests.kept.1", "main_entry:lab_tests.recorder.1", "main_entry:lab_tests.text_player.13"], ke
	assert "(asan, core; 2 entries" in ke["main_entry:lab_tests.recorder.1"]["what"] and "no longer" in ke["main_entry:lab_tests.text_player.13"]["what"]
	assert ke["main_entry:lab_tests.kept.1"]["at"] == iso_s("2026-12-24T18:27:36Z") and of_known({"at": now, "known": {}}, now) == {}
	try:
		assert not of_known({"at": now - 7 * HOUR, "known": {}}, now), "an old file: not read, no row closed by it"
		raise AssertionError("an old main_known.json read as none")
	except ValueError:
		fired.add("main_entry")
	mf = of_main_fails(rows, [])
	assert sorted(mf) == ["main_fails:verify_golden.beer", "main_fails:verify_golden.kc"] and mf["main_fails:verify_golden.kc"]["at"] == now - 50
	assert "2 times, last at bbbbbbbbb; y.log" in mf["main_fails:verify_golden.kc"]["what"]
	led = {}
	merge(led, mf, ok, now)
	assert next_of(led["open"]["main_fails:verify_golden.kc"], now)[1]
	assert [merge(led, {}, ok, now + i) for i in range(1, 5)] == [[]] * 4 and len(led["open"]) == 2, "not closed by its file's going"
	mended = [dict(mf["main_fails:verify_golden.kc"], key="main_fails:verify_golden.kc", owner="Speed", fixed=now - 10)]
	assert sorted(of_main_fails(rows, mended)) == ["main_fails:verify_golden.beer"]
	again = of_main_fails(rows + [dict(rows[1], at=now)], mended)["main_fails:verify_golden.kc"]
	assert (again["owner"], again["at"]) == ("Speed", now) and "1 times" in again["what"]
	fired.add("main_fails")
	# (Stage 1044) circles in the queue's holds. (Stage 1058) 780, 827, 880 and 939 as they stood on 2026-12-23 at 19:57: 780
	# and 880 behind each other is the circle; 827 behind 880, which is made on it, is dropped by the conductor itself
	E = lambda n, *behind, **more: dict({"branch": f"stage-{n}", "tip": f"t{n}", "tip_at": now - 60 - n, "behind": [f"stage-{x}" for x in behind]}, **more)
	on = lambda **o: (lambda e: set(o.get(e["tip"], "").split()) | {e["tip"][1:]})  # (its own entry is among them)
	q = [E(939), E(780, 880, 914), E(827, 880), E(880, 780, 939), E(909)]
	got = hold_cycles(q, on(t880="827", t939="827"))
	assert got == [(["stage-780", "stage-880"], [("stage-780", "behind", "stage-880"), ("stage-880", "behind", "stage-780")])], got
	hc = of_cycles(got, q, lambda b: "Pack")["hold_cycle:stage-780+stage-880"]
	assert hc["owner"] == "Pack" and hc["at"] == now - 60 - 780 and "stage-880 is behind stage-780" in hc["what"] and "land-out" in hc["what"]
	assert next_of(dict(hc, seen=now, state="new"), now) == ("tell Pack and the Judge at once", True)
	assert all(next_of(dict(hc, owner=o, seen=now, state="new"), now) == (f"tell {o}", True) for o in JUDGE)
	assert [a[:2] for a in cycle_alarms(got, lambda b: "Pack")] == [("cycle:stage-780+stage-880", ["stage-780", "stage-880"])]
	assert not hold_cycles([E(827, 880), E(880)], on(t880="827")), "the conductor's own to end (Stage 1043)"
	assert [r for r, _ in hold_cycles([E(1, 2), E(2), E(3, 1), E(4, 3)], on(t2="3"))] == [["stage-1", "stage-2", "stage-3"]], "three deep; 4 only waits"
	assert len(hold_cycles([E(1, 2), E(2, 1), E(3, 4), E(4, 3)], on())) == 2, "two apart"
	assert not hold_cycles([E(827, 880), E(939)], on(t939="827")), "880 out of the queue: broken"
	assert not hold_cycles([E(1), E(2, 1), E(3, 2)], on(t3="1 2")), "a row is no circle"
	stack = [E(721, **{"with": "stage-783"}), E(783), E(900, 721)]
	assert not hold_cycles(stack, on(t783="721")), "boarding together: no circle"
	assert [r for r, _ in hold_cycles([dict(stack[0], behind=["stage-900"]), stack[1], E(900)], on(t900="783"))] == [["stage-721", "stage-783", "stage-900"]]
	fired.add("hold_cycle")
	# one said by hand stays until it is closed by hand
	led = {"open": {"reported:1": dict(error("reported", now, "T2", "Pack"), seen=now, state="new")}}
	assert merge(led, {}, ok, now) == merge(led, {}, ok, now + 1) == merge(led, {}, ok, now + 2) == [] and led["open"]
	fired.add("reported")
	# (Stage 874) the same words while open: the same error; after it is closed, a new one
	led = {}
	k = reported(led, "main: alum's parts", "Watch", False, now)
	led["open"][k].update(state="acked", owner="Mishap")
	assert reported(led, "main: alum's parts", "Watch", True, now + 5) == k and len(led["open"]) == 1
	# (Stage 954) a branch held, acknowledged, its mark gone for a round and back: still acknowledged; held on another stage, or
	# past its wait: new; another kind that comes back is new
	def back(kind="held_in_queue", what="held: Stage 675", after=600):
		l = {}
		merge(l, {"x": error(kind, now, "held: Stage 675")}, ok, now)
		l["open"]["x"].update(state="acked", told=now, acked=now, wait_until=now + HOUR)
		gone = [c for i in range(GONE_READS) for c in merge(l, {}, ok, now + 60 + i)]
		assert len(gone) == 1 and not l["open"]
		merge(l, {"x": error(kind, now + after, what)}, ok, now + after)
		return l["open"]["x"]["state"]
	assert (back(), back(what="held: Stage 693"), back(after=2 * HOUR), back(kind="main_red")) == ("acked", "new", "new", "new")
	assert (led["open"][k]["owner"], led["open"][k]["state"], led["open"][k]["blocks"], led["open"][k]["at"]) == ("Mishap", "acked", True, now)
	assert reported(led, "another", "Watch", False, now) != k and len(led["open"]) == 2
	led["open"].pop(k)
	assert reported(led, "main: alum's parts", "Watch", False, now + 9) and len(led["open"]) == 2
	# (Stage 1475) main's known wrongs: one row an id, its owner the row's, a wait
	# (Stage 1598) 2026-12-26: the tap landed with no ratio
	whole = dict.fromkeys(("work_all", "work_most", "x100_work_all", "x100_work_most"), 0.9)
	two = {"experiments": {"beer": {"work_all": 5}, "tap": {"work_all": 4}, "in_parts": {"work_all": 9, "parts": 2}}}
	fires("no_ratio", nr := of_ratios(two, {"ratios": {"beer": whole}}, now), of_ratios(two, {"ratios": {"beer": whole, "tap": whole}}, now))
	assert nr["no_ratio:pace_arm"]["causes"] == ["tap"], nr
	assert of_ratios(two, {"ratios": {"beer": whole, "tap": {"work_all": 0.9}}}, now), "not of every count"
	kw = of_known_wrongs([{"id": "a_b", "file": "native/tests/t.cpp", "lines": [7], "owner": "Torch", "until": "T-X-1", "decided": "the user"},
	                      {"id": "a_b", "file": "native/tests/u.cpp", "lines": [9], "owner": "Torch", "decided": "the user"}], now)
	fires("known_wrong", kw, of_known_wrongs([], now))
	assert list(kw) == ["known_wrong:a_b"] and kw["known_wrong:a_b"]["owner"] == "Torch" and "2 test cases" in kw["known_wrong:a_b"]["what"]
	assert is_wait(dict(kw["known_wrong:a_b"], state="new")), "a known wrong the user kept is a wait, not a failure"
	import datetime
	kept = {"unbuilt": {"9": {"reason": "it needs the hood", "owner": "Year1", "until": "2027-01-05"}}, "shipped": {}}
	pl = of_puzzles(kept, datetime.date(2027, 1, 6), now)
	fires("puzzle_late", pl, of_puzzles(kept, datetime.date(2027, 1, 5), now))
	assert list(pl) == ["puzzle_late:9"] and pl["puzzle_late:9"]["owner"] == "Year1" and "2027-01-05" in pl["puzzle_late:9"]["what"], pl
	listed = set(re.findall(r"^  ([a-z]+(?:_[a-z]+)+|reported) +\S", __doc__, re.M))
	assert fired == listed and set(SOURCE_OF) == fired - {"source_unread", "reported"}, (fired ^ listed, set(SOURCE_OF) ^ fired)
	print("errors: self-test ok")
	return 0


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
