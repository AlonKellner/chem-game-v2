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
  census.py --close [--only ID,...] [--seconds S] [--read]     # (Stage 537) each experiment's busiest vessel seen close
  census.py --paced [--only ID,...] [--seconds S] [--read]     # (Stage 559) the display waited for: the refreshes missed
  census.py --self-test

--paced (Stage 559, `make census PACED=1`): the frames are handed out 120 a second, as a 120 Hz display hands them, so a
long frame with short ones round it costs what a person would see of it, which the share over 8.33 ms does not say. A
phase's frames against the refreshes its time held: the refreshes missed, the frames a second, and the half seconds
(STRETCH frames) that missed STUTTER or more, the worst named by its place. Its logs: census_paced_<id>_governed_0_1.log.

--close (Stage 537, `make census CLOSE=1`): the person plays for CLOSE_SECONDS and on to their next wait on the lab, then the vessel there is the most to
see in (lab::busiest) is seen 2.4 and 6 times closer (data/plays/census_close.json): each view's arrival (its first frame
and the mean), its settling and its holding, beside the bench as it stood fitted; its table lists the worst held at 6x first.
Pictures of each view: build/census/close/<id>/. Its logs: census_close_<id>_governed_0_1.log; its tables: census_close.json.

The plays go to build/census/plays/, each run's log to build/profile/pass_times/census_<id>_governed_0_1.log (as
pass_times keeps it), the tables to build/profile/census.json.
"""
import json
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import playing # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUDGET_MS = 1000.0 / 120.0
CLOSE_SECONDS = 60 # (Stage 537) and before a close view: a person's first minute (the median experiment takes 100 s)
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
CLOSE_TEMPLATE = os.path.join(ROOT, "data", "plays", "census_close.json")
SERIES = ["the game's frame, the scene composed, the pass sent, the list painted (CPU):", '"%s%.1f/%.1f/%.1f/%.1f"', '"%s%.1f", i % 30']


def play_of(eid, seconds, template=TEMPLATE):
	"""data/plays/census.json (or the close views') with the experiment's row and the person's seconds."""
	play = json.load(open(template))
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


def expected_s(eid, cap, times=None):
	"""What a person plays of it: its person run's seconds (data/times.json, or TIMES), or the cap, the less."""
	times = times if times is not None else json.load(open(os.path.join(ROOT, "data", "times.json")))["experiments"]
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


# ------------------------------------------------------------------ (Stage 537) the views seen close
CLOSE_VIEWS = ["fit", "2.4x", "6x"]
BUDGETS, LEVELS = " the rays' budget (the governor's, thousands of points):", " the level of the rays' limits (Stage 484: 0 the five, 4 none):"


def beside(text):
	"""Each mark's rays' budget (thousands of points) and limits' level, a frame each: {name: (budgets, levels)}."""
	out, name, into = {}, None, None
	for line in text.splitlines():
		if line.endswith(":") and not line.startswith(" "):
			name, into = line[:-1], None
		elif line == BUDGETS and name is not None:
			into = out.setdefault(name, ([], []))[0]
		elif line == LEVELS and name is not None:
			into = out.setdefault(name, ([], []))[1]
		elif line.startswith("  ") and into is not None:
			into.extend([float(t) for t in line.split()] if into is out[name][0] else [int(c) for c in line.strip()])
		elif not line.startswith("  "):
			into = None
	return out


def close_of(text):
	"""A close census's log: {view: its arrival's first frame and worst after it, its settling's and its holding's mean, its
	worst frame but the first, the share over the budget, the CPU's part's mean held, the budget and the level it ends at}."""
	m, b = marks(text), beside(text)
	out = {}
	for view in CLOSE_VIEWS:
		held = m.get("held " + view)
		if held is None or not held[0]:
			continue
		arrive, settle = m.get("arrive " + view, ([], []))[0], m.get("settle " + view, ([], []))[0]
		rest = arrive[1:] + settle + held[0]
		rays, levels = b.get("held " + view, ([], []))
		out[view] = {"first": arrive[0] if arrive else None, "arrive": sum(arrive) / len(arrive) if arrive else None, "settle": sum(settle) / len(settle) if settle else None,
				"held": sum(held[0]) / len(held[0]), "worst": max(rest), "over": sum(1 for f in rest if f > BUDGET_MS) / len(rest),
				"cpu": sum(sum(c) for c in held[1]) / max(len(held[1]), 1), "rays": rays[-1] if rays else None, "level": levels[-1] if levels else None}
	return out


def close_tables(results):
	def ms(v):
		return "%6.1f" % v if v is not None else "     -"
	lines = ["%-22s | %s" % ("experiment (mean ms)", " | ".join("%5s: first arrive settle   held  worst  over   cpu rays k level" % v if v != "fit" else "  fit:   held  worst   cpu rays k level" for v in CLOSE_VIEWS))]
	for eid, r in sorted(results.items(), key=lambda kv: -(kv[1].get("6x") or {"held": 0.0})["held"]):
		cells = []
		for v in CLOSE_VIEWS:
			c = r.get(v)
			if c is None:
				cells.append("(not reached)")
				continue
			tail = "%5.1f %6s %5s" % (c["cpu"], "%.0f" % c["rays"] if c["rays"] is not None else "-", c["level"] if c["level"] is not None else "-")
			cells.append("       %s %s %s" % (ms(c["held"]), ms(c["worst"]), tail) if v == "fit" else "%s %s %s %s %s %4.0f%% %s" % (ms(c["first"]), ms(c["arrive"]), ms(c["settle"]), ms(c["held"]), ms(c["worst"]), 100.0 * c["over"], tail))
		lines.append("%-22s | %s" % (eid, " | ".join(cells)))
	lines.append("")
	for v in CLOSE_VIEWS:
		at = [r[v] for r in results.values() if v in r]
		if at:
			held = sorted(c["held"] for c in at)
			lines.append("held at %-4s %d experiments: the median %.1f ms, the worst %.1f; over %.2f ms on the mean: %d, over 16.7: %d" % (v, len(at), held[len(held) // 2], held[-1], BUDGET_MS, sum(h > BUDGET_MS for h in held), sum(h > 16.7 for h in held)))
	return lines


# ------------------------------------------------------------------ (Stage 559) the display waited for
STRETCH, STUTTER = 60, 6 # half a second's frames, and the refreshes missed in it that make it a stutter: a tenth


def missed(ms):
	"""The refreshes missed in a run of frames handed out one a refresh: those its time held, less the frames drawn (never
	under none: a frame is taken up early or late by a little)."""
	return max(0.0, sum(ms) / BUDGET_MS - len(ms))


def paced_of(series):
	"""Each phase: its frames, its milliseconds, the refreshes missed, its stretches, those that stutter, the worst (its
	mark, its first frame, what it missed)."""
	out = {}
	for mark, (frames, _) in series.items():
		p = out.setdefault(phase_of(mark), {"frames": 0, "ms": 0.0, "missed": 0.0, "stretches": 0, "stutters": 0, "worst": None})
		p["frames"] += len(frames)
		p["ms"] += sum(frames)
		p["missed"] += missed(frames)
		for k in range(0, len(frames), STRETCH):
			m = missed(frames[k:k + STRETCH])
			p["stretches"] += 1
			p["stutters"] += 1 if m >= STUTTER else 0
			if p["worst"] is None or m > p["worst"][2]:
				p["worst"] = [mark, k, m]
	return out


def paced_sum(phases):
	total = {"frames": 0, "ms": 0.0, "missed": 0.0, "stretches": 0, "stutters": 0, "worst": None}
	for p in phases:
		for key in ("frames", "ms", "missed", "stretches", "stutters"):
			total[key] += p[key]
		if p["worst"] is not None and (total["worst"] is None or p["worst"][2] > total["worst"][2]):
			total["worst"] = p["worst"]
	return total


def paced_row(name, p):
	w = p["worst"] or ["-", 0, 0.0]
	return "%-22s %7d %7.1f %7.2f%% %5d of %-5d  %4.1f at %s, frame %d" % (name, p["frames"], 1000.0 * p["frames"] / max(p["ms"], 1e-9),
			100.0 * p["missed"] / max(p["frames"] + p["missed"], 1), p["stutters"], p["stretches"], w[2], w[0], w[1])


def paced_tables(results):
	lines = ["%-22s %7s %7s %8s %14s  %s" % ("experiment", "frames", "fps", "missed", "stutters", "the worst half second's refreshes missed")]
	whole = {eid: paced_sum(r.values()) for eid, r in results.items()}
	for eid, p in sorted(whole.items(), key=lambda kv: -kv[1]["missed"] / max(kv[1]["frames"], 1)):
		lines.append(paced_row(eid, p))
	lines.append("")
	for phase in ("opening", "acting", "waiting"):
		lines.append(paced_row("all: " + phase, paced_sum([r[phase] for r in results.values() if phase in r])))
	lines.append(paced_row("all", paced_sum(whole.values())))
	return lines


WINDOW_WAIT_S = 3 * 3600 # the longest a census waits for another's game window, before each experiment


def windows():
	"""Game windows open that are not a timed run's: a person playing (make run) shares the GPU, and its frames would
	be the census's (a timed run plays a snapshot under the caches' gpu/, tools/gpu_snapshot.py; a headless one draws none)."""
	listed = subprocess.run(["pgrep", "-fl", "godot"], capture_output=True, text=True).stdout.splitlines()
	return [l for l in listed if " --path " in l and "chem-game-v2/gpu/" not in l and "--headless" not in l and playing.asleep(l.split()[0]) is None] # (Stage 1797)


def wait_for_windows():
	waited = 0
	while windows() and waited < WINDOW_WAIT_S:
		if waited == 0:
			print("census: a game window is open (%s): waiting for it to close" % windows()[0][:80], flush=True)
		time.sleep(30)
		waited += 30


def run(eid, seconds, godot, close=False, paced=False):
	wait_for_windows()
	os.makedirs(PLAYS, exist_ok=True)
	path = os.path.join(PLAYS, "census_%s%s.json" % ("close_" if close else "paced_" if paced else "", eid))
	json.dump(play_of(eid, seconds, CLOSE_TEMPLATE if close else TEMPLATE), open(path, "w"), indent="\t")
	limit = int(600 + seconds * (30 if close else 6)) # the window's: a cold compile, then frames of up to 50 ms
	env = dict(os.environ, LAB_PLAY_SERIES="1", QUIET_GODOT_PACED="1" if paced else "0")
	done = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "pass_times.py"), "--godot", godot, "--project", os.path.join(ROOT, "engines", "godot"),
			"--play", path, "--governed", "--limit", str(limit)] + (["--shots", os.path.join(ROOT, "build", "census", "close", eid)] if close else []), env=env, capture_output=True, text=True, cwd=ROOT)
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
	# (Stage 936) a row of its own, not the live file's (which a remake moves)
	kept = {"capillary": {"screen_s": 9.7}, "alum": {"screen_s": 400.0}}
	assert expected_s("capillary", 120, kept) == 9.7 and expected_s("alum", 120, kept) == 120 and expected_s("none", 120, kept) == 120
	short = tables({"x": {"phases": phases, "done": "3", "expected_s": 60.0}})
	assert "stopped short" in short[1], short
	# (Stage 537) the close views'
	log = "held fit:\n  4.0 6.0\n%s\n  0.0/2.0/0.0/1.0 0.0/2.0/0.0/1.0\n%s\n  300 200\n%s\n  42\n" % (" the game's frame, the scene composed, the pass sent, the list painted (CPU):", BUDGETS, LEVELS)
	log += "arrive 6x:\n  30.0 9.0\nsettle 6x:\n  8.0 8.0\nheld 6x:\n  7.0 21.0\n%s\n  20 15\n%s\n  00\n" % (BUDGETS, LEVELS)
	c = close_of(log)
	assert set(c) == {"fit", "6x"} and c["fit"]["held"] == 5.0 and c["fit"]["cpu"] == 3.0 and c["fit"]["rays"] == 200 and c["fit"]["level"] == 2, c
	assert c["6x"]["first"] == 30.0 and c["6x"]["worst"] == 21.0 and c["6x"]["held"] == 14.0 and c["6x"]["over"] == 0.4 and c["6x"]["rays"] == 15 and c["6x"]["level"] == 0, c
	page = close_tables({"a": c, "b": {"fit": c["fit"]}})
	assert page[1].startswith("a ") and "(not reached)" in page[2] and "over 8.33 ms on the mean: 1" in page[-1], page
	for form in (BUDGETS, LEVELS):
		assert form in host, "the host no longer prints " + form
	play = play_of("divider", 30, CLOSE_TEMPLATE)
	have = {s.get("mark") for s in play["steps"]}
	assert {"person": 30, "mark": "person", "to_wait": True} in play["steps"] and have >= {"held " + v for v in CLOSE_VIEWS} | {"arrive 6x", "settle 6x"}, play
	# (Stage 559) the display waited for: a frame of two refreshes misses one; one late and the next early miss none
	r = BUDGET_MS
	assert missed([r, 2 * r, r]) > 0.99 and missed([r, 1.2 * r, 0.8 * r]) < 1e-9 and missed([0.5 * r]) == 0.0
	p = paced_of({"opening": ([r] * 60 + [2 * r] * 6 + [r] * 54, []), "person: waiting": ([r] * 60, [])})
	assert p["opening"]["stutters"] == 1 and p["opening"]["stretches"] == 2 and p["opening"]["worst"][:2] == ["opening", 60], p
	assert p["waiting"]["stutters"] == 0 and abs(p["waiting"]["missed"]) < 1e-9, p
	page = paced_tables({"a": {"waiting": p["waiting"]}, "b": p})
	assert page[1].startswith("b ") and "1 of 3" in page[1] and page[2].startswith("a ") and " 120.0 " in page[2], page
	assert "QUIET_GODOT_PACED" in open(os.path.join(ROOT, "tools", "quiet_godot.m")).read()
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
	close, paced = "--close" in args, "--paced" in args
	if "--read" not in args:
		seconds = int(value("--seconds") or (CLOSE_SECONDS if close else SECONDS))
		for eid in ids:
			status = run(eid, seconds, value("--godot") or "godot", close, paced) or status
	if close:
		kept = {eid: os.path.join(LOGS, "census_close_%s_governed_0_1.log" % eid) for eid in ids}
		results = {eid: close_of(open(path).read()) for eid, path in kept.items() if os.path.exists(path)}
		if not results:
			print("census: no logs kept")
			return 1
		print("\n".join(close_tables(results)))
		json.dump({"budget_ms": BUDGET_MS, "experiments": results}, open(os.path.join(ROOT, "build", "profile", "census_close.json"), "w"), indent=1)
		return status
	if paced:
		kept = {eid: os.path.join(LOGS, "census_paced_%s_governed_0_1.log" % eid) for eid in ids}
		results = {eid: paced_of(marks(open(path).read())) for eid, path in kept.items() if os.path.exists(path)}
		if not results:
			print("census: no logs kept")
			return 1
		print("\n".join(paced_tables(results)))
		json.dump({"refresh_ms": BUDGET_MS, "experiments": results}, open(os.path.join(ROOT, "build", "profile", "census_paced.json"), "w"), indent=1)
		return status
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
