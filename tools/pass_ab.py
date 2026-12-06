#!/usr/bin/env python3
"""The optical pass at two commits, held to each other (Stage 242, docs/WORKFLOW.md "The pass's digest").

`chem_tool study pass` steps the pass's own frames through the plays of data/plays and prints, mark by mark, a digest
of every sampled pixel's bits and the work the frames took. This builds that tool for a base and for the tree as it
stands, runs both, and says which of three things a change of the per-pixel source did:

  same bits      every mark's digest is the base's, in double and in single precision (a change that says it moves
                 no picture is held to this)
  same picture   bits moved, and no pixel of any mark is further from the base's than WITHIN on the eye metric
                 (1 by default; 8 is visible)
  another        some pixel is further

  pass_ab.py BASE                 # exit 0 on the same bits alone
  pass_ab.py BASE --picture       # exit 0 on the same picture too
  pass_ab.py BASE --only bench    # one play (chem_tool study pass --only)
  pass_ab.py BASE --whole         # the base built whole, as its commit has it (it must have the tool: Stage 242 on)

Without --whole the base is this tree's HEAD with BASE's native/game/shader alone: the two per-pixel sources through
one host, one scene composer and one set of data, so a difference is the source's. What is not committed outside
native/game/shader is in the new side only: commit first, or the difference may be that.

With the verdict, the work: the instructions the new side's frames retired as a part of the base's (where the machine
counts them: lab/work.hpp), each build's whole, and each play's where it is more than WORK_APART from the base's. It
is what the change costs or saves a pixel on the CPU; a GPU's time is its own (make pass-cost). It decides no verdict.

The base is built in a worktree of its own (.claude/worktrees/pass-base, made once, its build cached). Both runs take
the machine's slots (tools/slots.py).
"""
import argparse
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LINE = re.compile(r"^pass (\S+)\s+(\S+)\s+(\d+) (\S+)\s+frames\s+(\d+) digest (\S+) read\s+(\d+) rays\s+(\d+) corrections\s+(\d+) walls\s+(\d+) lean\s+(\d+)(?: work\s+(\d+))?")
WORK_APART = 0.005  # two runs of one source are 0.002 apart at most in a mark's instructions; a play's said beyond this
AGAINST = re.compile(r"^pass (\S+)\s+(\S+)\s+(\d+) against: (\d+) pixels, (\d+) not the same bits, (\d+) over ([\d.]+), (\d+) visible, the worst ([\d.]+)")


def marks(text):
	"""{(play, build, mark number): (mark, digest, [read, rays, corrections, walls, lean], instructions or None)}"""
	out = {}
	for line in text.split("\n"):
		m = LINE.match(line)
		if m:
			out[(m.group(1), m.group(2), int(m.group(3)))] = (m.group(4), m.group(6), [int(v) for v in m.groups()[6:11]], int(m.group(12)) if m.group(12) else None)
	return out


def work_lines(base, new):
	"""the instructions the new side's frames retired, as a part of the base's: each build's whole, and each play's
	where it is further from the base's than two runs of one source are"""
	if any(base[k][3] is None or new[k][3] is None for k in base):
		return []  # (a machine that counts no instructions, or a base from before the count)
	sums = {}
	for k in base:
		for key in ((None, k[1]), k[:2]):
			t = sums.setdefault(key, [0, 0])
			t[0] += base[k][3]
			t[1] += new[k][3]
	if any(b == 0 for b, n in sums.values()):
		return []
	lines = ["the work (instructions retired): " + ", ".join("%.4f of the base's in %s" % (n / b, build) for (play, build), (b, n) in sorted(sums.items(), key=lambda i: i[0][1]) if play is None)]
	for (play, build), (b, n) in sorted((k, v) for k, v in sums.items() if k[0] is not None):
		if abs(n / b - 1.0) > WORK_APART:
			lines.append("%s %s: the work %.4f of the base's (%d -> %d)" % (play, build, n / b, b, n))
	return lines


def verdict(base, new, against, within):
	"""("same bits" | "same picture" | "another" | "not comparable", lines)"""
	lines = []
	if set(base) != set(new):
		# (Stage 252) two commits whose studies have not the same plays (--whole across a stage that adds one) are
		# held on the plays both have, mark for mark, and the others are said
		of = lambda run: {play: {k for k in run if k[0] == play} for play in {k[0] for k in run}}
		in_base, in_new = of(base), of(new)
		both = sorted(play for play in in_base if in_new.get(play) == in_base[play])
		if both:
			lines.append("held on the plays both runs have (%s); not on: %s" % (", ".join(both), ", ".join(sorted((set(in_base) | set(in_new)) - set(both)))))
		base = {k: v for k, v in base.items() if k[0] in both}
		new = {k: v for k, v in new.items() if k[0] in both}
	if not base:
		lines.append("the two runs have no play with the same marks")
		return "not comparable", lines
	moved = sorted(k for k in base if base[k][1] != new[k][1])
	work = {}
	for k in base:
		t = work.setdefault(k[:2], [[0] * 5, [0] * 5])
		for i in range(5):
			t[0][i] += base[k][2][i]
			t[1][i] += new[k][2][i]
	for (play, build), (b, n) in sorted(work.items()):
		if b != n:
			lines.append("%s %s: rays %d -> %d, corrections %d -> %d, walls %d -> %d, lean %d -> %d" % (play, build, b[1], n[1], b[2], n[2], b[3], n[3], b[4], n[4]))
	lines += work_lines(base, new)
	if not moved:
		return "same bits", lines
	first = {}
	for k in moved:
		first.setdefault(k[:2], k)
	for (play, build), k in sorted(first.items()):
		lines.append("%s %s: bits moved from mark %d (%s) on" % (play, build, k[2], base[k][0]))
	over = worst = 0
	seen = 0
	for line in against.split("\n"):
		m = AGAINST.match(line)
		if m:
			seen += 1
			over += int(m.group(6))
			if float(m.group(9)) > worst:
				worst = float(m.group(9))
				lines.append("  " + line.strip())
	if seen == 0:
		return "not comparable", lines + ["the new run compared no mark's colours"]
	lines.append("%d pixels over %.2f on the eye metric, the worst %.3f" % (over, within, worst))
	return ("same picture" if over == 0 else "another"), lines


def self_test():
	row = "pass bench    %s  %d %s      frames   10 digest %s read      2790 rays       %d corrections       5492 walls         0 lean      1432\n"
	a = row % ("double", 0, "settled", "aa", 5492) + row % ("double", 1, "carry", "bb", 100)
	same = marks(a)
	assert len(same) == 2 and same[("bench", "double", 1)][0] == "carry"
	assert verdict(same, marks(a), "", 1.0)[0] == "same bits"
	b = row % ("double", 0, "settled", "aa", 5492) + row % ("double", 1, "carry", "cc", 120)
	near = "pass bench    double  1 against: 32400 pixels, 12 not the same bits, 0 over 1.00, 0 visible, the worst 0.310 at (4, 4), their mean 0.1\n"
	far = "pass bench    double  1 against: 32400 pixels, 12 not the same bits, 3 over 1.00, 1 visible, the worst 9.5 at (4, 4), their mean 0.1\n"
	v, lines = verdict(same, marks(b), near, 1.0)
	assert v == "same picture" and any("mark 1 (carry)" in l for l in lines) and any("rays 5592 -> 5612" in l for l in lines), (v, lines)
	assert verdict(same, marks(b), far, 1.0)[0] == "another"
	assert verdict(same, marks(b), "", 1.0)[0] == "not comparable"
	assert verdict(same, marks(row % ("double", 0, "settled", "aa", 5492)), near, 1.0)[0] == "not comparable"
	assert verdict({}, {}, "", 1.0)[0] == "not comparable"
	# a play one side has not: held on the others, and said
	more = marks(a + a.replace("bench ", "tubing"))
	v, lines = verdict(same, more, "", 1.0)
	assert v == "same bits" and any("held on the plays both runs have (bench); not on: tubing" in l for l in lines), (v, lines)
	assert len(more) == 4
	# the work: said as a part of the base's where both sides counted it, a play's where it is apart
	counted = lambda text, work: marks("".join(l + " work %d\n" % w for l, w in zip(text.strip().split("\n"), work)))
	v, lines = verdict(counted(a, [1000, 3000]), counted(a, [1001, 2400]), "", 1.0)
	assert v == "same bits" and any("0.8502 of the base's in double" in l for l in lines) and any("bench double: the work 0.8502" in l for l in lines), (v, lines)
	v, lines = verdict(counted(a, [1000, 3000]), counted(a, [1001, 3001]), "", 1.0)
	assert v == "same bits" and any("1.0005 of the base's in double" in l for l in lines) and not any("bench double: the work" in l for l in lines), (v, lines)
	assert not any("work" in l for l in verdict(same, counted(a, [1, 2]), "", 1.0)[1])
	print("pass_ab: self-test ok")
	return 0


def run(argv, cwd, **more):
	return subprocess.run(argv, cwd=cwd, text=True, **more)


def main():
	if "--self-test" in sys.argv:
		return self_test()
	ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	ap.add_argument("base")
	ap.add_argument("--picture", action="store_true")
	ap.add_argument("--whole", action="store_true")
	ap.add_argument("--only", default="")
	ap.add_argument("--within", type=float, default=1.0)
	asked = ap.parse_args()

	sha = run(["git", "rev-parse", "--verify", asked.base + "^{commit}"], ROOT, capture_output=True)
	if sha.returncode != 0:
		print("pass_ab: no commit is called %s" % asked.base, file=sys.stderr)
		return 2
	sha = sha.stdout.strip()
	common = run(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"], ROOT, capture_output=True).stdout.strip()
	tree = os.path.join(os.path.dirname(common), ".claude", "worktrees", "pass-base")
	if not asked.whole:
		loose = run(["git", "status", "--porcelain", "--", ".", ":!native/game/shader"], ROOT, capture_output=True).stdout.strip()
		if loose:
			print("pass_ab: not committed outside native/game/shader (in the new side alone):\n%s" % loose, file=sys.stderr)
	at = sha if asked.whole else run(["git", "rev-parse", "HEAD"], ROOT, capture_output=True).stdout.strip()
	if not os.path.isdir(tree):
		if run(["git", "worktree", "add", "--detach", tree, at], ROOT, capture_output=True).returncode != 0:
			print("pass_ab: %s is not made" % tree, file=sys.stderr)
			return 2
	else:
		# (the tree is this tool's own: what an earlier run left of another base's shader is put back first)
		run(["git", "checkout", "--quiet", "--force", "--detach", at], tree, check=True)
	if not asked.whole:
		run(["git", "checkout", "--quiet", sha, "--", "native/game/shader"], tree, check=True)
	if not os.path.exists(os.path.join(tree, "native", "hosts", "headless", "pass.cpp")):
		print("pass_ab: %s has no chem_tool study pass (a commit before Stage 242): without --whole, its shader alone is held" % asked.base, file=sys.stderr)
		return 2

	out = os.path.join(ROOT, "build", "pass_ab")
	dump = os.path.join(out, "base")
	os.makedirs(dump, exist_ok=True)
	only = ["--only", asked.only] if asked.only else []
	texts = {}
	for side, where, more in (("base", tree, ["--dump", dump]), ("new", ROOT, ["--against", dump, "--within", str(asked.within)])):
		built = run(["make", "chem-tool"], where, capture_output=True)
		if built.returncode != 0:
			print("pass_ab: the %s side does not build:\n%s" % (side, (built.stdout + built.stderr)[-3000:]), file=sys.stderr)
			return 2
		tool = os.path.join(where, "native", "build-core", "chem_tool")
		ran = run([sys.executable, "-I", os.path.join(where, "tools", "slots.py"), "run", "--slots", "6", "--kind", "test", "--name", "pass_ab %s" % side, "--", tool, "study", "pass"] + only + more, where, capture_output=True)
		texts[side] = ran.stdout
		open(os.path.join(out, side + ".txt"), "w").write(ran.stdout + ran.stderr)
		if ran.returncode not in (0, 1):
			print("pass_ab: the %s side's run failed (%d): build/pass_ab/%s.txt" % (side, ran.returncode, side), file=sys.stderr)
			return 2
	base, new = marks(texts["base"]), marks(texts["new"])
	what, lines = verdict(base, new, texts["new"], asked.within)
	for line in lines:
		print(line)
	print("pass_ab: %s against %s (%s): %d marks of %d plays, in double and in single precision; build/pass_ab/base.txt, new.txt" % (
		what, asked.base, "the whole commit" if asked.whole else "its shader in this tree", len(base), len({k[0] for k in base})))
	return 0 if what == "same bits" or (asked.picture and what == "same picture") else 1


if __name__ == "__main__":
	sys.exit(main())
