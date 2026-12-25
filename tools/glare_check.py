#!/usr/bin/env python3
"""Stage 1332: the eye's glare on the GPU held to the reference (make glare-check: data/plays/glare.json under
LAB_GLARE_PROBE, docs/TDD_1332_GLARE.md). From the play's log: under the mark `lit` (a plain flame, nothing past the
display's white) every probe's picture the same with the glare and without it; under `dim` and `green` (sodium's flame,
then barium's, at 1 % of the room's lights) every probe's veil within a tenth of the reference's (the limit written before any number was read).

  python3 -I tools/glare_check.py build/glare/run.log
"""
import re
import sys

TENTH = 0.1


def main(argv):
	if len(argv) != 2:
		print(__doc__)
		return 2
	text = open(argv[1], errors="replace").read()
	same = [(m.group(1), int(m.group(2))) for m in re.finditer(r"glare same \[([^\]]*)\]: (\d+) of \d+ pixels apart", text)]
	held = [(m.group(1), float(m.group(2)), m.group(3)) for m in re.finditer(r"glare held \[([^\]]*)\]: worst ([0-9.]+) at (.*)", text)]
	failed = []
	lit = [n for mark, n in same if mark == "lit"]
	dim = [(w, rest) for mark, w, rest in held if mark in ("dim", "green")]
	green = [w for mark, w, _ in held if mark == "green"]
	if not lit:
		failed.append("no probe under `lit` found nothing past white")
	if any(n != 0 for n in lit):
		failed.append(f"under `lit` the picture moved: {max(lit)} pixels apart")
	if not dim:
		failed.append("no probe under `dim` held the veil")
	if not green:
		failed.append("no probe under `green` (barium at 1 %: a light whose red is none) held the veil")
	worst = max((w for w, _ in dim), default=0.0)
	if worst > TENTH:
		failed.append(f"under `dim` the GPU's veil stands {worst:.3f} off the reference's (limit {TENTH})")
	print(f"glare_check: lit {len(lit)} probes, the most apart {max(lit, default=0)} pixels; dim and green {len(dim)} probes ({len(green)} green), the worst {worst:.4f}")
	for w, rest in dim[-1:]:
		print(f"glare_check: the last under `dim`: {w:.4f} at {rest}")
	for f in failed:
		print("glare_check: FAILED: " + f)
	return 1 if failed else 0


if __name__ == "__main__":
	sys.exit(main(sys.argv))
