#!/usr/bin/env python3
"""Where the optical pass's time goes on the CPU, by the per-pixel source's functions (Stage 247, docs/WORKFLOW.md
"The pass's digest").

`chem_tool study pass --build single` plays the plays through the pass's frames in single precision, as the GPU's
arithmetic. This runs it from a tree whose build of the source keeps the source's functions as functions
(CHEM_PASS_PROFILE: `make pass-cpu-profile` builds it), on one thread, under the system's sampler (`sample`, macOS),
and reads the sampler's call trees:

  own     the samples in a function of the source itself and in what it calls that is not a function of the source
          (the arithmetic's helpers, the system's sine and exponential): the time that is this function's text
  with    the samples in it and in everything it calls: what would be saved were it never called

as shares of the samples inside the frames. A thread that waits is not counted.

A corner's samples are weighed a quarter. The study's frames are a sample of the screen (every eighth pixel), and each
sampled pixel has four corners of the lattice to itself, where a whole screen has a corner a pixel: unweighed, the
corners' pass would show four times what it is of a frame (the frames' own ray count does the same:
optics_pixel_host.inc). The first line says how many of the samples were a corner's as they were taken.

  pass_profile.py --tool native/build-prof/chem_tool [--plain native/build-core/chem_tool] [--only NAME] [--top N]
  pass_profile.py --read FILE          # a sampler's report read again
  pass_profile.py --self-test

With --plain, the same plays through the ordinary build first: the profiled build's instructions as a part of the
ordinary one's, which is how far keeping the functions apart bends what is measured (a call costs what putting the
function in line does not; small functions called often weigh more here than in the build that is played).

What it is not: a GPU's time. It ranks what a pixel's step does; a pass's milliseconds are also its lanes' waiting
(Stage 221) and are measured on the GPU. Each play's table and the sampler's report are left in build/profile/.
"""
import argparse
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))  # (-I leaves the script's folder out)
import check_shader_budget as budget  # noqa: E402

NODE = re.compile(r"^([ +!:|]*?)(\d+) (.*)$")
PLACE = re.compile(r"^(.*?) +\(in ([^)]+)\) +\+ [0-9,.]+ +\[")  # `symbol  (in binary) + offset  [address]  file:line`
CHUNK_S = 2  # the sampler is asked for this long at a time (one asked until the play ends leaves no report)
SOURCES = re.compile(r"lab::(shader32|shader|plain)::([A-Za-z_][A-Za-z_0-9]*)\(")
HOST = "(the frames' own loop)"
OUTSIDE = "(outside the frames)"
WAITS = ("libsystem_kernel.dylib",)  # a thread in the kernel is waiting (or asking the time): no work of the pass
CORNER = "corner_step"  # the corners' pass's entry
CORNER_WEIGHT = 0.25  # a sampled pixel has four corners to itself; a whole screen has a corner a pixel


def functions_of_source():
	text = open(budget.SOURCE).read()
	text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
	names = set()
	for line in text.split("\n"):
		m = budget.DEFINED.match(line.split("//", 1)[0].rstrip())
		if m and m.group(1) not in ("if", "for", "while", "switch"):
			names.add(m.group(1))
	return names


def read(report, names):
	"""{function: [own, with]} and the samples inside the frames (a corner's weighed a quarter in both), outside
	them, waiting, and the corners' as they were taken"""
	lines = report.split("\n")
	try:
		start = next(i for i, l in enumerate(lines) if l.startswith("Call graph:")) + 1
	except StopIteration:
		return {}, 0, 0, 0, 0
	nodes = []  # (depth, count, what, binary)
	for line in lines[start:]:
		if not line.strip() or line.startswith("Total number in stack") or line.startswith("Sort by top of stack"):
			break
		m = NODE.match(line)
		if not m:
			continue
		p = PLACE.match(m.group(3))
		nodes.append((len(m.group(1)), int(m.group(2)), p.group(1) if p else m.group(3), p.group(2) if p else ""))
	table = {}
	inside = outside = waiting = corners = 0
	stack = []  # (depth, the function of the source it is, or HOST, or None)
	for i, (depth, count, what, binary) in enumerate(nodes):
		while stack and stack[-1][0] >= depth:
			stack.pop()
		m = SOURCES.match(what)
		above = [k for d, k in stack if k is not None]
		called = [k for k in above if k != HOST]  # the functions of the source it is under
		if m and m.group(2) in names:
			kind = m.group(2)
		elif not called and ("lab::shader32::" in what or "lab::shader::" in what or "lab::plain::" in what):
			kind = HOST  # (under a function of the source, the arithmetic's helpers are that function's own)
		else:
			kind = None
		weight = CORNER_WEIGHT if kind == CORNER or CORNER in above else 1.0
		if kind is not None and kind != HOST and kind not in above:
			table.setdefault(kind, [0, 0])[1] += count * weight
		stack.append((depth, kind))
		# the samples that end here: its count less its children's
		own = count
		below = nodes[i + 1][0] if i + 1 < len(nodes) and nodes[i + 1][0] > depth else None  # (the line after, where deeper, is its first child)
		for d, c, w, b in nodes[i + 1:]:
			if d <= depth:
				break
			if d == below:
				own -= c
		if own <= 0:
			continue
		if binary in WAITS:
			waiting += own
			continue
		holder = kind if kind is not None else (called[-1] if called else (HOST if above else None))
		if holder is None:
			outside += own
			continue
		inside += own * weight
		corners += own if weight != 1.0 else 0
		table.setdefault(holder, [0, 0])[0] += own * weight
	return table, inside, outside, waiting, corners


def printed(play, table, inside, outside, waiting, corners, top):
	out = []
	if inside == 0:
		return ["%s: no sample inside the frames" % play]
	taken = inside + corners * (1.0 - CORNER_WEIGHT)
	out.append("%s: %d samples inside the frames, %d of them a corner's (%.0f%% as taken; weighed a quarter below, as a whole screen has them: %.0f%%); %d outside, %d of threads waiting" % (
		play, taken, corners, 100.0 * corners / taken, 100.0 * corners * CORNER_WEIGHT / inside, outside, waiting))
	out.append("  %-28s %7s %7s" % ("function", "own", "with"))
	rows = sorted(table.items(), key=lambda kv: -kv[1][0])
	for name, (own, total) in rows[:top]:
		out.append("  %-28s %6.1f%% %6.1f%%" % (name, 100.0 * own / inside, 100.0 * total / inside if name != HOST else 100.0 * own / inside))
	rest = sum(own for name, (own, total) in rows[top:])
	if rest:
		out.append("  %-28s %6.1f%%" % ("(%d more)" % (len(rows) - top), 100.0 * rest / inside))
	return out


def work_of(text):
	"""the instructions a run's frames retired (the study's last field), or None where it printed none"""
	found = re.findall(r"^pass .* work\s+(\d+)\s*$", text, flags=re.M)
	return sum(int(v) for v in found) if found else None


def self_test():
	names = {"step_pixel", "ray_met", "wall_at", "corner_step"}
	report = """Analysis of sampling chem_tool (pid 1) every 1 millisecond
Call graph:
    140 Thread_1   DispatchQueue_1: com.apple.main-thread  (serial)
    + 140 start  (in dyld) + 6076  [0x1]
    +   140 main  (in chem_tool) + 96  [0x2]
    +     90 lab::shader32::Frames::frame(lab::OpticsScene const&)::$_0::operator()(int) const  (in chem_tool) + 500  [0x3]
    +     ! 80 lab::shader32::step_pixel(lab::shader32::vec2)  (in chem_tool) + 40  [0x4]
    +     ! : 50 lab::shader32::ray_met(lab::shader32::Path const&, int)  (in chem_tool) + 8  [0x5]
    +     ! : | 20 lab::shader32::wall_at(lab::shader32::f32)  (in chem_tool) + 8  [0x6]  optics_pixel.glsl:100
    +     ! : | + 5 expf  (in libsystem_m.dylib) + 12  [0x7]
    +     ! : | + 9 lab::shader32::wall_at(lab::shader32::f32)  (in chem_tool) + 320,292,...  [0x61,0x62,...]  optics_pixel.glsl:101
    +     ! : | 10 lab::shader32::ray_met(lab::shader32::Path const&, int)  (in chem_tool) + 80  [0x8]
    +     ! : 10 lab::shader32::operator*(lab::shader32::vec4, lab::shader32::f32)  (in chem_tool) + 8  [0x9]
    +     ! 4 lab::shader32::done(lab::shader32::Path const&)  (in chem_tool) + 8  [0xa]
    +     40 lab::shader32::Frames::frame(lab::OpticsScene const&)::$_1::operator()(int) const  (in chem_tool) + 300  [0x31]
    +     ! 40 lab::shader32::corner_step(lab::shader32::vec2)  (in chem_tool) + 40  [0x32]
    +     !   24 lab::shader32::ray_met(lab::shader32::Path const&, int)  (in chem_tool) + 8  [0x33]
    +     6 lab::Ui::frame(double)  (in chem_tool) + 8  [0xb]
    40 Thread_2
    + 40 thread_start  (in libsystem_pthread.dylib) + 8  [0xc]
    +   40 __psynch_cvwait  (in libsystem_kernel.dylib) + 8  [0xd]

Total number in stack (recursive counted multiple, when >=5):
        5       expf  (in libsystem_m.dylib) + 0  [0xe]
"""
	table, inside, outside, waiting, corners = read(report, names)
	# step_pixel: 80 with, own 80 - 50 = 30 (its own 20 and the product's 10); ray_met: 50 with (the one inside
	# itself not counted twice), own 50 - 20 = 30; wall_at: 20 with, all its own (the exponential's 5 in it);
	# the frames' loop: 90 - 80 - 4 = 6 and done's 4 (a function of the host, not of the source). (wall_at's own
	# samples are lines of its name under it, as the sampler writes a function's places: counted once.)
	# The corners: 40 taken, a quarter each: corner_step 10 with and (40 - 24) / 4 = 4 its own; ray_met's 24 there
	# are 6 more of its own and with.
	assert table["step_pixel"] == [30, 80], table
	assert table["ray_met"] == [36, 56], table
	assert table["wall_at"] == [20, 20], table
	assert table["corner_step"] == [4, 10], table
	assert table[HOST] == [10, 0], table
	assert (inside, outside, waiting, corners) == (100, 10, 40, 40), (inside, outside, waiting, corners)
	lines = printed("bench", table, inside, outside, waiting, corners, 2)
	assert any("step_pixel" in l and "30.0%" in l and "80.0%" in l for l in lines), lines
	assert any("130 samples inside the frames, 40 of them a corner's (31% as taken" in l and "10%)" in l for l in lines), lines
	assert any("(3 more)" in l for l in lines), lines
	assert read("no call graph here", names) == ({}, 0, 0, 0, 0)
	assert work_of("pass bench single 0 - frames 1 digest aa read 1 rays 1 corrections 1 walls 1 lean 1 work 120\npass bench single 1 x frames 1 digest aa read 1 rays 1 corrections 1 walls 1 lean 1 work 30\n") == 150
	assert work_of("pass bench single 0 - frames 1 digest aa read 1 rays 1 corrections 1 walls 1 lean 1\n") is None
	assert len(functions_of_source()) > 100
	print("pass_profile: self-test ok")
	return 0


def main():
	if "--self-test" in sys.argv:
		return self_test()
	ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	ap.add_argument("--tool", default="")
	ap.add_argument("--plain", default="")
	ap.add_argument("--only", default="")
	ap.add_argument("--top", type=int, default=25)
	ap.add_argument("--read", default="")
	asked = ap.parse_args()
	names = functions_of_source()
	if asked.read:
		table, inside, outside, waiting, corners = read(open(asked.read, errors="replace").read(), names)
		print("\n".join(printed(os.path.basename(asked.read), table, inside, outside, waiting, corners, asked.top)))
		return 0 if inside else 1
	if not asked.tool or not os.path.exists(asked.tool):
		print("pass_profile: --tool: the profiled tree's chem_tool (make pass-cpu-profile builds it)", file=sys.stderr)
		return 2
	if sys.platform != "darwin":
		print("pass_profile: the sampler is macOS's `sample`", file=sys.stderr)
		return 2
	out = os.path.join(ROOT, "build", "profile")
	os.makedirs(out, exist_ok=True)
	env = dict(os.environ, LAB_THREADS="1")
	# the study's own plays, as the tool names them
	said = subprocess.run([asked.tool, "study", "pass", "--help"], capture_output=True, text=True).stderr
	named = re.search(r"the plays:(.*)", said)
	plays = [asked.only] if asked.only else (named.group(1).split() if named else [])
	if not plays:
		print("pass_profile: the tool names no plays:\n%s" % said[-500:], file=sys.stderr)
		return 2
	whole, whole_inside, whole_corners = {}, 0, 0
	failed = False
	for play in plays:
		argv = ["study", "pass", "--only", play, "--build", "single"]
		plain = None
		if asked.plain:
			ran = subprocess.run([asked.plain] + argv, env=env, capture_output=True, text=True)
			plain = work_of(ran.stdout) if ran.returncode == 0 else None
		report = os.path.join(out, "cpu_%s.sample.txt" % play)
		run = subprocess.Popen([asked.tool] + argv, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
		# the sampler, CHUNK_S at a time while the play runs (the play's last part, under CHUNK_S, is not sampled: the
		# sampler leaves no report of a process that ended under it); the last report is kept beside the table
		table, inside, outside, waiting, corners = {}, 0, 0, 0, 0
		chunk = report + ".part"
		for _ in range(3000):
			if run.poll() is not None:
				break
			if os.path.exists(chunk):
				os.remove(chunk)
			subprocess.run(["sample", str(run.pid), str(CHUNK_S), "1", "-file", chunk], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
			if not os.path.exists(chunk):
				continue
			t, i, o, w, c = read(open(chunk, errors="replace").read(), names)
			inside, outside, waiting, corners = inside + i, outside + o, waiting + w, corners + c
			for n, (own, total) in t.items():
				both = table.setdefault(n, [0, 0])
				both[0] += own
				both[1] += total
			os.replace(chunk, report)
		text, errors = run.communicate()
		if run.returncode != 0:
			print("pass_profile: %s: the play failed (%d)\n%s" % (play, run.returncode, errors[-2000:]), file=sys.stderr)
			failed = True
			continue
		lines = printed(play, table, inside, outside, waiting, corners, asked.top)
		profiled = work_of(text)
		if plain and profiled:
			lines.append("  (its instructions: %.2f of the ordinary build's)" % (profiled / plain))
		print("\n".join(lines))
		sys.stdout.flush()
		json.dump({"play": play, "inside": inside, "outside": outside, "waiting": waiting, "corners_as_taken": corners, "instructions": profiled, "ordinary_instructions": plain,
				"functions": {n: {"own": o, "with": w} for n, (o, w) in table.items()}}, open(os.path.join(out, "cpu_%s.json" % play), "w"), indent="\t", sort_keys=True)
		failed = failed or inside == 0
		whole_inside += inside
		whole_corners += corners
		for n, (o, w) in table.items():
			t = whole.setdefault(n, [0, 0])
			t[0] += o
			t[1] += w
	if len(plays) > 1 and whole_inside:
		print("\n".join(printed("every play", whole, whole_inside, 0, 0, whole_corners, asked.top)))
	return 1 if failed else 0


if __name__ == "__main__":
	sys.exit(main())
