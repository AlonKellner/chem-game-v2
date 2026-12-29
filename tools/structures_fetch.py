#!/usr/bin/env python3
"""The substances' structures as PubChem gives them (Stage 1423, GAME_SPEC §13.26; docs/roadmap/COMPENDIUM.md row e):
each substance of data/names.json that no species.json "smiles" draws, asked of PubChem's PUG REST by its scientific
name, kept in the cache, and written as data/structures.json where PubChem's record is the substance: its formula's
atoms and its charge PubChem's own (and, by the build, its SMILES's: the gate `structures: ...`), its name among the
record's synonyms. Anything else is left out and listed, never forced.

  structures_fetch.py fetch     # ask PubChem (the machine's own python3; under five requests a second): each answer
                                # into a new, empty folder of ~/Library/Caches/chem-game-v2/sources/pubchem_smiles/
  python3 -I structures_fetch.py build   # read the cache (no network) and write data/structures.json; print what is left out
  python3 -I structures_fetch.py check   # (the same, compared with data/structures.json: what PubChem said is what it holds)

Only a substance made of more than one atom is asked: an atom alone, a metal or a monatomic ion, is its own formula.
A polymer (its formula a repeating unit), a macromolecule and a network solid or mineral have no molecule to draw and
are left out by their names below (LEFT_OUT), each with why.
"""

from __future__ import annotations

import json
import os
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(os.path.expanduser("~"), "Library", "Caches", "chem-game-v2", "sources", "pubchem_smiles")
OUT = os.path.join(ROOT, "data", "structures.json")
PUG = "https://pubchem.ncbi.nlm.nih.gov/rest/pug/compound"
AGENT = "structure-data-client"  # a generic client name: no person's or project's details leave the machine
PROPERTIES = "Title,IUPACName,MolecularFormula,Charge,ConnectivitySMILES"

# no molecule to draw: each by its scientific name (data/names.json), with why
LEFT_OUT = {
	"silica glass": "a network solid (an amorphous one): no molecule",
	"silicon dioxide, quartz grains stained by a little iron": "a network solid (quartz): PubChem's O=Si=O is the gas's molecule, not the solid",
	"mullite": "a mineral of no molecular unit (an aluminosilicate network)",
	"kaolinite": "a layered mineral of no molecular unit",
	"sodium chloride with a trace of iron(III) oxide": "a mixture: its formula is a stand-in",
	"polyisoprene": "a polymer: its formula is the repeating unit, PubChem's record a monomer or none",
	"polystyrene": "a polymer: its formula is the repeating unit, PubChem's record a monomer or none",
	"polypropylene": "a polymer: its formula is the repeating unit, PubChem's record a monomer or none",
	"polyethylene": "a polymer: its formula is the repeating unit, PubChem's record a monomer or none",
	"nylon 6,6": "a polymer: its formula is the repeating unit, PubChem's record a monomer or none",
	"poly(methyl methacrylate)": "a polymer: its formula is the repeating unit, PubChem's record a monomer or none",
	"poly(ethylene terephthalate)": "a polymer: its formula is the repeating unit, PubChem's record a monomer or none",
	"haemoglobin": "a protein: no SMILES",
	"starch": "a polysaccharide: its formula is a stand-in unit",
	"starch and iodine complex": "a polysaccharide's complex: its formula is a stand-in unit",
}
# the non-metals (IUPAC's Red Book, IR-3.6): a bond from any other element in a salt's SMILES draws an ionic solid as
# a molecule, which the design does not (ionic solids are drawn as their ions)
NON_METALS = {"H", "He", "B", "C", "N", "O", "F", "Ne", "Si", "P", "S", "Cl", "Ar", "As", "Se", "Br", "Kr", "Te", "I", "Xe", "At", "Rn"}


def counts(formula: str) -> tuple[dict[str, int], int]:
	"""A formula's atoms and charge: "Cu(NH3)4SO4.H2O", "SO4-2", "CH3COO-1", PubChem's "C2H3O2-" and "CuO4S.5H2O"."""
	charge = 0
	m = re.search(r"([+-])(\d*)$", formula)
	if m and not re.search(r"[A-Za-z)]$", formula):
		charge = (1 if m.group(1) == "+" else -1) * int(m.group(2) or 1)
		formula = formula[: m.start()]
	total: dict[str, int] = {}
	for part in formula.split("."):
		k = re.match(r"^(\d*)(.*)$", part)
		times = int(k.group(1) or 1)
		for e, n in group(k.group(2)).items():
			total[e] = total.get(e, 0) + times * n
	return total, charge


def group(text: str) -> dict[str, int]:
	stack: list[dict[str, int]] = [{}]
	i = 0
	while i < len(text):
		c = text[i]
		if c == "(":
			stack.append({})
			i += 1
		elif c == ")":
			m = re.match(r"\d*", text[i + 1 :])
			n = int(m.group(0) or 1)
			inner = stack.pop()
			for e, k in inner.items():
				stack[-1][e] = stack[-1].get(e, 0) + k * n
			i += 1 + len(m.group(0))
		else:
			m = re.match(r"([A-Z][a-z]?)(\d*)", text[i:])
			if not m:
				raise ValueError(f"formula {text!r} at {i}")
			stack[-1][m.group(1)] = stack[-1].get(m.group(1), 0) + int(m.group(2) or 1)
			i += len(m.group(0))
	return stack[0]


def substances():
	"""(scientific name, everyday name, species ids, formula, charge) of each substance to ask, and those left out."""
	species = {s["id"]: s for s in json.load(open(os.path.join(ROOT, "data", "species.json"), encoding="utf-8"))["species"]}
	rows: dict[str, dict] = {}
	for r in json.load(open(os.path.join(ROOT, "data", "names.json"), encoding="utf-8"))["names"]:
		name = r["scientific"]
		ids = [i for i in r["species"] if i in species]
		row = rows.setdefault(name, {"name": name, "everyday": r.get("everyday"), "species": []})
		row["species"] += ids
	ask, out = [], []
	for row in rows.values():
		ids = row["species"]
		if not ids:
			continue
		if any("smiles" in species[i] for i in ids):
			continue  # drawn from species.json's own
		atoms, charge = counts(species[ids[0]]["formula"])
		if len({json.dumps(counts(species[i]["formula"]), sort_keys=True) for i in ids}) != 1:
			out.append((row["name"], ids, "its species do not share one formula"))
			continue
		if sum(atoms.values()) < 2:
			continue  # an atom alone: its formula is its picture (not asked, not listed)
		if row["name"] in LEFT_OUT:
			out.append((row["name"], ids, LEFT_OUT[row["name"]]))
			continue
		ask.append(dict(row, atoms=atoms, charge=charge, formula=species[ids[0]]["formula"]))
	return ask, out


def slug(name: str) -> str:
	return re.sub(r"[^a-z0-9]+", "_", name.lower()).strip("_")


def spellings(name: str) -> list[str]:
	"""The name, then PubChem's spellings of it: US (aluminum, cesium), an ion's without "ion"."""
	out = [name]
	us = name.replace("aluminium", "aluminum").replace("caesium", "cesium").replace("sulphate", "sulfate")
	for n in (us, re.sub(r" ion$", "", name), re.sub(r" ion$", "", us)):
		if n not in out:
			out.append(n)
	return out


def get(url: str, folder: str) -> dict | None:
	"""One answer, into a new, empty folder (a download is untrusted: nothing else is beside it)."""
	os.makedirs(folder, exist_ok=False)
	req = urllib.request.Request(url, headers={"User-Agent": AGENT})
	time.sleep(0.25)  # under PubChem's five requests a second
	try:
		with urllib.request.urlopen(req, timeout=60) as r:
			body = r.read()
			status = r.status
	except urllib.error.HTTPError as e:
		body, status = e.read(), e.code
	with open(os.path.join(folder, "response.json"), "wb") as f:
		f.write(body)
	with open(os.path.join(folder, "request.json"), "w", encoding="utf-8") as f:
		json.dump({"url": url, "status": status, "read": time.strftime("%Y-%m-%d")}, f)
	return None


def fetch():
	ask, _ = substances()
	os.makedirs(CACHE, exist_ok=True)
	for s in ask:
		base = os.path.join(CACHE, slug(s["name"]))
		if os.path.isdir(base):
			continue  # asked already
		os.makedirs(base)
		for k, n in enumerate(spellings(s["name"])):
			folder = os.path.join(base, f"name{k}")
			get(f"{PUG}/name/{urllib.parse.quote(n, safe='')}/property/{PROPERTIES}/JSON", folder)
			props = read(folder)
			if props:
				cid = props[0]["CID"]
				get(f"{PUG}/cid/{cid}/synonyms/JSON", os.path.join(base, f"synonyms{k}"))
				break
		print(s["name"], "asked", flush=True)


def read(folder: str) -> list[dict]:
	try:
		with open(os.path.join(folder, "response.json"), encoding="utf-8") as f:
			return json.load(f).get("PropertyTable", {}).get("Properties", [])
	except (OSError, ValueError):
		return []


def norm(name: str) -> str:
	return re.sub(r"[^a-z0-9()]", "", name.lower().replace("aluminum", "aluminium").replace("cesium", "caesium"))


def judged():
	"""Each substance asked: its row for data/structures.json, or why it is left out."""
	ask, out = substances()
	rows = []
	for s in ask:
		base = os.path.join(CACHE, slug(s["name"]))
		if not os.path.isdir(base):
			out.append((s["name"], s["species"], "not asked yet"))
			continue
		k = 0
		while os.path.isdir(os.path.join(base, f"name{k}")) and not read(os.path.join(base, f"name{k}")):
			k += 1
		props = read(os.path.join(base, f"name{k}"))
		if not props:
			out.append((s["name"], s["species"], "PubChem has no compound of that name"))
			continue
		p = props[0]
		with open(os.path.join(base, f"synonyms{k}", "response.json"), encoding="utf-8") as f:
			synonyms = json.load(f)["InformationList"]["Information"][0].get("Synonym", [])
		names = {norm(x) for x in synonyms + [p.get("Title", ""), p.get("IUPACName", "")]}
		if not ({norm(n) for n in spellings(s["name"])} & names):
			out.append((s["name"], s["species"], f"PubChem's CID {p['CID']} ({p.get('Title')}) is not named so"))
			continue
		atoms, _ = counts(p["MolecularFormula"])
		if atoms != s["atoms"] or int(p.get("Charge", 0)) != s["charge"]:
			out.append((s["name"], s["species"], f"PubChem's CID {p['CID']} is {p['MolecularFormula']} (charge {p.get('Charge', 0)}), not {s['formula']}"))
			continue
		smiles = p.get("ConnectivitySMILES", "")
		metal = [e for e in s["atoms"] if e not in NON_METALS]
		if metal:
			if bonded_metal(smiles, metal):
				out.append((s["name"], s["species"], f"PubChem's CID {p['CID']} draws a salt as a molecule ({smiles}): ionic solids are drawn as their ions"))
				continue
		if (atom := past_valence(smiles)) is not None:
			out.append((s["name"], s["species"], f"PubChem's CID {p['CID']} writes {atom} out of brackets past its valence ({smiles}), which the game's SMILES reader refuses"))
			continue
		rows.append({"name": s["name"], "species": s["species"], "cid": int(p["CID"]), "smiles": smiles})
	return rows, out


def bonded_metal(smiles: str, metals: list[str]) -> bool:
	"""A neutral part with a metal atom bonded in it: PubChem's covalent drawing of a salt ("O=[Cu]", "Cl[Ag]"). A
	charged part may hold one (chromate, permanganate: the ion is the molecule)."""
	for part in smiles.split("."):
		atoms = list(re.finditer(r"\[([A-Z][a-z]?)[^\]]*\]", part))
		if not any(m.group(1) in metals for m in atoms) or len(atoms) == 1 and atoms[0].group(0) == part:
			continue
		charge = sum((1 if c == "+" else -1) * int(n or 1) for c, n in re.findall(r"([+-])(\d*)\]", part))
		if charge == 0:
			return True
	return False


VALENCES = {"B": 3, "C": 4, "N": 5, "O": 2, "P": 5, "S": 6, "F": 1, "Cl": 1, "Br": 1, "I": 1}  # smiles.hpp's highest


def past_valence(smiles: str) -> str | None:
	"""An atom written out of brackets with more bonds than its highest valence ("Cl(=O)(=O)=O"): the game's reader
	(native/core/include/chem/smiles.hpp) refuses it, so the row is left out, never rewritten. Its symbol, or None."""
	bonds: list[int] = []
	symbols: list[str | None] = []
	stack, rings, prev, order, i = [], {}, -1, 1, 0
	while i < len(smiles):
		c = smiles[i]
		if c == "[":
			j = smiles.index("]", i)
			symbols.append(None)
			bonds.append(0)
			if prev >= 0:
				bonds[prev] += order
				bonds[-1] += order
			prev, order, i = len(symbols) - 1, 1, j + 1
		elif c in "=#$":
			order, i = {"=": 2, "#": 3, "$": 4}[c], i + 1
		elif c in "-/\\:":
			i += 1
		elif c == "(":
			stack.append(prev)
			i += 1
		elif c == ")":
			prev, i = stack.pop(), i + 1
		elif c == ".":
			prev, i = -1, i + 1
		elif c.isdigit() or c == "%":
			n = smiles[i : i + 3] if c == "%" else c
			if n in rings:
				a, o = rings.pop(n)
				bonds[a] += max(o, order)
				bonds[prev] += max(o, order)
			else:
				rings[n] = (prev, order)
			order, i = 1, i + len(n)
		else:
			sym = smiles[i : i + 2] if smiles[i : i + 2] in ("Cl", "Br") else c
			symbols.append(sym.capitalize() if sym.islower() else sym)
			bonds.append(0)
			if prev >= 0:
				bonds[prev] += order
				bonds[-1] += order
			prev, order, i = len(symbols) - 1, 1, i + len(sym)
	for sym, n in zip(symbols, bonds):
		if sym is not None and n > VALENCES.get(sym, 99):
			return sym
	return None


def text(rows) -> str:
	head = {
		"format": "chem-structures/1",
		"note": (
			"(Stage 1423, GAME_SPEC §13.26; docs/roadmap/COMPENDIUM.md row e) each substance's structure as PubChem "
			"(NCBI, CC0) gives it, for the substances of data/names.json no species.json \"smiles\" draws: its compound "
			"(cid, pubchem.ncbi.nlm.nih.gov/compound/<cid>) found by the scientific name, PubChem's ConnectivitySMILES "
			"(no stereo marks), read 2026-12-25. Made by tools/structures_fetch.py, never by hand: the record's formula "
			"and charge are the species' own, the name among its synonyms; the build reads each smiles "
			"(native/core/include/chem/smiles.hpp) and holds it to the formula's atoms and charge (lab_tests "
			"'structures: ...'). Not species.json's smiles: a smiles there makes a liquid's estimates (Joback) and tells "
			"isomers apart, which would move the simulation; here it only draws the picture "
			"(data/structure_pictures.json)."
		),
	}
	lines = ["{"] + [f"\t{json.dumps(k)}: {json.dumps(v, ensure_ascii=False)}," for k, v in head.items()] + ['\t"structures": [']
	for i, r in enumerate(rows):
		lines.append("\t\t" + json.dumps(r, ensure_ascii=False) + ("," if i + 1 < len(rows) else ""))
	return "\n".join(lines + ["\t]", "}", ""])


def main(argv):
	if argv[1:] == ["fetch"]:
		fetch()
		return 0
	if argv[1:] not in (["build"], ["check"]):
		print(__doc__)
		return 2
	rows, out = judged()
	made = text(rows)
	if argv[1] == "build":
		with open(OUT, "w", encoding="utf-8") as f:
			f.write(made)
		print(f"structures: {len(rows)} written to data/structures.json; {len(out)} left out:")
		for name, ids, why in out:
			print(f"  {name} ({', '.join(ids)}): {why}")
		return 0
	with open(OUT, encoding="utf-8") as f:
		kept = f.read()
	if kept != made:
		print("structures: data/structures.json is not what PubChem's answers in the cache make (structures_fetch.py build)")
		return 1
	print(f"structures: data/structures.json is PubChem's answers ({len(rows)} rows)")
	return 0


if __name__ == "__main__":
	sys.exit(main(sys.argv))
