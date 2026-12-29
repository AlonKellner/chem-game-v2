#!/usr/bin/env python3
"""(Stage 1706, docs/TDD_1706_PLAYED.md; the user, 2026-12-28: "Playtest: Recommendation approved. I also want a weekly full Playtest of all
puzzles, including hand gestures, and one end to end run through all puzzles.") What a player has still to play.

A landed change a player can meet is played within OWED_DAYS, or the ledger (tools/errors.py) names it: `not_played`. A stage counts whose merge
changed a file of the game's own (tools/landing_kind.py), whatever its words say: when unsure it counts. It is no condition of any landing.
The weekly rounds: every puzzle played by hand gestures, and one run through all of them to the end, each at most ROUND_DAYS ago: `round_owed`.
The plays are kept beside the ledger (plays.jsonl, in the shared cache), so that a play costs no landing.

  plays.py                                                    (make plays) what is owed, the oldest first
  plays.py stage N[,N] PLAYER passed|failed|unseen [--main SHA] [--note TEXT]     a landed change played; unseen: the note says why a player cannot meet it
  plays.py puzzle ID[,ID] PLAYER passed|failed [--hand] [--main SHA] [--note TEXT]    puzzles played (--hand: by hand gestures)
  plays.py run PLAYER passed|failed [--main SHA] [--note TEXT]     the run through all puzzles in order; passed: it came to the last one's end
  plays.py --self-test
A failed play is a play: its NOTE says what was found, and where it was told. SHA: the main it was played on (default: origin/main).
"""
import argparse
import calendar
import json
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import landing_kind  # noqa: E402

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DAY = 86400
BEGAN = calendar.timegm((2026, 12, 29, 0, 0, 0))  # (the Judge, 2026-12-28: "Start counting on 12-29")
OWED_DAYS = 3
ROUND_DAYS = 8
WHY_LEAST = 20
RESULTS = {"stage": ("passed", "failed", "unseen"), "puzzle": ("passed", "failed"), "run": ("passed", "failed")}


def file():
	import land
	return os.path.join(os.path.dirname(land.cache_dir()), "plays", "plays.jsonl")


def git(*args, cwd=REPO, ok=False):
	r = subprocess.run(["git", *args], cwd=cwd, check=not ok, capture_output=True, text=True)
	return r.returncode == 0 if ok else r.stdout


def kept(path):
	"""Every play kept. ValueError at a line that cannot be read: a play lost would be owed, or an owed one passed over, unsaid."""
	if not os.path.exists(path):
		return []
	with open(path, encoding="utf-8") as f:
		return [json.loads(line) for line in f if line.strip()]


def landed(since=BEGAN, ref="origin/main", cwd=REPO):
	"""[{n, merge, at, what}] the landings since SINCE that a player can meet, the oldest first; a stage landed again is owed again."""
	out = []
	for block in git("log", ref, "--first-parent", "--merges", f"--since=@{since}", "-m", "--name-only", "--format=%x01%H%x02%ct%x02%s%x02", cwd=cwd).split("\x01")[1:]:
		merge, at, subject, files = block.split("\x02", 3)
		m = re.match(r"Merge Stages? (\d+)[a-z]?\b:?\s*(.*)", subject)
		met = any(landing_kind.GAME.search(f) and not landing_kind.NOT_GAME.search(f) for f in files.split())
		if m and met and int(at) >= since:
			out.append({"n": int(m[1]), "merge": merge, "at": int(at), "what": m[2]})
	return sorted(out, key=lambda x: (x["at"], x["n"]))


def owed(lands, plays):
	"""Of the landings LANDS those no play is kept of, the oldest first."""
	done = {p["merge"] for p in plays if p["what"] == "stage"}
	return [x for x in lands if x["merge"] not in done]


def rounds(plays, puzzles, now):
	"""{which round: (since when it is owed or None, what is lacking, in words)}: the puzzles by hand, the run to the end."""
	def of(at, lacks):
		due = max(at, BEGAN) + ROUND_DAYS * DAY
		return (due if now > due else None, lacks)
	hand = {i: max((p["at"] for p in plays if p["what"] == "puzzle" and p.get("hand") and p["id"] == i), default=0) for i in puzzles}
	old = sorted((i for i in puzzles if now - hand[i] > ROUND_DAYS * DAY), key=lambda i: hand[i])
	run = max((p["at"] for p in plays if p["what"] == "run" and p["result"] == "passed"), default=0)
	ago = lambda t: f"{(now - t) / DAY:.1f} days ago" if t else "never"
	first = min(hand.values(), default=0)
	return {"the puzzles by hand gestures": of(first, f"{len(old)} of {len(puzzles)} puzzles not played by hand gestures in {ROUND_DAYS} days" + (f": {', '.join(old[:6])}{' ...' if len(old) > 6 else ''}" if old else "")),
	        "the run through all puzzles": of(run, f"the last run through all {len(puzzles)} puzzles to the end: {ago(run)}")}


def alarms(lands, plays, puzzles, now):
	"""What the ledger is to say: {key: (since when, what)}."""
	out = {}
	late = [x for x in owed(lands, plays) if now - x["at"] > OWED_DAYS * DAY]
	if late:
		out["not_played"] = (late[0]["at"], f"{len(late)} landed change{'s' if len(late) > 1 else ''} a player can meet not played in {OWED_DAYS} days: "
		                   f"{', '.join('Stage %d' % x['n'] for x in late[:30])}{f' and {len(late) - 30} more' if len(late) > 30 else ''}; the oldest landed {(now - late[0]['at']) / DAY:.1f} days ago (make plays)")
	due = {k: v for k, v in rounds(plays, puzzles, now).items() if v[0]}
	if due:
		out["round_owed"] = (min(t for t, _ in due.values()), "a weekly round is overdue: " + "; ".join(what for _, what in due.values()) + " (make plays)")
	return out


def on_main(now=None):
	"""alarms() of main as it stands and of the plays kept."""
	now = now or time.time()
	return alarms(landed(), kept(file()), puzzle_ids(), now) if now >= BEGAN else {}


def puzzle_ids(ref="origin/main", cwd=REPO):
	return [e["id"] for e in json.loads(git("show", f"{ref}:data/puzzles.json", cwd=cwd))["experiments"]]


def said(lands, plays, puzzles, now):
	lacks = owed(lands, plays)
	out = [f"{len(lands) - len(lacks)} of {len(lands)} landings a player can meet played, since {time.strftime('%Y-%m-%d', time.gmtime(BEGAN))}; one is owed in {OWED_DAYS} days"]
	out += [f"  owed {(now - x['at']) / DAY:4.1f} days  Stage {x['n']}: {x['what'][:200]}" for x in lacks]
	out += [f"{name}: {what}{' (OVERDUE)' if due else ''}" for name, (due, what) in rounds(plays, puzzles, now).items()]
	out += [f"  {p['result']} {time.strftime('%m-%d', time.gmtime(p['at']))}  {'Stage ' + str(p['n']) if p['what'] == 'stage' else p.get('id') or 'the run'} ({p['player']}): {p['note']}"
	        for p in plays if p.get("note") and now - p["at"] < 7 * DAY]
	return "\n".join(out)


def record(what, names, player, result, main="", hand=False, note="", now=None, cwd=REPO, path=None, since=BEGAN):
	"""The plays kept, one of each of NAMES. ValueError where one is not as it should be: then none is."""
	now, path = now or time.time(), path or file()
	if result not in RESULTS[what]:
		raise ValueError(f"a play of a {what} is {', '.join(RESULTS[what])}, not {result!r}")
	if not player.strip():
		raise ValueError("who played? (PLAYER)")
	if result != "passed" and len(note.strip()) < WHY_LEAST:
		raise ValueError(f"{result} says what was found, or why no player can meet it (NOTE, {WHY_LEAST} letters or more)")
	try:
		main = git("rev-parse", "--verify", "-q", f"{main or 'origin/main'}^{{commit}}", cwd=cwd).strip()
	except subprocess.CalledProcessError:
		raise ValueError(f"no commit {main}")
	if not git("merge-base", "--is-ancestor", main, "origin/main", cwd=cwd, ok=True):
		raise ValueError(f"{main[:9]} is not on main: a play is of what landed")
	head = {"what": what, "at": now, "player": player.strip(), "result": result, "main": main, **({"note": note.strip()} if note.strip() else {})}
	put = []
	if what == "stage":
		lands = landed(since, cwd=cwd)
		for n in names:
			if not n.isdigit() or not (mine := [x for x in lands if x["n"] == int(n)]):
				raise ValueError(f"Stage {n} is no landing of a change a player can meet, since the counting began")
			there = [x for x in mine if git("merge-base", "--is-ancestor", x["merge"], main, cwd=cwd, ok=True)]
			if not there:
				raise ValueError(f"Stage {n} is not in {main[:9]}, the main it was played on")
			put += [{**head, "n": int(n), "merge": x["merge"]} for x in there]
	elif what == "puzzle":
		ids = puzzle_ids(main, cwd=cwd)
		if wrong := [n for n in names if n not in ids]:
			raise ValueError(f"no puzzle {', '.join(wrong)} in data/puzzles.json at {main[:9]}")
		put = [{**head, "id": n, "hand": bool(hand)} for n in names]
	else:
		put = [head]
	if not put:
		raise ValueError(f"which {what}?")
	os.makedirs(os.path.dirname(path), exist_ok=True)
	with open(path, "a", encoding="utf-8") as f:
		f.write("".join(json.dumps(p, ensure_ascii=False) + "\n" for p in put))
	return put


def self_test():
	import tempfile
	with tempfile.TemporaryDirectory() as d:
		env = {**os.environ, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_SYSTEM": os.devnull}
		path, clock = os.path.join(d, "plays", "plays.jsonl"), [BEGAN - DAY]

		def g(*args):
			stamp = f"{clock[0]} +0000"
			return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=d, check=True, capture_output=True, text=True,
			                      env={**env, "GIT_AUTHOR_DATE": stamp, "GIT_COMMITTER_DATE": stamp}).stdout.strip()

		def land(n, files, words=""):
			g("switch", "-q", "-c", f"s{clock[0]}")
			for name, text in files.items():
				os.makedirs(os.path.dirname(os.path.join(d, name)), exist_ok=True)
				with open(os.path.join(d, name), "w") as f:
					f.write(text)
			g("add", "-A"), g("commit", "-qm", "work"), g("switch", "-q", "main"), g("merge", "-q", "--no-ff", "-m", f"Merge Stage {n}: {words}", f"s{clock[0]}")
			g("update-ref", "refs/remotes/origin/main", "HEAD")
			return g("rev-parse", "HEAD")
		g("init", "-qb", "main"), g("commit", "-q", "--allow-empty", "-m", "root")
		list_of = lambda *ids: json.dumps({"experiments": [{"id": i} for i in ids]})
		land(1, {"native/game/src/a.cpp": "1", "data/puzzles.json": list_of("one", "two")}, "before the counting")
		clock[0] = BEGAN + DAY
		two = land(2, {"native/game/src/a.cpp": "2"}, "a tap (no behaviour)")  # (its words say nothing is met: its files count)
		clock[0] += 60
		land(3, {"tools/x.py": "3", "docs/a.md": "3", "native/tests/game/t.cpp": "3", "engines/godot/tests/t.gd": "3"}, "a new tap for the player")
		clock[0] += 60
		four = land(4, {"engines/godot/shaders/a.gdshader": "4"}, "a new light")
		lands = landed(cwd=d)
		assert [x["n"] for x in lands] == [2, 4], lands
		at = lambda days: BEGAN + days * DAY
		play = lambda what, names, result="passed", **k: record(what, names, "haiku 1", result, cwd=d, path=path, **k)

		def no(text, *a, **k):
			try:
				play(*a, **k)
			except ValueError as e:
				assert text in str(e), e
			else:
				raise SystemExit(f"kept: {a} {k}")
		assert not alarms(lands, [], ["one"], at(3.9)), "nothing is late yet"
		(when, words), = alarms(lands, [], ["one"], at(4.1)).values()
		assert when == lands[0]["at"] and "Stage 2, Stage 4" in words and "2 landed changes" in words, words
		no("not in", "stage", ["4"], main=two)
		no("no landing", "stage", ["3"])
		no("no landing", "stage", ["1"])
		no("what was found", "stage", ["2"], "failed", note="bad")
		no("not 'fine'", "stage", ["2"], "fine")
		no("not 'unseen'", "puzzle", ["one"], "unseen", note="nobody can see this puzzle at all")
		no("no puzzle three", "puzzle", ["one", "three"])
		no("no commit", "stage", ["2"], main="0123abc")
		no("which stage", "stage", [])
		g("switch", "-q", "-c", "aside"), g("commit", "-q", "--allow-empty", "-m", "not landed")
		no("not on main", "stage", ["2"], main="HEAD")
		g("switch", "-q", "main")
		assert not kept(path), "a wrong play keeps nothing"
		play("stage", ["2"], main=two)
		play("stage", ["4"], "failed", note="the light flickers: told to Screen")
		assert not owed(lands, kept(path)) and "the light flickers" in said(lands, kept(path), ["one"], time.time())
		clock[0] += 60
		land(2, {"native/game/src/a.cpp": "22"}, "the tap again")
		again = landed(cwd=d)
		assert [x["n"] for x in owed(again, kept(path))] == [2] and four, "a stage landed again is owed again"
		play("stage", ["2"], "unseen", note="the same drawing by another path in the code")
		assert not owed(again, kept(path))
		# the weekly rounds
		ids = puzzle_ids(cwd=d)
		none = lambda t: alarms([], kept(path), ids, t).get("round_owed")
		assert ids == ["one", "two"] and none(at(7.9)) is None
		when, words = none(at(8.1))
		assert when == at(8) and "2 of 2 puzzles" in words and "to the end: never" in words, words
		play("puzzle", ["one", "two"], hand=True, now=at(7))
		play("puzzle", ["one"], now=at(9))  # (by name: no hand's play)
		play("run", [], "failed", note="stopped at the second puzzle", now=at(7))
		words = none(at(8.1))[1]
		assert "to the end: never" in words and "not played by hand" not in words, words  # (a run that stopped is no run to the end)
		play("run", [], now=at(7.5))
		assert none(at(14.9)) is None
		play("puzzle", ["one"], hand=True, now=at(12))
		words = none(at(15.2))[1]
		assert "1 of 2 puzzles" in words and ": two" in words and "run through" not in words, words
		assert "the last run" in none(at(15.6))[1]
		with open(path, "a") as f:
			f.write("{broken\n")
		try:
			kept(path)
			raise SystemExit("a play that cannot be read passed over")
		except ValueError:
			pass
	print("plays: self-test ok")
	return 0


def main(argv):
	a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	a.add_argument("words", nargs="*")
	a.add_argument("--main", default="")
	a.add_argument("--note", default="")
	a.add_argument("--hand", action="store_true")
	a.add_argument("--self-test", action="store_true")
	o = a.parse_args(argv)
	if o.self_test:
		return self_test()
	subprocess.run(["git", "fetch", "-q", "origin", "main"], cwd=REPO, capture_output=True)
	if not o.words:
		print(said(landed(), kept(file()), puzzle_ids(), time.time()))
		return 0
	what, rest = o.words[0], o.words[1:]
	names = [n for n in rest.pop(0).split(",") if n] if what in ("stage", "puzzle") and rest else []
	if what not in RESULTS or len(rest) != 2:
		print(__doc__, file=sys.stderr)
		return 2
	try:
		put = record(what, names, *rest, main=o.main, hand=o.hand, note=o.note)
	except ValueError as e:
		print(f"plays: {e}; nothing kept", file=sys.stderr)
		return 1
	print(f"plays: {len(put)} kept, on {put[0]['main'][:9]}")
	return 0


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
