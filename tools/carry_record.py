#!/usr/bin/env python3
"""How torn a play's moves are shown, against the record of what stands (Stage 578; `make carry-check`).

`chem_tool study carry --play FILE --json OUT` plays a play as a host does, steps the optical pass's frames as the GPU
steps them, and holds each frame of a move to the truth of its scene (GAME_SPEC §12.3 "What moves is shown where it
is", lab/tear.hpp): the share of the pixels a move changed that show an earlier frame instead (torn: a ghost, a hole,
a lagging piece), mark by mark. This holds a run's rows to two things:

  O50 (GAME_SPEC §18), on every mark (Stage 1737: a body turned in hand too, carried by its turn): no judged frame in
  which it does not hold (the study's own count, by lab::check_O50's limits).

  The record (bench/carry/<play>.json): no mark's mean share, worst frame's share, most ghosts or most holes above
  what stands, by more than what differs between machines (the frames are single precision, and the pass's own
  source calls the C library: SLACK). A mark the record has and the run lacks fails too.

  carry_record.py check RUN.json [--record FILE]    # the verdict
  carry_record.py write RUN.json [--record FILE]    # the run as the record (APPROVED=1 where a row is worse)
  carry_record.py --self-test
"""
import json
import os
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# what a row may be over its record by: (of its value, and at least)
# (Stage 583) over_share, over_share_worst: where a moved body is over another; held where the record has them
SLACK = {"share": (0.10, 0.3), "share_worst": (0.15, 1.5), "ghost_most": (0.25, 3), "hole_most": (0.25, 3), "over_share": (0.10, 0.5), "over_share_worst": (0.15, 2.5), "jump_share": (0.10, 0.5), "over_jump_share": (0.10, 0.5)}
NOTE = ("How torn each mark of the play's moves is shown (Stage 578, GAME_SPEC §12.3 'What moves is shown where it is'; "
		"chem_tool study carry, tools/carry_record.py): of the pixels a move changed, the share that show an earlier frame, "
		"in the mean over the judged frames and in the worst (percent), and the most ghosts and holes of a frame (sampled "
		"pixels, every step-th). make carry-check fails where a mark is worse than its row, or O50 does not hold in a "
		"move; make carry-record writes it (APPROVED=1 for a row worse).")


def record_path(play):
	return os.path.join(ROOT, "bench", "carry", play + ".json")


def worse(run, record, play=""):
	"""The rows of `run` (mark -> row) above the record's, as lines; and the recorded marks it lacks. (Stage 1759) A mark's worst
	share is its worst but a known-wrong row's frame of few pixels (worst_of), in the plays the row names."""
	lines = []
	for mark in sorted(record):
		if mark not in run:
			lines.append("carry %s: recorded, not measured" % mark)
			continue
		for key, (share, least) in SLACK.items():
			if key not in record[mark]:
				continue # (a row recorded before the key was measured)
			was, now = float(record[mark].get(key, 0)), float(run[mark].get(key, 0))
			if key == "share_worst":
				now, past = worst_of(mark, run[mark], play)
				lines += past
			if now > was + max(share * was, least):
				lines.append("carry %s: %s %s, %s recorded: WORSE" % (mark, key, fmt(now), fmt(was)))
		# (Stage 1765, the Judge's word to the user) the frames O50 does not hold in, known ones counted, no more than recorded:
		# a known row lets its frames be, but no more of them (the close-up's 3 with 1759's slip, where main broke more), where
		# the record tells its frames (a record of none known holds them by O50 alone, above)
		if "o50_frames" in record[mark] and int(run[mark].get("o50", 0)) > int(record[mark].get("o50", 0)):
			lines.append("carry %s: O50 does not hold in %d frames, known ones counted, %d recorded: WORSE" % (mark, int(run[mark].get("o50", 0)), int(record[mark]["o50"])))
	return lines


def fmt(v):
	return ("%.2f" % v).rstrip("0").rstrip(".")


# (Stage 1597) the known-wrong rows (native/tests/known_wrongs.json, tools/known_wrongs.py): a move's frames (straight, or turned: Stage 1737) O50
# may fail in, by the user's word alone, each scoped to its frames, the clause it breaks and a share it stays within.
# Nothing wider: any other frame, a frame that breaks another clause too, a share past its most, is failed as before;
# a run that does not record its frames (o50_frames) is let off nothing; and every figure of a row is held as before.
KNOWN_WRONG = {
	# the user, 2026-12-26 (q1699): "mark frame 308 known-wrong": frame 308 alone, its holes alone (9 of 92 on the CPU, 10 of
	# 92 on the GPU); the O50 line only: a row's figures (the GPU's hole_most, jump_share) are held as before
	"across": {"id": "carry_across_o50_308", "plays": ("carried", "carried_gpu"), "frames": (308, 308), "clause": "hole", "most": 12.0},
	# (Stage 1737) the user, 2026-12-29 16:48Z ("yes to both, and A"): a body turned in hand, its liquid's draining surface lagging, each
	# frame its own row at the share measured (CPU: the study at step 6; GPU: four runs, the worst), the share clause alone,
	# until the rendering guard; main fails each of them as well, by as much or more (docs/TDD_1737_WHAT_TURNS.md)
	"held_far_457": {"id": "carry_held_far_457_o50", "mark": "held_far", "plays": ("poured",), "frames": (457, 457), "clause": "share", "most": 24.72},
	# (Stage 1759, the user's 2026-12-30 21:24Z) poured's upright far, frame 506: one judged pixel (of 1 changed), traced 3 frames later
	# with the slip than without, off its truth by more than the eye's least; O50 lets the frame be (8 pixels or fewer), the worst
	# share (100 %) is the whole mark's: that frame alone taken out of it, at most 1 changed pixel, every other frame held to 36 %
	"upright_far_506": {"id": "carry_upright_far_506_worst", "mark": "upright_far", "marks": ("upright_far", "all"), "plays": ("poured",), "frames": (506, 506), "clause": "worst", "changed_most": 1, "rest_most": 36.0},
	# (Stage 1765, the user's 2026-12-30 21:24Z: "the close-up frame 854 as they are") poured's upright near, frame 854: the second
	# frame of the bottle's turn from rest, the whole body marked slipped and so traced on the long stride while 21 of its 27
	# lagging pixels lie along one edge (row 867), two frames behind; the share clause alone, at most the share measured
	"upright_near_854": {"id": "carry_upright_near_854_o50", "mark": "upright_near", "plays": ("poured",), "frames": (854, 854), "clause": "share", "most": 47.37},
	# (Stage 1765, the user's 2026-12-30 22:49Z: "the close-up frames 732 at 22.2 % and 733 at 21.4 % as they are") poured's tilt
	# near, frames 732 and 733: the bottle tipping to pour, its draining surface lagging (main: 20.41 % and 20.95 %); the share
	# clause alone, each at most the share measured
	"tilt_near_732": {"id": "carry_tilt_near_732_o50", "mark": "tilt_near", "plays": ("poured",), "frames": (732, 732), "clause": "share", "most": 22.22},
	"tilt_near_733": {"id": "carry_tilt_near_733_o50", "mark": "tilt_near", "plays": ("poured",), "frames": (733, 733), "clause": "share", "most": 21.43},
}


def let_be(mark, row, play):
	"""How many of a mark's O50 frames its known-wrong rows let be (in the plays each names). (Stage 1737) A mark may have
	several rows, one a frame, each with its own most: a row's mark is its "mark", or its key."""
	rows = [kw for key, kw in KNOWN_WRONG.items() if kw.get("mark", key) == mark and play in kw["plays"]]
	frames = row.get("o50_frames")
	if not rows or not isinstance(frames, list) or len(frames) != int(row.get("o50", 0)):
		return 0
	return sum(1 for f in frames if any(kw["frames"][0] <= int(f[0]) <= kw["frames"][1] and f[1] == kw["clause"] and float(f[2]) <= kw["most"] for kw in rows))


def worst_of(mark, row, play):
	"""(Stage 1759) A mark's worst share, and the lines of its known-wrong "worst" row's limit broken. Such a row takes one frame
	out of the worst (its frame, the run's few_worst: that frame's changed pixels at most changed_most, the worst share the
	run has), and holds the worst of the mark's other frames to rest_most; a run that does not tell few_worst, another
	frame, more pixels: the worst as measured."""
	worst = float(row.get("share_worst", 0))
	few = row.get("few_worst")
	if not isinstance(few, list) or len(few) != 4 or float(few[2]) != worst:
		return worst, []
	for kw in KNOWN_WRONG.values():
		if kw.get("clause") == "worst" and mark in kw["marks"] and play in kw["plays"] and int(few[0]) == kw["frames"][0] and int(few[1]) <= kw["changed_most"]:
			rest = float(few[3])
			return rest, (["carry %s: share_worst %s on its frames but %d, %s at most (%s): WORSE" % (mark, fmt(rest), kw["frames"][0], fmt(kw["rest_most"]), kw["id"])] if rest > kw["rest_most"] else [])
	return worst, []


def held(run, play=""):
	"""The marks O50 does not hold in, as lines (a known-wrong row's frames let be)."""
	return ["carry %s: O50 does not hold in %d frames of a move" % (mark, int(row.get("o50", 0)) - let_be(mark, row, play))
			for mark, row in sorted(run.items()) if int(row.get("o50", 0)) - let_be(mark, row, play) > 0 and mark != "all"]


# (Stage 1579) what a move leaves on a screen, some of it at least: 'across' was recorded as zero in all of them from
# 2026-12-22 to 12-26, and a mark that measures nothing passes whatever the drawing does
MOVED = ("share", "share_worst", "ghost_most", "hole_most", "off_most", "lagging_most", "jump_share")


def still(marks, what):
	"""(Stage 1579) The marks of MARKS (a run's or the record's: WHAT) in which nothing moved, as lines."""
	return ["carry %s: nothing moved in it, %s: every figure is zero, so it holds nothing" % (mark, what)
			for mark, row in sorted(marks.items()) if not any(float(row.get(k, 0)) for k in MOVED)]


def verdict(run, record):
	lines = held(run["marks"], run.get("play", "")) + still(run["marks"], "measured") + (still(record["marks"], "recorded") if record else []) + (worse(run["marks"], record["marks"], run.get("play", "")) if record else ["carry: no record (make carry-record)"])
	if record and int(record.get("step", 0)) != int(run.get("step", 0)):
		lines.append("carry: measured on every %s-th pixel, recorded on every %s-th" % (run.get("step"), record.get("step")))
	ok = not lines
	lines.append("carry record %s: %s: %d marks, torn %s %% of what a move changed in the mean" % (
			run.get("play", "?"), "ok" if ok else "FAILED", len(run["marks"]) - ("all" in run["marks"]), fmt(float(run["marks"].get("all", {}).get("share", 0)))))
	return ok, lines


def load(path):
	return json.load(open(path)) if os.path.exists(path) else None


def save(path, run):
	os.makedirs(os.path.dirname(path), exist_ok=True)
	with open(path, "w") as f:
		# (Stage 1759) a known-wrong row's frame kept out of the worst written as well: the record holds every other frame
		marks = {mark: dict(row, share_worst=worst_of(mark, row, run["play"])[0]) if "share_worst" in row else row for mark, row in run["marks"].items()}
		json.dump({"note": NOTE, "format": run["format"], "play": run["play"], "step": run["step"], "marks": marks}, f, indent="\t")
		f.write("\n")


def self_test():
	row = {"judged": 100, "share": 2.0, "share_worst": 8.0, "ghost_most": 9, "hole_most": 8, "lagging_most": 27, "off_most": 79, "clean_most": 1, "o50": 0}
	run = {"format": "chem-carry/1", "play": "p", "step": 4, "marks": {"across": dict(row), "pour": dict(row, share=6.0), "all": dict(row)}}
	record = json.loads(json.dumps(run))
	assert verdict(run, record)[0] # as recorded
	assert not verdict(dict(run, marks=dict(run["marks"], pour=dict(row, share=6.0, o50=1))), record)[0] # (Stage 1737) O50 in a turn, as in any move
	assert verdict(dict(run, marks=dict(run["marks"], across=dict(row, share=2.2))), record)[0] # within what machines differ by
	assert not verdict(dict(run, marks=dict(run["marks"], across=dict(row, share=2.4))), record)[0] # the mean worse
	assert not verdict(dict(run, marks=dict(run["marks"], across=dict(row, share_worst=10.0))), record)[0] # the worst frame worse
	assert not verdict(dict(run, marks=dict(run["marks"], across=dict(row, ghost_most=13))), record)[0] # more ghosts
	assert not verdict(dict(run, marks=dict(run["marks"], across=dict(row, hole_most=12))), record)[0] # more holes
	assert verdict(dict(run, marks=dict(run["marks"], across=dict(row, share=0.5, share_worst=1.0))), record)[0] # better is no failure
	assert not verdict(dict(run, marks=dict(run["marks"], across=dict(row, o50=1))), record)[0] # O50 in a straight move
	# (Stage 1597) the known-wrong row: across's holes at frame 308 alone, up to 12 %, in the plays it names; any other
	# frame, clause, share, play or mark not; and the O50 line alone: the kept records' rows, as measured on main
	known = lambda mark, frames, play="carried": dict(run, play=play, marks=dict(run["marks"], **{mark: dict(row, o50=len(frames), o50_frames=frames)}))
	assert verdict(known("across", [[308, "hole", 9.78]]), record)[0]
	assert not verdict(known("across", [[307, "hole", 9.78]]), record)[0] # another frame
	assert not verdict(known("across", [[308, "hole", 12.5]]), record)[0] # past its share
	assert not verdict(known("across", [[308, "ghost", 9.0]]), record)[0] # another clause
	assert not verdict(known("across", [[308, "hole+share", 9.0]]), record)[0] # another clause as well
	assert not verdict(known("across", [[308, "hole", 9.0], [200, "share", 30.0]]), record)[0] # one frame outside
	assert not verdict(dict(run, marks=dict(run["marks"], across=dict(row, o50=2, o50_frames=[[308, "hole", 9.0]]))), record)[0] # frames not all told
	assert not verdict(known("set_down", [[308, "hole", 9.78]]), record)[0] # another mark: no row
	assert not verdict(known("across", [[308, "hole", 9.78]], "p"), record)[0] # a play the row does not name
	# (Stage 1737) a mark with a row a frame, each at its own most (KNOWN_WRONG's upright rows, keyed upright_<frame>)
	turned = lambda frames, play="carried", mark="upright": dict(run, play=play, marks=dict(run["marks"], **{mark: dict(row, o50=len(frames), o50_frames=frames)}))
	# (Stage 1739) the rows of upright (1231 to 1237) and upright_far (522, 523) taken out: the let-go's own ease no longer fails them, so those frames fail as any other
	assert not verdict(turned([[1231, "share", 22.81]]), record)[0] # a row taken out
	assert not verdict(turned([[1234, "share", 26.15]], "carried_gpu"), record)[0] # ... on the GPU too
	assert not verdict(turned([[522, "share", 36.0]], "poured", "upright_far"), record)[0] # ... and upright_far's
	assert verdict(turned([[457, "share", 24.72]], "poured", "held_far"), record)[0] # held_far 457 stays, within its row
	assert not verdict(turned([[457, "share", 26.0]], "poured", "held_far"), record)[0] # a share past its most
	assert not verdict(turned([[457, "hole", 9.0]], "poured", "held_far"), record)[0] # the share clause alone
	# the across rows as they stood when the user decided (q1699, q1706): copies, so a record made again moves no test
	cpu_row = {"judged": 105, "share": 2.69, "share_worst": 15.03, "ghost_most": 5, "hole_most": 8, "lagging_most": 17, "off_most": 39, "clean_most": 3, "o50": 0, "jump_share": 4.51}
	gpu_row = {"judged": 105, "share": 2.86, "share_worst": 16.67, "ghost_most": 5, "hole_most": 6, "lagging_most": 7, "off_most": 8, "clean_most": 2, "o50": 0, "jump_share": 2.96}
	as_kept = lambda play, r: {"format": "chem-carry/1", "play": play, "step": 6, "marks": {"across": dict(r)}}
	measured = lambda rec, holes, jumps, frames: dict(rec, marks={"across": dict(rec["marks"]["across"], o50=1, o50_frames=frames, hole_most=holes, jump_share=jumps)})
	cpu, gpu = as_kept("carried", cpu_row), as_kept("carried_gpu", gpu_row)
	cpu_run = measured(cpu, 9, 4.2, [[308, "hole", 9.78]]) # (main's CPU study: 9 holes, jump_share 4.2)
	assert held(cpu_run["marks"], "carried") == [] and verdict(cpu_run, cpu)[0]
	gpu_run = measured(gpu, 10, 3.99, [[308, "hole", 10.87]]) # (main's GPU hold, q1706: 10 holes, jump_share 3.99)
	assert held(gpu_run["marks"], "carried_gpu") == [] # its O50 line let be ...
	assert [l for l in verdict(gpu_run, gpu)[1] if "WORSE" in l] == ["carry across: hole_most 10, 6 recorded: WORSE", "carry across: jump_share 3.99, 2.96 recorded: WORSE"] # ... its figures not (a record the user approves is another matter)
	assert not verdict(dict(run, marks={"all": dict(row)}), record)[0] # a recorded mark not measured
	assert not verdict(dict(run, step=8), record)[0] # another sample
	assert not verdict(run, None)[0] # no record is no pass
	# (Stage 583) where a moved body is over another: held where the record has it, let be where it was recorded before
	over = dict(run, marks=dict(run["marks"], across=dict(row, over_share=30.0, over_share_worst=60.0)))
	assert verdict(over, record)[0] and verdict(over, json.loads(json.dumps(over)))[0]
	assert not verdict(dict(run, marks=dict(run["marks"], across=dict(row, over_share=34.0, over_share_worst=60.0))), over)[0]
	assert not verdict(dict(run, marks=dict(run["marks"], across=dict(row, over_share=30.0, over_share_worst=70.0))), over)[0]
	# (Stage 1759) the worst row: poured's upright far, frame 506, one pixel, out of the worst; every other frame held to 36
	far = {"format": "chem-carry/1", "play": "poured", "step": 4, "marks": {"upright_far": dict(row, share_worst=36.0), "all": dict(row, share_worst=36.0)}}
	few = lambda frame, changed, rest, mark="upright_far", play="poured", worst=100.0: dict(far, play=play, marks=dict(far["marks"], **{mark: dict(row, share_worst=worst, few_worst=[frame, changed, worst, rest])}))
	assert not verdict(dict(far, marks=dict(far["marks"], upright_far=dict(row, share_worst=100.0))), far)[0] # the worst at 100, not told
	assert verdict(few(506, 1, 36.0), far)[0] and verdict(few(506, 1, 20.0, "all"), far)[0] # frame 506 alone, one pixel (and all's)
	assert not verdict(few(506, 2, 36.0), far)[0] # a second pixel in 506
	assert not verdict(few(507, 1, 36.0), far)[0] # 100 % in 507
	assert not verdict(few(506, 1, 100.0), far)[0] # ... beside 506's: the others' worst past 36
	assert not verdict(few(506, 1, 37.0), far)[0] # the others' worst past 36, within the slack
	assert not verdict(few(506, 1, 36.0, play="poured_gpu"), far)[0] # a play the row does not name
	assert not verdict(few(506, 1, 36.0, "held_far"), dict(far, marks=dict(far["marks"], held_far=dict(row, share_worst=36.0))))[0] # another mark
	# (Stage 1765) the close-up's known frames, no more of them than recorded: a fourth let be by a known row's frame still fails
	near = {"format": "chem-carry/1", "play": "poured", "step": 6, "marks": {"tilt_near": dict(row, share_worst=22.22, o50=2, o50_frames=[[732, "share", 22.22], [733, "share", 21.43]])}}
	assert verdict(near, near)[0] # as recorded: both frames known
	assert not verdict(dict(near, marks={"tilt_near": dict(near["marks"]["tilt_near"], o50=3, o50_frames=[[732, "share", 22.22], [732, "share", 20.5], [733, "share", 21.43]])}), near)[0] # a third, let be, still more than recorded
	assert verdict(dict(near, marks={"tilt_near": dict(near["marks"]["tilt_near"], o50=1, o50_frames=[[732, "share", 22.22]])}), near)[0] # fewer is no failure
	with tempfile.TemporaryDirectory() as d:
		path, out = os.path.join(d, "carry", "p.json"), os.path.join(d, "run.json")
		json.dump(run, open(out, "w"))
		assert main(["write", out, "--record", path]) == 0
		assert load(path)["marks"]["across"]["share"] == 2.0
		assert main(["check", out, "--record", path]) == 0
		json.dump(dict(run, marks=dict(run["marks"], across=dict(row, share=5.0))), open(out, "w"))
		assert main(["check", out, "--record", path]) == 1
		assert main(["write", out, "--record", path]) == 1 # a row worse is written only once approved
		os.environ["APPROVED"] = "1"
		assert main(["write", out, "--record", path]) == 0
		json.dump(dict(run, marks=dict(run["marks"], across=dict(row, o50=1))), open(out, "w"))
		assert main(["write", out, "--record", path]) == 1 # O50 in a straight move: not written, approved or not
		# (Stage 1579) a mark in which nothing moved: neither written, approved or not, nor passed, measured or recorded
		none = dict(run, marks=dict(run["marks"], across=dict.fromkeys(row, 0)))
		json.dump(none, open(out, "w"))
		assert main(["write", out, "--record", path]) == 1
		assert not verdict(none, none)[0] and not verdict(run, none)[0] and not verdict(none, record)[0]
		del os.environ["APPROVED"]
		assert load(path)["marks"]["across"]["share"] == 5.0
	for name in os.listdir(os.path.join(ROOT, "bench", "carry")): # the kept records read
		assert load(os.path.join(ROOT, "bench", "carry", name))["marks"], name
	print("carry_record: self-test passed")


def main(argv):
	if argv[:1] == ["--self-test"]:
		self_test()
		return 0
	if len(argv) < 2 or argv[0] not in ("check", "write"):
		print(__doc__)
		return 2
	run = json.load(open(argv[1]))
	path = argv[argv.index("--record") + 1] if "--record" in argv else record_path(run["play"])
	record = load(path)
	if argv[0] == "write":
		invariant = held(run["marks"], run.get("play", ""))
		if invariant: # (Stage 583) O50 is an invariant: no approval writes a run it does not hold in
			print("\n".join(invariant))
			print("carry record: not written: O50 does not hold in a move (no approval takes that)")
			return 1
		empty = still(run["marks"], "measured")
		if empty: # (Stage 1579) no approval writes a record that measures nothing
			print("\n".join(empty))
			print("carry record: not written: a mark in which nothing moved (its play no longer reaches the body?)")
			return 1
		lines = worse(run["marks"], record["marks"], run.get("play", "")) if record else []
		if lines and os.environ.get("APPROVED") != "1":
			print("\n".join(lines))
			print("carry record: not written: a row is worse than what stands (APPROVED=1 after the user's approval)")
			return 1
		save(path, run)
		print("carry record: written: %d marks (%s)" % (len(run["marks"]), os.path.relpath(path, ROOT) if path.startswith(ROOT) else path))
		return 0
	ok, lines = verdict(run, record)
	print("\n".join(lines))
	return 0 if ok else 1


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
