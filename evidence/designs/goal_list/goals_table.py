#!/usr/bin/env python3
# Stage 1722 (B): every puzzle's goals, today's name -> the concrete words its terms really require.
# python3 -I goals_table.py [--check]   (writes goals_table.md beside it; --check fails if a number in a sentence is not its term's)
import glob, json, os, re, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
AM = {"H": 1.008, "C": 12.011, "N": 14.007, "O": 15.999, "Na": 22.990, "Mg": 24.305, "Al": 26.982, "Si": 28.086, "S": 32.06,
	  "Cl": 35.45, "K": 39.098, "Ca": 40.078, "Fe": 55.845, "Cu": 63.546, "Zn": 65.38, "Ba": 137.327, "I": 126.904, "Pb": 207.2, "Br": 79.904}
SP = {s["id"]: s for s in json.load(open(os.path.join(ROOT, "data/species.json")))["species"]}
SRC = {"calcium_ion": "calcium_carbonate"}  # an ion told as the chalk it came from, where one source is the puzzle's own


def molar(sid):
	f = SP.get(sid, {}).get("formula")
	if not f:
		return None
	f = re.sub(r"[+-]\d*$", "", f.replace("·", ""))
	def grp(s):
		tot = 0.0
		for m in re.finditer(r"\(([^()]*)\)(\d*)|([A-Z][a-z]?)(\d*)", s):
			if m.group(1) is not None:
				tot += grp(m.group(1)) * int(m.group(2) or 1)
			else:
				if m.group(3) not in AM:
					return None
				tot += AM[m.group(3)] * int(m.group(4) or 1)
		return tot
	try:
		return grp(f)
	except TypeError:
		return None


def num(v):
	return f"{v:g}"


def term_words(t):
	q, cmp_ = t["quantity"], t["compare"]
	what, meas = q["what"], q.get("measure")
	if cmp_ == "between":
		lo, hi = t["values"]
		return f"{what.replace('_', ' ')} between {num(lo)} and {num(hi)} mL resting"
	v = t["value"]
	name = what.replace("_", " ")
	how = {"at_least": "at least", "at_most": "at most", "below": "below", "above": "above"}.get(cmp_, cmp_)
	if what == "worn":
		return f"{meas.replace('_', ' ')} worn" if v >= 1 else f"{meas.replace('_', ' ')} not worn"
	if what == "worn_throughout":
		return f"{meas.replace('_', ' ')} worn the whole way"
	if what == "on_mark":
		return f"standing on {meas.replace('_', ' ')}"
	if what in ("hands", "eyes", "body", "lungs"):
		return f"{what} bar {how} {num(round(v * 100))} %"
	if meas == "g":
		return f"{how} {num(v)} g of {name}"
	if meas == "mol":
		m = molar(what)
		g = f" = {num(round(v * m, 3))} g" if m else ""
		src = SRC.get(what)
		ms = molar(src) if src else None
		s = f" = {num(round(v * ms, 3))} g {src.replace('_', ' ')}" if ms else ""
		return f"{how} {num(v)} mol {name}{g}{s}"
	units = {"celsius": "°C", "gas_ml": "mL of gas", "liquid_ml": "mL of liquid", "solid_ml": "mL of solid", "free_ml": "mL free", "mass_g": "g on the scales"}
	if what in units:
		return f"{how} {num(v)} {units[what]}"
	if what == "ph":
		return f"pH {how} {num(v)}"
	return f"{name} {how} {num(v)}"


def main():
	rows = ["| puzzle | secret | slot | id | today's name | new concrete words (what the terms require) |", "|---|---|---|---|---|---|"]
	n = bad = 0
	for p in sorted(glob.glob(os.path.join(ROOT, "data/puzzles/*.json"))):
		d = json.load(open(p))
		pid = os.path.basename(p)[:-5]
		for g in d.get("goals", []):
			words = "; ".join(term_words(t) for t in g.get("terms", []))
			for t in g.get("terms", []):  # the check: each term's number is in the sentence
				vs = t.get("values", [t.get("value")])
				if t["quantity"]["what"] in ("hands", "eyes", "body", "lungs", "worn", "worn_throughout", "on_mark"):
					vs = []
				if any(num(v) not in words for v in vs):
					bad += 1
			n += 1
			rows.append(f"| {pid} | {'yes' if d.get('secret') else ''} | {g.get('slot', '')} | {g['id']} | {g['name']} | {words} |")
	open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "goals_table.md"), "w").write("\n".join(rows) + "\n")
	print(n, "goals;", bad, "numbers not held")
	if "--check" in sys.argv and bad:
		sys.exit(1)


main()
