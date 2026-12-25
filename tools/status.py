#!/usr/bin/env python3
"""(Stage 629, docs/TDD_629_SESSION_STATUS.md; the dev-cycle backlog's item 3, 2026-12-20) Each session's one line:
what it does and what it waits on, since when; all of them in one table, for the Inbox (the user reads it alone) and
for the sessions themselves. No session is asked "what are you doing?" by a message, and none is forgotten waiting.

  status.py set --doing D [--waiting W] [--who NAME]    # make status DOING='...' WAITING='...' [WHO=]: this worktree's
  status.py clear                                       # make status-clear: this worktree's line taken away
  status.py show [--all]                                # make sessions-status: every line of the last day (ALL: older)
  status.py --self-test

A line is a worktree's (a session works in one at a time, and may move on: its new worktree's line is the one that
holds); in the main checkout, every session's, a session's own. A landed stage's row goes once its session says a newer one. Each is shown with what the machine knows of its branch besides: its train's state (queued, on its way, landed,
out), its inbox requests still open, and how long since it was said (over STALE_H hours: marked stale). Kept in the
inbox's folder (~/Library/Caches/chem-game-v2/inbox/status/; CHEM_INBOX: another).
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

STALE_H = 2.0
SHOWN_H = 24.0


def status_dir():
	import inbox
	d = os.path.join(inbox.root(), "status")
	os.makedirs(d, exist_ok=True)
	return d


def key_of(worktree):
	return re.sub(r"[^\w.-]+", "_", os.path.abspath(worktree).strip("/"))[-120:]


def git(*a, cwd=None):
	r = subprocess.run(["git", *a], cwd=cwd, capture_output=True, text=True)
	return r.stdout.strip() if r.returncode == 0 else ""


def path_of(cwd, who=""):
	"""The file of CWD's line. The main checkout is every session's: there a line is its session's own (WHO); else one
	session's line was written over the last's, and the Inbox read a session as hours old that had said its line since."""
	mine = f"@{re.sub(r'[^A-Za-z0-9_.-]+', '_', who.strip())}" if who.strip() and os.path.isdir(os.path.join(cwd, ".git")) else ""
	return os.path.join(status_dir(), key_of(cwd) + mine + ".json")


def put(doing, waiting="", who="", cwd=None, now=None):
	cwd = os.path.abspath(cwd or os.getcwd())
	branch = git("symbolic-ref", "--short", "-q", "HEAD", cwd=cwd)
	m = re.search(r"(\d+)", branch or "")
	line = {"worktree": cwd, "branch": branch, "stage": int(m.group(1)) if m else None, "doing": doing.strip(),
	        "waiting": waiting.strip(), "who": who.strip(), "at": now or time.time()}
	old = load(path_of(cwd))
	if old and not line["who"] and not os.path.isdir(os.path.join(cwd, ".git")):
		line["who"] = old.get("who", "")  # (a name said once is kept; in the main checkout it may be another session's)
	path = path_of(cwd, line["who"])
	if old and path != path_of(cwd) and old.get("who", "") == line["who"]:
		os.remove(path_of(cwd))  # (its line from before a line was a session's)
	with open(path + ".tmp", "w") as f:
		json.dump(line, f, indent=1, sort_keys=True)
	os.replace(path + ".tmp", path)
	return line


def load(path):
	try:
		with open(path) as f:
			return json.load(f)
	except (OSError, ValueError):
		return None


def clear(cwd=None, who=""):
	try:
		os.remove(path_of(os.path.abspath(cwd or os.getcwd()), who))
		return True
	except OSError:
		return False


def lines():
	return [s for s in (load(p) for p in glob.glob(os.path.join(status_dir(), "*.json"))) if s]


def train_state(branch):
	"""The branch's train state as the land's state says (queued, on its way, landed, failed...), with its time."""
	if not branch:
		return ""
	try:
		import land
		s = land.load_state(branch)
	except (ImportError, OSError, ValueError):
		return ""
	what, at = s.get("train"), s.get("train_at")
	return f"{what} {time.strftime('%H:%M', time.localtime(at))}" if what and at else (what or "")


def open_requests(branch):
	try:
		import inbox
		return [f"{e['id']}{'q' if inbox.kind_of(e) == 'question' else ''} {e['status']}" for e in inbox.requests()
		        if e.get("branch") == branch and e.get("status") in ("open", "escalated")]
	except (ImportError, OSError, ValueError):
		return []


def ago(s):
	return f"{s / 60:.0f} min" if s < 5400 else f"{s / 3600:.1f} h"


def show(all_=False, now=None, out=sys.stdout, rows=None, state=train_state, requests=open_requests):
	now = time.time() if now is None else now
	got = sorted(rows if rows is not None else lines(), key=lambda s: -s.get("at", 0))
	shown, hidden, named = 0, 0, set()
	for s in got:
		age = now - s.get("at", 0)
		if age > SHOWN_H * 3600 and not all_:
			continue
		newest = not s.get("who") or s["who"] not in named
		named.add(s.get("who"))
		if not all_ and not newest and state(s.get("branch")).startswith("landed"):
			hidden += 1  # (a stage landed, and its session said a newer line: that one is what it does)
			continue
		shown += 1
		name = s.get("who") or os.path.basename(s.get("worktree", "")) or "?"
		where = s.get("branch") or "?"
		extra = [x for x in (state(s.get("branch")),) if x]
		reqs = requests(s.get("branch"))
		if reqs:
			extra.append("inbox " + ", ".join(reqs))
		print(f"{name:10.10s} {where:12.12s} {ago(age):>8} ago{' STALE' if age > STALE_H * 3600 else ''}: {s.get('doing')}"
		      + (f" | waiting on: {s['waiting']}" if s.get("waiting") else "")
		      + (f" [{'; '.join(extra)}]" if extra else ""), file=out)
	if hidden:
		print(f"({hidden} older rows of landed stages not shown: make sessions-status ALL=1)", file=out)
	if not shown:
		print("sessions-status: no session said its status in the last day (make status DOING='...' WAITING='...')",
		      file=out)
	return 0


def self_test():
	import io
	import tempfile
	with tempfile.TemporaryDirectory() as d:
		os.environ["CHEM_INBOX"] = d
		main_ = os.path.join(d, "main")  # the main checkout, and a worktree of it
		repo = os.path.join(d, "wt")
		subprocess.run(["git", "init", "-q", "-b", "main", main_], check=True)
		subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "--allow-empty", "-m", "m"], cwd=main_, check=True)
		subprocess.run(["git", "worktree", "add", "-q", "-b", "stage-629", repo], cwd=main_, check=True)
		t0 = 2_000_000_000.0
		a = put("item 3: session status", "inbox request 42", who="Dev", cwd=repo, now=t0)
		assert a["stage"] == 629 and a["branch"] == "stage-629" and a["who"] == "Dev", a
		b = put("its docs", "", cwd=repo, now=t0 + 60)                       # one line a worktree; the name kept
		assert b["who"] == "Dev" and len(lines()) == 1 and lines()[0]["doing"] == "its docs"
		out = io.StringIO()
		show(now=t0 + 120, out=out, state=lambda b: "queued 10:00", requests=lambda b: ["42 open"])
		said = out.getvalue()
		assert "Dev" in said and "stage-629" in said and "its docs" in said and "queued 10:00" in said and \
		       "inbox 42 open" in said and "STALE" not in said and "waiting on" not in said, said
		put("waits", "the train's CI run 1", cwd=repo, now=t0)
		out = io.StringIO()
		show(now=t0 + 3 * 3600, out=out, state=lambda b: "", requests=lambda b: [])
		assert "STALE" in out.getvalue() and "waiting on: the train's CI run 1" in out.getvalue(), out.getvalue()
		out = io.StringIO()
		show(now=t0 + 2 * 86400, out=out, state=lambda b: "", requests=lambda b: [])  # older than a day: not shown
		assert "no session said" in out.getvalue(), out.getvalue()
		out = io.StringIO()
		show(all_=True, now=t0 + 2 * 86400, out=out, state=lambda b: "", requests=lambda b: [])
		assert "waits" in out.getvalue()
		assert clear(repo) and lines() == [] and not clear(repo)
		# the main checkout is every session's: a line each, neither written over the other's, none given another's name
		put("a's", who="A", cwd=main_, now=t0)
		put("b's", who="B", cwd=main_, now=t0 + 1)
		put("a's next", who="A", cwd=main_, now=t0 + 2)
		assert sorted((s["who"], s["doing"]) for s in lines()) == [("A", "a's next"), ("B", "b's")], lines()
		put("nobody's", cwd=main_, now=t0 + 3)
		assert sorted(s["who"] for s in lines()) == ["", "A", "B"], lines()
		assert clear(main_) and clear(main_, "B") and [s["who"] for s in lines()] == ["A"]
		# a line of before (the checkout's own file): taken away by its session's next, left by another's
		os.rename(path_of(main_, "A"), path_of(main_))
		put("b's", who="B", cwd=main_, now=t0 + 4)
		assert sorted(s["who"] for s in lines()) == ["A", "B"], lines()
		put("a's again", who="A", cwd=main_, now=t0 + 5)
		assert sorted((s["who"], s["doing"]) for s in lines()) == [("A", "a's again"), ("B", "b's")], lines()

		# a landed stage's row is hidden where its session said a newer line; its newest line, landed or not, is shown
		def shows(rows, **k):
			o = io.StringIO()
			show(now=t0 + 60, out=o, rows=rows, state=lambda b: {"stage-1": "landed 10:00", "stage-2": "queued 10:00"}.get(b, ""),
			     requests=lambda b: [], **k)
			return o.getvalue()

		def row(who, n, at):
			return {"who": who, "branch": f"stage-{n}", "doing": f"{who or 'nobody'}-{n}", "at": t0 + at}
		said = shows([row("A", 1, 0), row("A", 2, 1), row("A", 3, 2), row("B", 1, 0), row("", 1, 0)])
		assert "A-1" not in said and all(x in said for x in ("A-2", "A-3", "B-1", "nobody-1", "(1 older rows")), said
		assert "A-1" in shows([row("A", 1, 0), row("A", 3, 2)], all_=True)
	os.environ.pop("CHEM_INBOX", None)
	print("status: self-test ok")
	return 0


def main(argv):
	if argv[:1] == ["--self-test"]:
		return self_test()
	a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	sub = a.add_subparsers(dest="cmd")
	s = sub.add_parser("set")
	s.add_argument("--doing", required=True)
	s.add_argument("--waiting", default="")
	s.add_argument("--who", default="")
	sub.add_parser("clear").add_argument("--who", default="")
	sh = sub.add_parser("show")
	sh.add_argument("--all", action="store_true")
	args = a.parse_args(argv)
	if args.cmd == "set":
		if not args.doing.strip():
			print("status: DOING='what this session does now' (and WAITING='on what', named: an inbox request, a run)")
			return 2
		line = put(args.doing, args.waiting, args.who)
		print(f"status: {line['who'] or os.path.basename(line['worktree'])} ({line['branch']}): {line['doing']}"
		      + (f" | waiting on: {line['waiting']}" if line["waiting"] else ""))
		return 0
	if args.cmd == "clear":
		print("status: cleared" if clear(who=args.who) else "status: none to clear here")
		return 0
	if args.cmd == "show":
		return show(args.all)
	a.print_help()
	return 2


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
