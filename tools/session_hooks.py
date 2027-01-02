#!/usr/bin/env python3
"""(Stage 741, docs/TDD_741_SESSION_HOOKS.md; Flow's proposal B, the user's yes 2026-12-22) Claude Code's hooks for the
background sessions (.claude/settings.json), so that no session sits idle with nothing to wake it:

  stop     (Stop) a background session about to go idle while its status line (make status WAITING=...) names what it
           waits on, with no task in flight and no wake set, is told once to put that wait in the background
           (run_in_background), so its end wakes it. Lost wake-ups were 14 % of the sessions' waits (about 37 session-
           hours in 36 hours to 2026-12-22 11:00).
  pretool  (PreToolUse, Bash) a background session's long foreground wait is refused with how to run it instead: a sleep
           of WAIT_MOST_S or more, a polling loop (while/until with a sleep, or a for loop sleeping that long in all),
           `make land`/`ask-wait`/`remote-wait`/`pre-land`, `remote.py wait`, `gh run watch` not sent to the background;
           (Stage 747) and those sent off with & or nohup, whose end wakes nobody: run_in_background instead.
           (The Inbox, 2026-12-22: Screen sat 32 minutes in a foreground sleep 2900, Pack 22 in a foreground make land.)

           (Stage 1963, docs/TDD_1963_NO_RUN_TAKES_THE_FOCUS.md) In every session, the Judge's and the person's too: a Godot started
           by hand with a window is refused, since it takes the focus from whoever is at this Mac (godot_by_hand). `make run`,
           tools/slots.py, a headless one and GPU_WINDOW=front (at a person's asking) go as before.

But for that last, neither acts outside a background session (no CLAUDE_JOB_DIR), nor in the Judge's (SKIP), and stop can't loop: it says
nothing where Claude Code says the session is already stopping because of a hook (stop_hook_active), and says each
WAITING once. Either one failing lets the session go on (exit 0): a hook never stops work by its own fault.

  session_hooks.py stop|pretool    # read the hook's JSON on stdin
  session_hooks.py --self-test
"""
import glob
import json
import os
import re
import shlex
import sys
import tempfile

SKIP = ("Judge", "Inbox")  # (Stage 1661: the signing session's name, and the one before)
WAIT_MOST_S = int(os.environ.get("HOOK_WAIT_MOST_S", "240"))
SAID = "stop_hook_said.json"


def job():
	"""This session's background job: (its folder, its state), else (None, {})."""
	d = os.environ.get("CLAUDE_JOB_DIR")
	if not d:
		return None, {}
	try:
		with open(os.path.join(d, "state.json")) as f:
			return d, json.load(f)
	except (OSError, ValueError):
		return d, {}


def status_root():
	return os.path.join(os.environ.get("CHEM_INBOX") or os.path.expanduser("~/Library/Caches/chem-game-v2/inbox"), "status")


def waiting_of(name):
	"""What NAME's newest status line says it waits on ("" where none)."""
	best = None
	for p in glob.glob(os.path.join(status_root(), "*.json")):
		try:
			with open(p) as f:
				s = json.load(f)
		except (OSError, ValueError):
			continue
		if s.get("who") == name and (best is None or s.get("at", 0) > best.get("at", 0)):
			best = s
	return ((best or {}).get("waiting") or "").strip()


def stop(event):
	"""The Stop hook's answer: None (let it stop), else the reason to go on once more."""
	if event.get("stop_hook_active"):
		return None
	d, st = job()
	if not d or st.get("name") in SKIP:
		return None
	fl = st.get("inFlight") or {}
	if fl.get("tasks") or (fl.get("wake") or {}).get("at"):
		return None
	waiting = waiting_of(st.get("name") or "")
	if not waiting:
		return None
	p = os.path.join(d, SAID)
	try:
		said = json.load(open(p))
	except (OSError, ValueError):
		said = {}
	if said.get("waiting") == waiting:
		return None
	with open(p, "w") as f:
		json.dump({"waiting": waiting}, f)
	return (f"(Stage 741) Your status line says you wait on: {waiting!r}, but nothing is in flight to wake you: no "
	        f"background task, no wake-up. Idle like this, nobody wakes you when it ends. Put the wait in the background "
	        f"(Bash run_in_background: make ask-wait ID=n, tools/remote.py wait REF, make land), or, if it has ended, act "
	        f"on it now; if you wait on nothing, make status WAITING= to clear it. This is said once.")


LONG = re.compile(r"(?:^|[\s;&|(])(?:make\s+(?:-\S+\s+)*(?:land|ask-wait|remote-wait|pre-land)(?![\w-])|\S*remote\.py\s+wait\b|gh\s+run\s+watch\b)")


def sleeps(cmd):
	return [float(x) for x in re.findall(r"\bsleep\s+(\d+(?:\.\d+)?)\b", cmd)]


def loop_count(cmd):
	"""How many times a for loop runs, where it says (seq A B, or a word list); None for while/until (unbounded)."""
	if re.search(r"\b(?:while|until)\b", cmd):
		return None
	m = re.search(r"\bfor\s+\w+\s+in\s+\$\(\s*seq\s+(?:(\d+)\s+)?(\d+)\s*\)", cmd)
	if m:
		return int(m.group(2)) - int(m.group(1) or 1) + 1
	m = re.search(r"\bfor\s+\w+\s+in\s+([^;]*);", cmd)
	return len(m.group(1).split()) if m else 1


def backgrounded(cmd, at):
	"""Whether what starts at AT is sent to the background in the command itself (a lone & after it, or nohup)."""
	rest = cmd[at:]
	return bool(re.search(r"(?<![&>])&(?!&)\s*($|[;)\n]|\w)", rest)) or "nohup" in cmd[:at + 1]


BEFORE = ("do", "then", "else", "if", "while", "until", "!", "{", "exec", "command", "nohup", "env", "time", "nice", "caffeinate", "timeout", "gtimeout")  # words a program may follow
SHELLS = ("sh", "bash", "zsh")
NO_WINDOW = ("--headless", "--version", "--help", "-h")


def godot_by_hand(cmd, depth=0):
	"""(Stage 1963) The start of a Godot with a window in CMD that no tool of ours quiets, as it is written there; else None. What
	only speaks of one (a grep, a path, a text written to a file) is none, and what cannot be read as a shell's words is let go."""
	if "godot" not in cmd.lower() or depth > 3:
		return None
	# (a text written by <<: not commands, unless a shell reads it)
	cmd = re.sub(r"^(.*?)<<-?\s*(['\"]?)(\w+)\2(.*)\n(?:.*\n)*?\s*\3[ \t]*$", lambda m: m[0] if re.search(r"(?:^|[|;&])\s*(?:sh|bash|zsh)\b[^|;&]*$", m[1]) else m[1] + m[4],
	             cmd, flags=re.M)
	words = shlex.shlex(cmd.replace("\\\n", " "), posix=True, punctuation_chars=";&|()\n")
	words.whitespace, words.commenters, words.whitespace_split = " \t\r", "", True
	try:
		words = list(words)
	except ValueError:
		return None
	parts = [[]]
	for w in words:
		if w and not w.strip(";&|()\n"):
			parts.append([])
		else:
			parts[-1].append(w)
	for p in parts:
		given = []
		while p:
			name = os.path.basename(p[0])
			if re.match(r"\w+=", p[0]):
				given.append(p[0])
			elif name in BEFORE:
				while len(p) > 1 and re.match(r"-|\d", p[1]):  # (its own options and their numbers)
					p = p[1:]
			elif re.match(r"python", name) and "--" in p and any(w.endswith("slots.py") and n == "run" for w, n in zip(p, p[1:])):
				p = p[p.index("--"):]  # (a branch from before this stage shows what its `run` starts; `gpu` is quiet in every one)
			elif name == "perl" and any("exec @ARGV" in w for w in p):
				p = p[next(i for i, w in enumerate(p) if "exec @ARGV" in w):]
			else:
				break
			p = p[1:]
		if not p:
			continue
		name = os.path.basename(p[0])
		if name in SHELLS and "-c" in p[:-1]:
			if "GPU_WINDOW=front" not in given and (found := godot_by_hand(p[p.index("-c") + 1], depth + 1)):
				return found
			continue
		opened = name == "open" and any(re.search(r"(^|/)godot(\.app/?)?$", w, re.I) for w in p[1:])
		named = re.match(r"godot$", name, re.I) or re.match(r"\$\{?GODOT(_BIN)?\b", p[0])
		if (opened or named and not any(w in NO_WINDOW for w in p)) and "/quiet_godot/" not in p[0] and "GPU_WINDOW=front" not in given:
			return " ".join(p)[:80]
	return None


def pretool(event):
	"""The PreToolUse hook's answer for Bash: None (let it run), else why it is refused."""
	if event.get("tool_name", "Bash") == "Bash" and sys.platform == "darwin" and (w := godot_by_hand((event.get("tool_input") or {}).get("command") or "")):
		return (f"(Stage 1963; the user, 2027-01-02: no window of ours takes the focus) a Godot with a window, started by hand: {w!r}. Put "
		        "`python3 -I tools/slots.py gpu --name NAME --` before it (perl's alarm and all): it draws the same and nobody sees it. "
		        "Where a person asked to play or to watch: `make run`, or GPU_WINDOW=front before it: both open as ever.")
	d, st = job()
	if not d or st.get("name") in SKIP:
		return None
	ti = event.get("tool_input") or {}
	if event.get("tool_name", "Bash") != "Bash" or ti.get("run_in_background"):
		return None
	cmd = ti.get("command") or ""
	how = ("(Stage 741) a background session runs its waits in the background, so it is woken when they end and is "
	       "never stuck in a foreground wait: Bash with run_in_background (a loop that exits when the thing ends), or "
	       "make ask-wait / make land / tools/remote.py wait in the background. Refused: ")
	m = LONG.search(cmd)
	if m and not backgrounded(cmd, m.end()):
		return how + f"{m.group(0).strip()!r} in the foreground."
	if m:  # (Stage 747) sent off with & (or nohup), its end wakes nobody: the lost wake-up the Stop hook finds later
		return how + (f"{m.group(0).strip()!r} sent off with & or nohup: nothing wakes you when it ends. Run the same "
		              f"command (without the &) with run_in_background.")
	s = sleeps(cmd)
	if s:
		n = loop_count(cmd) if re.search(r"\b(?:for|while|until)\b", cmd) else 1
		if n is None:
			return how + "a polling loop (while/until with a sleep) in the foreground."
		if max(s) >= WAIT_MOST_S or n * sum(s) >= WAIT_MOST_S:
			return how + f"a foreground wait of about {n * sum(s):.0f} s (at most {WAIT_MOST_S} s)."
	return None


def self_test():
	with tempfile.TemporaryDirectory() as jd, tempfile.TemporaryDirectory() as inbox:
		os.environ["CLAUDE_JOB_DIR"], os.environ["CHEM_INBOX"] = jd, inbox
		os.makedirs(os.path.join(inbox, "status"))
		st = lambda **k: json.dump({"name": "Wall", "inFlight": {"tasks": 0}, **k}, open(os.path.join(jd, "state.json"), "w"))
		line = lambda w, at=1: json.dump({"who": "Wall", "waiting": w, "at": at}, open(os.path.join(inbox, "status", f"x{at}.json"), "w"))
		st()
		assert stop({}) is None  # (no status line)
		line("request 12", at=1)
		line("run/stage-9/abc", at=2)
		r = stop({})
		assert r and "run/stage-9/abc" in r, r  # (the newest line)
		assert stop({}) is None  # (once)
		line("request 13", at=3)
		assert stop({"stop_hook_active": True}) is None  # (never loops)
		st(inFlight={"tasks": 1})
		assert stop({}) is None
		st(inFlight={"tasks": 0, "wake": {"at": 1}})
		assert stop({}) is None
		for name in ("Judge", "Inbox"):
			st(name=name)
			assert stop({}) is None and pretool({"tool_input": {"command": "sleep 2900"}}) is None, name
		st()
		bad = ["sleep 2900", "make land PRIORITY=1", "make -s ask-wait ID=4", "python3 -I tools/remote.py wait run/x/y",
		       "while true; do sleep 30; done", "for i in $(seq 1 60); do grep -q x f && break; sleep 30; done",
		       "cd w && make -s land", "gh run watch 123",
		       "(timeout 9 make -s land > l 2>&1; echo $? >> l) >/dev/null 2>&1 & sleep 10; tail l",  # (Stage 747: & wakes nobody)
		       "nohup make land > l &", "make ask-wait ID=3 > a.log 2>&1 &"]
		good = ["sleep 100; tail f", "for k in 1 2 3; do x; sleep 40; done", "make gate", "make landmarks", "make land-status", "make -s land-status",
		        "make play-ready > p.log 2>&1 &", "make ask SUMMARY='x'", "echo 'make land' > notes", "git status"]
		for c in bad:
			assert pretool({"tool_input": {"command": c}}), c
			assert pretool({"tool_input": {"command": c, "run_in_background": True}}) is None, c
		for c in good:
			assert pretool({"tool_input": {"command": c}}) is None, c
		# (Stage 1963) a Godot by hand
		shown = ["godot --path engines/godot -s tools/play.gd -- x.json", "cd w && perl -e 'alarm 90; exec @ARGV' godot --path engines/godot",
		         "LAB_SHOTS=/x timeout 60 godot --path p", "timeout -k 5 60 /Applications/Godot.app/Contents/MacOS/Godot --path p > l 2>&1 &", "open -a Godot", "open /Applications/Godot.app",
		         "for k in 1 2; do godot --path p -s $k.gd; done", "sh -c 'cd w; godot --path p'", "ls\ngodot --path p", "env A=1 godot --path p", "nohup godot --path p &",
		         "$GODOT --path p", "\"${GODOT_BIN}\" --path p", "x=$(godot --path p)", "GPU_WINDOW=1 godot --path p", "godot \\\n  --path p", "bash <<'E'\ngodot --path p\nE",
		         "godot --headless --path p --import && godot --path p", "nice -n 5 godot --path p",
		         "LOCAL=gpu python3 -I tools/slots.py run --slots 5 --kind gpu --name shot -- perl -e 'alarm 90; exec @ARGV' godot --path p -s tools/play.gd"]
		quiet = ["godot --headless --path p -s x.gd", "perl -e 'alarm 60; exec @ARGV' godot --headless --path p", "make run", "make screenshots GODOT=godot",
		         "python3 -I tools/slots.py gpu --name x -- perl -e 'alarm 90; exec @ARGV' godot --path p", "python3 -I tools/slots.py run --kind gpu --name shot -- godot --headless --path p", "python3 -I tools/slots.py run --slots 2 -- make x",
		         "grep -rn godot tools", "ls engines/godot", "cd engines/godot && ls", "which godot; godot --version", "git add engines/godot", "GPU_WINDOW=front godot --path p", "make play-ready", "cd ~/x/chem-game-play && make run",
		         "GPU_WINDOW=front perl -e 'alarm 900; exec @ARGV' godot --path engines/godot", "make run RUN_ARGS='--resolution 1280x720'",
		         "cat > s.sh <<'E'\ngodot --path p\nE", "cat > s.sh <<E\ngodot --path p\nE\nls", "echo 'run godot --path p'", "pgrep -lf godot", "ps ax | grep [g]odot", "sed -n '/godot/p' Makefile",
		         "git commit -m 'Stage 9: godot is quiet' && git push", "$(python3 -I tools/quiet_godot.py path) --path p", "echo it's godot --path p"]
		if sys.platform == "darwin":
			for name in ("Judge", "Wall"):
				st(name=name)
				for c in shown:
					for more in ({}, {"run_in_background": True}):
						r = pretool({"tool_input": {"command": c, **more}})
						assert r and "slots.py gpu" in r and "make run" in r and "GPU_WINDOW=front" in r, (name, c)
				for c in quiet:
					assert pretool({"tool_input": {"command": c}}) is None, (name, c)
			assert pretool({"tool_name": "Read", "tool_input": {"command": shown[0]}}) is None
		del os.environ["CLAUDE_JOB_DIR"]
		assert (pretool({"tool_input": {"command": shown[0]}}) is None) == (sys.platform != "darwin"), "a person's own session too"
		assert pretool({"tool_input": {"command": "sleep 2900"}}) is None and stop({}) is None  # (not a background session)
	print("session_hooks: self-test ok")
	return 0


def main(argv):
	if argv[:1] == ["--self-test"]:
		return self_test()
	try:
		event = json.load(sys.stdin)
		if argv[:1] == ["stop"]:
			r = stop(event)
			if r:
				print(json.dumps({"decision": "block", "reason": r}))
		elif argv[:1] == ["pretool"]:
			r = pretool(event)
			if r:
				print(r, file=sys.stderr)
				return 2
	except Exception as e:  # (a hook's own fault never stops a session's work)
		print(f"session_hooks: {e}", file=sys.stderr)
	return 0


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
