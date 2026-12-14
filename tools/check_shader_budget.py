#!/usr/bin/env python3
"""The per-pixel source's size, held (the ctest entry shader_budget, Stage 242; GAME_SPEC §12.3).

The GPU's compiler writes every call out where it is made, so what a pass costs to compile, and often to run, follows
how much code it holds and at how many places each large function is called (docs/TDD_83, 136, 172, 201). This counts,
in native/game/shader/optics_pixel.glsl: its lines of code (not blank, not a comment alone), its functions, its
per-thread globals, the places each large function is called from, and each entry's lines with every call written out
where it is made (what the device is given to compile); and fails where one is over its number in
tools/shader_budget.json. A stage that adds to the source raises the number there, in the open; one that takes away
lowers it (--write).

(Stage 465) What is counted is the source as the game's passes hold it: the blocks of a study's limits on a ray (STUDY:
each there only where its name is defined, by the host from the environment for a timing or a look, docs/TDD_465) are
left out, their #else kept; the blocks of the limits the game is drawn with (TAKEN: the host defines each always) are
counted, their #else (the picture with no limit, the CPU's frames') left out.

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
# (Stage 465) a study's limits on a ray: defined only where a study asks (LAB_TRACE_TURNS, LAB_BENT_MOST,
# LAB_MEMBERS_BENT, LAB_LEGS, LAB_NODES), and whether a pixel whose rays go one way asks for corrections (LAB_ONE_WAY)
STUDY = ["OPTICS_BENT_MOST_ASKED", "OPTICS_MEMBERS_ASKED"]
# (Stage 465, the user's choice) the limits the game's passes are compiled with (the host defines each always): their
# blocks are the source the game holds, their #else's the CPU's frames' alone (the picture with no limit), not counted
TAKEN = ["OPTICS_TRACE_TURNS_ASKED", "OPTICS_LEGS_ASKED", "OPTICS_NODES_ASKED", "OPTICS_ONE_WAY_ASKED"]
DEFINED = re.compile(r"^[A-Za-z_][A-Za-z_0-9]*(?:\[[0-9]*\])? +([A-Za-z_][A-Za-z_0-9]*)\(([^;]*)\) *\{ *$")


def held(text):
	"""The source with none of STUDY defined and each of TAKEN: a study's block's lines blank (its #else's kept), a taken
	limit's kept (its #else's blank), every other line as it is and where it was. A condition of the preprocessor that
	names one of them names nothing else."""
	out, stack = [], [] # (a block: whether it is a study's, whether its lines are held now)
	for line in text.split("\n"):
		m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", line)
		if m:
			kind, rest = m.group(1), m.group(2)
			if kind in ("ifdef", "ifndef", "if"):
				taken = any(name in rest for name in TAKEN)
				study = taken or any(name in rest for name in STUDY)
				stack.append([study, (kind == "ifndef") != taken if study else True])
				if study:
					out.append("")
					continue
			elif stack and stack[-1][0] and kind in ("else", "elif"):
				stack[-1][1] = not stack[-1][1]
				out.append("")
				continue
			elif kind == "endif" and stack and stack.pop()[0]:
				out.append("")
				continue
		out.append(line if all(on for study, on in stack if study) else "")
	return "\n".join(out)


def counted(text):
	text = held(text)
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
		# (Stage 465) a study's block is not the game's: its lines are not counted, its #else's are
		studied, _ = counted(text + "\n#ifdef OPTICS_MEMBERS_ASKED\nfloat one_more(float x) {\n\treturn ray_met(vec2(x, x), 550.0, true).x;\n}\n#endif\n")
		assert studied == now, "a study's block is not counted"
		other, _ = counted(text + "\n#ifdef OPTICS_BENT_MOST_ASKED\n#else\nfloat one_more(float x) {\n\treturn x;\n}\n#endif\n")
		assert other["functions"] == now["functions"] + 1, "a study's #else is the game's"
		# a limit the game is drawn with: its block is the game's, its #else (the picture with no limit) is not
		taken, _ = counted(text + "\n#ifdef OPTICS_LEGS_ASKED\nfloat one_more(float x) {\n\treturn x;\n}\n#else\nfloat another(float x) {\n\treturn x;\n}\nfloat a_third(float x) {\n\treturn x;\n}\n#endif\n")
		assert taken["functions"] == now["functions"] + 1, "a taken limit's block is counted, its #else is not"
		assert held("a\n#if defined(OPTICS_BENT_MOST_ASKED) || defined(OPTICS_MEMBERS_ASKED)\nb\n#ifdef OPTICS_MEMBERS_ASKED\nc\n#endif\n#else\nd\n#endif\n#ifdef OTHER\ne\n#endif") == "a\n\n\n\n\n\n\nd\n\n#ifdef OTHER\ne\n#endif"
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
