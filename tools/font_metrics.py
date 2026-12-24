#!/usr/bin/env python3
"""The screen's font's advances (GAME_SPEC §13.24 Text in runs, Stage 1240; docs/TDD_1240_FONT_AND_SPANS.md).

The game draws its text in one bundled open font (data/fonts/, Open Sans, SIL OFL 1.1): its SemiBold the regular face
(the face Godot 4.7 itself falls back to), its Bold the face of names. This reads each face's TrueType tables (head,
hhea, hmtx, cmap) and writes data/font_metrics.json: each face's units per em, its ascender and descender, the advance of its .notdef glyph (what a
character it has not is measured by) and the advance of every character the game draws that it holds, in font units.
The game embeds the file and measures a string by it (lab/text_metrics.hpp): the sum of its characters' advances, the
host drawing with kerning and ligatures off. Run ahead, never during play.

  python3 -I tools/font_metrics.py --write      # data/font_metrics.json made again from the fonts
  python3 -I tools/font_metrics.py --check      # (ctest font_metrics_source) the file is what the fonts hold
  python3 -I tools/font_metrics.py --self-test  # (ctest font_metrics_source_self_test) the check fires
"""
import argparse
import copy
import hashlib
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "data")
OUT = os.path.join(DATA, "font_metrics.json")
FACES = (("regular", "fonts/OpenSans-SemiBold.ttf"), ("bold", "fonts/OpenSans-Bold.ttf"))
# the blocks the game's text draws from: Basic Latin's printable, Latin-1 and Extended-A, the combining marks, Greek,
# general punctuation, super- and subscripts, letterlike symbols, arrows, mathematical operators, box drawing (a sweep of
# data/ and native/ for characters past ASCII, Stage 1240, found none outside them); those a face holds are listed
BLOCKS = ((0x20, 0x7E), (0xA0, 0x17F), (0x300, 0x36F), (0x370, 0x3FF), (0x2000, 0x206F), (0x2070, 0x209F), (0x2100, 0x214F),
	(0x2190, 0x21FF), (0x2200, 0x22FF), (0x2500, 0x257F))


def tables(blob):
	"""The font's table directory: {tag: bytes}."""
	count = struct.unpack(">H", blob[4:6])[0]
	out = {}
	for k in range(count):
		tag, _, offset, length = struct.unpack(">4sIII", blob[12 + 16 * k:28 + 16 * k])
		out[tag.decode("latin-1")] = blob[offset:offset + length]
	return out


def cmap(table):
	"""{codepoint: glyph} from the Unicode subtables (formats 4 and 12; 12 preferred, it holds the most)."""
	count = struct.unpack(">H", table[2:4])[0]
	best = {}
	for k in range(count):
		platform, encoding, offset = struct.unpack(">HHI", table[4 + 8 * k:12 + 8 * k])
		if not (platform == 0 or (platform == 3 and encoding in (1, 10))):
			continue
		form = struct.unpack(">H", table[offset:offset + 2])[0]
		if form in best:
			continue
		m = {}
		if form == 4:
			segs = struct.unpack(">H", table[offset + 6:offset + 8])[0] // 2
			at = offset + 14
			ends = struct.unpack(f">{segs}H", table[at:at + 2 * segs])
			at += 2 * segs + 2
			starts = struct.unpack(f">{segs}H", table[at:at + 2 * segs])
			at += 2 * segs
			deltas = struct.unpack(f">{segs}h", table[at:at + 2 * segs])
			at += 2 * segs
			range_at = at
			ranges = struct.unpack(f">{segs}H", table[at:at + 2 * segs])
			for s in range(segs):
				for c in range(starts[s], ends[s] + 1):
					if c == 0xFFFF:
						continue
					if ranges[s] == 0:
						g = (c + deltas[s]) & 0xFFFF
					else:
						p = range_at + 2 * s + ranges[s] + 2 * (c - starts[s])
						g = struct.unpack(">H", table[p:p + 2])[0]
						g = (g + deltas[s]) & 0xFFFF if g else 0
					if g:
						m[c] = g
		elif form == 12:
			groups = struct.unpack(">I", table[offset + 12:offset + 16])[0]
			for k2 in range(groups):
				first, last, glyph = struct.unpack(">III", table[offset + 16 + 12 * k2:offset + 28 + 12 * k2])
				for c in range(first, last + 1):
					m[c] = glyph + c - first
		else:
			continue
		best[form] = m
	return best.get(12) or best.get(4) or {}


def advances(t):
	"""Every glyph's advance width, font units (hmtx; past numberOfHMetrics, the last one's)."""
	hmetrics = struct.unpack(">H", t["hhea"][34:36])[0]
	glyphs = struct.unpack(">H", t["maxp"][4:6])[0]
	widths = [struct.unpack(">H", t["hmtx"][4 * k:4 * k + 2])[0] for k in range(hmetrics)]
	return widths + [widths[-1]] * (glyphs - hmetrics)


def face(rel):
	path = os.path.join(DATA, rel)
	with open(path, "rb") as f:
		blob = f.read()
	t = tables(blob)
	upem = struct.unpack(">H", t["head"][18:20])[0]
	ascender, descender = struct.unpack(">hh", t["hhea"][4:8])
	widths = advances(t)
	m = cmap(t["cmap"])
	ranges = []
	for lo, hi in BLOCKS:
		run = None
		for c in range(lo, hi + 1):
			if c in m:
				if run is None or run["first"] + len(run["advances"]) != c:
					run = {"first": c, "advances": []}
					ranges.append(run)
				run["advances"].append(widths[m[c]])
			else:
				run = None
	return {"file": rel, "sha256": hashlib.sha256(blob).hexdigest(), "units_per_em": upem, "ascender": ascender, "descender": -descender, "notdef": widths[0],
		"ranges": ranges}


def made():
	return {
		"format": "chem-font-metrics/1",
		"note": "Made by tools/font_metrics.py from data/fonts/ (Stage 1240): each face's units per em, its ascender and descender (hhea), its .notdef glyph's advance, and the advance of every character of the game's blocks it holds (runs of codepoints from `first`), in font units. Not edited by hand.",
		"faces": [dict(id=i, **face(rel)) for i, rel in FACES],
	}


def check(have, want):
	""""" when the file is what the fonts make, else what differs."""
	if have.get("format") != want["format"]:
		return "font_metrics.json: not chem-font-metrics/1"
	hf = {f.get("id"): f for f in have.get("faces", [])}
	for w in want["faces"]:
		h = hf.get(w["id"])
		if h is None:
			return f"font_metrics.json: no face {w['id']}"
		for key in ("file", "sha256", "units_per_em", "ascender", "descender", "notdef", "ranges"):
			if h.get(key) != w[key]:
				return f"font_metrics.json: face {w['id']}'s {key} is not its font's ({w['file']}): python3 -I tools/font_metrics.py --write"
	if len(hf) != len(want["faces"]):
		return "font_metrics.json: a face no font makes"
	return ""


def self_test():
	want = made()
	assert check(copy.deepcopy(want), want) == ""
	bad = copy.deepcopy(want)
	bad["faces"][0]["ranges"][0]["advances"][33] += 1  # 'A''s advance moved by a unit
	assert "ranges" in check(bad, want), check(bad, want)
	bad = copy.deepcopy(want)
	bad["faces"][1]["units_per_em"] = 1000
	assert "units_per_em" in check(bad, want)
	bad = copy.deepcopy(want)
	bad["faces"][0]["sha256"] = "0" * 64
	assert "sha256" in check(bad, want)
	bad = copy.deepcopy(want)
	del bad["faces"][1]
	assert "no face bold" in check(bad, want)
	# the reader itself: Open Sans' 'A' and 'i' as its hmtx has them, and it holds the subscript digits but not the arrows
	regular = want["faces"][0]
	at = {r["first"] + k: a for r in regular["ranges"] for k, a in enumerate(r["advances"])}
	assert regular["units_per_em"] == 2048 and at[ord("A")] > at[ord("i")] > 0 and 0x2082 in at, (regular["units_per_em"], at.get(ord("A")))
	print("font_metrics self-test: every check fires")


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--write", action="store_true")
	parser.add_argument("--check", action="store_true")
	parser.add_argument("--self-test", action="store_true")
	args = parser.parse_args()
	if args.self_test:
		self_test()
		return 0
	want = made()
	if args.write:
		text = json.dumps(want, indent=1, ensure_ascii=False)
		# (each run's advances on one line)
		text = re.sub(r"\[\s*(-?\d+(?:,\s*-?\d+)*)\s*\]", lambda m: "[" + ", ".join(re.split(r",\s*", m.group(1))) + "]", text)
		with open(OUT, "w", encoding="utf-8") as f:
			f.write(text + "\n")
		print(f"wrote {os.path.relpath(OUT, ROOT)}")
		return 0
	with open(OUT, encoding="utf-8") as f:
		why = check(json.load(f), want)
	if why:
		print(why, file=sys.stderr)
		return 1
	print("font_metrics.json: what the fonts hold")
	return 0


if __name__ == "__main__":
	sys.exit(main())
