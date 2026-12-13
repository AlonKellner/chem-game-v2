#!/usr/bin/env python3
"""The screenshots' O4 against a record of the pixels that stand off (Stage 442; `make screenshots`).

At each of its shots `make screenshots` holds the GPU's settled picture of the optical pass to what each pixel should
show (GAME_SPEC §18: O4) and prints a line: the pixels in bodies, the largest difference on the eye metric, where, and
how many are visibly off (above 8). Some have been off since Stage 290 (TDD 294: one to six pixels at the rim of the
flask held over the burner, in nine of the shots), so every run failed, and a run that failed told nothing: a new pixel
off was not seen among them. The pixels that stand are recorded here, a count a shot (bench/o4/screenshots.json); a run
fails where a shot has more visibly off than its record, or a recorded shot was not reached. The count varies from run
to run (the pour panel's 11 to 16 in six runs, the infrared view's 1 to 7): the record is each shot's most over the runs
it was written from, and a write adds a run's to it (each shot's most of the two); to start it again, remove it first.

  o4_record.py check LOG [--record FILE] [--status N]   # the verdict (N: the Godot runs' own exit, 0 or not)
  o4_record.py write LOG [LOG...] [--record FILE]       # runs' lines into the record: each shot's most
  o4_record.py --self-test
"""
import json
import os
import re
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RECORD = os.path.join(ROOT, "bench", "o4", "screenshots.json")
LINE = re.compile(r"^O4 (\S+): (\d+) pixels in bodies, the largest difference (\d+) on the eye metric \(at (-?\d+), (-?\d+)\), (\d+) visible")
NOTE = ("The pixels each of make screenshots' shots shows visibly off (O4, above 8 on the eye metric) and that stand "
		"(Stage 442; tools/o4_record.py): a run fails only where a shot has more. Since Stage 290 the rim of the flask "
		"held over the burner (TDD 294). Each shot's most over the runs it was written from (the count varies from run to run); "
		"make screenshots O4_WRITE=1 adds a run's.")


def read(text):
	"""Each shot's line: name -> (covered, worst, visible); the last line of a name stands."""
	shots = {}
	for line in text.splitlines():
		m = LINE.match(line.strip())
		if m:
			shots[m.group(1)] = (int(m.group(2)), int(m.group(3)), int(m.group(6)))
	return shots


def verdict(shots, record, status=0, path=RECORD):
	"""(ok, lines): the run against the record."""
	lines, ok = [], status == 0
	if status != 0:
		lines.append("O4 record: the Godot run failed (exit %d): its own errors above" % status)
	if not shots:
		lines.append("O4 record: no shot's O4 line in the log (headless, or the pass flat?): nothing held")
		return False, lines
	for name in sorted(set(shots) | set(record)):
		stand = record.get(name, 0)
		if name not in shots:
			ok = False
			lines.append("O4 %s: recorded, not reached" % name)
			continue
		covered, worst, visible = shots[name]
		if visible > stand:
			ok = False
			lines.append("O4 %s: %d visibly off, %d recorded: NEW (the largest difference %d)" % (name, visible, stand, worst))
	off = sum(v for _, _, v in shots.values())
	lines.append("O4 record: %s: %d shots, %d pixels visibly off, %d recorded (%s)" % ("ok" if ok else "FAILED", len(shots), off,
			sum(record.values()), os.path.relpath(path, ROOT)))
	return ok, lines


def load(path):
	if not os.path.exists(path):
		return {}
	return {k: int(v) for k, v in json.load(open(path))["shots"].items()}


def save(path, shots):
	os.makedirs(os.path.dirname(path), exist_ok=True)
	with open(path, "w") as f:
		json.dump({"note": NOTE, "shots": {k: shots[k][2] for k in sorted(shots)}}, f, indent="\t")
		f.write("\n")


def self_test():
	log = "\n".join([
		"O4 1_set_up: 500000 pixels in bodies, the largest difference 4 on the eye metric (at 10, 20), 0 visible",
		"O4 4_boiling: 600000 pixels in bodies, the largest difference 14 on the eye metric (at 900, 610), 3 visible",
		"noise"])
	shots = read(log)
	assert shots == {"1_set_up": (500000, 4, 0), "4_boiling": (600000, 14, 3)}, shots
	assert verdict(shots, {"4_boiling": 3})[0]
	assert verdict(shots, {"4_boiling": 5})[0] # fewer: no failure (the count varies from run to run)
	assert not verdict(shots, {"4_boiling": 2})[0] # one more than stands
	assert not verdict(shots, {})[0] # none recorded: every visible pixel new
	assert not verdict(shots, {"4_boiling": 3, "9_circuit_open": 0})[0] # a recorded shot not reached
	assert not verdict(shots, {"4_boiling": 3}, status=1)[0] # the run's own failure stands
	assert not verdict({}, {})[0] # nothing held is no pass
	with tempfile.TemporaryDirectory() as d:
		path = os.path.join(d, "o4", "r.json")
		save(path, shots)
		assert load(path) == {"1_set_up": 0, "4_boiling": 3}
		assert verdict(shots, load(path))[0]
		log = os.path.join(d, "run.log")
		open(log, "w").write("O4 4_boiling: 600000 pixels in bodies, the largest difference 9 on the eye metric (at 1, 2), 1 visible\n")
		assert main(["write", log, "--record", path]) == 0
		assert load(path)["4_boiling"] == 3 # a write only adds to the record
		other = os.path.join(d, "other.log")
		open(other, "w").write("O4 4_boiling: 600000 pixels in bodies, the largest difference 9 on the eye metric (at 1, 2), 5 visible\n")
		assert main(["write", log, other, "--record", path]) == 0
		assert load(path)["4_boiling"] == 5 # each shot's most over the runs
	assert load(RECORD) is not None # the kept record reads
	print("o4_record: self-test passed")


def main(argv):
	if argv[:1] == ["--self-test"]:
		self_test()
		return 0
	if len(argv) < 2 or argv[0] not in ("check", "write"):
		print(__doc__)
		return 2
	record, status = RECORD, 0
	for i, a in enumerate(argv):
		if a == "--record":
			record = argv[i + 1]
		if a == "--status":
			status = int(argv[i + 1])
	logs = [a for i, a in enumerate(argv[1:], 1) if not a.startswith("--") and argv[i - 1] not in ("--record", "--status")]
	shots = read(open(logs[0], errors="replace").read())
	if argv[0] == "write":
		for name, visible in load(record).items(): # (the record's own: a write only adds to it)
			logs_shots = shots.get(name)
			if logs_shots is not None:
				shots[name] = (logs_shots[0], logs_shots[1], max(logs_shots[2], visible))
		for log in logs[1:]: # each shot's most over the runs
			for name, (covered, worst, visible) in read(open(log, errors="replace").read()).items():
				was = shots.get(name, (covered, worst, 0))
				shots[name] = (covered, max(worst, was[1]), max(visible, was[2]))
		if not shots or status != 0:
			print("O4 record: nothing written: %s" % ("the run failed" if status != 0 else "no shot's line in the log"))
			return 1
		save(record, shots)
		print("O4 record: written from %d run(s), %d shots, %d pixels visibly off (%s)" % (len(logs), len(shots), sum(v for _, _, v in shots.values()), record))
		return 0
	ok, lines = verdict(shots, load(record), status, record)
	print("\n".join(lines))
	return 0 if ok else 1


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
