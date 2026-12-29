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


# ---- the label (Judge's rules, request 1914): an amount first in g or mL of the substance as the player knows it on this bench,
# never under the term, never more than 5 % over; purity in a word; a trace limit is "no X"; no mol.
import math
SHORT = {"calcium_carbonate": "chalk", "sodium_chloride": "salt", "potassium_nitrate": "saltpetre", "iron_iii_hydroxide": "rust",
		 "copper_hydroxide": "blue flakes", "zinc_hydroxide": "zinc white", "aluminium_hydroxide": "white solid", "barium_sulfate": "barium white",
		 "quartz": "sand", "kaolinite": "clay", "copper_oxide": "black oxide", "ammonium_chloride": "sal ammoniac", "iodine": "iodine",
		 "pink_rock_salt": "pink salt", "nylon_66": "bead", "cyclohexane": "oil", "iron_iii_ion": "iron", "iron_hydroxo_ion": "iron",
		 "copper_ammine_4": "copper in ammonia", "bromothymol_blue_dianion": "blue dye", "magnesium": "magnesium", "aluminium": "aluminium",
		 "iron": "iron", "lead": "lead", "copper": "copper", "water": "water", "ice": "ice", "nitrate_ion": "nitrate",
		 "chloride_ion": "chloride", "sodium_ion": "sodium", "potassium_ion": "potassium", "calcium_ion": "calcium", "sulfate_ion": "sulfate",
		 "barium_ion": "barium", "bicarbonate_ion": "bicarbonate", "copper_ion": "copper"}
# an ion told as what the player holds: (words, the stuff's molar mass, the ion's share of it)
ION = {"calcium_ion": ("dissolved chalk", 100.09), "potassium_ion": ("dissolved saltpetre", 101.10), "copper_ion": ("dissolved copper", 63.546),
	   "sodium_ion": ("dissolved salt", 58.44), "chloride_ion": ("acid", 36.46), "bicarbonate_ion": ("bicarbonate", 84.01), "copper_ammine_4": ("copper", 63.546)}
ION_BY_PUZZLE = {("acid_water_base", "sodium_ion"): ("caustic soda", 40.00), ("two_dyes", "sodium_ion"): ("caustic soda", 40.00),
				 ("acid_or_water", "chloride_ion"): ("acid", 36.46), ("four_clear_cups", "chloride_ion"): ("salt water", 58.44),
				 ("full_or_not", "chloride_ion"): ("salt", 58.44), ("heavier_water", "chloride_ion"): ("salt", 58.44),
				 ("hold_salt", "chloride_ion"): ("salt", 58.44), ("without_a_bubble", "chloride_ion"): ("salt", 58.44),
				 ("four_salts", "chloride_ion"): ("chloride", 35.45), ("blue_yellow_blue", "chloride_ion"): ("acid", 36.46)}
CAN = {"calcium_ion": 0.0001, "copper_ion": 1e-5}


def sig_up(x, ref, hi=1.05):
	"""the shortest decimal of x that is not under ref and not above ref * hi (so ceil to 1..4 significant digits)"""
	for d in range(1, 6):
		e = math.floor(math.log10(abs(x))) - d + 1
		r = math.ceil(x / 10 ** e - 1e-9) * 10 ** e
		if ref <= r <= ref * hi + 1e-12:
			return r
	return x


def fmt(x):
	return f"{x:.3g}" if x >= 0.01 else f"{x:.2g}"


def label_of(pid, g, secret):
	"""-> (label, [(shown_number, term_value_in_the_label's_unit, kind)]) for the by-code check"""
	checks, amount, pure, odd = [], None, [], []
	for t in g["terms"]:
		q, c = t["quantity"], t["compare"]
		what, meas = q["what"], q.get("measure")
		v = t.get("value")
		if meas in ("g", "mol"):
			if c == "at_least":
				if meas == "g":
					nm, gv = SHORT.get(what, what.replace("_", " ")), v
				else:
					nm, mm = ION_BY_PUZZLE.get((pid, what)) or ION.get(what) or (SHORT.get(what, what), molar(what))
					gv = v * mm
				if what == "water" or amount is None or what in ("calcium_ion",):
					shown = sig_up(gv, gv)
					amount = (f"{fmt(shown)} g {nm}", what) if amount is None or what != "water" else amount
					if (what == "water") and amount[1] == "water":
						pass
					checks.append((shown, gv, "least"))
			else:
				if what in ("water",) and v <= 1:
					odd.append("dry")
				elif what != "water" or v <= 1:
					pure.append("no " + SHORT.get(what, what.replace("_", " ")))
		elif what == "ph":
			odd.append(("pH", c, v))
		elif what == "celsius":
			odd.append(("T", c, v))
		elif what in ("gas_ml", "liquid_ml"):
			amount = (f"{fmt(v)} mL {'gas' if what == 'gas_ml' else 'liquid'}", what); checks.append((v, v, "least"))
		elif what == "mass_g":
			odd.append(("mass", c, v))
		elif what in ("solid_ml", "free_ml"):
			pass
		elif what == "nylon_66":
			odd.append(("bead", c, t.get("values")))
		else:
			odd.append(("bar", what, v))
	# pH / temperature words
	phs = [o for o in odd if isinstance(o, tuple) and o[0] == "pH"]
	words = []
	if amount:
		words.append(amount[0])
	if phs:
		lo = [o[2] for o in phs if o[1] == "at_least"]; hi = [o[2] for o in phs if o[1] == "at_most"]
		words.append("pH " + (f"{fmt(lo[0])} to {fmt(hi[0])}" if lo and hi else (f"over {fmt(lo[0])}" if lo else f"under {fmt(hi[0])}")))
	for o in odd:
		if isinstance(o, tuple) and o[0] == "T":
			words.append(f"under {fmt(o[2])} °C" if o[1] in ("below", "at_most") else f"over {fmt(o[2])} °C")
		if isinstance(o, tuple) and o[0] == "mass":
			words.append(f"scales under {fmt(o[2])} g")
		if isinstance(o, tuple) and o[0] == "bead":
			words.append(f"bead rests {o[2][0]}-{o[2][1]} mL")
	if "dry" in odd:
		words.append("dry")
	if any(o[0] == "bar" for o in odd if isinstance(o, tuple)):
		return None, checks
	traces = [p for p in pure if not (amount and p[3:] in amount[0])]
	traces = list(dict.fromkeys(traces))
	if len(traces) > 2:
		traces = ["nothing else"]
	lab = ", ".join(words + traces) if words else None
	return lab, checks


def label_for(pid, g, secret):
	if g.get("label"):  # (Stage 1722 review) the shipped label is the one held to the terms: read from the puzzle, not a table of its own
		assert len(g["label"]) <= 40, (pid, g["id"], len(g["label"]))
		return g["label"], []
	if (pid, g["id"]) in OVR and not secret:
		return OVR[(pid, g["id"])], []
	if secret:
		return g["name"] + " *", []  # a secret bench: an amount or a substance would give the idea away: today's words stand
	lab, ch = label_of(pid, g, secret)
	if lab is None or len(lab) > 40:
		return (g["name"] if len(g["name"]) <= 40 else g["name"][:37] + "..."), []
	return lab, ch


def every_term(pid, g, lab):
	"""Judge's check (1915): each lower bound of the goal is in the label (a number within [term, term*1.05], in g of the stuff the player holds)
	or the term is in WAIVED; every pH, temperature and volume limit is its number in the label. -> the terms the label leaves out"""
	nums = [float(x) for x in re.findall(r"\d+(?:\.\d+)?", lab)]
	miss = []
	mols = [t for t in g["terms"] if t["quantity"].get("measure") == "mol" and t["compare"] == "at_least"]
	for t in g["terms"]:
		q, c, v = t["quantity"], t["compare"], t.get("value")
		what, meas = q["what"], q.get("measure")
		if (pid, g["id"], what) in WAIVED:
			word = WAIVED_WORD.get((pid, g["id"], what))
			if word and not re.search(word, lab):
				miss.append(f"{what} {c} {v}: waived for its words /{word}/, which the label lacks")
			continue
		if c == "at_least" and meas in ("g", "mol"):
			cands = [v] if meas == "g" else [v * m for m in {molar(what), ION.get(what, (0, 0))[1], ION_BY_PUZZLE.get((pid, what), (0, 0))[1]} if m]
			if meas == "mol" and len(mols) > 1:
				cands.append(sum(x["value"] * (molar(x["quantity"]["what"]) or 0) for x in mols))
			if not any(c0 <= n <= c0 * 1.05 + 1e-9 for c0 in cands for n in nums):
				miss.append(f"{what} {c} {v}")
		elif what in ("ph", "celsius", "liquid_ml", "gas_ml", "mass_g") and v is not None:
			if not any(abs(n - v) < 1e-9 for n in nums):
				miss.append(f"{what} {c} {v}")
	atmost = [t for t in g["terms"] if t["compare"] == "at_most" and t["quantity"].get("measure") in ("g", "mol")]
	only = atmost and not any(t["compare"] == "at_least" for t in g["terms"])  # a goal of upper limits alone: its label says only what they allow
	if only and (pid, g["id"]) not in AT_MOST_REVIEWED:
		miss.append("an upper limit in g or mol, whose label no one has read against it: add it to AT_MOST_REVIEWED once read")
	elif only and AT_MOST_REVIEWED[(pid, g["id"])] != (lab, tuple((t["quantity"]["what"], t["quantity"]["measure"], t["value"]) for t in atmost)):
		miss.append(f"an upper limit or its label changed since it was read: {AT_MOST_REVIEWED[(pid, g['id'])]!r}")
	return miss


# the goals of upper limits alone, each label read against its terms (12-29, Stage 1722 round 5): (puzzle, goal) -> (the label read, the upper limits it was read against)
AT_MOST_REVIEWED = {
	('count_the_acid', 'small_gone'): ('no chalk left (small pile)', (('calcium_carbonate', 'g', 0.01),)),
	('count_the_acid', 'big_gone'): ('no chalk left (big pile)', (('calcium_carbonate', 'g', 0.01),)),
	('two_small_cups', 'cup_1_clear'): ('nothing lying in cup 1', (('sodium_chloride', 'g', 0.02), ('potassium_nitrate', 'g', 0.02))),
	('two_small_cups', 'cup_2_clear'): ('nothing lying in cup 2', (('sodium_chloride', 'g', 0.02), ('potassium_nitrate', 'g', 0.02))),
	('two_small_cups', 'salt_used'): ('salt beaker empty', (('sodium_chloride', 'g', 0.02),)),
	('two_small_cups', 'saltpetre_used'): ('saltpetre beaker empty', (('potassium_nitrate', 'g', 0.02),)),
	('water_three_ways', 'boiled'): ('cup empty: under 0.1 g water', (('water', 'g', 0.1),)),
}


# a lower bound the label leaves out on purpose: (puzzle, goal, what) -> why
WAIVED = {("lighter", "lighter", "mass_g"): "'2 g lighter' is the mass term, in the puzzle's own words (the cup's contents: 58 g)",
		  ("lighter", "lighter", "calcium_ion"): "the calcium term (0.045 mol) is left to the third hint: 'chalk dissolved' would give the way away",
		  ("without_a_bubble", "whole", "bicarbonate_ion"): "'all of both in A' is both ion terms, in words: a number would name the product",
		  ("without_a_bubble", "whole", "chloride_ion"): "'all of both in A' is both ion terms, in words: a number would name the product",
		  ("blue_yellow_blue", "blue_again", "bromothymol_blue_dianion"): "the dye is in the cup already: the colour says it",
		  ("blue_yellow_blue", "blue_again", "chloride_ion"): "0.036 g of acid: \"with acid in it\" says it"}


# a waiver holds only while the label still has the words it waives for: (puzzle, goal, what) -> regex
WAIVED_WORD = {("lighter", "lighter", "mass_g"): r"2 g lighter", ("without_a_bubble", "whole", "bicarbonate_ion"): r"all of both", ("without_a_bubble", "whole", "chloride_ion"): r"all of both",
	       ("blue_yellow_blue", "blue_again", "bromothymol_blue_dianion"): r"blue", ("blue_yellow_blue", "blue_again", "chloride_ion"): r"acid"}


def SEC(d):  # a secret bench: any of its items hides its contents
	return bool(d.get("limits", {}).get("secret"))


# hand labels where the terms say more than an amount (a count by code is not enough): (puzzle, goal) -> label
OVR = {("acid_water_base", "base"): "1.9 g caustic soda, nothing else", ("ammonia_keeps_copper", "rust"): "0.3 g rust, no copper",
	   ("ammonia_keeps_copper", "copper"): "0.16 g copper, dissolved", ("blue_no_base", "blue"): "the cup blue",
	   ("blue_yellow_blue", "blue_again"): "the cup blue, with acid in it", ("blue_no_acid", "clear"): "30 mL clear, nothing added",
	   ("bead_hangs", "hangs"): "bead rests 15-25 mL, 10 min", ("balloon_full", "full"): "balloon holds 100 mL of gas",
	   ("count_the_acid", "small_gone"): "no chalk left (small pile)", ("count_the_acid", "big_gone"): "no chalk left (big pile)",
	   ("four_clear_cups", "saltpetre"): "15 g saltpetre water", ("four_clear_cups", "acid"): "8 g acid, pH under 2",
	   ("four_clear_cups", "soda"): "25 g soda, pH over 12", ("four_clear_cups", "salt"): "10 g salt water, pH 5-9",
	   ("four_clear_cups", "water"): "5 g water, nothing else",
	   ("four_salts", "nacl"): "1.12 g dissolved NaCl, pH 2-12", ("four_salts", "kcl"): "1.42 g dissolved KCl, pH 2-12",
	   ("four_salts", "nano3"): "1.62 g dissolved NaNO3, pH 2-12", ("four_salts", "kno3"): "1.93 g dissolved KNO3, pH 2-12",
	   ("full_or_not", "full"): "55 g salt water, 0.33 mol Cl", ("nothing_takes", "salt_in"): "0.95 g salt dissolved, no chalk",
	   ("nothing_takes", "chalk_in"): "0.96 g chalk dissolved, no salt", ("own_helper", "copper"): "0.25 g copper, no iron, no new salt",
	   ("pure_water", "water"): "50 g water, nothing in it", ("water_three_ways", "boiled"): "cup empty: under 0.1 g water",
	   ("water_three_ways", "frozen"): "9.5 g ice, under 0.5 g water", ("no_cold_bath", "frozen"): "9.5 g ice, under 0.5 g water",
	   ("carry_safely", "empty_on_a"): "empty beaker on A, bars full", ("carry_safely", "acid_on_b"): "acid on B, gear on all along",
	   ("carry_safely", "hot_on_c"): "hot water on C, bars full", ("carry_safely", "gear_on"): "gloves, coat, goggles on",
	   ("three_metals", "brown"): "0.3 g rust, nothing else", ("three_metals", "blue"): "0.25 g blue flakes, nothing else",
	   ("three_metals", "white"): "0.19 g white solid, nothing else", ("two_small_cups", "cup_1_clear"): "nothing lying in cup 1",
	   ("two_small_cups", "cup_2_clear"): "nothing lying in cup 2", ("two_small_cups", "salt_used"): "salt beaker empty",
	   ("two_small_cups", "saltpetre_used"): "saltpetre beaker empty", ("hot_without_fire", "dissolved"): "28 g saltpetre dissolved",
	   ("lighter", "lighter"): "2 g lighter, 49 g water kept", ("blue_out", "clear"): "60 g clear water, no copper",
	   ("without_a_bubble", "whole"): "all of both in A, no gas lost", ("weak_base", "white"): "0.25 g white solid",
	   ("two_in_one", "both_gone"): "6 g salt, 4 g saltpetre dissolved", ("both_alone", "saltpetre"): "8 g saltpetre, no salt",
	   ("blue_no_acid", "no_acid"): "pH 3.5 or more", ("balloon_full", "cool"): "25 °C or less", ("white_vanishes", "white"): "0.38 g white solid",
	   ("no_room", "water_kept"): "70 g water, no acid, no chalk", ("one_cup_short", "water_in_b"): "38 g water, no acid, no oil",
	   ("one_cup_short", "oil_in_c"): "27 g oil, dry, no acid", ("pour_apart", "water_in_b"): "45 g water, no oil, no acid",
	   ("wait_pour", "chalk_clean"): "1 g chalk, no salt",
	   ("one_cup_short", "acid_in_a"): "1.43 g acid in A, no oil", ("sharp_or_deep", "dissolved"): "4 g chalk dissolved"}
for _k, _v in list(OVR.items()):
	assert len(_v) <= 40, (_k, len(_v))


def main():
	rows = ["| puzzle | secret | slot | id | today's name | LABEL (<= 40 chars; * secret: today's words) | full terms (the hover card) |", "|---|---|---|---|---|---|---|"]
	badl = 0
	nmiss = 0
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
			lab, chk = label_for(pid, g, SEC(d))
			for shown, tv, kind in chk:  # both ways: not under the term, not more than 5 % over it
				if not (tv - 1e-9 <= shown <= tv * 1.05 + 1e-9):
					badl += 1
					print("label number off:", pid, g["id"], shown, tv)
			if not SEC(d) and lab != g["name"] and not lab.endswith("..."):
				for m in every_term(pid, g, lab):
					nmiss += 1
					print("label leaves out a term:", pid, g["id"], "|", lab, "|", m)
			rows.append(f"| {pid} | {'yes' if SEC(d) else ''} | {g.get('slot', '')} | {g['id']} | {g['name']} | {lab} | {words} |")
	open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "goals_table.md"), "w").write("\n".join(rows) + "\n")
	print(n, "goals;", bad, "numbers not held;", badl, "label numbers off;", nmiss, "terms left out of a label")
	if "--check" in sys.argv and (bad or badl or nmiss):
		sys.exit(1)


main()
