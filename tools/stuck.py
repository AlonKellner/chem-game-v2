#!/usr/bin/env python3
"""(Stage 730, docs/TDD_730_SESSIONS_STUCK.md; Flow's bottleneck list, item 5, the Inbox's yes 2026-12-22) The sessions that
sit idle while what they wait on has ended: for the Judge to wake them. In the 36 hours to 2026-12-22 11:00 about 37
session-hours went so: Sep sat 330 minutes after its walks had finished, Torch 142 when a watch did not wake it.

A session is a background job of Claude's (~/.claude/jobs/<id>/state.json: its name, its tempo, what it has in flight and
when it wakes). One that is idle is stuck where:
  - nothing would wake it: no task in flight, no wake set ("nothing to wake it");
  - or what its status line (make status WAITING=...) names has ended over GRACE_S ago and it has done nothing since:
    an inbox request answered ("request 231", "q223"), a remote run fetched or a GitHub run finished ("run/stage-648/
    2851dc0d0", a run's id or URL), its branch's train landed or out ("the land", "the train").
It reads this machine alone (the jobs, the inbox, the land's states, the remote runs' files) but for a run named by its
id, asked of the shared reader (tools/ci.py gh), cached.

  stuck.py [--json]          # make sessions-stuck: one line a stuck session, with what ended and when; none: says so
  stuck.py --self-test
"""
import glob
import json
import os
import re
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

GRACE_S = float(os.environ.get("STUCK_GRACE_S", "600"))  # what ended this long ago and the session still idle
SKIP = ("Judge", "Inbox")  # (the signing session: it waits on the user by design; (Stage 1661) "Inbox" its name before)


def jobs_dir():
	return os.environ.get("CLAUDE_JOBS") or os.path.expanduser("~/.claude/jobs")


def iso_s(t):
	try:
		import calendar
		return calendar.timegm(time.strptime(str(t)[:19], "%Y-%m-%dT%H:%M:%S"))
	except ValueError:
		return None


def sessions():
	"""Every background session's state: [{name, tempo, state, updated, tasks, wake, detail}]."""
	got = []
	for p in glob.glob(os.path.join(jobs_dir(), "*", "state.json")):
		try:
			with open(p) as f:
				d = json.load(f)
		except (OSError, ValueError):
			continue
		fl = d.get("inFlight") or {}
		wake = (fl.get("wake") or {}).get("at")
		got.append({"name": d.get("name") or os.path.basename(os.path.dirname(p)), "tempo": d.get("tempo"),
		            "state": d.get("state"), "updated": iso_s(d.get("updatedAt")) or 0, "tasks": fl.get("tasks") or 0,
		            "wake": wake / 1000 if wake else None, "detail": d.get("detail") or ""})
	return got


def status_of(name):
	"""The newest status line of the session NAME (tools/status.py), or {}."""
	try:
		import status
		got = [s for s in status.lines() if (s.get("who") or "").lower() == name.lower()]
	except (ImportError, OSError, ValueError):
		return {}
	return max(got, key=lambda s: s.get("at", 0)) if got else {}


def request_ended(n):
	"""When inbox request N was last answered (its verdict's time), or None while open."""
	try:
		import inbox
		e = inbox.load(n)
	except (ImportError, OSError, ValueError):
		return None
	if e.get("status") in ("open", "escalated"):
		return None
	h = e.get("history") or []
	return h[-1].get("at") if h else e.get("at")


def remote_ended(ref):
	"""When the remote run REF (run/<branch>/<sha>) came back here (its summary fetched), or None."""
	d = os.path.join(os.path.expanduser("~/Library/Caches/chem-game-v2/wip/remote"), ref.replace("/", "_"))
	p = os.path.join(d, "summary.md")
	return os.path.getmtime(p) if os.path.isfile(p) else None


def run_ended(run_id):
	"""When GitHub's run RUN_ID completed, or None (running, or GitHub silent): the shared reader."""
	try:
		import ci
		r = json.loads(ci.gh("api", f"repos/{ci.repo()}/actions/runs/{run_id}"))
	except Exception:
		return None
	return iso_s(r.get("updated_at")) if r.get("status") == "completed" else None


def train_ended(branch):
	"""When BRANCH's train settled (landed, or out of the queue), or None."""
	try:
		import land
		s = land.load_state(branch)
	except (ImportError, OSError, ValueError):
		return None
	return s.get("train_at") if s.get("train") in ("landed", "failed", "conflict", "records", "version", "stopped") else None


def ended(waiting, branch, req=request_ended, remote=remote_ended, run=run_ended, train=train_ended):
	"""[(what, when it ended)] of what WAITING names that has ended; and whether anything it names is still open."""
	got, still = [], False
	w = waiting or ""
	for n in sorted(set(re.findall(r"\b(?:request|requests|q|question|ask)\s*#?(\d{2,4})\b", w, re.I))):
		t = req(int(n))
		if t:
			got.append((f"inbox request {n} answered", t))
		still = still or t is None
	for ref in sorted(set(re.findall(r"\brun/[\w.-]+/[0-9a-f]{7,40}\b", w))):
		t = remote(ref)
		if t:
			got.append((f"remote run {ref} back", t))
		still = still or t is None
	for rid in sorted(set(re.findall(r"(?:runs/|\brun\s+)(\d{9,})\b", w))):
		t = run(rid)
		if t:
			got.append((f"GitHub run {rid} done", t))
		still = still or t is None
	if branch and re.search(r"\b(land|train)\b", w, re.I):
		t = train(branch)
		if t:
			got.append((f"{branch}'s train settled", t))
		still = still or t is None
	return got, still


def stuck(now=None, rows=None, status=status_of, **readers):
	"""[(name, why)] of the idle sessions that something should have woken."""
	now = time.time() if now is None else now
	out = []
	for s in rows if rows is not None else sessions():
		if s["name"] in SKIP or s.get("tempo") != "idle" or s.get("state") not in (None, "working"):
			continue
		idle = now - s["updated"]
		if s["tasks"] == 0 and not s["wake"] and idle > GRACE_S:
			out.append((s["name"], f"idle {idle / 60:.0f} min with nothing running or set to wake it ({s['detail'][:100]})"))
			continue
		line = status(s["name"])
		got, still = ended(line.get("waiting"), line.get("branch"), **readers)
		late = [(w, t) for w, t in got if t and now - t > GRACE_S and t > s["updated"]]
		if late and not still:
			w, t = max(late, key=lambda x: x[1])
			woke = f", its next wake in {(s['wake'] - now) / 60:.0f} min" if s["wake"] and s["wake"] > now else ""
			out.append((s["name"], f"{w} {(now - t) / 60:.0f} min ago; idle since, {idle / 60:.0f} min{woke}"
			                        f" (waiting on: {line.get('waiting', '')[:120]})"))
	return out


def self_test():
	t0 = 2_000_000_000.0
	rows = [
		{"name": "Sep", "tempo": "idle", "state": "working", "updated": t0 - 3600, "tasks": 0, "wake": None, "detail": "walks done"},
		{"name": "Torch", "tempo": "idle", "state": "working", "updated": t0 - 1800, "tasks": 2, "wake": t0 + 3000, "detail": ""},
		{"name": "Wall", "tempo": "idle", "state": "working", "updated": t0 - 1800, "tasks": 1, "wake": t0 + 60, "detail": ""},
		{"name": "Pack", "tempo": "active", "state": "working", "updated": t0 - 9000, "tasks": 0, "wake": None, "detail": ""},
		{"name": "Inbox", "tempo": "idle", "state": "working", "updated": t0 - 9000, "tasks": 0, "wake": None, "detail": ""},
		{"name": "Judge", "tempo": "idle", "state": "working", "updated": t0 - 9000, "tasks": 0, "wake": None, "detail": ""},
		{"name": "Dev", "tempo": "idle", "state": "working", "updated": t0 - 1800, "tasks": 1, "wake": None, "detail": ""}]
	lines = {"Torch": {"waiting": "inbox question 223; the 648 walk run/stage-648/2851dc0d0", "branch": "stage-721"},
	         "Wall": {"waiting": "request 99 and the land", "branch": "stage-712"},
	         "Dev": {"waiting": "GitHub run 51038525329", "branch": "stage-720"}}
	readers = dict(req=lambda n: {223: t0 - 1500, 99: t0 - 1200}.get(n), remote=lambda ref: t0 - 1200,
	               run=lambda rid: None, train=lambda b: None)
	got = dict(stuck(t0, rows, status=lambda n: lines.get(n, {}), **readers))
	assert set(got) == {"Sep", "Torch"}, got                     # Wall's land still open; Dev's run still running
	assert "nothing running" in got["Sep"] and "remote run run/stage-648/2851dc0d0 back 20 min ago" in got["Torch"], got
	assert "next wake in 50 min" in got["Torch"], got
	# what ended before the session's last move is no stuck: it saw it
	assert stuck(t0, [dict(rows[1], updated=t0 - 600)], status=lambda n: lines.get(n, {}), **readers) == []
	# ended under GRACE_S ago: not yet
	quick = dict(readers, req=lambda n: t0 - 60, remote=lambda ref: t0 - 60)
	assert stuck(t0, [rows[1]], status=lambda n: lines.get(n, {}), **quick) == []
	got, still = ended("q223, run 51038525329 and the train", "stage-1", req=lambda n: 5, remote=lambda r: None,
	                   run=lambda r: 7, train=lambda b: 9)
	assert sorted(t for _, t in got) == [5, 7, 9] and not still, (got, still)
	print("stuck: self-test ok")
	return 0


def main(argv):
	if argv[:1] == ["--self-test"]:
		return self_test()
	got = stuck()
	if "--json" in argv:
		print(json.dumps([{"session": n, "why": w} for n, w in got], indent=1))
		return 0
	for n, w in got:
		print(f"STUCK {n}: {w}")
	if not got:
		print("sessions-stuck: none (every idle session has something running, a wake set, or waits on what is still open)")
	return 0


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
