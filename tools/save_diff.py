#!/usr/bin/env python3
"""(Stage 254, R-CORE-3) Two of the lab's saves compared field by field: what two builds' digests differ by.

  save_diff.py A B [--all]     every field that differs, grouped by its path with indices as *: how many, the first,
                               and for a float (a save keeps a double's bits, "f<16 hex>") the most it moved, in units
                               in the last place and relatively; ends 1 when any differs
  save_diff.py --self-test

The saves come from `chem_tool run SESSION --save-at N FILE` (N = -1: the lab as opened), one per build: the Mac's,
Linux's, the web's (determinism.yml).
"""
import json
import re
import struct
import sys


def as_float(value):
	"""a save's float ("f" and its 16 hex bits) as a Python float, else None"""
	if isinstance(value, str) and len(value) == 17 and value[0] == "f" and re.fullmatch(r"[0-9a-f]{16}", value[1:]):
		return struct.unpack(">d", bytes.fromhex(value[1:]))[0]
	return None


def ulps(a, b):
	"""how many doubles lie between a and b (their bits' distance, signs taken as ordered)"""
	def ordered(x):
		n = struct.unpack(">q", struct.pack(">d", x))[0]
		return n if n >= 0 else -(n & 0x7FFFFFFFFFFFFFFF)
	return abs(ordered(a) - ordered(b))


def walk(a, b, path, out):
	if type(a) is not type(b):
		out.append((path, a, b))
	elif isinstance(a, dict):
		for k in sorted(set(a) | set(b)):
			walk(a.get(k), b.get(k), f"{path}.{k}", out)
	elif isinstance(a, list):
		if len(a) != len(b):
			out.append((f"{path}[len]", len(a), len(b)))
		for i, (x, y) in enumerate(zip(a, b)):
			walk(x, y, f"{path}[{i}]", out)
	elif a != b:
		out.append((path, a, b))


def differences(a, b):
	out = []
	walk(a, b, "", out)
	return out


def grouped(diffs):
	"""(pattern, count, first path, first a, first b, most ulps, most relative), in the order first met"""
	groups = {}
	for path, a, b in diffs:
		key = re.sub(r"\[\d+\]", "[*]", path)
		g = groups.setdefault(key, {"n": 0, "first": (path, a, b), "ulps": 0, "rel": 0.0})
		g["n"] += 1
		fa, fb = as_float(a), as_float(b)
		if fa is not None and fb is not None:
			g["ulps"] = max(g["ulps"], ulps(fa, fb))
			scale = max(abs(fa), abs(fb))
			if scale > 0:
				g["rel"] = max(g["rel"], abs(fa - fb) / scale)
	return [(k, g["n"], *g["first"], g["ulps"], g["rel"]) for k, g in groups.items()]


def shown(v):
	f = as_float(v)
	return repr(f) if f is not None else json.dumps(v)[:60]


def report(a, b, show_all=False):
	diffs = differences(a, b)
	if not diffs:
		print("the same, field for field")
		return 0
	rows = grouped(diffs)
	print(f"{len(diffs)} fields differ, in {len(rows)} kinds of field")
	for key, n, path, x, y, u, rel in rows if show_all else rows[:40]:
		moved = f", the most {u} ulp ({rel:.2e})" if u else ""
		print(f"  {key}: {n}{moved}; first {path}: {shown(x)} against {shown(y)}")
	if not show_all and len(rows) > 40:
		print(f"  ... {len(rows) - 40} more kinds (--all)")
	return 1


def self_test():
	one = "f3ff0000000000000"  # 1.0
	next_one = "f3ff0000000000001"
	assert as_float(one) == 1.0 and as_float("x") is None
	assert ulps(1.0, as_float(next_one)) == 1 and ulps(-0.0, 0.0) == 0
	a = {"cells": [{"t": one, "n": 3}, {"t": one, "n": 4}], "id": "x"}
	b = {"cells": [{"t": next_one, "n": 3}, {"t": one, "n": 5}], "id": "x"}
	rows = grouped(differences(a, b))
	assert [(r[0], r[1]) for r in rows] == [(".cells[*].t", 1), (".cells[*].n", 1)], rows
	assert rows[0][5] == 1
	assert differences(a, a) == []
	assert differences({"l": [1]}, {"l": [1, 2]}) == [(".l[len]", 1, 2)]
	print("save_diff: self-test passed")
	return 0


def main(argv):
	if argv[:1] == ["--self-test"]:
		return self_test()
	files = [x for x in argv if not x.startswith("--")]
	if len(files) != 2:
		print(__doc__)
		return 2
	with open(files[0]) as f:
		a = json.load(f)
	with open(files[1]) as f:
		b = json.load(f)
	return report(a, b, "--all" in argv)


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
