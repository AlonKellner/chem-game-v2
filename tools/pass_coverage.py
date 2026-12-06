#!/usr/bin/env python3
"""What of the per-pixel source the study's plays run (Stage 252, docs/WORKFLOW.md "The pass's digest").

`make pass-ab` holds a change of the source to the plays `chem_tool study pass` steps: a line of the source no play
runs is a line a change is not held on. This plays each play through the coverage tree's build of the tool
(native/build-cov, clang's source-based coverage: `make pass-coverage` builds it) and reads, line by line of
native/game/shader/optics_pixel.glsl, whether the CPU's builds of the source hold it and whether a play ran it:

  - the source's lines held and run, and what each play adds to the plays before it;
  - the functions reached from the frames' entries (a pixel's step, a corner's, a sensor's display) that no play
    runs at all: what `make pass-ab` is blind to;
  - the functions run in part, the least run first;
  - with --try, what each further play of data/plays would add: how a play is chosen for the study.

  pass_coverage.py --tool native/build-cov/chem_tool [--try data/plays/a.json,data/plays/b.json] [--top N]
  pass_coverage.py --self-test

The plays are run on one thread: with several, the coverage's counters race and lines show as run that were not.
A line is run where either arithmetic (double, single) ran it. A line the CPU's builds do not hold (the GPU's own
branches of the preprocessor) is not counted: no CPU play can run it. Tables are left in build/coverage/.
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

ENTRIES = ["step_pixel", "corner_step", "relay_step"]  # what the frames call: a pixel's step, a corner's, a sensor's display
SHOWN = re.compile(r"^\s*(\d+)\|\s*([0-9.]+[kMGTE]?[0-9+]*)?\|")


def functions_of(text):
	"""{name: (first line, last line)}, lines from 1, and {name: the functions it calls}"""
	text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
	code = [line.split("//", 1)[0].rstrip() for line in text.split("\n")]
	spans, name, start = {}, None, 0
	for i, line in enumerate(code, 1):
		m = budget.DEFINED.match(line)
		if name is None and m and m.group(1) not in ("if", "for", "while", "switch"):
			name, start = m.group(1), i
		elif name is not None and line == "}":
			spans[name] = (start, i)
			name = None
	word = re.compile(r"(?<![A-Za-z_0-9])([A-Za-z_][A-Za-z_0-9]*)\(")
	calls = {n: {c for line in code[a:b - 1] for c in word.findall(line) if c in spans and c != n} for n, (a, b) in spans.items()}
	return spans, calls


def reached(calls, entries):
	seen, todo = set(), [e for e in entries if e in calls]
	while todo:
		n = todo.pop()
		if n not in seen:
			seen.add(n)
			todo.extend(calls[n])
	return seen


def lines_of(shown):
	"""{line: True where run, False where held and not run}, from `llvm-cov show`'s text of the one file"""
	out = {}
	for line in shown.split("\n"):
		m = SHOWN.match(line)
		if m and m.group(2) is not None:
			n = int(m.group(1))
			out[n] = out.get(n, False) or m.group(2) not in ("0", "0.0")
	return out


def table(spans, calls, plays):
	"""plays: [(name, {line: run})] in order. What the plays together run, what each adds, each function's lines."""
	held, run, adds = set(), set(), []
	for name, lines in plays:
		held |= set(lines)
		now = {n for n, r in lines.items() if r}
		adds.append((name, len(now - run), sorted(f for f, (a, b) in spans.items() if any(a <= n <= b for n in now) and not any(a <= n <= b for n in run))))
		run |= now
	inside = reached(calls, ENTRIES)
	functions = {}
	for f, (a, b) in spans.items():
		h = sum(1 for n in held if a <= n <= b)
		r = sum(1 for n in run if a <= n <= b)
		functions[f] = {"held": h, "run": r, "frames": f in inside}
	frames = [sum(v[k] for v in functions.values() if v["frames"]) for k in ("held", "run")]
	return {"held": len(held), "run": len(run), "frames_held": frames[0], "frames_run": frames[1], "adds": adds, "functions": functions}


def printed(t, top):
	out = ["pass_coverage: the source's lines the CPU's builds hold: %d; run by the plays: %d (%.1f%%)" % (t["held"], t["run"], 100.0 * t["run"] / max(t["held"], 1))]
	out.append("of them, in the functions the frames' entries reach: %d held, %d run (%.1f%%)" % (t["frames_held"], t["frames_run"], 100.0 * t["frames_run"] / max(t["frames_held"], 1)))
	out.append("each play, after those before it: " + ", ".join("%s +%d" % (n, k) for n, k, f in t["adds"]))
	fs = t["functions"]
	blind = sorted(f for f, v in fs.items() if v["frames"] and v["held"] and not v["run"])
	out.append("reached from the frames' entries and run by no play (%d): %s" % (len(blind), ", ".join(blind) or "none"))
	apart = sorted(f for f, v in fs.items() if not v["frames"] and v["held"] and not v["run"])
	out.append("not reached from the frames' entries, and not run (%d: other passes', or the CPU's alone): %s" % (len(apart), ", ".join(apart) or "none"))
	gone = sorted(f for f, v in fs.items() if not v["held"])
	out.append("not held by the CPU's builds (%d): %s" % (len(gone), ", ".join(gone) or "none"))
	part = sorted(((v["held"] - v["run"], f, v) for f, v in fs.items() if v["frames"] and 0 < v["run"] < v["held"]), reverse=True)
	out.append("run in part, the most lines not run first (%d functions, %d lines):" % (len(part), sum(k for k, f, v in part)))
	for k, f, v in part[:top]:
		out.append("  %-24s %4d of %4d lines not run" % (f, k, v["held"]))
	return out


def self_test():
	source = "\n".join([
		"float leaf(float x) {",          # 1
		"	return x;",                     # 2
		"}",                              # 3
		"float rare(float x) {",          # 4
		"	return leaf(x);",               # 5
		"}",                              # 6
		"float step_pixel(float x) {",    # 7
		"	if (x > 0.0) {",                # 8
		"		return rare(x);",              # 9
		"	}",                             # 10
		"	return leaf(x);",               # 11
		"}",                              # 12
		"float truth(float x) {",         # 13
		"	return x;",                     # 14
		"}",                              # 15
		"#ifdef GPU_ONLY",                # 16
		"float gpu(float x) {",           # 17
		"	return x;",                     # 18
		"}",                              # 19
		"#endif",                         # 20
	])
	spans, calls = functions_of(source)
	assert spans["step_pixel"] == (7, 12) and calls["step_pixel"] == {"rare", "leaf"} and calls["leaf"] == set(), (spans, calls)
	assert reached(calls, ENTRIES) == {"step_pixel", "rare", "leaf"}
	first = lines_of("    1|  1.20k|float leaf(float x) {\n    2|  1.20k|\treturn x;\n    3|  1.20k|}\n    4|      0|float rare(float x) {\n    5|      0|\treturn leaf(x);\n    6|      0|}\n"
			"    7|    600|float step_pixel(float x) {\n    8|    600|\tif (x > 0.0) {\n    9|      0|\t\treturn rare(x);\n   10|      0|\t}\n   11|    600|\treturn leaf(x);\n   12|    600|}\n"
			"   13|      0|float truth(float x) {\n   14|      0|\treturn x;\n   15|      0|}\n   16|       |#ifdef GPU_ONLY\n   17|       |float gpu(float x) {\n")
	assert first[1] is True and first[4] is False and 16 not in first and 17 not in first, first
	second = dict(first)
	second.update({4: True, 5: True, 6: True, 9: True})
	t = table(spans, calls, [("one", first), ("two", second)])
	assert (t["held"], t["run"]) == (15, 11), t
	assert (t["frames_held"], t["frames_run"]) == (12, 11), t
	assert t["adds"][0][:2] == ("one", 7) and t["adds"][1] == ("two", 4, ["rare"]), t["adds"]
	assert t["functions"]["truth"] == {"held": 3, "run": 0, "frames": False} and t["functions"]["gpu"]["held"] == 0
	lines = printed(table(spans, calls, [("one", first)]), 5)
	assert any("run by no play (1): rare" in l for l in lines), lines
	assert any("not run (1: other passes'" in l and "truth" in l for l in lines), lines
	assert any("not held by the CPU's builds (1): gpu" in l for l in lines), lines
	assert any("step_pixel" in l and "2 of    6 lines not run" in l for l in lines), lines
	assert any("run by no play (0): none" in l for l in printed(t, 5))
	real, real_calls = functions_of(open(budget.SOURCE).read())
	assert len(real) > 200 and "ray_met" in reached(real_calls, ENTRIES)
	print("pass_coverage: self-test ok")
	return 0


def main():
	if "--self-test" in sys.argv:
		return self_test()
	ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	ap.add_argument("--tool", required=True)
	ap.add_argument("--try", dest="more", default="")
	ap.add_argument("--top", type=int, default=30)
	asked = ap.parse_args()
	if not os.path.exists(asked.tool):
		print("pass_coverage: --tool: the coverage tree's chem_tool (make pass-coverage builds it)", file=sys.stderr)
		return 2
	# the study's own plays, as the tool names them
	said = subprocess.run([asked.tool, "study", "pass", "--help"], env=dict(os.environ, LLVM_PROFILE_FILE=os.devnull), capture_output=True, text=True).stderr  # (no profile of the asking)
	m = re.search(r"the plays:(.*)", said)
	if not m:
		print("pass_coverage: the tool names no plays:\n%s" % said[-500:], file=sys.stderr)
		return 2
	runs = [(name, ["--only", name]) for name in m.group(1).split()]
	tried = [p for p in asked.more.split(",") if p]
	runs += [("+" + os.path.basename(p).split(".")[0], ["--play", p]) for p in tried]
	out = os.path.join(ROOT, "build", "coverage")
	os.makedirs(out, exist_ok=True)
	# One thread. The coverage's counters are not atomic, and a branch's count is often another's less a third's: with
	# threads counting at once a difference of two counts comes out above nothing for a branch never taken, so lines
	# show as run that were not (the layers play: 3,744 lines on six threads, 3,630 on one, the same digests and rays
	# on both), and two threaded runs differ by a few lines.
	slots = [sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "run", "--slots", "1", "--kind", "test"]
	plays = []
	for name, argv in runs:
		raw, data = os.path.join(out, name + ".profraw"), os.path.join(out, name + ".profdata")
		for f in (raw, data):
			if os.path.exists(f):
				os.remove(f)
		ran = subprocess.run(slots + ["--name", "pass coverage %s" % name, "--", asked.tool, "study", "pass"] + argv, env=dict(os.environ, LLVM_PROFILE_FILE=raw, LAB_THREADS="1"), capture_output=True, text=True, cwd=ROOT)
		if ran.returncode != 0 or not os.path.exists(raw):
			print("pass_coverage: %s: the play failed (%d)\n%s" % (name, ran.returncode, ran.stderr[-1500:]), file=sys.stderr)
			return 2
		subprocess.run(["xcrun", "llvm-profdata", "merge", "-sparse", "-o", data, raw], check=True)
		os.remove(raw)
		shown = subprocess.run(["xcrun", "llvm-cov", "show", asked.tool, "-instr-profile=" + data, "-show-instantiations=false", budget.SOURCE], capture_output=True, text=True)
		lines = lines_of(shown.stdout)
		if not lines:
			print("pass_coverage: %s: the coverage names no line of the source\n%s" % (name, shown.stderr[-1500:]), file=sys.stderr)
			return 2
		marks = len(re.findall(r"^pass ", ran.stdout, flags=re.M))
		print("%-14s %3d lines of marks; %5d lines of the source run" % (name, marks, sum(1 for r in lines.values() if r)))
		sys.stdout.flush()
		plays.append((name, lines))
	spans, calls = functions_of(open(budget.SOURCE).read())
	own = [(n, l) for n, l in plays if not n.startswith("+")]
	t = table(spans, calls, own)
	print("\n".join(printed(t, asked.top)))
	json.dump(t, open(os.path.join(out, "plays.json"), "w"), indent="\t", sort_keys=True)
	if tried:
		print("further plays, each after the study's own:")
		for n, l in plays:
			if n.startswith("+"):
				with_it = table(spans, calls, own + [(n, l)])
				print("  %-14s +%d lines; functions it alone runs: %s" % (n[1:], with_it["adds"][-1][1], ", ".join(with_it["adds"][-1][2]) or "none"))
		whole = table(spans, calls, plays)
		print("with all of them:")
		print("\n".join(printed(whole, asked.top)))
		json.dump(whole, open(os.path.join(out, "plays_tried.json"), "w"), indent="\t", sort_keys=True)
	return 0


if __name__ == "__main__":
	sys.exit(main())
