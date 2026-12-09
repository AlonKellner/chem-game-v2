#!/usr/bin/env python3
"""Every experiment's frames as a person plays it, against a 120 Hz display's 8.3 ms (Stage 311; `make census`).

Each experiment of data/experiments.json with a tutorial is opened as a player opens it (the experiments' menu, its
row: fitted, strict) and its tutorial played by the pupil `chem_tool verify` plays at a person's pace (a play's
"person" step, lab/play.hpp), for at most SECONDS of the screen, in a window on the GPU with the governor on: the frames
a player has (tools/pass_times.py --governed, every frame's series kept: LAB_PLAY_SERIES). Each experiment is a run of
its own through the GPU's queue (tools/slots.py gpu), so other sessions' GPU runs go between them.

Every frame is counted against BUDGET_MS: over it or not, and, of those over, whether its CPU's part alone (the game's
frame, the scene composed, the pass sent, the list painted) is over it too, so that no change on the GPU could bring it
under. By phase: "opening" (the menu, the row, the bench fitted), "acting" (a person reading, reaching, gesturing) and
"waiting" (the lab waited on).

  census.py [--only ID[,ID...]] [--seconds S] [--godot PATH]   # run, then the tables
  census.py --read                                             # the tables from the kept logs, nothing run
  census.py --self-test

The plays go to build/census/plays/, each run's log to build/profile/pass_times/census_<id>_governed_0_1.log (as
pass_times keeps it), the tables to build/profile/census.json.
"""
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUDGET_MS = 1000.0 / 120.0
SECONDS = 120 # of the screen a person plays each experiment: some 14,400 frames of a play's 1/120 s
PLAYS = os.path.join(ROOT, "build", "census", "plays")
LOGS = os.path.join(ROOT, "build", "profile", "pass_times")
OUT = os.path.join(ROOT, "build", "profile", "census.json")
PARTS = ["game", "composed", "sent", "painted"]
DONE = re.compile(r"^play\.gd: done, at step (.+)$", re.M)


def experiments():
	"""The catalogue's experiments a person plays: with a tutorial, not a scene of the optics alone."""
	doc = json.load(open(os.path.join(ROOT, "data", "experiments.json")))
	return [e["id"] for e in doc["experiments"] if e.get("tutorial") and "scene" not in e]


TEMPLATE = os.path.join(ROOT, "data", "plays", "census.json") # (written for capillary: lab_tests plays it)
SERIES = ["the game's frame, the scene composed, the pass sent, the list painted (CPU):", '"%s%.1f/%.1f/%.1f/%.1f"', '"%s%.1f", i % 30']


def play_of(eid, seconds):
	"""data/plays/census.json with the experiment's row and the person's seconds."""
	play = json.load(open(TEMPLATE))
	rows = [s for s in play["steps"] if s.get("to", "").startswith("experiment:")]
	people = [s for s in play["steps"] if "person" in s]
	assert len(rows) == 1 and len(people) == 1, "census.json: one row and one person's step"
	rows[0]["to"] = "experiment:" + eid
	people[0]["person"] = seconds
	return play


def marks(text):
	"""A LAB_PLAY_SERIES log's marks: {name: (frames ms, [[game, composed, sent, painted] ms])}."""
	lines = text.splitlines()
	out = {}
	i = 0
	while i < len(lines):
		line = lines[i]
		if line.endswith(":") and not line.startswith(" ") and i + 1 < len(lines) and lines[i + 1].startswith("  "):
			name = line[:-1]
			frames, cpu = [], []
			part = frames
			i += 1
			while i < len(lines) and lines[i].startswith(" "):
				row = lines[i]
				if row.startswith(" the game's frame"):
					part = cpu
				elif row.startswith(" ") and not row.startswith("  "):
					part = None
				elif part is cpu:
					cpu.extend([float(x) for x in t.split("/")] for t in row.split())
				elif part is not None:
					frames.extend(float(t) for t in row.split())
				i += 1
			out[name] = (frames, cpu)
			continue
		i += 1
	return out


def phase_of(mark):
	return "acting" if mark.endswith(": acting") else "waiting" if mark.endswith(": waiting") else "opening"


def counted(series):
	"""Each phase's frames counted: frames, over the budget, the CPU's part alone over, the mean frame, the CPU's
	parts' means over every frame and over those over the budget."""
	phases = {}
	for mark, (frames, cpu) in series.items():
		p = phases.setdefault(phase_of(mark), {"frames": 0, "over": 0, "cpu_over": 0, "ms": 0.0, "parts": [0.0] * 4, "over_parts": [0.0] * 4})
		for k, ms in enumerate(frames):
			parts = cpu[k] if k < len(cpu) else [0.0] * 4
			p["frames"] += 1
			p["ms"] += ms
			for j in range(4):
				p["parts"][j] += parts[j]
			if ms > BUDGET_MS:
				p["over"] += 1
				p["cpu_over"] += 1 if sum(parts) > BUDGET_MS else 0
				for j in range(4):
					p["over_parts"][j] += parts[j]
	return phases


def merged(phases_list):
	total = {"frames": 0, "over": 0, "cpu_over": 0, "ms": 0.0, "parts": [0.0] * 4, "over_parts": [0.0] * 4}
	for phases in phases_list:
		for p in phases.values():
			for key in ("frames", "over", "cpu_over", "ms"):
				total[key] += p[key]
			for j in range(4):
				total["parts"][j] += p["parts"][j]
				total["over_parts"][j] += p["over_parts"][j]
	return total


def row(name, p):
	n = max(p["frames"], 1)
	o = max(p["over"], 1)
	return "%-22s %7d %7.1f %6.0f%% %6.0f%%   %s   %s" % (name, p["frames"], p["ms"] / n, 100.0 * p["over"] / n, 100.0 * p["cpu_over"] / n,
			"/".join("%.1f" % (v / n) for v in p["parts"]), "/".join("%.1f" % (v / o) for v in p["over_parts"]) if p["over"] else "-")


HEADER = "%-22s %7s %7s %7s %7s   %s   %s" % ("experiment", "frames", "mean ms", "over", "cpu over", "CPU parts (game/composed/sent/painted ms)", "of the frames over")
FRAME_S = 1.0 / 120.0 # a frame's seconds under a play (the host's, Stage 280)


def expected_s(eid, cap):
	"""What a person plays of it: its person run's seconds (data/times.json), or the cap, the less."""
	times = json.load(open(os.path.join(ROOT, "data", "times.json")))["experiments"]
	return min(times[eid]["screen_s"], cap) if eid in times else cap


def tables(results):
	lines = [HEADER]
	for eid, r in sorted(results.items()):
		person = sum(p["frames"] for k, p in r["phases"].items() if k != "opening") * FRAME_S
		short = "" if person >= 0.9 * r["expected_s"] - 1.0 else "   (played %.0f s of %.0f: the person stopped short)" % (person, r["expected_s"])
		lines.append(row(eid, merged([r["phases"]])) + short + ("" if r.get("done") else "   (no end read)"))
	lines.append("")
	for phase in ("opening", "acting", "waiting"):
		lines.append(row("all: " + phase, merged([{phase: r["phases"][phase]} for r in results.values() if phase in r["phases"]])))
	lines.append(row("all", merged([r["phases"] for r in results.values()])))
	return lines


def log_of(eid):
	return os.path.join(LOGS, "census_%s_governed_0_1.log" % eid)


def read_kept(eid):
	path = log_of(eid)
	if not os.path.exists(path):
		return None
	text = open(path).read()
	done = DONE.search(text)
	play = os.path.join(PLAYS, "census_%s.json" % eid)
	cap = next((s["person"] for s in json.load(open(play))["steps"] if "person" in s), SECONDS) if os.path.exists(play) else SECONDS
	return {"phases": counted(marks(text)), "done": done.group(1) if done else None, "expected_s": expected_s(eid, cap)}


WINDOW_WAIT_S = 3 * 3600 # the longest a census waits for another's game window, before each experiment


def windows():
	"""Game windows open that are not a timed run's: a person playing (make run) shares the GPU, and its frames would
	be the census's (a timed run plays a snapshot under the caches' gpu/, tools/gpu_snapshot.py; a headless one draws none)."""
	listed = subprocess.run(["pgrep", "-fl", "godot"], capture_output=True, text=True).stdout.splitlines()
	return [l for l in listed if " --path " in l and "chem-game-v2/gpu/" not in l and "--headless" not in l]


def wait_for_windows():
	waited = 0
	while windows() and waited < WINDOW_WAIT_S:
		if waited == 0:
			print("census: a game window is open (%s): waiting for it to close" % windows()[0][:80], flush=True)
		time.sleep(30)
		waited += 30


def run(eid, seconds, godot):
	wait_for_windows()
	os.makedirs(PLAYS, exist_ok=True)
	path = os.path.join(PLAYS, "census_%s.json" % eid)
	json.dump(play_of(eid, seconds), open(path, "w"), indent="\t")
	limit = int(600 + seconds * 6) # the window's: a cold compile, then frames of up to 50 ms
	env = dict(os.environ, LAB_PLAY_SERIES="1")
	done = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "pass_times.py"), "--godot", godot, "--project", os.path.join(ROOT, "engines", "godot"),
			"--play", path, "--governed", "--limit", str(limit)], env=env, capture_output=True, text=True, cwd=ROOT)
	print("census: %s: %s" % (eid, (done.stdout.splitlines() or ["(nothing)"])[min(2, len(done.stdout.splitlines()) - 1)] if done.stdout else done.stderr.strip()[-200:]), flush=True)
	return done.returncode


def self_test():
	log = """play: x
opening:
  5.0 9.0
 the game's frame, the scene composed, the pass sent, the list painted (CPU):
  0.5/3.0/0.0/1.0 1.0/8.0/0.0/1.0
 the rays' budget (the governor's, thousands of points):
  300 300
person: acting:
  12.0
 the game's frame, the scene composed, the pass sent, the list painted (CPU):
  0.0/2.0/0.0/1.0
 the rays' budget (the governor's, thousands of points):
  150
person: waiting:
  7.0 20.0
 the game's frame, the scene composed, the pass sent, the list painted (CPU):
  0.0/3.0/0.0/1.0 10.0/5.0/0.0/2.0
 the rays' budget (the governor's, thousands of points):
  300 300
play.gd: done, at step 3
"""
	m = marks(log)
	assert set(m) == {"opening", "person: acting", "person: waiting"}, m
	phases = counted(m)
	assert phases["opening"]["frames"] == 2 and phases["opening"]["over"] == 1 and phases["opening"]["cpu_over"] == 1, phases["opening"]
	assert phases["acting"]["over"] == 1 and phases["acting"]["cpu_over"] == 0, phases["acting"]
	assert phases["waiting"]["over"] == 1 and phases["waiting"]["cpu_over"] == 1, phases["waiting"]
	total = merged([phases])
	assert total["frames"] == 5 and total["over"] == 3 and total["cpu_over"] == 2, total
	assert DONE.search(log).group(1) == "3"
	play = play_of("divider", 60)
	assert {"to": "experiment:divider", "frames": 30, "button": "click", "mark": "opening"} in play["steps"], play
	assert {"person": 60, "mark": "person"} in play["steps"], play
	# the host's series as this reads it (native/hosts/godot/chem_lab.cpp's LAB_PLAY_SERIES)
	host = open(os.path.join(ROOT, "native", "hosts", "godot", "chem_lab.cpp")).read()
	for form in SERIES:
		assert form in host, "the host no longer prints " + form
	assert "lechatelier" in experiments() and all(e for e in experiments())
	assert expected_s("capillary", 120) == 9.7 and expected_s("alum", 120) == 120
	short = tables({"x": {"phases": phases, "done": "3", "expected_s": 60.0}})
	assert "stopped short" in short[1], short
	print("census: self-test ok")
	return 0


def main():
	args = sys.argv[1:]
	if "--self-test" in args:
		return self_test()

	def value(flag):
		return args[args.index(flag) + 1] if flag in args and args.index(flag) + 1 < len(args) else None

	ids = experiments()
	if value("--only"):
		asked = value("--only").split(",")
		unknown = [a for a in asked if a not in ids]
		if unknown:
			print("census: not an experiment a person plays: %s" % ", ".join(unknown))
			return 2
		ids = asked
	status = 0
	if "--read" not in args:
		seconds = int(value("--seconds") or SECONDS)
		for eid in ids:
			status = run(eid, seconds, value("--godot") or "godot") or status
	results = {eid: r for eid in ids for r in [read_kept(eid)] if r is not None}
	if not results:
		print("census: no logs kept")
		return 1
	print("\n".join(tables(results)))
	os.makedirs(os.path.dirname(OUT), exist_ok=True)
	json.dump({"budget_ms": BUDGET_MS, "experiments": results}, open(OUT, "w"), indent=1)
	return status


if __name__ == "__main__":
	sys.exit(main())
