#!/usr/bin/env python3
"""Each pass of the optical shader timed on the GPU, by a play's mark (Stage 272; `make pass-times`).

The Godot host runs a frame's passes in one list and times the frame alone: which pass a mark's milliseconds are in,
nothing said. With LAB_PASS_TIMES the host ends its list after each kind of pass and waits for the device (a small
read back: Metal's own timestamps read nothing through Godot's device), a line a frame (PT), and names the play's
mark where it changes (PM). This plays a play in a window (time-limited, alone on the GPU: tools/slots.py gpu), the
governor off (LAB_GOVERNOR=0: the rays' budget fixed, the waits not answered by fewer rays), gives each frame's line
to its mark, and prints a mark's median frame by pass.

  pass_times.py --godot PATH [--project DIR] [--play FILE]   # the working tree's shader
  pass_times.py --godot PATH --base COMMIT                   # and COMMIT's per-pixel source, turn about
  pass_times.py --godot PATH --stub F[,G...]                 # and the tree's with the named functions returning at once
                                                             # (what a pass costs without their code; --stub again: one more)
  pass_times.py ... --with LAB_NODES=1[,LAB_LEGS=1]          # (Stage 465) and the tree's with a study's knobs set in the
                                                             # host's environment (a limit on a ray, docs/TDD_465); --with
                                                             # again: one more version
  pass_times.py ... --shots DIR                              # (Stage 465) each version's pictures at the play's shots, in
                                                             # DIR/<version> (a run for pictures: its frames not for timing)
  pass_times.py ... --out NAME                               # (Stage 465) the table and the logs named NAME, not the play's
  pass_times.py ... --turns N                                # each version N times, turn about (3 where there are two)
  pass_times.py ... --rays N                                 # the rays' budget (LAB_RAY_POINTS; the host's 300000)
  pass_times.py ... --fps N                                  # the frames held to N a second (the engine's --max-fps)
  pass_times.py ... --limit S                                # (Stage 311) the window's time limit, S seconds (900)
  pass_times.py ... --seconds S                              # (Stage 429) the play shortened: no step over S seconds
                                                             # of the screen (a person's, a step's frames at 120 a second)
  pass_times.py ... --whole                                  # the list whole, waited for once a frame: the passes together
  pass_times.py ... --plain                                  # no pass ended early, nothing waited for: the frame's own
  pass_times.py ... --governed                               # --plain with the governor on: the frame a player has
  pass_times.py --read LOG [--read LOG]                      # kept logs' lines alone, each a version
  pass_times.py --self-test

The waits cost: a frame so timed is longer than the frame a player has (each wait is the device run dry), so the
passes' milliseconds are compared with each other and between versions, and the frame's own with --plain. Two versions
are run turn about, and a mark's difference is "apart" only where the turns' ranges do not meet and it is 0.1 ms or
more ("overlap": the machine's own spread hides it). A version's first run compiles its passes cold (some five minutes; the device keeps
them for its later turns). The versions' per-pixel sources are read when the run is asked, and
the project (its extension, its data, its shaders) taken as it stands then, a snapshot (Stage 286, tools/gpu_snapshot.py):
each version's source goes into the snapshot's copy (shaders/optics_pixel.glslinc), never the tree's, so the tree
edits and builds on while the run waits for the GPU and plays, and every turn times what was asked. The tables go
to build/profile/pass_times_<play>.json (_whole, _plain, _governed by the mode), and each run's own lines to
build/profile/pass_times/<play>_<mode>_<version>_<turn>.log (--read reads them).

A line's columns: the screen's pass; the corners'; the lean pass (the beams' pixels stepped without the tracer); the
full pass (the pixels the lean pass listed, traced); the parts apart (the corrections' passes and the finishing
pass); the meter and the exposure; their sum; the play's own frame, its mean and its worst (with the waits, the game's
own frame and the painting in it; where the device is behind, a frame in many waits for it and the median is the
rest's: the mean says what the frames come to, and is what two versions' unwaited frames are compared by); the pixels the lean pass listed and the parts put apart (jobs), a frame's mean.
"""
import json
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))) # (python3 -I: the tools' own directory is not on the path)
import pass_compile # noqa: E402
import gpu_snapshot # noqa: E402
import playing # noqa: E402

ROOT = pass_compile.ROOT
LIMIT_S = 900 # the window's time limit: a hung script on the engine's thread never holds a window (CLAUDE.md)
SLOTS = ["screen", "corners", "lean", "full", "apart", "meter"] # what the host's list is ended after, in a line's order
PT = re.compile(r"^PT f(-?[0-9]+) screen ([0-9.]+) corners ([0-9.]+) lean ([0-9.]+) full ([0-9.]+) apart ([0-9.]+) meter ([0-9.]+)"
		r" listed ([0-9]+)\+([0-9]+) jobs ([0-9]+)\+([0-9]+) pending ([0-9]+) budget ([0-9.]+) rays ([0-9.]+) rects ([0-9]+) \(([0-9]+) px\) past ([0-9]+) \(([0-9]+) px\)( again)?$")
PM = re.compile(r"^PM (.+)$")
LEVEL = re.compile(r"^level (.+): mean ([0-9.]+), last ([0-9]+), ([0-9]+) changes in ([0-9]+) frames$") # (Stage 484: LAB_PLAY_LEVELS)
ROW = re.compile(r"^(.+?) +([0-9]+) frames: a frame +([0-9.]+) ms(?: \(the worst +([0-9.]+)(?:, the mean +([0-9.]+))?\))?$")
LEAST_MS = 0.1 # a difference under this is no difference: two turns of a quiet mark are within hundredths, and so "apart" by their ranges
FRAMES_A_SECOND = 120 # (Stage 429) a play's frames a second of the screen (its frame clock, 1/120 s: tools/census.py)
AFTER = "restart" # the frames after the play: tools/play.gd's, every pixel's history starting again


def median(values):
	values = sorted(values)
	return values[len(values) // 2] if values else None # (as the host's own: ChemLab::played)


def read(text):
	"""A run's lines: the marks in the order they came; each mark's frames (a frame its six milliseconds, the pixels
	the lean pass listed, the corrections put apart); each mark's row of the play's own (frames, a frame's
	milliseconds, the worst). A frame under no mark is no mark's; the frames after the play's rows are "restart"."""
	marks, frames, rows, mark, after, levels = [], {}, {}, None, False, {}
	for line in text.split("\n"):
		line = line.strip()
		m = PM.match(line)
		if m:
			mark = None if m.group(1) == "-" else m.group(1)
			if mark is not None and mark not in marks:
				marks.append(mark)
			continue
		m = PT.match(line)
		if m:
			name = AFTER if after else mark
			if name is None or m.group(19):
				continue # (under no mark; or a frame run again, the screenshots' own)
			if name not in marks:
				marks.append(name)
			if name not in frames:
				frames[name] = []
			frames[name].append({"ms": [float(m.group(2 + i)) for i in range(6)], "listed": int(m.group(8)) + int(m.group(9)),
					"jobs": int(m.group(10)) + int(m.group(11)), "rays": float(m.group(14))})
			continue
		m = LEVEL.match(line)
		if m:
			levels[m.group(1)] = {"level": float(m.group(2)), "changes": int(m.group(4))}
			continue
		m = ROW.match(line)
		if m:
			after = True
			rows[m.group(1)] = {"frames": int(m.group(2)), "frame": float(m.group(3)), "worst": float(m.group(4)) if m.group(4) else None,
					"mean": float(m.group(5)) if m.group(5) else None}
			if m.group(1) not in frames and m.group(1) not in marks:
				marks.append(m.group(1))
	for name, one in levels.items(): # (Stage 484) the mark's level of the rays' limits (its mean) and its changes
		rows.setdefault(name, {}).update(one)
	return marks, frames, rows


def summed(marks, frames, rows, whole=False):
	"""A run's marks, each its median frame: by pass, the passes' sum (a frame's sum, its median), the frame's own from
	the play's row, the pixels listed and the corrections put apart (means). whole: the list waited for once a frame,
	its milliseconds the line's sum and no pass's own."""
	out = {}
	for mark in marks:
		of = frames.get(mark, [])
		row = rows.get(mark, {})
		one = {"frames": len(of) if of else row.get("frames", 0), "frame": row.get("frame"), "worst": row.get("worst"), "mean": row.get("mean")}
		if "level" in row: # (Stage 484)
			one["level"], one["changes"] = row["level"], row["changes"]
		if of and whole:
			one["list"] = round(median([sum(f["ms"]) for f in of]), 3)
		elif of:
			for i, slot in enumerate(SLOTS):
				one[slot] = median([f["ms"][i] for f in of])
			one["sum"] = round(median([sum(f["ms"]) for f in of]), 3)
		if of:
			one["listed"] = round(sum(f["listed"] for f in of) / len(of))
			one["jobs"] = round(sum(f["jobs"] for f in of) / len(of))
		out[mark] = one
	return out


def version_of(label, turns):
	"""A version's turns as one: each mark's values the median of its turns', and each turn's own (the sum where the
	passes were timed, else the frame) for the comparison."""
	marks = []
	for turn in turns:
		marks += [m for m in turn if m not in marks]
	out = {"label": label, "marks": {}, "order": marks}
	for mark in marks:
		had = [turn[mark] for turn in turns if mark in turn]
		one = {}
		for key in ["frames", "frame", "worst", "mean", "sum", "list", "listed", "jobs", "level", "changes"] + SLOTS:
			values = [h[key] for h in had if h.get(key) is not None]
			if values:
				one[key] = median(values)
		key = "sum" if "sum" in one else "list" if "list" in one else "mean" if "mean" in one else "frame"
		one["turns"] = [h[key] for h in had if h.get(key) is not None]
		out["marks"][mark] = one
	return out


def table(version):
	"""A version's lines: a mark a line, its median frame by pass."""
	timed = any("sum" in one for one in version["marks"].values())
	whole = any("list" in one for one in version["marks"].values())
	head = "  %-10s %6s" % ("mark", "frames")
	if timed:
		head += "".join(" %7s" % s for s in SLOTS) + " %7s" % "sum"
	if whole:
		head += " %7s" % "list"
	head += " %7s %7s %7s" % ("frame", "mean", "worst")
	if timed or whole:
		head += " %8s %7s" % ("listed", "jobs")
	levelled = any(one.get("level") for one in version["marks"].values()) # (Stage 484) the rays' limits lifted at a mark
	if levelled:
		head += " %6s %7s" % ("level", "changes")
	out = ["  %s" % version["label"], head]
	for mark in version["order"]:
		one = version["marks"][mark]
		line = "  %-10s %6d" % (mark[:10], one.get("frames", 0))
		if timed:
			if "sum" in one:
				line += "".join(" %7.2f" % one[s] for s in SLOTS) + " %7.2f" % one["sum"]
			else:
				line += " %s" % "(no pass run: the view moving)".ljust(8 * 7 - 1)
		if whole:
			line += " %7s" % ("%.2f" % one["list"] if "list" in one else "-")
		line += " %7s %7s %7s" % tuple("%.2f" % one[k] if one.get(k) is not None else "-" for k in ("frame", "mean", "worst"))
		if "listed" in one:
			line += " %8d %7d" % (one["listed"], one["jobs"])
		elif levelled and (timed or whole):
			line += " %8s %7s" % ("", "")
		if levelled and one.get("level") is not None:
			line += " %6.2f %7d" % (one["level"], one.get("changes", 0))
		out.append(line.rstrip())
	return out


def compared(base, new):
	"""Two versions mark by mark: each one's milliseconds (the turns' median) and the turns' range, the difference, and
	whether the ranges are apart."""
	out = ["  %s -> %s (a mark's %s, the turns' range of each)" % (base["label"], new["label"],
			"passes summed" if any("sum" in one for one in base["marks"].values()) else "list" if any("list" in one for one in base["marks"].values()) else "mean frame")]
	rows = []
	for mark in base["order"]:
		a, b = base["marks"][mark].get("turns"), new["marks"].get(mark, {}).get("turns")
		if not a or not b:
			continue
		ma, mb = median(a), median(b)
		verdict = "one turn" if len(a) < 2 or len(b) < 2 else "overlap" if abs(mb - ma) < LEAST_MS or (min(a) <= max(b) and min(b) <= max(a)) else "apart"
		rows.append({"mark": mark, "base": ma, "new": mb, "difference": round(mb - ma, 3), "verdict": verdict})
		out.append("  %-10s %7.2f (%.2f..%.2f) -> %7.2f (%.2f..%.2f): %+6.2f ms (%+.0f %%)  %s" % (mark[:10], ma, min(a), max(a), mb, min(b), max(b), mb - ma,
				100.0 * (mb - ma) / ma if ma > 0 else 0.0, verdict))
	return out, rows


def command_of(godot, project, play, name, limit=LIMIT_S, fps=None):
	"""A play's Godot under the GPU's queue and a time limit. (Stage 1031, the user: an automated run with no player never
	reaches the speakers, as its window never shows) Godot's own silent audio driver."""
	return [sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "gpu", "--name", name, "--",
			"perl", "-e", "alarm %d; exec @ARGV" % limit, godot, "--disable-vsync", "--audio-driver", "Dummy"] + (["--max-fps", str(fps)] if fps else []) + \
		["--path", project, "-s", "tools/play.gd", "--", play]


def run(godot, project, play, name, mode, rays, fps=None, limit=LIMIT_S, more=None):
	"""The play played once in a window, every pass compiled before its first frame: the host's output. mode: "passes"
	(the list ended after each kind of pass), "whole" (waited for once a frame), "plain" (nothing waited for) or
	"governed" (plain, the governor on)."""
	env = dict(os.environ, LAB_COMPILE_WAIT="1", LAB_PLAY_LEVELS="1")
	env.pop("LAB_PASS_TIMES", None)
	if mode != "governed":
		env["LAB_GOVERNOR"] = "0"
	if mode in ("passes", "whole"):
		env["LAB_PASS_TIMES"] = "1" if mode == "passes" else "frame"
	if rays:
		env["LAB_RAY_POINTS"] = str(rays)
	env.update(more or {}) # (Stage 465) a version's own: a study's knobs, its pictures' folder
	command = command_of(godot, project, play, name, limit, fps)
	done = subprocess.run(command, env=env, capture_output=True, text=True, cwd=ROOT)
	return done.stdout + done.stderr, done.returncode


def shortened(play, seconds):
	"""(Stage 429) A play no step of which is over `seconds` of the screen: a person's step (its "person" seconds) and a
	step's frames (FRAMES_A_SECOND to a second). A step whose frames are what its gesture moves by (a zoom's or a pan's
	a frame) or a key's pace ("until", "arrows_to") is as it was: cut, it would leave the view or the focus elsewhere.
	Every version and turn plays the same play, so a shortened run compares versions as the whole one does, on fewer
	frames (a census's A/B: 30 s of a person's 120)."""
	most = max(1, int(round(seconds * FRAMES_A_SECOND)))
	steps = []
	for step in play["steps"]:
		step = dict(step)
		if "person" in step:
			step["person"] = min(step["person"], seconds)
		elif "frames" in step and not any(k in step for k in ("zoom", "pan", "until", "arrows_to")):
			step["frames"] = min(step["frames"], most)
		steps.append(step)
	return dict(play, steps=steps)


def as_printed(form):
	"""A printf format's line with a value at each place: what the host's line looks like."""
	for spec, value in (("%.2f", "1.25"), ("%.0f", "30000"), ("%6.2f", "  1.25"), ("%ld", "12"), ("%4d", "  60"), ("%d", "3"), ("%u", "7"), ("%-8s", "settled "), ("%s", "")):
		form = form.replace(spec, value)
	return form.replace("\\n", "")


def self_test():
	play = {"format": "chem-play/1", "steps": [{"frames": 600, "mark": "pour"}, {"frames": 30, "zoom": 1.1}, {"person": 120, "mark": "person"},
			{"key": "tab", "until": "x", "frames": 999}, {"to": "item:a", "button": "click"}, {"person": 10}]}
	short = shortened(play, 2)
	assert [s.get("frames", s.get("person")) for s in short["steps"]] == [240, 30, 2, 999, None, 2], short
	assert play["steps"][0]["frames"] == 600 and play["steps"][2]["person"] == 120, "the play itself is left as it was"
	assert shortened(play, 30)["steps"][0]["frames"] == 600, "a step under the seconds is as it was"
	text = """slots: waiting
PM -
PT f1 screen 0.50 corners 0.25 lean 1.00 full 2.00 apart 0.00 meter 0.50 listed 10+0 jobs 0+0 pending 0 budget 0 rays 300000 rects 3 (4000 px) past 0 (0 px)
PM settled
PT f2 screen 0.50 corners 0.25 lean 1.00 full 2.00 apart 0.25 meter 0.50 listed 10+2 jobs 4+0 pending 1 budget 0 rays 300000 rects 3 (4000 px) past 0 (0 px)
PT f3 screen 0.75 corners 0.25 lean 1.00 full 4.00 apart 0.25 meter 0.50 listed 20+2 jobs 4+0 pending 1 budget 0 rays 300000 rects 3 (4000 px) past 0 (0 px)
PT f3 screen 9.00 corners 9.00 lean 9.00 full 9.00 apart 9.00 meter 9.00 listed 20+2 jobs 4+0 pending 1 budget 0 rays 300000 rects 3 (4000 px) past 0 (0 px) again
PT f4 screen 0.50 corners 0.25 lean 1.00 full 2.00 apart 0.25 meter 0.50 listed 30+2 jobs 4+0 pending 1 budget 0 rays 300000 rects 3 (4000 px) past 0 (0 px)
PM -
PT f5 screen 5.00 corners 0.25 lean 1.00 full 2.00 apart 0.25 meter 0.50 listed 30+2 jobs 4+0 pending 1 budget 0 rays 300000 rects 3 (4000 px) past 0 (0 px)
PM set down
PT f6 screen 1.00 corners 0.00 lean 0.00 full 0.00 apart 0.00 meter 0.00 listed 0+0 jobs 0+0 pending 0 budget 0 rays 300000 rects 3 (4000 px) past 0 (0 px)
PM -
settled     3 frames: a frame   6.50 ms (the worst   8.00, the mean   7.00)
zoom        8 frames: a frame   3.00 ms (the worst   4.00, the mean   3.25)
set down    1 frames: a frame   2.00 ms (the worst   2.00)
PT f7 screen 2.00 corners 0.00 lean 0.00 full 0.00 apart 0.00 meter 0.00 listed 0+0 jobs 0+0 pending 0 budget 0 rays 300000 rects 3 (4000 px) past 0 (0 px)
restart    10 frames: a frame  12.00 ms
play.gd: done, at step 100
"""
	marks, frames, rows = read(text)
	# a frame under no mark is no mark's; one run again is left out; a mark of two words; after the rows, the restart's
	assert marks == ["settled", "set down", "zoom", AFTER], marks
	assert read("PM zoom\nPM close\n" + text)[0] == ["zoom", "close", "settled", "set down", AFTER] # (a mark no pass runs under keeps its place)
	# the list waited for once a frame: its milliseconds, no pass's own
	once = summed(marks, frames, rows, True)
	assert once["settled"] == {"frames": 3, "frame": 6.5, "worst": 8.0, "mean": 7.0, "list": 4.5, "listed": 22, "jobs": 4}, once["settled"]
	assert version_of("w", [once])["marks"]["settled"]["turns"] == [4.5] and table(version_of("w", [once]))[2].split() == ["settled", "3", "4.50", "6.50", "7.00", "8.00", "22", "4"]
	assert [len(frames[m]) for m in ("settled", "set down", AFTER)] == [3, 1, 1] and "zoom" not in frames, frames
	assert rows["set down"] == {"frames": 1, "frame": 2.0, "worst": 2.0, "mean": None} and rows[AFTER] == {"frames": 10, "frame": 12.0, "worst": None, "mean": None}, rows # (an older host's row, no mean, is read as it was)
	one = summed(marks, frames, rows)
	assert one["settled"] == {"frames": 3, "frame": 6.5, "worst": 8.0, "mean": 7.0, "screen": 0.5, "corners": 0.25, "lean": 1.0, "full": 2.0, "apart": 0.25, "meter": 0.5, "sum": 4.5, "listed": 22, "jobs": 4}, one["settled"]
	assert one["zoom"] == {"frames": 8, "frame": 3.0, "worst": 4.0, "mean": 3.25}, one["zoom"] # (the view moving: no pass run, the play's row alone)
	# two versions, three turns each: a mark whose turns' ranges do not meet is apart, one whose do overlaps
	def turn(settled, down):
		return {"settled": dict(one["settled"], sum=settled), "set down": dict(one["set down"], sum=down), "zoom": one["zoom"]}
	base = version_of("main", [turn(4.5, 1.0), turn(4.7, 1.2), turn(4.6, 0.9)])
	new = version_of("the tree", [turn(4.0, 1.1), turn(4.2, 1.0), turn(4.1, 1.3)])
	assert base["marks"]["settled"]["turns"] == [4.5, 4.7, 4.6] and base["marks"]["settled"]["sum"] == 4.6, base["marks"]["settled"]
	assert base["marks"]["zoom"]["turns"] == [3.25, 3.25, 3.25], base["marks"]["zoom"] # (no pass timed: the frame's own, its mean)
	lines, compared_rows = compared(base, new)
	assert [(r["mark"], r["difference"], r["verdict"]) for r in compared_rows] == [("settled", -0.5, "apart"), ("set down", 0.1, "overlap"), ("zoom", 0.0, "overlap")], compared_rows
	assert lines[1].split() == ["settled", "4.60", "(4.50..4.70)", "->", "4.10", "(4.00..4.20):", "-0.50", "ms", "(-11", "%)", "apart"], lines[1]
	assert compared(version_of("a", [turn(4.5, 1.0)]), version_of("b", [turn(4.0, 1.0)]))[1][0]["verdict"] == "one turn"
	# ranges that do not meet by hundredths are no difference
	near = compared(version_of("a", [turn(4.50, 1.0), turn(4.51, 1.0)]), version_of("b", [turn(4.54, 1.0), turn(4.55, 1.0)]))[1][0]
	assert near["verdict"] == "overlap" and near["difference"] == 0.04, near
	lines = table(new)
	assert lines[2].split() == ["settled", "3", "0.50", "0.25", "1.00", "2.00", "0.25", "0.50", "4.10", "6.50", "7.00", "8.00", "22", "4"], lines[2]
	assert "no pass run" in lines[4] and lines[4].split()[-3:] == ["3.00", "3.25", "4.00"], lines[4]
	# a plain run: the play's rows alone
	plain = version_of("plain", [summed(*read("settled    60 frames: a frame   4.53 ms (the worst   4.75, the mean   4.60)\n"))])
	assert plain["marks"]["settled"] == {"frames": 60, "frame": 4.53, "worst": 4.75, "mean": 4.6, "turns": [4.6]} and table(plain)[2].split() == ["settled", "60", "4.53", "4.60", "4.75"], plain
	# (Stage 484) a governed run's levels: a mark's mean level of the rays' limits and its changes, a column each
	levelled = version_of("governed", [summed(*read("level settled: mean 1.50, last 2, 1 changes in 60 frames\nsettled    60 frames: a frame   4.53 ms (the worst   4.75, the mean   4.60)\n"))])
	assert levelled["marks"]["settled"]["level"] == 1.5 and levelled["marks"]["settled"]["changes"] == 1, levelled
	assert table(levelled)[1].split()[-2:] == ["level", "changes"] and table(levelled)[2].split() == ["settled", "60", "4.53", "4.60", "4.75", "1.50", "1"], table(levelled)
	# the lines the host and the play's script print are the lines read here
	host = open(pass_compile.HOST).read()
	form = re.search(r'std::printf\("(PT f%d [^"]*)"', host)
	assert form and PT.match(as_printed(form.group(1))) and PT.match(as_printed(form.group(1)) + " again"), "the host's PT line (optics_compute.cpp) is not the line read here"
	lab = open(os.path.join(os.path.dirname(pass_compile.HOST), "chem_lab.cpp")).read()
	form = re.search(r'std::printf\("(PM %s)\\n"', lab)
	assert form and PM.match(as_printed(form.group(1)) + "pour"), "the host's PM line (chem_lab.cpp) is not the line read here"
	form = re.search(r'std::printf\("(level %s: [^"]*)\\n"', lab)
	assert form and LEVEL.match(as_printed(form.group(1).replace("%s", "pour", 1))), "the host's level line (chem_lab.cpp) is not the line read here"
	script = open(os.path.join(ROOT, "engines", "godot", "tools", "play.gd")).read()
	forms = re.findall(r'print\("([^"]* frames: a frame [^"]*)"', script)
	assert len(forms) == 2 and all(ROW.match(as_printed(f)) for f in forms), "the rows of tools/play.gd are not the lines read here: %s" % forms
	# (Stage 553) a base that reads the scene's tables elsewhere is told apart; a new table after them is not
	assert laid_apart("const int A_BASE = 4; // a\nconst int B_VECS = 2;", "const int A_BASE = 4;\nconst int B_VECS = 3;\nconst int C_BASE = 9;") == ["B_VECS"]
	assert LAID.search(open(pass_compile.SOURCE).read())
	# (Stage 1031) every play silent: Godot's Dummy audio driver, before the project's path
	c = command_of("godot", "p", "x.json", "n")
	assert c[c.index("--audio-driver") + 1] == "Dummy" and c.index("--audio-driver") < c.index("--path"), c
	print("pass_times: self-test ok")
	return 0


# where the pass finds the scene's tables: a base's source that has any of them elsewhere misreads what the tree's host
# gives it, and its frames are no frames (Stage 553: a tile's squares read as at rest, a base at half its cost)
LAID = re.compile(r"^const int ([A-Z_]*(?:BASE|VECS|BLOCK|PER_SET|STRIDE)) = ([^;]+);", re.M)


def laid_apart(base, here):
	its, ours = dict(LAID.findall(base)), dict(LAID.findall(here))
	return sorted(name for name in its if name in ours and its[name] != ours[name])


def main():
	args = sys.argv[1:]
	if "--self-test" in args:
		return self_test()

	def value(flag):
		return args[args.index(flag) + 1] if flag in args and args.index(flag) + 1 < len(args) else None

	def values(flag):
		return [args[i + 1] for i, a in enumerate(args) if a == flag and i + 1 < len(args)]

	if "--read" in args:
		versions = [version_of(os.path.basename(path), [summed(*read(open(path).read()))]) for path in values("--read")]
		for v in versions:
			print("\n".join(table(v)))
		for v in versions[1:]:
			print("\n".join(compared(versions[0], v)[0]))
		return 0 if versions and all(v["marks"] for v in versions) else 1
	godot = value("--godot") or "godot"
	# (Stage 286) on a snapshot of the project taken now (tools/gpu_snapshot.py): the versions' sources go into its
	# copy, never the tree's, and the tree builds on while this waits for the GPU and plays
	tree_project = value("--project") or os.path.join(ROOT, "engines", "godot")
	if os.path.realpath(tree_project) != os.path.realpath(os.path.join(ROOT, "engines", "godot")):
		# (Stage 553: another tree's extension under this tree's per-pixel source: neither tree's frames)
		print("pass_times: %s is not this tree's project, and the per-pixel source timed is this tree's: run that tree's own tools/pass_times.py" % tree_project)
		return 1
	project = tree_project
	play = os.path.abspath(value("--play") or os.path.join(ROOT, "data", "plays", "cost.json"))
	mode = "governed" if "--governed" in args else "plain" if "--plain" in args else "whole" if "--whole" in args else "passes"
	plain = mode in ("plain", "governed")
	rays = value("--rays")
	fps = value("--fps")
	limit = int(value("--limit") or LIMIT_S) # (Stage 311: a census's person runs take longer)
	# (Stage 429) the play shortened: its own copy, beside the logs, named for its seconds (so are the logs and the table)
	seconds = value("--seconds")
	name = os.path.splitext(os.path.basename(play))[0]
	if seconds:
		name = "%s_%ss" % (name, seconds)
		short = os.path.join(ROOT, "build", "profile", "pass_times", name + ".json")
		os.makedirs(os.path.dirname(short), exist_ok=True)
		with open(short, "w") as out:
			json.dump(shortened(json.load(open(play)), float(seconds)), out, indent="\t")
			out.write("\n")
		play = short
	if value("--out"):
		name = re.sub(r"[^A-Za-z0-9_.-]+", "_", value("--out")) # (Stage 465) the table's and the logs' name, a study's own
	here = open(pass_compile.SOURCE).read()
	# the versions: a base's first (what the tree's is compared with), the tree's, the tree's without some functions
	asked = []
	if value("--base"):
		shown = subprocess.run(["git", "show", "%s:native/game/shader/optics_pixel.glsl" % value("--base")], capture_output=True, text=True, cwd=ROOT)
		if shown.returncode != 0:
			print("pass_times: no per-pixel source at %s" % value("--base"))
			return 1
		apart = laid_apart(shown.stdout, here)
		if apart:
			print("pass_times: %s's source has the scene's tables elsewhere than this tree's host puts them (%s): time %s in a worktree of its own, by its own tools/pass_times.py" % (value("--base"), ", ".join(apart), value("--base")))
			return 1
		asked.append((value("--base"), shown.stdout, {}))
	asked.append(("the tree", here, {}))
	for names in values("--stub"):
		try:
			asked.append(("without " + names, pass_compile.stubbed(here, names.split(",")), {}))
		except pass_compile.Misread as why:
			print("pass_times: %s" % why)
			return 1
	# (Stage 465) the tree's with a study's knobs set: the host writes each as a define before a pass's source
	# (optics_compute.cpp), so a version so asked is another shader on the device, compiled cold at its first turn
	for knobs in values("--with"):
		pairs = [k.split("=", 1) for k in knobs.split(",")]
		if any(len(pair) != 2 or not re.match(r"^LAB_[A-Z_]+$", pair[0]) for pair in pairs):
			print("pass_times: --with %s: NAME=VALUE[,NAME=VALUE], each name a LAB_ knob of the host" % knobs)
			return 1
		asked.append(("with " + knobs, here, dict(pairs)))
	shots = value("--shots")
	turns = int(value("--turns") or (3 if len(asked) > 1 else 1))
	print("pass_times: %s, %s; the governor %s, the rays' budget %s; %s%d version%s, %d turn%s each%s" % (os.path.relpath(play, ROOT),
			{"passes": "each pass ended and waited for (ms a frame, a mark's median)", "whole": "the list waited for once a frame", "plain": "the frame's own milliseconds (nothing waited for)",
				"governed": "the frame's own milliseconds, as a player has them"}[mode], "on" if mode == "governed" else "off", rays or "the host's", "the frames held to %s a second; " % fps if fps else "",
			len(asked), "" if len(asked) == 1 else "s", turns, "" if turns == 1 else "s", ", turn about" if len(asked) > 1 and turns > 1 else ""), flush=True)
	project = gpu_snapshot.snapshot(tree_project)
	copy = os.path.join(project, "shaders", "optics_pixel.glslinc")
	print("%s: the project as it stands, in %s: the tree is free while this runs" % ("pass_times", project), flush=True)
	had = {label: [] for label, _, _ in asked}
	try:
		for turn in range(turns):
			for label, text, more in asked:
				with open(copy, "w") as out:
					out.write(text)
				if shots:
					more = dict(more, LAB_SHOTS=os.path.join(os.path.abspath(shots), re.sub(r"[^A-Za-z0-9_=.-]+", "_", label)))
					os.makedirs(more["LAB_SHOTS"], exist_ok=True)
				log, status = run(godot, project, play, "pass-times %s %d (%s)" % (label, turn + 1, os.path.basename(ROOT)), mode, rays, fps, limit, more)
				# (each run's own lines kept: --read reads them again, a frame at a time)
				os.makedirs(os.path.join(ROOT, "build", "profile", "pass_times"), exist_ok=True)
				if playing.WOKE in log: # (Stage 1797) thrown away, and no older run's log left in its place taken for it
					print(log[-3000:])
					return playing.WOKE_RC
				with open(os.path.join(ROOT, "build", "profile", "pass_times", "%s_%s%s_%d_%d.log" % (name, mode, "_%sfps" % fps if fps else "",
						[l for l, _, _ in asked].index(label), turn + 1)), "w") as out:
					out.write(log)
				marks, frames, rows = read(log)
				if status != 0 or not rows or (not plain and not frames):
					print(log[-3000:])
					print("pass_times: the run of %s did not time the play (status %d, %d marks' rows, %d marks' frames)" % (label, status, len(rows), len(frames)))
					return 1
				# (the snapshot is this run's alone: a copy written over is a fault, not a build in the tree)
				if open(copy).read() != text:
					print("pass_times: the snapshot's copy of the per-pixel source was written over while %s ran: its frames are not its own; run again" % label)
					return 1
				had[label].append(summed(marks, frames, rows, mode == "whole"))
				print("  %s, turn %d: %s" % (label, turn + 1, "; ".join("%s %.2f" % (m, one.get("sum", one.get("list", one.get("frame")))) for m, one in had[label][-1].items()
						if one.get("sum", one.get("list", one.get("frame"))) is not None)), flush=True)
	finally:
		shutil.rmtree(project, ignore_errors=True)
	versions = [version_of(label, had[label]) for label, _, _ in asked]
	result = {"play": os.path.relpath(play, ROOT), "mode": mode, "rays": rays, "fps": fps, "turns": turns, "versions": versions, "compared": []}
	for v in versions:
		print("\n".join(table(v)))
	for v in versions[1:]:
		lines, rows = compared(versions[0], v)
		print("\n".join(lines))
		result["compared"].append({"base": versions[0]["label"], "new": v["label"], "marks": rows})
	os.makedirs(os.path.join(ROOT, "build", "profile"), exist_ok=True)
	kept = "pass_times_%s%s%s.json" % (name, "" if mode == "passes" else "_" + mode, "_%sfps" % fps if fps else "")
	with open(os.path.join(ROOT, "build", "profile", kept), "w") as out:
		json.dump(result, out, indent="\t", sort_keys=True)
		out.write("\n")
	return 0


if __name__ == "__main__":
	sys.exit(main())
