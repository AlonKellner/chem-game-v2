#!/usr/bin/env python3
"""The colour names' reference colours (GAME_SPEC §13.18, Stage 273; docs/TDD_273_ACCESSIBILITY_COLOUR.md).

ISCC-NBS: each of its 267 Level 3 blocks' centroid (Kelly 1958, data/colour/kelly_1958.csv) in Munsell notation, its
Level 2 name (NBS SP 440), converted here to CIE XYZ under D65 (the white's Y 1) through the 1943 Munsell renotation
(Newhall, Nickerson and Judd; RIT's tables, data/colour/munsell_all.csv): written to data/colour_names.json, which the
game embeds and names a colour by (lab/colour_names.hpp). Run ahead, never during play.

  python3 -I tools/colour_names.py --write    # data/colour_names.json made again
  python3 -I tools/colour_names.py --check    # (ctest colour_names_source) the file is what the tables make, and the
                                              # conversion holds at the renotation's own points and its value scale
  python3 -I tools/colour_names.py --self-test  # (ctest colour_names_source_self_test) the check fires

The conversion (none of it fitted):
- a value's luminance factor by ASTM D1535's fifth-degree polynomial (the renotation's Y relative to smoked magnesium
  oxide, times 0.975: relative to the perfect diffuser);
- a colour's chromaticity at the renotation's whole values (and 0.2 to 0.8, RIT's extrapolation) linear in chroma between
  its grid's even chromas (chroma 0: Illuminant C's own white), then linear in hue between its 2.5-step neighbours, then
  linear in value between the grid's two values about it; a chroma past its hue's and value's last, extrapolated from the
  last two;
- XYZ under Illuminant C, to D65 by the Bradford transform.
"""
import argparse
import csv
import json
import math
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KELLY = os.path.join(ROOT, "data", "colour", "kelly_1958.csv")
RENOTATION = os.path.join(ROOT, "data", "colour", "munsell_all.csv")
OUT = os.path.join(ROOT, "data", "colour_names.json")

FAMILIES = ["R", "YR", "Y", "GY", "G", "BG", "B", "PB", "P", "RP"]
C_WHITE = (0.31006, 0.31616)  # Illuminant C's chromaticity (CIE 15)
WHITE_C = (0.98074, 1.0, 1.18232)  # XYZ of C, Y 1
WHITE_D65 = (0.95047, 1.0, 1.08883)  # XYZ of D65, Y 1
BRADFORD = ((0.8951, 0.2664, -0.1614), (-0.7502, 1.7135, 0.0367), (0.0389, -0.0685, 1.0296))
LEVEL2 = ["pink", "red", "yellowish pink", "reddish orange", "reddish brown", "orange", "brown", "orange yellow", "yellowish brown", "yellow",
	"olive brown", "greenish yellow", "olive", "yellow green", "olive green", "yellowish green", "green", "bluish green", "greenish blue", "blue",
	"purplish blue", "violet", "purple", "reddish purple", "purplish pink", "purplish red", "white", "gray", "black"]


def hue_position(hue):
	"""A Munsell hue ("5R", "10RP", "2.5GY") as a place on the circle of 100: R's 0 to 10, YR's 10 to 20, ... (10RP = 0R = 100)."""
	for family in sorted(FAMILIES, key=len, reverse=True):
		if hue.endswith(family):
			return (FAMILIES.index(family) * 10 + float(hue[: -len(family)])) % 100.0
	raise ValueError(f"not a Munsell hue: {hue}")


def d1535(v):
	"""ASTM D1535: a Munsell value's luminance factor (0 to 1, the perfect diffuser 1)."""
	return (1.1914 * v - 0.22533 * v**2 + 0.23352 * v**3 - 0.020484 * v**4 + 0.00081939 * v**5) / 100.0


def read_renotation(path=RENOTATION):
	grid = {}
	with open(path, newline="") as f:
		for row in csv.DictReader(f):
			key = (float(row["value"]), round(hue_position(row["hue"]), 4), float(row["chroma"]))
			grid[key] = (float(row["x"]), float(row["y"]), float(row["Y"]))
	return grid


class Renotation:
	def __init__(self, grid):
		self.grid = grid
		self.values = sorted({k[0] for k in grid})
		self.most = {}  # (value, hue): the largest chroma it has
		for v, h, c in grid:
			self.most[(v, h)] = max(self.most.get((v, h), 0.0), c)

	def at_chroma(self, v, h, c):
		"""xy at a grid value and hue, at any chroma."""
		if c <= 0.0:
			return C_WHITE
		top = self.most.get((v, h))
		if top is None:
			raise ValueError(f"no renotation at value {v}, hue {h}")

		def point(cc):
			return C_WHITE if cc == 0.0 else self.grid[(v, h, cc)][:2]

		if c > top:  # past the last: from the last two
			lo, hi = max(top - 2.0, 0.0), top
		else:
			lo = math.floor(c / 2.0) * 2.0
			hi = lo + 2.0 if lo < c else lo
			if hi == lo:
				return point(lo)
		p, q = point(lo), point(hi)
		t = (c - lo) / (hi - lo)
		return (p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1]))

	def at_value(self, v, hue, c):
		"""xy at a grid value, any hue and chroma."""
		h0 = math.floor(hue / 2.5) * 2.5
		h1 = h0 + 2.5
		t = (hue - h0) / 2.5
		p = self.at_chroma(v, round(h0 % 100.0, 4), c)
		if t == 0.0:
			return p
		q = self.at_chroma(v, round(h1 % 100.0, 4), c)
		return (p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1]))

	def xyY(self, hue, v, c):
		"""A Munsell colour's chromaticity under Illuminant C and its luminance factor."""
		if c == 0.0:
			return (C_WHITE[0], C_WHITE[1], d1535(v))
		lower = max([g for g in self.values if g <= v], default=self.values[0])
		upper = min([g for g in self.values if g >= v], default=self.values[-1])
		p = self.at_value(lower, hue, c)
		if upper == lower:
			return (p[0], p[1], d1535(v))
		q = self.at_value(upper, hue, c)
		t = (v - lower) / (upper - lower)
		return (p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1]), d1535(v))


def mul(m, v):
	return tuple(sum(m[i][k] * v[k] for k in range(3)) for i in range(3))


def inverse(m):
	a, b, c = m[0]
	d, e, f = m[1]
	g, h, i = m[2]
	det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g)
	return ((( e * i - f * h) / det, -(b * i - c * h) / det, (b * f - c * e) / det),
		(-(d * i - f * g) / det, (a * i - c * g) / det, -(a * f - c * d) / det),
		(( d * h - e * g) / det, -(a * h - b * g) / det, (a * e - b * d) / det))


def c_to_d65(xyz):
	"""Bradford: a colour seen under C, as seen under D65."""
	src, dst = mul(BRADFORD, WHITE_C), mul(BRADFORD, WHITE_D65)
	cone = mul(BRADFORD, xyz)
	return mul(inverse(BRADFORD), tuple(cone[k] * dst[k] / src[k] for k in range(3)))


def xyz_of(hue, value, chroma, renotation):
	x, y, big_y = renotation.xyY(0.0 if hue == "N" else hue_position(hue), value, chroma)
	return c_to_d65((x * big_y / y, big_y, (1.0 - x - y) * big_y / y))


def make():
	renotation = Renotation(read_renotation())
	blocks = []
	with open(KELLY, newline="") as f:
		for row in csv.DictReader(f):
			xyz = xyz_of(row["hue"], float(row["value"]), float(row["chroma"]), renotation)
			blocks.append({"n": int(row["n"]), "name": row["level3"], "level2": row["level2"], "xyz": [round(v, 6) for v in xyz]})
	return {
		"format": "chem-colour-names/1",
		"note": "GAME_SPEC §13.18 (Stage 273): ISCC-NBS's Level 2 names (NBS SP 440) and its 267 Level 3 blocks' centroids (Kelly 1958, J. Res. NBS 61, 427), each as CIE XYZ under D65 (the white's Y 1), converted by tools/colour_names.py through the 1943 Munsell renotation; a colour is named by its nearest block's Level 2 name",
		"level2": LEVEL2,
		"blocks": blocks,
	}


def text(made):
	return json.dumps(made, indent="\t", ensure_ascii=False) + "\n"


def check(file_text=None, value_scale=None):
	"""What is wrong ([] nothing); `file_text` and `value_scale` stand in for the file and D1535 (the self-test's)."""
	scale = value_scale or d1535
	errors = []
	grid = read_renotation()
	renotation = Renotation(grid)
	# the renotation's own points come back to themselves (every value, hue and chroma of its grid)
	for (v, h, c), (x, y, _) in grid.items():
		px, py, _ = renotation.xyY(h, v, c)
		if abs(px - x) > 1e-12 or abs(py - y) > 1e-12:
			errors.append(f"renotation {h} {v}/{c}: {px:.4f},{py:.4f} not its own {x:.4f},{y:.4f}")
			break
	# the value scale: the renotation's Y (relative to magnesium oxide) times 0.975 is D1535's, at its whole values
	for (v, h, c), (_, _, big_y) in grid.items():
		if v >= 1.0 and v == int(v) and abs(big_y * 0.975 / 100.0 - scale(v)) > 0.0006:
			errors.append(f"value {v}: the renotation's Y {big_y} is not D1535's {scale(v) * 100 / 0.975:.3f}")
			break
	# the adaptation keeps white white
	w = c_to_d65(WHITE_C)
	if max(abs(w[k] - WHITE_D65[k]) for k in range(3)) > 1e-9:
		errors.append(f"C's white adapted is {w}, not D65's")
	made = make()
	names = {b["level2"] for b in made["blocks"]}
	if names != set(LEVEL2) or len(made["blocks"]) != 267:
		errors.append(f"{len(made['blocks'])} blocks, Level 2 names {sorted(names ^ set(LEVEL2))} out of place")
	if file_text is None:
		with open(OUT, encoding="utf-8") as f:
			file_text = f.read()
	if file_text != text(made):
		errors.append(f"{os.path.relpath(OUT, ROOT)} is not what the tables make: python3 -I tools/colour_names.py --write")
	return errors


def self_test():
	"""The check fires: on a file with one number moved, and on a value scale that is not D1535's."""
	with open(OUT, encoding="utf-8") as f:
		good = f.read()
	assert not check(), "the repository itself must pass first"
	moved = good.replace(json.dumps(make()["blocks"][10]["xyz"][0]), json.dumps(make()["blocks"][10]["xyz"][0] + 0.01), 1)
	assert moved != good and any("not what the tables make" in e for e in check(file_text=moved)), "a moved number not found"
	assert any("not D1535" in e for e in check(value_scale=lambda v: d1535(v) * 1.01)), "a wrong value scale not found"
	print("colour names: the check fires on a moved number and a wrong value scale")


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--write", action="store_true")
	parser.add_argument("--check", action="store_true")
	parser.add_argument("--self-test", action="store_true")
	args = parser.parse_args()
	if args.self_test:
		self_test()
		return
	if args.write:
		with open(OUT, "w", encoding="utf-8") as f:
			f.write(text(make()))
		print(f"wrote {os.path.relpath(OUT, ROOT)}")
	if args.check or not args.write:
		errors = check()
		for e in errors:
			print("colour names:", e)
		if errors:
			sys.exit(1)
		print("colour names: the file is what the tables make; the renotation's points and value scale hold")


if __name__ == "__main__":
	main()
