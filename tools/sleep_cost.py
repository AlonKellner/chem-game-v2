#!/usr/bin/env python3
"""(Stage 1079, GAME_SPEC §13.23) What the game costs asleep against awake, and how soon a key wakes it.

The game opened in a window (time-limited, alone on the GPU: tools/slots.py gpu; silent: --audio-driver Dummy, never
the speakers) with `-- --sleep-probe`: the host stays awake 15 s, sleeps 20 s (as Z puts it to sleep), then a key is
given and it runs 5 s more (native/hosts/godot/chem_lab.cpp, ChemLab::sleep_probe). Its lines ("SLEEP awake 15.0 s
1800 frames 0.0 ms") give each phase's frames drawn and the waking's milliseconds; the process's CPU time, read with ps
four times a second, gives each phase's share of one core.

  sleep_cost.py [--godot PATH]   (make sleep-cost)
  sleep_cost.py --self-test
"""
import os
import re
import subprocess
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from own_user import own_user # noqa: E402
LIMIT_S = 90
LINE = re.compile(r"^SLEEP (\w+) ([\d.]+) s (\d+) frames ([\d.]+) ms$")


def cpu_seconds(text):
	"""ps's cumulative CPU time ("1:02.50", "0:00.03", "1-02:03:04"): seconds."""
	text = text.strip()
	days = 0
	if "-" in text:
		d, text = text.split("-", 1)
		days = int(d)
	parts = [float(p) for p in text.split(":")]
	seconds = 0.0
	for p in parts:
		seconds = seconds * 60.0 + p
	return days * 86400.0 + seconds


def phases(lines, samples):
	"""Each phase the host said (awake, asleep, after): its seconds, frames, frames a second, CPU share (of one core) and
	the waking's ms. lines: (wall time, line); samples: (wall time, CPU seconds)."""
	out = []
	start = next((t for t, l in lines if l.strip() == "SLEEP begin"), None)

	def cpu_at(t):
		best = min(samples, key=lambda s: abs(s[0] - t)) if samples else (t, 0.0)
		return best[1]

	last = start
	for t, l in lines:
		m = LINE.match(l.strip())
		if not m or last is None:
			continue
		what, secs, frames, ms = m.group(1), float(m.group(2)), int(m.group(3)), float(m.group(4))
		used = cpu_at(t) - cpu_at(last)
		out.append({"phase": what, "s": secs, "frames": frames, "fps": frames / secs if secs > 0 else 0.0,
			"cpu": 100.0 * used / max(t - last, 1e-9), "ms": ms})
		last = t
	return out


def table(rows):
	said = ["%-8s %7s %7s %8s %7s %9s" % ("phase", "s", "frames", "frame/s", "CPU %", "waking ms")]
	for r in rows:
		said.append("%-8s %7.1f %7d %8.1f %7.1f %9s" % (r["phase"], r["s"], r["frames"], r["fps"], r["cpu"], "%.1f" % r["ms"] if r["phase"] == "woke" else ""))
	return said


def run(godot):
	with own_user() as own: # (Stage 1733: never the player's folder)
		return run_on(godot, own)


def run_on(godot, own):
	command = [sys.executable, "-I", os.path.join(ROOT, "tools", "slots.py"), "gpu", "--name", "sleep-cost", "--",
		"perl", "-e", "alarm %d; exec @ARGV" % LIMIT_S, *own.words, godot, "--audio-driver", "Dummy", "--path", os.path.join(ROOT, "engines", "godot"), "--", "--sleep-probe"]
	proc = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, cwd=ROOT)
	lines, samples = [], []

	def read():
		for line in proc.stdout:
			lines.append((time.monotonic(), line))

	reader = threading.Thread(target=read, daemon=True)
	reader.start()
	game = None
	while proc.poll() is None:
		if game is None: # (slots.py's child: perl, which became the game)
			kids = subprocess.run(["pgrep", "-P", str(proc.pid)], capture_output=True, text=True).stdout.split()
			game = kids[0] if kids else None
		if game is not None:
			cpu = subprocess.run(["ps", "-o", "time=", "-p", game], capture_output=True, text=True).stdout
			if cpu.strip():
				samples.append((time.monotonic(), cpu_seconds(cpu)))
		time.sleep(0.25)
	reader.join(timeout=5)
	return lines, samples, proc.returncode


def self_test():
	assert cpu_seconds("0:00.03") == 0.03
	assert abs(cpu_seconds("1:02.50") - 62.5) < 1e-9
	assert cpu_seconds("1-00:00:01") == 86401.0
	lines = [(0.0, "SLEEP begin\n"), (15.0, "SLEEP awake 15.000 s 1800 frames 0.0 ms\n"), (15.6, "SLEEP dozed 0.600 s 60 frames 0.0 ms\n"),
		(35.6, "SLEEP asleep 20.000 s 1 frames 0.0 ms\n"), (35.65, "SLEEP woke 0.050 s 1 frames 48.0 ms\n")]
	samples = [(0.0, 1.0), (15.0, 13.0), (15.6, 13.5), (35.6, 13.7), (35.65, 13.71)]
	rows = phases(lines, samples)
	assert [r["phase"] for r in rows] == ["awake", "dozed", "asleep", "woke"], rows
	assert abs(rows[0]["cpu"] - 80.0) < 1e-6 and abs(rows[0]["fps"] - 120.0) < 1e-6
	assert abs(rows[2]["cpu"] - 1.0) < 1e-6 and rows[2]["frames"] == 1
	assert rows[3]["ms"] == 48.0
	assert len(table(rows)) == 5
	print("sleep_cost: self-test passed")
	return 0


def main():
	args = sys.argv[1:]
	if "--self-test" in args:
		return self_test()
	godot = args[args.index("--godot") + 1] if "--godot" in args else "godot"
	lines, samples, code = run(godot)
	rows = phases(lines, samples)
	print("\n".join(table(rows)))
	if not any(r["phase"] == "woke" for r in rows):
		print("sleep_cost: the probe did not finish (exit %s); its last lines:" % code)
		print("".join(l for _, l in lines[-15:]))
		return 1
	return 0


if __name__ == "__main__":
	sys.exit(main())
