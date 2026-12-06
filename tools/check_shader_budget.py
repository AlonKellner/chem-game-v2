#!/usr/bin/env python3
"""The per-pixel source's size, held (the ctest entry shader_budget, Stage 242; GAME_SPEC §12.3).

The GPU's compiler writes every call out where it is made, so what a pass costs to compile, and often to run, follows
how much code it holds and at how many places each large function is called (docs/TDD_83, 136, 172, 201). This counts,
in native/game/shader/optics_pixel.glsl: its lines of code (not blank, not a comment alone), its functions, its
per-thread globals, the places each large function is called from, and each entry's lines with every call written out
where it is made (what the device is given to compile); and fails where one is over its number in
tools/shader_budget.json. A stage that adds to the source raises the number there, in the open; one that takes away
lowers it (--write).

  check_shader_budget.py              # check the repository's source
  check_shader_budget.py --print      # what it counts now, beside the budget
  check_shader_budget.py --write      # the budget set to what is counted now
  check_shader_budget.py --table [ENTRY]   # under an entry (step_pixel), each function's copies and their lines
  check_shader_budget.py --self-test  # prove it fires on a grown copy
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "native", "game", "shader", "optics_pixel.glsl")
BUDGET = os.path.join(ROOT, "tools", "shader_budget.json")
# the functions whose bodies are large, or are written out at many places: each call is a copy of all it calls
LARGE = ["ray_met", "trace_group", "trace_one", "trace_body", "beam_trace", "beam_means", "beam_read", "beam_fan", "step_pixel", "path_of", "layer_at", "liquid_at",
		"inside_medium", "wall_at", "wall_mean", "path_along", "tube_along", "torus_meet", "stream_meet", "bubbles_at", "patch_within", "shade_layer", "slot_does", "body_does"]
# what a pass's main calls for a pixel, a corner and a sensor's display
ENTRIES = ["step_pixel", "corner_step", "relay_step"]
DEFINED = re.compile(r"^[A-Za-z_][A-Za-z_0-9]*(?:\[[0-9]*\])? +([A-Za-z_][A-Za-z_0-9]*)\(([^;]*)\) *\{ *$")


def counted(text):
	text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
	code = [line.split("//", 1)[0].rstrip() for line in text.split("\n")]
	out = {"code_lines": sum(1 for line in code if line.strip()), "functions": 0, "thread_globals": 0}
	defined = set()
	bare = [] # a per-thread global with no initialiser: garbage on the GPU, zero on the CPU
	counted.bare = bare
	for line in code:
		m = DEFINED.match(line)
		if m and m.group(1) not in ("if", "for", "while", "switch"):
			out["functions"] += 1
			defined.add(m.group(1))
		if line.startswith("OPTICS_THREAD "):
			out["thread_globals"] += 1
			if not re.match(r"OPTICS_THREAD [A-Za-z_0-9]+ [A-Za-z_][A-Za-z_0-9]* = [^;]+;$", line):
				bare.append(line)
	for name in LARGE:
		calls = sum(len(re.findall(r"(?<![A-Za-z_0-9])%s\(" % name, line)) for line in code)
		# (its definition is not a call; one the source has not is counted as none, and said)
		out["calls:" + name] = calls - (1 if name in defined else 0)
	# Each entry's lines with every call written out where it is made, as the GPU's compiler writes them (every branch
	# of the preprocessor counted: the most a pass could hold). A function's: its own lines and, for each call in
	# them, the callee's.
	bodies, name, body = {}, None, []
	for line in code:
		m = DEFINED.match(line)
		if name is None and m and m.group(1) in defined:
			name, body = m.group(1), []
		elif name is not None and line == "}":
			bodies[name] = body
			name = None
		elif name is not None and line.strip():
			body.append(line)
	word = re.compile(r"(?<![A-Za-z_0-9])([A-Za-z_][A-Za-z_0-9]*)\(")
	calls_of = {n: [c for line in b for c in word.findall(line) if c in bodies and c != n] for n, b in bodies.items()}
	sizes = {}

	def size(n, above=()):
		if n in sizes:
			return sizes[n]
		if n in above: # (the shading language has no recursion; a cycle here would be a misreading)
			return 0
		sizes[n] = len(bodies[n]) + sum(size(c, above + (n,)) for c in calls_of[n])
		return sizes[n]

	for entry in ENTRIES:
		out["written_out:" + entry] = size(entry) if entry in bodies else 0

	# (--table) how many times each function is written out under an entry, and the lines that comes to
	def table(entry):
		copies = {}

		def walk(n, times):
			copies[n] = copies.get(n, 0) + times
			seen = {}
			for c in calls_of[n]:
				seen[c] = seen.get(c, 0) + 1
			for c, k in seen.items():
				walk(c, times * k)

		walk(entry, 1)
		return sorted(((copies[n] * len(bodies[n]), copies[n], len(bodies[n]), n) for n in copies), reverse=True)

	counted.table = table
	return out, sorted(n for n in LARGE + ENTRIES if n not in defined)


def failures(now, budget):
	found = []
	for key in sorted(set(now) | set(budget)):
		if key not in budget:
			found.append("%s is counted (%d) and has no number in tools/shader_budget.json" % (key, now[key]))
		elif key not in now:
			found.append("%s is in tools/shader_budget.json and is not counted" % key)
		elif now[key] > budget[key]:
			found.append("%s: %d, over its %d (a stage that adds it says so: tools/shader_budget.json)" % (key, now[key], budget[key]))
	return found


def main():
	text = open(SOURCE).read()
	if "--self-test" in sys.argv:
		now, missing = counted(text)
		assert not missing, missing
		assert now["code_lines"] > 1000 and now["functions"] > 100 and now["calls:ray_met"] >= 1, now
		assert failures(now, dict(now)) == []
		grown, _ = counted(text + "\nfloat one_more(float x) {\n\treturn ray_met(vec2(x, x), 550.0, true).x; // a call more\n}\n")
		fired = failures(grown, dict(now))
		# (Stage 221: its beam read at one call site, some 44 times the source; 160 before)
		assert now["written_out:step_pixel"] > 20 * now["code_lines"], "the pixel's step written out is many times the source"
		assert any(f.startswith("calls:ray_met") for f in fired) and any(f.startswith("code_lines") for f in fired) and any(f.startswith("functions") for f in fired), fired
		commented, _ = counted(text + "\n// a comment alone\n\n/* and\n another */\n")
		assert commented == now, "a comment or a blank line is no code"
		counted(text + "\nOPTICS_THREAD int left_bare;\n")
		assert counted.bare == ["OPTICS_THREAD int left_bare;"], counted.bare
		counted(text)
		assert counted.bare == []
		less = dict(now)
		del less["functions"]
		assert any("has no number" in f for f in failures(now, less))
		print("shader_budget: self-test ok (%d lines of code, %d functions)" % (now["code_lines"], now["functions"]))
		return 0
	now, missing = counted(text)
	if "--write" in sys.argv:
		with open(BUDGET, "w") as out:
			json.dump(now, out, indent="\t", sort_keys=True)
			out.write("\n")
		print("shader_budget: written (%d lines of code, %d functions)" % (now["code_lines"], now["functions"]))
		return 0
	if "--table" in sys.argv:
		at = sys.argv.index("--table")
		entry = sys.argv[at + 1] if at + 1 < len(sys.argv) else "step_pixel"
		print("%s written out: %d lines; each function's copies, its own lines, and what they come to" % (entry, now.get("written_out:" + entry, 0)))
		for lines, copies, own, name in counted.table(entry)[:30]:
			print("  %-18s %6d copies x %4d lines = %8d" % (name, copies, own, lines))
		return 0
	budget = json.load(open(BUDGET))
	if "--print" in sys.argv:
		for key in sorted(now):
			print("%-22s %6d  (budget %s)" % (key, now[key], budget.get(key, "-")))
	found = failures(now, budget) + ["the source has no function `%s` (tools/check_shader_budget.py: LARGE)" % n for n in missing]
	found += ["`%s` has no initialiser: garbage on the GPU, zero on the CPU" % line for line in counted.bare]
	for f in found:
		print("shader_budget: " + f)
	under = [k for k in now if k in budget and now[k] < budget[k]]
	if under and not found:
		print("shader_budget: under its budget in %d counts (check_shader_budget.py --write lowers them)" % len(under))
	return 1 if found else 0


if __name__ == "__main__":
	sys.exit(main())
