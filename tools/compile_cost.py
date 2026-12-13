#!/usr/bin/env python3
"""What the device takes to compile each pass of the optical shader, cold (Stage 259; `make compile-cost`).

The Godot host compiles thirteen passes when a window opens, four side by side (Stage 352; two before), and the device keeps what it compiled:
a second opening of the same source is quick. A person's first opening is not, and nothing said what it takes. This
opens the game once in a window (time-limited, alone on the GPU: tools/slots.py gpu) with a source the device's cache
has not (LAB_COMPILE_COLD: a test no invocation passes, a number in it), reads the host's line a pass
(LAB_COMPILE_TIMES), and prints each pass's seconds beside what tools/pass_compile.py counts in it off the GPU.

  compile_cost.py --godot PATH [--project DIR]   # the working tree's shader, cold
  compile_cost.py --godot PATH --base COMMIT     # COMMIT's per-pixel source too, after the tree's
  compile_cost.py --godot PATH --stub F[,G...]   # and the tree's with the named functions returning at once (what the
                                                 # device takes without them; --stub again: a run more)
  compile_cost.py --read LOG                     # a kept log's lines alone
  compile_cost.py --self-test

A run is one opening, some five minutes: the runs are one after another, the tree's first. The tables go to
build/profile/compile_cost.json. The sources are read when the runs are asked, and the project (its
extension, its data, its shaders) taken as it stands then, a snapshot (Stage 286, tools/gpu_snapshot.py): each run's
source goes into the snapshot's copy (shaders/optics_pixel.glslinc), never the tree's, so the tree edits and builds on
while the runs wait for the GPU and compile.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))) # (python3 -I: the tools' own directory is not on the path)
import pass_compile # noqa: E402
import gpu_snapshot # noqa: E402

ROOT = pass_compile.ROOT
LINE = re.compile(r"^compile pass ([0-9]+): to SPIR-V ([0-9.]+) s, the device's ([0-9.]+) s, the pipeline ([0-9.]+) s; SPIR-V ([0-9]+) bytes; (?:[0-9]+ functions unforced; )?([0-9]+) of ([0-9]+) at ([0-9.]+) s")
LIMIT_S = 900 # the window's time limit: a hung script on the engine's thread never holds a window (CLAUDE.md)
PLAY = os.path.join("data", "plays", "barometer.json") # a short play: the passes compile before its first frame


def read(text):
	"""The host's lines: each pass's seconds (to SPIR-V, the device's and the pipeline together), when the last was
	done, and how many passes the host said it has."""
	passes, whole, count = {}, 0.0, None
	for line in text.split("\n"):
		m = LINE.match(line.strip())
		if m:
			passes[int(m.group(1))] = round(float(m.group(2)) + float(m.group(3)) + float(m.group(4)), 1)
			whole = max(whole, float(m.group(8)))
			count = int(m.group(7))
	return passes, whole, count


def table(runs, names):
	"""The lines to print: a column a run (its label, each pass's seconds, the clock's seconds, each pass's
	instructions written out), the passes by the first run's seconds, the most first."""
	first = runs[0]
	out = ["compile_cost: %d passes compiled cold, %s side by side: %s" % (len(first["passes"]), os.environ.get("LAB_COMPILE_THREADS", "four"),
			"; ".join("%s %.0f s on the clock (%.0f s summed)" % (r["label"], r["seconds"], sum(r["passes"].values())) for r in runs))]
	out.append("  %-18s" % "pass" + "".join("  %22s" % r["label"][:22] for r in runs))
	for n in sorted(first["passes"], key=lambda n: -first["passes"][n]):
		name = names.get(n, "pass %d" % n)
		line = "  %-18s" % name
		for r in runs:
			written = r["counts"].get(name, {}).get("written_out")
			line += "  %8s s %11s" % ("%.1f" % r["passes"][n] if n in r["passes"] else "-", "(%d)" % written if written is not None else "")
		out.append(line.rstrip())
	return out


def counted(host, pixel):
	"""Each pass's counts off the GPU for a per-pixel source; none without glslang and spirv-opt."""
	glslang, opt, _, missing = pass_compile.tools_of(None)
	if missing:
		return {}
	work = tempfile.mkdtemp(prefix="compile_cost.")
	try:
		return pass_compile.measured(host, pixel, glslang, opt, work)[0]
	finally:
		shutil.rmtree(work, ignore_errors=True)


def run(godot, project, cold, name):
	"""The game opened once in a window, every pass compiled cold before the play's first frame: the host's output."""
	env = dict(os.environ, LAB_COMPILE_WAIT="1", LAB_COMPILE_TIMES="1", LAB_COMPILE_COLD=str(cold))
	command = [sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "gpu", "--name", name, "--",
			"perl", "-e", "alarm %d; exec @ARGV" % LIMIT_S, godot, "--disable-vsync", "--path", project, "-s", "tools/play.gd", "--", os.path.join(ROOT, PLAY)]
	done = subprocess.run(command, env=env, capture_output=True, text=True, cwd=ROOT)
	return done.stdout + done.stderr, done.returncode


def self_test():
	os.environ.pop("LAB_COMPILE_THREADS", None) # (the host's own number in the table's line)
	text = """slots: waiting
compile pass 3: to SPIR-V 0.1 s, the device's 0.0 s, the pipeline 0.2 s; SPIR-V 109408 bytes; 12 functions unforced; 1 of 3 at 0.3 s
compile pass 1: to SPIR-V 0.1 s, the device's 0.4 s, the pipeline 127.1 s; SPIR-V 810656 bytes; 2 of 3 at 130.7 s
 compile pass 6: to SPIR-V 0.1 s, the device's 0.4 s, the pipeline 174.7 s; SPIR-V 907736 bytes; 3 of 3 at 189.0 s
settled    60 frames: a frame   4.53 ms (the worst   4.75)
"""
	passes, whole, count = read(text)
	assert passes == {3: 0.3, 1: 127.6, 6: 175.2} and whole == 189.0 and count == 3, (passes, whole, count)
	assert read("no line of the host's") == ({}, 0.0, None)
	runs = [{"label": "the tree", "passes": passes, "seconds": whole, "counts": {"BEAMS": {"written_out": 1696491}}},
			{"label": "without ray_met", "passes": {1: 60.0, 6: 61.5}, "seconds": 70.0, "counts": {"BEAMS": {"written_out": 991875}}}]
	lines = table(runs, {1: "BEAMS", 6: "BEAMS_GROUPS"})
	assert lines[0] == "compile_cost: 3 passes compiled cold, four side by side: the tree 189 s on the clock (303 s summed); without ray_met 70 s on the clock (122 s summed)", lines[0]
	# the most seconds first; a pass with no name by its number; a run without a pass a dash
	assert lines[2].split() == ["BEAMS_GROUPS", "175.2", "s", "61.5", "s"], lines[2]
	assert lines[3].split() == ["BEAMS", "127.6", "s", "(1696491)", "60.0", "s", "(991875)"], lines[3]
	assert lines[4].split() == ["pass", "3", "0.3", "s", "-", "s"], lines[4]
	print("compile_cost: self-test ok")
	return 0


def main():
	args = sys.argv[1:]
	if "--self-test" in args:
		return self_test()

	def value(flag):
		return args[args.index(flag) + 1] if flag in args and args.index(flag) + 1 < len(args) else None

	host = pass_compile.host_of(open(pass_compile.HOST).read(), open(pass_compile.HOST_HEADER).read())
	names = {n: name for name, n in host["passes"].items()}
	here = open(pass_compile.SOURCE).read()
	if "--read" in args:
		passes, whole, _ = read(open(value("--read")).read())
		if passes:
			print("\n".join(table([{"label": "the log", "passes": passes, "seconds": whole, "counts": counted(host, here)}], names)))
		return 0 if passes else 1
	godot = value("--godot") or "godot"
	# (Stage 286) on a snapshot of the project taken now (tools/gpu_snapshot.py): the versions' sources go into its
	# copy, never the tree's, and the tree builds on while this waits for the GPU and plays
	tree_project = value("--project") or os.path.join(ROOT, "engines", "godot")
	project = tree_project
	# the runs: the tree's, a base's, the tree's without some functions
	asked = [("the tree", here)]
	if value("--base"):
		shown = subprocess.run(["git", "show", "%s:native/game/shader/optics_pixel.glsl" % value("--base")], capture_output=True, text=True, cwd=ROOT)
		if shown.returncode != 0:
			print("compile_cost: no per-pixel source at %s" % value("--base"))
			return 1
		asked.append((value("--base"), shown.stdout))
	for i, a in enumerate(args):
		if a == "--stub" and i + 1 < len(args):
			try:
				asked.append(("without " + args[i + 1], pass_compile.stubbed(here, args[i + 1].split(","))))
			except pass_compile.Misread as why:
				print("compile_cost: %s" % why)
				return 1
	project = gpu_snapshot.snapshot(tree_project)
	copy = os.path.join(project, "shaders", "optics_pixel.glslinc")
	print("%s: the project as it stands, in %s: the tree is free while this runs" % ("compile_cost", project), flush=True)
	cold = int(time.time()) % 1000000 # (a number no earlier run gave the device)
	runs = []
	try:
		for label, text in asked:
			with open(copy, "w") as out:
				out.write(text)
			log, status = run(godot, project, cold + len(runs), "compile-cost %s (%s)" % (label, os.path.basename(ROOT)))
			passes, whole, count = read(log)
			if status != 0 or not passes or len(passes) != count:
				print(log[-3000:])
				print("compile_cost: the run of %s did not compile every pass (status %d, %d of %s)" % (label, status, len(passes), count))
				return 1
			# (the snapshot is this run's alone: a copy written over is a fault, not a build in the tree)
			if open(copy).read() != text:
				print("compile_cost: the snapshot's copy of the per-pixel source was written over while %s ran: its seconds are not its own; run again" % label)
				return 1
			runs.append({"label": label, "passes": passes, "seconds": whole, "counts": counted(host, text)})
			print("\n".join(table(runs, names)), flush=True)
	finally:
		shutil.rmtree(project, ignore_errors=True)
	os.makedirs(os.path.join(ROOT, "build", "profile"), exist_ok=True)
	with open(os.path.join(ROOT, "build", "profile", "compile_cost.json"), "w") as out:
		json.dump({"cold": cold, "names": {str(n): name for n, name in names.items()},
				"runs": [{"label": r["label"], "seconds": r["seconds"], "passes": {str(n): s for n, s in r["passes"].items()}, "counts": r["counts"]} for r in runs]}, out, indent="\t", sort_keys=True)
		out.write("\n")
	return 0


if __name__ == "__main__":
	sys.exit(main())
