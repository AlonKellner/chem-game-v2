#!/usr/bin/env python3
"""The game's table of smells held to what it is made from and to the game's species (Stage 684, docs/roadmap/SMELL.md
step 4): the ctest entries smell_rows and smell_rows_self_test. Python's own library alone.

data/smell/table.json is baked by the research pipeline (make smell-bake) and never edited by hand. This fails when a
species that can be in the air (a gas or a vapour of data/species.json) has neither a row nor a place among the odourless,
and says the command to run; when a settled row (tools/smell/lab_smells.json) was changed and not baked again; when a row's
look, threshold or pleasantness is missing, given twice or out of its range; and when the folder lacks its licence or its
credits. A copy of the game without the folder is whole: there is then nothing to hold, and this says so and passes.

  smell_rows.py              # check the repository
  smell_rows.py --table F    # another table (one baked elsewhere)
  smell_rows.py --self-test  # prove each failure fires on a corrupted copy
"""
import copy
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TABLE = os.path.join(ROOT, "data", "smell", "table.json")
ROWS = os.path.join(ROOT, "tools", "smell", "lab_smells.json")
SPECIES = os.path.join(ROOT, "data", "species.json")
FORMAT = "chem-smells-1"
BAKE = "bake the table again (make smell-bake NAME=<the found table>; tools/smell/README.md, \"A compound's smell\")"
MOST_WORDS = 7  # a row settled by hand has up to seven; the rule gives six
MOST_BYTES = 400000


def airborne(species):
	rows = species["species"] if isinstance(species, dict) else species
	return [r["id"] for r in rows if r.get("phase") == "g" and not r.get("retired")]


def faults(table, settled, species):
	"""Every way the table is wrong, a sentence each."""
	out = []
	if table.get("format") != FORMAT:
		out.append(f"the table's format is not {FORMAT}")
	if table.get("licence") != "CC-BY-NC-4.0":
		out.append("the table does not say its licence (CC-BY-NC-4.0)")
	rows, none = table.get("rows", []), table.get("odourless", [])
	ids = [r["id"] for r in rows + none]
	for i in sorted({i for i in ids if ids.count(i) > 1}) if len(set(ids)) < len(ids) else []:
		out.append(f"{i}: two rows of one id")
	known = {r["id"]: r for r in rows}
	# the looks
	numbers, looks, look_of = table.get("numbers", []), table.get("looks", []), table.get("look_of", {})
	for k, look in enumerate(looks):
		if len(look) != len(numbers) or not all(isinstance(v, (int, float)) and 0.0 <= v <= 1.0 for v in look):
			out.append(f"look {k}: not {len(numbers)} numbers of 0 to 1")
	if set(look_of.values()) - set(range(len(looks))) or set(range(len(looks))) - set(look_of.values()):
		out.append("a row's look is not among the looks, or a look is no row's")
	# each row's columns
	for name, least, most in (("thresholds", 0.0, 1e6), ("pleasantness", -1.0, 1.0)):
		given = {}
		for source, column in table.get(name, {}).items():
			for i, v in column.items():
				if i in given:
					out.append(f"{i}: its {name} given twice ({given[i]}, {source})")
				given[i] = source
				if not isinstance(v, (int, float)) or not least <= v <= most or (name == "thresholds" and v <= 0.0):
					out.append(f"{i}: its {name} is out of range ({v})")
		for i in sorted(set(known) - set(given)):
			out.append(f"{i}: no {name}")
		for i in sorted(set(given) - set(known)):
			out.append(f"{i}: {name} of no row")
	for i in sorted(set(known) ^ set(look_of)):
		out.append(f"{i}: a row without a look, or a look of no row")
	for r in rows:
		words = [w for w in r.get("words", "").split(", ") if w]
		if not words and not r.get("like"):
			out.append(f"{r['id']}: neither words nor what it is like")
		if len(words) > MOST_WORDS:
			out.append(f"{r['id']}: more than {MOST_WORDS} words")
		for other in r.get("like", []):
			if other not in known:
				out.append(f"{r['id']}: like {other}, which is no row")
	# the settled rows are the baked ones
	blank = {r["id"] for r in none}
	for r in settled["rows"]:
		i, decision = r["id"], r.get("decision")
		if decision == "odourless":
			if i not in blank:
				out.append(f"{i}: settled as odourless and not so in the table: {BAKE}")
		elif i not in known:
			out.append(f"{i}: settled and not in the table: {BAKE}")
		else:
			baked = known[i]
			ppm = next((c[i] for c in table["thresholds"].values() if i in c), None)
			h = next((c[i] for c in table["pleasantness"].values() if i in c), None)
			same = baked.get("words", "") == r.get("words", "") and ppm == r["threshold"]["ppm"] and baked.get("species", []) == r.get("species", [])
			if decision == "described":
				same = same and h == r["pleasantness"]["value"] and (i in table.get("irritants", [])) == r["irritant"]
			if not same:
				out.append(f"{i}: its row was changed and the table was not made again: {BAKE}")
	# every species that can be in the air
	named = {}
	for r in rows + none:
		for s in r.get("species", []):
			if s in named:
				out.append(f"{s}: a species of two rows ({named[s]}, {r['id']})")
			named[s] = r["id"]
	for s in airborne(species):
		if s not in named:
			out.append(f"{s}: this species can be in the air and has no smell row: make smell-row ID={s}, settle it, then {BAKE}")
	return out


def folder_faults(folder):
	out = []
	for f, said in (("LICENSE.md", "CC BY-NC 4.0"), ("CREDITS.md", "Leffingwell"), ("CREDITS.md", "state no terms")):
		p = os.path.join(folder, f)
		if not os.path.exists(p) or said not in " ".join(open(p, encoding="utf-8").read().split()):
			out.append(f"{os.path.basename(folder)}/{f}: missing, or it does not say \"{said}\"")
	return out


def load(path):
	with open(path, encoding="utf-8") as f:
		return json.load(f)


def small():
	"""A table, its settled rows and its species, all right."""
	look = [0.5] * 16
	table = {"format": FORMAT, "licence": "CC-BY-NC-4.0", "numbers": [f"n{k}" for k in range(16)], "looks": [look, look], "look_of": {"a": 0, "b": 1},
	         "thresholds": {"hsdb": {"a": 1.0}, "structure": {"b": 2.0}}, "pleasantness": {"words": {"a": 0.5, "b": -0.5}}, "irritants": ["a"],
	         "rows": [{"id": "a", "species": ["a_gas"], "words": "sharp, sour"}, {"id": "b", "words": "fishy", "like": ["a"]}],
	         "odourless": [{"id": "n", "species": ["n_gas"]}]}
	settled = {"rows": [{"id": "a", "species": ["a_gas"], "decision": "described", "words": "sharp, sour", "threshold": {"ppm": 1.0}, "pleasantness": {"value": 0.5}, "irritant": True},
	                    {"id": "n", "species": ["n_gas"], "decision": "odourless"}]}
	species = {"species": [{"id": "a_gas", "phase": "g"}, {"id": "n_gas", "phase": "g"}, {"id": "w", "phase": "l"}, {"id": "old", "phase": "g", "retired": True}]}
	return table, settled, species


def self_test():
	assert faults(*small()) == [], faults(*small())

	def broken(change, says):
		t, r, s = copy.deepcopy(small())
		change(t, r, s)
		got = faults(t, r, s)
		assert any(says in g for g in got), f"wanted '{says}', got {got}"

	broken(lambda t, r, s: s["species"].append({"id": "new_gas", "phase": "g"}), "make smell-row ID=new_gas")
	broken(lambda t, r, s: r["rows"][0].update(words="sharp, sweet"), "was not made again")
	broken(lambda t, r, s: r["rows"][0]["threshold"].update(ppm=2.0), "was not made again")
	broken(lambda t, r, s: r["rows"][0].update(irritant=False), "was not made again")
	broken(lambda t, r, s: r["rows"].append({"id": "c", "decision": "described"}), "settled and not in the table")
	broken(lambda t, r, s: r["rows"].append({"id": "o", "decision": "odourless"}), "settled as odourless")
	broken(lambda t, r, s: t["looks"][0].pop(), "not 16 numbers")
	broken(lambda t, r, s: t["looks"][0].__setitem__(3, 1.2), "not 16 numbers")
	broken(lambda t, r, s: t["look_of"].update(b=7), "not among the looks")
	broken(lambda t, r, s: t["look_of"].pop("b"), "without a look")
	broken(lambda t, r, s: t["thresholds"]["hsdb"].update(b=1.0), "given twice")
	broken(lambda t, r, s: t["thresholds"]["hsdb"].update(a=0.0), "out of range")
	broken(lambda t, r, s: t["pleasantness"]["words"].pop("b"), "no pleasantness")
	broken(lambda t, r, s: t["rows"][1].update(like=["z"]), "which is no row")
	broken(lambda t, r, s: (t["rows"][1].pop("words"), t["rows"][1].pop("like")), "neither words")
	broken(lambda t, r, s: t["rows"][1].update(species=["a_gas"]), "a species of two rows")
	broken(lambda t, r, s: t["rows"].append({"id": "a", "words": "x"}), "two rows of one id")
	broken(lambda t, r, s: t.update(licence="CC-BY-4.0"), "does not say its licence")
	assert folder_faults(os.path.join(ROOT, "no such folder")), "a folder with no licence passes"
	print("smell_rows: every failure fires")
	return 0


def main():
	if "--self-test" in sys.argv:
		return self_test()
	path = sys.argv[sys.argv.index("--table") + 1] if "--table" in sys.argv else TABLE
	if path == TABLE and not os.path.isdir(os.path.dirname(TABLE)):
		print("smell_rows: this copy has no data/smell: nothing smells in it, and there is nothing to hold")
		return 0
	out = faults(load(path), load(ROWS), load(SPECIES))
	if path == TABLE:
		out += folder_faults(os.path.dirname(TABLE))
	if os.path.getsize(path) > MOST_BYTES:
		out.append(f"the table is over {MOST_BYTES} bytes")
	for line in out[:40]:
		print("smell_rows: " + line)
	if out:
		return 1
	t = load(path)
	print(f"smell_rows: {len(t['rows'])} rows of {len(t['looks'])} looks and {len(t['odourless'])} odourless; every species that can be in the air has one")
	return 0


if __name__ == "__main__":
	sys.exit(main())
