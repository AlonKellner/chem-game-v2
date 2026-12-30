#!/usr/bin/env python3
"""Stage 1332: the eye's glare on the GPU held to the reference (make glare-check: data/plays/glare.json under
LAB_GLARE_PROBE, docs/TDD_1332_GLARE.md). From the play's log: under the mark `lit` (a plain flame, nothing past the
display's white) every probe's picture the same with the glare and without it; under `dim` and `green` (sodium's flame,
then barium's, at 1 % of the room's lights) every probe's veil within a tenth of the reference's (the limit written before any number was read).
(Stage 1751) From the second play's log (data/plays/flame_zoom.json, the user's flame ghosts): a burner lit low, under
`zoomed` (after the view was zoomed in at the flame and out again, at rest and panned) no more light past the white than under
`before` (the same view before the zoom), within twice: no flame's light left behind where the wall is shown.

  python3 -I tools/glare_check.py build/glare/run.log [build/glare/zoom.log]
  python3 -I tools/glare_check.py --zoom build/glare/zoom.log        (the flame play's alone: make glare-zoom)
"""
import re
import sys

TENTH = 0.1


def zoomed(text):
	"""(Stage 1751) The flame play's failures: back at the view's scale before the zoom (a probe's own scale, the scene's:
	the play's mark is set only on frames at rest, so a moving view's probes carry the last resting mark), after the view went in, more light past the white than before
	it: its pixels past the white, or their light summed, past twice the most of any probe under `before` (the limit
	written before main's numbers were read; a lit flame's own light moves as it burns)."""
	failed = []
	# the GPU run's own lines: from its first probe on (the headless run before it, in the same log, prints `play.gd: done` too)
	first = text.find("glare held")
	gpu = text[first:] if first >= 0 else ""
	pan_from, pan_to = gpu.find("play: ghost-nearer-out.png"), gpu.find("play: ghost-panned.png")
	panned = [m for m in re.finditer(r"glare held \[[^\]]*\]: .*; the scale ([0-9.eE+-]+)", gpu) if 0 <= pan_from < m.start() < pan_to]
	rows = [(m.group(1), int(m.group(2)), float(m.group(3)), float(m.group(4))) for m in re.finditer(r"glare held \[([^\]]*)\]: .*; past white (\d+) px, light ([0-9.eE+-]+); the scale ([0-9.eE+-]+)", text)]
	before = [(n, e, s) for k, n, e, s in rows if k == "before"]
	if not before:
		return ["no probe under `before` (a line with its pixels past the white and the scale)"]
	scale = before[0][2]
	at = lambda s: abs(s - scale) <= 1e-3 * scale
	went = next((i for i, (_, _, _, s) in enumerate(rows) if s > 1.5 * scale), None)
	after = [(n, e) for _, n, e, s in rows[went:] if at(s)] if went is not None else []
	most_n, most_e = max(n for n, _, _ in before), max(e for _, e, _ in before)
	print(f"glare_check: flame zoomed: `before` {len(before)} probes at the scale {scale:.5g}, the most {most_n} px past white, light {most_e:.5g}; "
		f"back at that scale after the zoom {len(after)} probes, the most {max((n for n, _ in after), default=0)} px, light {max((e for _, e in after), default=0.0):.5g}")
	deepest = max(range(len(rows)), key=lambda i: rows[i][3])
	if went is None:
		failed.append("the view never went in (no probe at 1.5 times the scale before)")
	elif rows[deepest][3] < 6.0 * scale:
		failed.append(f"the view went in only {rows[deepest][3] / scale:.3g} times (the play's nearer round is 8): the run ended early?")
	elif not any(i > deepest and at(s) for i, (_, _, _, s) in enumerate(rows)):
		failed.append("no probe back at the scale before the zoom after the nearest view")
	if "play.gd: done" not in gpu:
		failed.append("the GPU's play did not finish (no `play.gd: done` after its first probe)")
	if not any(at(float(m.group(1))) for m in panned):
		failed.append("no probe while the view panned at the scale before the zoom (between the shots ghost-nearer-out and ghost-panned)")
	for n, e in after:
		if n > 2 * most_n or e > 2.0 * most_e:
			failed.append(f"back at the scale {n} px past the white, light {e:.5g}: more than twice the most before the zoom ({most_n} px, {most_e:.5g})")
			break
	return failed


def main(argv):
	if len(argv) == 3 and argv[1] == "--zoom":
		failed = zoomed(open(argv[2], errors="replace").read())
		for f in failed:
			print("glare_check: FAILED: " + f)
		return 1 if failed else 0
	if len(argv) not in (2, 3):
		print(__doc__)
		return 2
	text = open(argv[1], errors="replace").read()
	failed = zoomed(open(argv[2], errors="replace").read()) if len(argv) == 3 else []
	same = [(m.group(1), int(m.group(2))) for m in re.finditer(r"glare same \[([^\]]*)\]: (\d+) of \d+ pixels apart", text)]
	held = [(m.group(1), float(m.group(2)), m.group(3)) for m in re.finditer(r"glare held \[([^\]]*)\]: worst ([0-9.]+) at (.*)", text)]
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
