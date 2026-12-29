#!/usr/bin/env python3
"""Every pass of the optical shader compiled off the GPU, and what each holds (Stage 259; GAME_SPEC §12.3).

The Godot host gives its device one source a pass: a head, the pass's defines, the per-pixel source
(native/game/shader/optics_pixel.glsl) and a tail with the pass's main (native/hosts/godot/optics_compute.cpp). Until
this stage a fault only the shading language's compiler sees showed in a window alone. This assembles each pass's
source as the host does (it reads the host's file: the three texts, the passes, each pass's defines), compiles it with
glslang, and reads the SPIR-V: the functions the pass holds (the compiler leaves out those no call names), their
instructions, and its main's instructions with every call written out where it is made. That last is counted as the
device's compiler meets it: after constants are carried through the locals (SPIRV-Tools' spirv-opt, no inlining) and
over what can then be reached; a pass's cold compile on the device follows it (docs/TDD_259). tools/pass_budget.json
holds each pass's two counts, and a pass may be SLACK over them (Stage 279: on every machine alike; held to the
instruction on the record's own tools alone, a few instructions more passed the runners, whose tools are others, and
then failed every gate on the machine that has the record's): a stage that adds more to a pass raises them there
(--write), and the entry's line says where the counts are no longer the record's.

  pass_compile.py                    # compile every pass; check the counts against the budget (ctest shader_compiles)
  pass_compile.py --print            # each pass: its SPIR-V's bytes, functions, instructions, written out
  pass_compile.py --table [PASS]     # under a pass's main, each function's copies and what they come to (BEAMS_GROUPS;
                                     # --with: ordered by a function with all it calls; --top N)
  pass_compile.py --callers F        # in each pass that reaches F: who calls it, in how many copies, how often in each
  pass_compile.py --write            # the budget set to what is counted now
  pass_compile.py --recorded         # exit 1 where the counts are not the record's to the instruction (77: other tools than the record's)
  pass_compile.py --dump DIR         # each pass's source and SPIR-V left in DIR (pass<N>.comp, .spv, .folded.spv)
  pass_compile.py --against DIR      # each pass's source the same text as the host wrote (LAB_DUMP_SOURCE=DIR, on a GPU)
  pass_compile.py --define NAME[=V]  # a define more in every pass (what a piece of the source costs: not checked)
  pass_compile.py --stub F[,G...]    # the named functions returning at once: each pass without them (not checked)
  pass_compile.py --glslang PATH     # the compiler (default: glslang or glslangValidator on the PATH)
  pass_compile.py --self-test        # the readers on made-up texts and SPIR-V, and on the repository's host file

With no glslang or no spirv-opt: 77 (ctest: skipped) on a person's machine, a failure on a Linux runner (GITHUB_ACTIONS,
RUNNER_OS: the gates' runners, whose setup installs them; Stage 272: a macOS runner, the smoke's alone, has neither).
"""
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOST = os.path.join(ROOT, "native", "hosts", "godot", "optics_compute.cpp")
HOST_HEADER = os.path.join(ROOT, "native", "hosts", "godot", "optics_compute.hpp")
SOURCE = os.path.join(ROOT, "native", "game", "shader", "optics_pixel.glsl")
BUDGET = os.path.join(ROOT, "tools", "pass_budget.json")
TEXTS = ["WRAPPER_HEAD", "TRACE_HEAD", "WRAPPER_TAIL"]
# how far over the budget a pass may be: other versions of the tools than the budget's write a little more or less
# for the same source, and what lands is decided on runners that have other versions
SLACK = 0.02
SKIPPED = 77


class Misread(Exception):
	"""The host's file is not as this tool reads it: the tool is to be taught, not the pass guessed."""


def host_of(cpp, hpp):
	"""What the host assembles a pass's source from: the texts, the passes by number, each pass's defines, the groups."""
	texts = {}
	for name in TEXTS:
		m = re.search(r"const char \*const %s = R\"\((.*?)\)\";" % name, cpp, re.S)
		if m is None:
			raise Misread("no text %s in the host's file" % name)
		texts[name] = (m.group(1), cpp[:m.start(1)].count("\n") + 1)
	m = re.search(r"enum Pass : int \{([^}]*)\}", hpp)
	if m is None:
		raise Misread("no `enum Pass : int` in the host's header")
	passes, count = {}, None
	for part in m.group(1).split(","):
		p = re.match(r"\s*([A-Z_]+)\s*=\s*([0-9]+)\s*$", part)
		if p is None:
			raise Misread("a pass not read in the host's enum: `%s`" % part.strip())
		if p.group(1) == "PASSES":
			count = int(p.group(2))
		else:
			passes[p.group(1)] = int(p.group(2))
	if count != len(passes) or sorted(passes.values()) != list(range(len(passes))):
		raise Misread("the host's passes are not 0 to PASSES - 1: %s, PASSES %s" % (passes, count))
	m = re.search(r"GROUP_X = ([0-9]+), GROUP_Y = ([0-9]+)", hpp)
	if m is None:
		raise Misread("no GROUP_X, GROUP_Y in the host's header")
	group = (int(m.group(1)), int(m.group(2)))
	# the one statement that assembles a pass's source
	m = re.search(r"->set_stage_source\(RenderingDevice::SHADER_STAGE_COMPUTE,(.*?)godot::String\(\)\);\n", cpp, re.S)
	if m is None:
		raise Misread("no set_stage_source statement in the host's file")
	made = re.sub(r"//[^\n]*", "", m.group(1))
	literal = r"\"((?:[^\"\\]|\\.)*)\""
	# a define a person asks for by the environment (LAB_...): none of them in a pass as the game compiles it, but one
	# with a value when not asked
	asked = []
	for a in re.finditer(r"\(std::getenv\(\"(LAB_[A-Z_]+)\"\) != nullptr \? godot::String\(%s\)[^\n]*: godot::String\(\)\) \+" % literal, made):
		asked.append(a.group(0))
	always = []
	for a in re.finditer(r"godot::String\(%s\) \+ godot::String\(std::getenv\(\"(LAB_[A-Z_]+)\"\) != nullptr \? std::getenv\(\"\2\"\) : %s\) \+ godot::String\(\"\\n\"\) \+" % (literal, literal), made):
		always.append(a.group(1) + a.group(3) + "\n")
		asked.append(a.group(0))
	rest = made
	for a in asked:
		rest = rest.replace(a, "")
	# (Stage 484) and the one piece every pass has as it is: the limits on a ray read from the frame's parameters, a
	# literal that begins `#define OPTICS_LIMITS_LIVE`
	for a in re.finditer(r"godot::String\(\"(#define OPTICS_LIMITS_LIVE\\n(?:[^\"\\]|\\.)*)\"\) \+", rest):
		always.append(a.group(1).replace("\\n", "\n"))
		rest = rest.replace(a.group(0), "", 1)
	defines, other = {}, None
	chain = re.search(r"godot::String\(((?:\s*:?\s*pass == [A-Z_]+\s*\? %s)+)\s*: %s\) \+" % (literal, literal), rest)
	if chain is None:
		raise Misread("the passes' defines are not a chain of `pass == NAME ? \"...\"` in the host's statement")
	for a in re.finditer(r"pass == ([A-Z_]+)\s*\? %s" % literal, chain.group(1)):
		if a.group(1) not in passes:
			raise Misread("the host's statement gives defines to %s, which its enum has not" % a.group(1))
		if a.group(1) in defines:
			raise Misread("the host's statement gives %s its defines twice" % a.group(1))
		defines[a.group(1)] = a.group(2).replace("\\n", "\n")
	other = chain.group(chain.lastindex).replace("\\n", "\n")
	rest = rest.replace(chain.group(0), "")
	sizes = re.search(r"\"#define OPTICS_GROUP_X \" \+ godot::String::num_int64\(pass == METER \? ([0-9]+) : pass == EXPOSE \? ([0-9]+) : GROUP_X\) \+ \"\\n#define OPTICS_GROUP_Y \" \+\s*"
			r"godot::String::num_int64\(pass == METER \? ([0-9]+) : pass == EXPOSE \? ([0-9]+) : GROUP_Y\) \+ \"\\n\" \+ pixel_source \+ godot::String\(WRAPPER_TAIL\) \+", rest)
	if sizes is None:
		raise Misread("the groups' defines, the per-pixel source and the tail are not as read in the host's statement")
	rest = rest.replace(sizes.group(0), "")
	head = re.search(r"godot::String\(WRAPPER_HEAD\) \+ godot::String\(TRACE_HEAD\) \+", rest)
	if head is None:
		raise Misread("the host's statement does not begin with the head and the tracer's head")
	rest = rest.replace(head.group(0), "")
	# whatever is left is a piece of a pass's source this tool has not read
	if rest.strip():
		raise Misread("the host's statement has a piece this tool does not read: `%s`" % " ".join(rest.split())[:200])
	groups = {name: group for name in passes}
	groups["METER"] = (int(sizes.group(1)), int(sizes.group(3)))
	groups["EXPOSE"] = (int(sizes.group(2)), int(sizes.group(4)))
	return {"texts": texts, "passes": passes, "defines": defines, "other": other, "always": always, "groups": groups}


DEFINITION = re.compile(r"^([A-Za-z_][A-Za-z_0-9]*(?:\[[0-9]*\])?) +([A-Za-z_][A-Za-z_0-9]*)\(([^;]*)\) *\{ *$")


def stubbed(pixel, names):
	"""The per-pixel source with each named function returning at once (what it returns is not set): what a pass holds,
	and what its device takes to compile, without the function and all only it calls. For measuring alone: the picture
	is not the game's. glslang takes the constant's branch and leaves the body in a block nothing leads to."""
	out, found = [], set()
	for line in pixel.split("\n"):
		out.append(line)
		m = DEFINITION.match(line)
		if m and m.group(2) in names:
			found.add(m.group(2))
			out.append("\tif (true) { return; }" if m.group(1) == "void" else "\tif (true) { %s stub_; return stub_; }" % m.group(1))
	missing = sorted(set(names) - found)
	if missing:
		raise Misread("the per-pixel source defines no function %s" % ", ".join(missing))
	return "\n".join(out)


def source_of(host, name, pixel, more=()):
	"""A pass's source as the host gives it to its device, and where each part's lines begin: (first line, file, its line)."""
	parts = [(host["texts"]["WRAPPER_HEAD"][0], "optics_compute.cpp", host["texts"]["WRAPPER_HEAD"][1]),
			(host["texts"]["TRACE_HEAD"][0], "optics_compute.cpp", host["texts"]["TRACE_HEAD"][1]),
			("".join(host["always"]) + "".join("#define %s\n" % d.replace("=", " ", 1) for d in more)
				+ host["defines"].get(name, host["other"]) + "#define OPTICS_GROUP_X %d\n#define OPTICS_GROUP_Y %d\n" % host["groups"][name], "the pass's defines", 1),
			(pixel, "optics_pixel.glsl", 1),
			(host["texts"]["WRAPPER_TAIL"][0], "optics_compute.cpp", host["texts"]["WRAPPER_TAIL"][1])]
	text, places = "", []
	for part, where, line in parts:
		places.append((text.count("\n") + 1, where, line))
		text += part
	return text, places


def placed(message, places):
	"""A compiler's message with its line said in the file a person edits."""
	def said(m):
		line = int(m.group(1))
		at = [p for p in places if p[0] <= line][-1]
		return "%s (%s:%d)" % (m.group(0), at[1], at[2] + line - at[0])
	return re.sub(r"(?<=:)([0-9]+)(?=: )", said, message)


def spirv_of(data):
	"""A SPIR-V module's functions: each one's name, all its instructions, and over the blocks it can reach from its
	first (a branch on a constant taken the one way; what follows a return left out) its instructions and the
	functions it calls; and the entry's id. glslang folds a constant condition and leaves what follows a return in a
	block nothing leads to: a pass compiled with a constant that returns early holds much its device never compiles."""
	if len(data) < 20 or len(data) % 4 != 0:
		raise ValueError("not SPIR-V: %d bytes" % len(data))
	words = struct.unpack("<%dI" % (len(data) // 4), data)
	if words[0] != 0x07230203:
		raise ValueError("not SPIR-V: its first word is %#x" % words[0])
	names, constants, bodies, entry = {}, {}, {}, None
	i, now, block = 5, None, None
	while i < len(words):
		op, n = words[i] & 0xFFFF, words[i] >> 16
		if n == 0:
			raise ValueError("SPIR-V with an instruction of no words at %d" % i)
		if op == 5: # OpName
			names[words[i + 1]] = b"".join(struct.pack("<I", w) for w in words[i + 2:i + n]).split(b"\0")[0].decode()
		elif op in (41, 42): # OpConstantTrue, OpConstantFalse
			constants[words[i + 2]] = op == 41
		elif op == 15 and entry is None: # OpEntryPoint
			entry = words[i + 2]
		elif op == 54: # OpFunction
			now, block = words[i + 2], None
			bodies[now] = {"all": 0, "first": None, "blocks": {}}
		elif op == 56: # OpFunctionEnd
			now = None
		elif now is not None:
			bodies[now]["all"] += 1
			if op == 248: # OpLabel
				block = words[i + 1]
				bodies[now]["blocks"][block] = {"own": 1, "calls": [], "next": []}
				if bodies[now]["first"] is None:
					bodies[now]["first"] = block
			elif block is not None:
				b = bodies[now]["blocks"][block]
				b["own"] += 1
				if op == 57: # OpFunctionCall
					b["calls"].append(words[i + 3])
				elif op == 249: # OpBranch
					b["next"] = [words[i + 1]]
				elif op == 250: # OpBranchConditional
					known = constants.get(words[i + 1])
					b["next"] = [words[i + 2], words[i + 3]] if known is None else [words[i + 2 if known else i + 3]]
				elif op == 251: # OpSwitch
					b["next"] = [words[i + 2]] + [words[k] for k in range(i + 4, i + n, 2)]
		i += n
	if entry not in bodies:
		raise ValueError("SPIR-V with no entry point's function")
	functions = {}
	for f, body in bodies.items():
		seen, ahead = set(), [body["first"]] if body["first"] is not None else []
		while ahead:
			b = ahead.pop()
			if b not in seen and b in body["blocks"]:
				seen.add(b)
				ahead += body["blocks"][b]["next"]
		# (the parameters before the first block are the function's too)
		before = body["all"] - sum(b["own"] for b in body["blocks"].values())
		functions[f] = {"name": names.get(f, "%d" % f).split("(")[0], "all": body["all"], "own": before + sum(body["blocks"][b]["own"] for b in seen),
				"calls": [c for b in body["blocks"] if b in seen for c in body["blocks"][b]["calls"]]}
	return functions, entry


def counted(functions, entry):
	"""A pass's counts (its functions, those its main reaches, the instructions of them all, and its main's with every
	call written out where it is made, over what can be reached), and each function's row under its main: its own
	instructions in all its copies, its copies, its own instructions, its name, and its copies with all they call."""
	order, seen = [], set()

	def after(f): # (each function after all it calls; the shading language has no recursion)
		if f in seen:
			return
		seen.add(f)
		for c in functions[f]["calls"]:
			after(c)
		order.append(f)

	after(entry)
	copies = {f: 0 for f in order}
	copies[entry] = 1
	for f in reversed(order): # (a function's copies are known once every caller's are)
		for c in functions[f]["calls"]:
			copies[c] += copies[f]
	whole = {} # (a function with all it calls written out in it: its callees come before it in the order)
	for f in order:
		whole[f] = functions[f]["own"] + sum(whole[c] for c in functions[f]["calls"])
	rows = sorted(((copies[f] * functions[f]["own"], copies[f], functions[f]["own"], functions[f]["name"], copies[f] * whole[f]) for f in order), reverse=True)
	callers = {} # (a function's name: who calls it, in how many copies, how many times in each)
	for f in order:
		for c in set(functions[f]["calls"]):
			callers.setdefault(functions[c]["name"], []).append((functions[f]["name"], copies[f], functions[f]["calls"].count(c)))
	counted.callers = callers
	return {"functions": len(functions), "reached": len(order), "instructions": sum(f["all"] for f in functions.values()),
			"written_out": sum(r[0] for r in rows)}, rows


# What the device's compiler does first, by SPIRV-Tools' optimizer without its inlining: locals to values, constants
# carried through them, the branches they decide dropped. A pass that sets a local to a constant and tests it (the
# screen's pass reads no pixel by its beam) holds much its device never compiles, and is counted without it.
FOLD = ["--eliminate-local-single-block", "--eliminate-local-single-store", "--ssa-rewrite", "--ccp", "--eliminate-dead-branches"]


def tools_of(asked):
	"""The compiler and the optimizer on the PATH, and their versions as one text; what is missing."""
	found, missing = {}, []
	for tool, names, version in (("glslang", [asked] if asked else ["glslang", "glslangValidator"], r"Glslang Version: *(\S+)"), ("spirv-opt", ["spirv-opt"], r"SPIRV-Tools (v\S+)")):
		path = next((shutil.which(name) for name in names if shutil.which(name)), None)
		if path is None:
			missing.append(tool)
			continue
		said = subprocess.run([path, "--version"], capture_output=True, text=True)
		m = re.search(version, said.stdout + said.stderr)
		found[tool] = (path, m.group(1) if m else "?")
	if missing:
		return None, None, None, missing
	return found["glslang"][0], found["spirv-opt"][0], "glslang %s, spirv-opt %s" % (found["glslang"][1], found["spirv-opt"][1]), []


def compiled(glslang, text, places, path):
	"""A pass's source compiled to SPIR-V at path + .spv: the compiler's message when it does not."""
	with open(path + ".comp", "w") as out:
		out.write(text)
	run = subprocess.run([glslang, "-V", "--target-env", "vulkan1.2", "-S", "comp", "-o", path + ".spv", path + ".comp"], capture_output=True, text=True)
	if run.returncode != 0:
		lines = [line for line in (run.stdout + run.stderr).split("\n") if line.strip() and not line.endswith(".comp")]
		return placed("\n".join(lines[:12]), places)
	return None


def measured(host, pixel, glslang, opt, work, more=()):
	"""Every pass compiled in work (pass<N>.comp, .spv, .folded.spv): each one's counts, its table, its SPIR-V's bytes;
	and what did not compile. A pass's functions and instructions are its SPIR-V's as compiled; those its main reaches
	and its main written out are counted after FOLD."""
	now, tables, sizes, failed = {}, {}, {}, []
	measured.callers = {}
	for name in sorted(host["passes"], key=lambda name: host["passes"][name]):
		text, places = source_of(host, name, pixel, more)
		path = os.path.join(work, "pass%d" % host["passes"][name])
		said = compiled(glslang, text, places, path)
		if said is not None:
			failed.append("the pass %s does not compile:\n%s" % (name, said))
			continue
		data = open(path + ".spv", "rb").read()
		fold = subprocess.run([opt] + FOLD + [path + ".spv", "-o", path + ".folded.spv"], capture_output=True, text=True)
		if fold.returncode != 0:
			failed.append("spirv-opt does not take the pass %s:\n%s" % (name, "\n".join((fold.stdout + fold.stderr).split("\n")[:6])))
			continue
		sizes[name] = len(data)
		whole, _ = counted(*spirv_of(data))
		now[name], tables[name] = counted(*spirv_of(open(path + ".folded.spv", "rb").read()))
		measured.callers[name] = counted.callers
		now[name]["functions"], now[name]["instructions"] = whole["functions"], whole["instructions"]
	return now, tables, sizes, failed


def failures(now, budget):
	"""What is over its number by more than SLACK, whatever the tools."""
	found = []
	slack = SLACK
	held = budget.get("passes", {})
	for name in sorted(set(now) | set(held)):
		if name not in held:
			found.append("the pass %s has no numbers in tools/pass_budget.json (pass_compile.py --write)" % name)
		elif name not in now:
			found.append("tools/pass_budget.json has a pass %s the host has not (pass_compile.py --write)" % name)
		else:
			for key in ("instructions", "written_out"):
				if now[name][key] > held[name][key] * (1.0 + slack):
					found.append("%s's %s: %d, over its %d by more than %d %% (a stage that adds to a pass says so: tools/pass_compile.py --write)"
							% (name, key.replace("_", " "), now[name][key], held[name][key], round(100 * slack)))
	return found


def off_record(now, budget):
	"""The passes whose two counts are not BUDGET's, those of one of the two alone among them."""
	held = budget.get("passes", {})
	return sorted(n for n in {*now, *held} if any(now.get(n, {}).get(k) != held.get(n, {}).get(k) for k in ("instructions", "written_out")))


def self_test():
	# a module of three functions: main calls a twice, a calls b three times
	def instruction(op, *words):
		return [((len(words) + 1) << 16) | op] + list(words)

	def named(i, name):
		raw = name.encode() + b"\0"
		raw += b"\0" * (-len(raw) % 4)
		return instruction(5, i, *struct.unpack("<%dI" % (len(raw) // 4), raw))

	words = [0x07230203, 0x00010500, 0, 100, 0]
	words += instruction(15, 5, 1, 0x6E69616D, 0) # OpEntryPoint GLCompute %1 "main"
	words += named(1, "main(") + named(2, "a(f1;") + named(3, "b(") + instruction(42, 7, 40) # (%40: a constant false)
	# main: its first block branches on the constant false to a block that calls the fourth function, else to one that
	# calls a twice and returns; a block after the return calls the fourth too: neither call is main's
	words += (instruction(54, 9, 1, 0, 8) + instruction(248, 20) + instruction(250, 40, 24, 25) + instruction(248, 24) + instruction(57, 9, 35, 4) + instruction(249, 25)
			+ instruction(248, 25) + instruction(57, 9, 30, 2) + instruction(57, 9, 31, 2) + instruction(253) + instruction(248, 26) + instruction(57, 9, 36, 4) + instruction(253) + instruction(56))
	words += instruction(54, 9, 2, 0, 8) + instruction(248, 21) + instruction(57, 9, 32, 3) + instruction(57, 9, 33, 3) + instruction(57, 9, 34, 3) + instruction(253) + instruction(56)
	words += instruction(54, 9, 3, 0, 8) + instruction(248, 22) + instruction(253) + instruction(56)
	words += instruction(54, 9, 4, 0, 8) + instruction(248, 23) + instruction(253) + instruction(56) # (one main does not reach)
	functions, entry = spirv_of(struct.pack("<%dI" % len(words), *words))
	assert entry == 1 and sorted(f["name"] for f in functions.values()) == ["4", "a", "b", "main"], functions
	now, rows = counted(functions, entry)
	# main 6 of its own it can reach (of 12), a 5, b 2: written out 6 + 2 x 5 + 6 x 2; the fourth function is not reached
	assert now == {"functions": 4, "reached": 3, "instructions": 21, "written_out": 28}, now
	assert rows == [(12, 6, 2, "b", 12), (10, 2, 5, "a", 22), (6, 1, 6, "main", 28)], rows
	assert counted.callers == {"a": [("main", 1, 2)], "b": [("a", 2, 3)]}, counted.callers
	for bad in (b"", b"abcd" * 5, struct.pack("<6I", 0x07230203, 0, 0, 0, 0, 0)):
		try:
			spirv_of(bad)
			raise AssertionError("read as SPIR-V: %r" % bad)
		except ValueError:
			pass
	# the budget: the same, a little over (within the slack), over it, under, a pass more, a pass less
	budget = {"tools": "1", "passes": {"A": {"instructions": 100, "written_out": 1000}}}
	assert failures({"A": {"instructions": 100, "written_out": 1000}}, budget) == []
	assert failures({"A": {"instructions": 102, "written_out": 1020}}, budget) == []
	assert len(failures({"A": {"instructions": 103, "written_out": 1021}}, budget)) == 2
	assert len(failures({"A": {"instructions": 103, "written_out": 1000}}, budget)) == 1 and "over its 100 by more than 2 %" in failures({"A": {"instructions": 103, "written_out": 1000}}, budget)[0]
	assert failures({"A": {"instructions": 50, "written_out": 500}}, budget) == []
	assert "has no numbers" in failures({"A": {"instructions": 1, "written_out": 1}, "B": {"instructions": 1, "written_out": 1}}, budget)[0]
	assert "the host has not" in failures({}, budget)[0]
	assert off_record({"A": {"instructions": 100, "written_out": 1000, "bytes": 9}}, budget) == [] and off_record({"A": {"instructions": 100, "written_out": 1001}}, budget) == ["A"]
	assert off_record({"B": {"instructions": 1, "written_out": 1}}, budget) == ["A", "B"]
	# a made-up host: two passes, a define asked for, one with a value when not asked
	cpp = '''const char *const WRAPPER_HEAD = R"(#version 450
void head();
)";
const char *const TRACE_HEAD = R"(
#define NEAR 1.0
)";
const char *const WRAPPER_TAIL = R"(
void main() {}
)";
		sources_[pass]->set_stage_source(RenderingDevice::SHADER_STAGE_COMPUTE,
				godot::String(WRAPPER_HEAD) + godot::String(TRACE_HEAD) +
						// a comment with "a string" in it
						(std::getenv("LAB_COLD") != nullptr ? godot::String("#define COLD ") + godot::String(std::getenv("LAB_COLD")) + godot::String("\\n") : godot::String()) +
						godot::String("#define SPREAD ") + godot::String(std::getenv("LAB_SPREAD") != nullptr ? std::getenv("LAB_SPREAD") : "1") + godot::String("\\n") +
						(std::getenv("LAB_COUNT") != nullptr ? godot::String("#define COUNT 1\\n") : godot::String()) +
						godot::String("#define OPTICS_LIMITS_LIVE\\n#define LEGS (params.plain >> 8)\\n") +
						godot::String(pass == BEAMS ? "#define BEAM 1\\n#define APART 1\\n"
										: pass == METER	   ? "#define SCREEN 1\\n#define METER 1\\n"
														   : "#define SCREEN 1\\n") +
						"#define OPTICS_GROUP_X " + godot::String::num_int64(pass == METER ? 8 : pass == EXPOSE ? 1 : GROUP_X) + "\\n#define OPTICS_GROUP_Y " +
						godot::String::num_int64(pass == METER ? 8 : pass == EXPOSE ? 1 : GROUP_Y) + "\\n" + pixel_source + godot::String(WRAPPER_TAIL) +
						godot::String());
'''
	hpp = "enum Pass : int { SCREEN = 0, BEAMS = 1, METER = 2, PASSES = 3 };\nstatic constexpr int GROUP_X = 2, GROUP_Y = 32;\n"
	host = host_of(cpp, hpp)
	assert host["passes"] == {"SCREEN": 0, "BEAMS": 1, "METER": 2} and host["other"] == "#define SCREEN 1\n", host
	assert host["defines"] == {"BEAMS": "#define BEAM 1\n#define APART 1\n", "METER": "#define SCREEN 1\n#define METER 1\n"}, host["defines"]
	assert host["always"] == ["#define SPREAD 1\n", "#define OPTICS_LIMITS_LIVE\n#define LEGS (params.plain >> 8)\n"] and host["groups"]["METER"] == (8, 8) and host["groups"]["BEAMS"] == (2, 32), host
	text, places = source_of(host, "BEAMS", "float pixel() {\n\treturn 1.0;\n}\n", more=["MORE=3"])
	assert text == ("#version 450\nvoid head();\n\n#define NEAR 1.0\n#define SPREAD 1\n#define OPTICS_LIMITS_LIVE\n#define LEGS (params.plain >> 8)\n#define MORE 3\n#define BEAM 1\n#define APART 1\n#define OPTICS_GROUP_X 2\n#define OPTICS_GROUP_Y 32\n"
			"float pixel() {\n\treturn 1.0;\n}\n\nvoid main() {}\n"), text
	assert source_of(host, "SCREEN", "")[0].count("#define SCREEN 1\n#define OPTICS_GROUP_X 2\n") == 1
	# a message's line said where a person edits: the per-pixel source's second line; the tail's main, in the host's file
	assert placed("ERROR: x.comp:14: 'y' : undeclared", places) == "ERROR: x.comp:14 (optics_pixel.glsl:2): 'y' : undeclared", placed("ERROR: x.comp:14: 'y' : undeclared", places)
	assert "(optics_compute.cpp:8)" in placed("ERROR: x.comp:17: no", places), placed("ERROR: x.comp:17: no", places)
	source = "float pixel(float x) {\n\treturn x;\n}\nvoid put(int i) {\n}\nvec4[2] both() {\n}\n"
	assert stubbed(source, ["pixel", "put", "both"]) == ("float pixel(float x) {\n\tif (true) { float stub_; return stub_; }\n\treturn x;\n}\nvoid put(int i) {\n\tif (true) { return; }\n}\n"
			"vec4[2] both() {\n\tif (true) { vec4[2] stub_; return stub_; }\n}\n"), stubbed(source, ["pixel", "put", "both"])
	assert stubbed(source, []) == source
	try:
		stubbed(source, ["other"])
		raise AssertionError("a function the source has not, stubbed")
	except Misread:
		pass
	# what the tool does not read stops it: a piece more in the statement, a pass the enum has not, a text gone
	for change, said in ((('godot::String(pass == BEAMS', 'godot::String("#define NEW 1\\n") + godot::String(pass == BEAMS'), "does not read"),
			(("pass == METER	   ?", "pass == OTHER ?"), "enum has not"), (("WRAPPER_TAIL = R", "WRAPPER_END = R"), "no text WRAPPER_TAIL")):
		try:
			host_of(cpp.replace(*change), hpp)
			raise AssertionError("read all the same: %s" % (change,))
		except Misread as why:
			assert said in str(why), why
	for bad in (hpp.replace("PASSES = 3", "PASSES = 4"), hpp.replace("GROUP_X", "GROUP_W")):
		try:
			host_of(cpp, bad)
			raise AssertionError("read all the same")
		except Misread:
			pass
	# the repository's host: every pass's source has the head's version line first, its own defines, the per-pixel
	# source and a main
	host = host_of(open(HOST).read(), open(HOST_HEADER).read())
	pixel = open(SOURCE).read()
	assert len(host["passes"]) >= 13 and "BEAMS_GROUPS" in host["passes"] and host["groups"]["EXPOSE"] == (1, 1), host["passes"]
	for name in host["passes"]:
		text, places = source_of(host, name, pixel)
		assert text.startswith("#version 450\n") and pixel in text and "void main()" in text.split(pixel)[1], name
		assert host["defines"].get(name, host["other"]) in text.split(pixel)[0] and len(places) == 5, name
	assert "#define OPTICS_GROUPS 1\n" in host["defines"]["BEAMS_GROUPS"] and "OPTICS_GROUPS" not in host["defines"]["BEAMS"]
	print("pass_compile: self-test ok (%d passes read from the host)" % len(host["passes"]))
	return 0


def main():
	args = sys.argv[1:]
	if "--self-test" in args:
		return self_test()

	def value(flag):
		return args[args.index(flag) + 1] if flag in args and args.index(flag) + 1 < len(args) else None

	try:
		host = host_of(open(HOST).read(), open(HOST_HEADER).read())
	except Misread as why:
		print("pass_compile: %s (tools/pass_compile.py reads native/hosts/godot/optics_compute.cpp)" % why)
		return 1
	pixel = open(SOURCE).read()
	more = [args[i + 1] for i, a in enumerate(args) if a == "--define" and i + 1 < len(args)]
	without = value("--stub").split(",") if value("--stub") else []
	if without:
		try:
			pixel = stubbed(pixel, without)
		except Misread as why:
			print("pass_compile: %s" % why)
			return 1
	order = sorted(host["passes"], key=lambda name: host["passes"][name])
	if "--against" in args:
		# (on a GPU: LAB_DUMP_SOURCE=DIR, the host's own text a pass)
		differ = []
		for name in order:
			path = os.path.join(value("--against"), "pass%d.comp" % host["passes"][name])
			if not os.path.exists(path):
				differ.append("%s: the host left no %s" % (name, path))
			elif open(path).read() != source_of(host, name, pixel)[0]:
				differ.append("%s: the host's source is another text than this tool's (%s)" % (name, path))
		for d in differ:
			print("pass_compile: " + d)
		if not differ:
			print("pass_compile: every pass's source is the host's own text (%d passes)" % len(order))
		return 1 if differ else 0
	glslang, opt, version, missing = tools_of(value("--glslang"))
	if missing:
		on_runner = os.environ.get("GITHUB_ACTIONS") is not None and os.environ.get("RUNNER_OS", "Linux") == "Linux"
		print("pass_compile: no %s on the PATH (brew install glslang; apt: glslang-tools spirv-tools): %s" % (" and no ".join(missing), "a Linux runner has them" if on_runner else "the passes are not compiled here"))
		return 1 if on_runner else SKIPPED
	keep = value("--dump")
	work = keep if keep else tempfile.mkdtemp(prefix="pass_compile.")
	os.makedirs(work, exist_ok=True)
	try:
		now, tables, sizes, failed = measured(host, pixel, glslang, opt, work, more)
	finally:
		if not keep:
			shutil.rmtree(work, ignore_errors=True)
	for f in failed:
		print("pass_compile: " + f)
	if failed:
		return 1
	if "--write" in args:
		if more or without:
			print("pass_compile: a budget is not written with --define or --stub")
			return 1
		with open(BUDGET, "w") as out:
			json.dump({"tools": version, "passes": now}, out, indent="\t", sort_keys=True)
			out.write("\n")
		print("pass_compile: written (%d passes; %s)" % (len(now), version))
		return 0
	budget = json.load(open(BUDGET)) if os.path.exists(BUDGET) else {}
	if "--recorded" in args: # (Stage 1726: asked of a stage that changes what the passes are made of, tools/ask_gate.py)
		if version != budget.get("tools"):
			print("pass_compile: the record is of other tools (%s; here %s): not compared" % (budget.get("tools"), version))
			return SKIPPED
		moved = off_record(now, budget)
		print("pass_compile: %s" % ("not the record's counts: %s" % ", ".join(moved) if moved else "every pass is at the record's counts"))
		return 1 if moved else 0
	if "--print" in args or more or without:
		more = more + ["%s stubbed" % f for f in without]
		print("%s%s; a pass, its SPIR-V's bytes, functions, instructions, the functions its main reaches and its main written out once constants are carried through (the budget's)"
				% (version, ", with " + ", ".join(more) if more else ""))
		for name in order:
			held = budget.get("passes", {}).get(name, {})
			print("  %2d %-18s %8d %4d %7d %4d %9d  (%s, %s)" % (host["passes"][name], name, sizes[name], now[name]["functions"], now[name]["instructions"], now[name]["reached"],
					now[name]["written_out"], held.get("instructions", "-"), held.get("written_out", "-")))
		if more and "--table" not in args:
			return 0
	if "--callers" in args:
		# where a function's copies come from, in each pass that reaches it
		for name in order:
			calls = measured.callers[name].get(value("--callers"))
			if calls:
				print("%-18s %s: %s" % (name, value("--callers"), "; ".join("%s x%d, %d in each" % c for c in sorted(calls, key=lambda c: -c[1] * c[2]))))
		return 0
	if "--table" in args:
		name = value("--table") if value("--table") in now else "BEAMS_GROUPS"
		most = int(value("--top")) if value("--top") else 30
		by = 4 if "--with" in args else 0
		print("%s written out: %d instructions; each function's copies, its own instructions, what they come to, and with all they call%s"
				% (name, now[name]["written_out"], " (the most with all they call first)" if by else ""))
		for row in sorted(tables[name], key=lambda r: -r[by])[:most]:
			total, copies, own, function, whole = row
			print("  %-18s %6d copies x %5d = %8d  (%4.1f %%)   with: %8d  (%4.1f %%)" % (function, copies, own, total, 100.0 * total / now[name]["written_out"],
					whole, 100.0 * whole / now[name]["written_out"]))
		return 0
	found = failures(now, budget)
	for f in found:
		print("pass_compile: " + f)
	if not found:
		held = budget.get("passes", {})
		same = version == budget.get("tools")
		moved = [n for n in now if (now[n]["written_out"], now[n]["instructions"]) != (held[n]["written_out"], held[n]["instructions"])]
		print("pass_compile: %d passes compile (%s%s), each within %d %% over its budget%s" % (len(now), version, "" if same else "; the budget's: %s" % budget.get("tools"), round(100 * SLACK),
				"; %d no longer at the record's counts, the most %+.2f %% (pass_compile.py --write records them)" % (len(moved),
					max((100.0 * (now[n]["written_out"] - held[n]["written_out"]) / held[n]["written_out"] for n in moved), key=abs)) if moved and same else ""))
	return 1 if found else 0


if __name__ == "__main__":
	sys.exit(main())
