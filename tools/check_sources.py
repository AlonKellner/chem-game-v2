#!/usr/bin/env python3
"""Every number in data/ has a known origin (CLAUDE.md, 'Fetched data is documented and held to
its source'): the ctest entries data_sources and data_sources_self_test.

data/sources.json maps each value to an entry: measured (the tests that hold it to its source, and
the phrases docs/DATA_SOURCES.md must contain), calibrated (why, the doc's phrases), estimated (Stage 510:
from what, its method, the error expected of it, the doc's phrases) or design (why).
This fails when a value matches no entry, or more than one (Stage 510: a value has one provenance), an entry
matches nothing (stale), a named test does not exist, a phrase is missing from the doc, or a pattern hides a
new file or item behind a wildcard. (Stage 510, T-LIC-1) And when an entry that is no design does not say the
terms its source is used under ("licence", one of the file's "licences"), or one whose terms are restricted
does not say why it is kept ("kept").

  check_sources.py              # check the repository
  check_sources.py --terms      # the entries whose terms are restricted or not read, for a review
  check_sources.py --twin TOOL  # (Stage 510) the game's reader (chem_tool tables --provenance) finds the same
                                # entry for every value as this one does
  check_sources.py --self-test  # prove each failure fires on a corrupted copy
"""
import bisect
import copy
import glob
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "data")
REGISTRY = "sources.json"
NUMBER = re.compile(r"^-?\d+(\.\d+)?([eE][-+]?\d+)?$")
KEYS = ("id", "symbol", "name", "half")  # (Stage 139: an electrode's couple by its half-reaction)
KINDS = ("measured", "calibrated", "estimated", "design")
STATUSES = ("open", "unsaid", "unread", "restricted")  # what a licence's terms let the repository do (Stage 674: "unsaid", read, and nothing said of these)
TEST_CASE = re.compile(r'TEST_CASE\("((?:[^"\\]|\\.)*)"')
GUT_TEST = re.compile(r"^func (test_\w+)", re.M)
PARTS = ("smell",)  # folders a copy may leave out (Stage 684; data/smell/LICENSE.md): their entries are not stale without them
MODELS = "models"  # (Stage 1207) data/models/<id>/: a model's own folder, held to its own sources.json, not to data/sources.json


def leaves(value, path, out):
	"""The numeric values under value, by path."""
	if isinstance(value, dict):
		for k, v in value.items():
			leaves(v, path + [k], out)
	elif isinstance(value, list):
		for i, v in enumerate(value):
			name = next((v[k] for k in KEYS if isinstance(v, dict) and isinstance(v.get(k), str)), None)
			leaves(v, path + [name if name is not None else "#"], out)
	elif isinstance(value, bool):
		return
	elif isinstance(value, (int, float)) or (isinstance(value, str) and NUMBER.match(value)):
		out.add("/".join(path))


def data_leaves(files):
	"""files: {relative path: parsed JSON, or None for a CSV table}."""
	out = set()
	for rel, parsed in files.items():
		if rel == REGISTRY:
			continue
		if parsed is None:
			out.add(rel)
		else:
			leaves(parsed, [rel], out)
	return out


def read_data(root=DATA, skip_models=True):
	"""(Stage 1207) the official model's files leave out data/models/: each model's folder is read alone (models())."""
	files = {}
	for path in sorted(glob.glob(os.path.join(root, "**", "*"), recursive=True)):
		rel = os.path.relpath(path, root).replace(os.sep, "/")
		if skip_models and rel.split("/")[0] == MODELS:
			continue
		if path.endswith(".json"):
			with open(path, encoding="utf-8") as f:
				files[rel] = json.load(f)
		elif path.endswith(".csv"):
			files[rel] = None
	return files


def segment_regex(segment):
	if segment == "#":
		return r"#"
	if segment.startswith("{") and segment.endswith("}"):
		return "(?:" + "|".join(re.escape(s) for s in segment[1:-1].split(",")) + ")"
	return re.escape(segment)


def expand(pattern):
	"""The pattern once for each combination of its '{a,b}' names."""
	out = [""]
	for i, part in enumerate(pattern.split("/")):
		names = part[1:-1].split(",") if part.startswith("{") and part.endswith("}") else [part]
		out = [(o + "/" if i else "") + n for o in out for n in names]
	return out


def compile_pattern(pattern):
	"""A path pattern as a regex, or the reason it is refused."""
	parts = pattern.split("/")
	out = []
	for i, part in enumerate(parts):
		last = i == len(parts) - 1
		if part in ("*", "**"):
			if not last:
				return None, f"'{pattern}': '{part}' only as the last segment, so a new item is entered by name"
			if i < 2:
				return None, f"'{pattern}': a wildcard below a file's own keys, not over files"
			out.append(r"[^/]+" if part == "*" else r".+")
		elif "*" in part or "?" in part:
			return None, f"'{pattern}': a wildcard inside a name"
		else:
			out.append(segment_regex(part))
	return re.compile("^" + "/".join(out) + "$"), None


class Values:
	"""The values' paths looked up by a pattern (one compile_pattern takes): by name and by parent, no scan."""

	def __init__(self, values):
		self.all, self.under, self.sorted = values, {}, sorted(values)
		for v in values:
			self.under.setdefault(v.rpartition("/")[0], []).append(v)

	def matches(self, single):
		"""The values a pattern of one name a segment (expand's) matches."""
		parent, _, last = single.rpartition("/")
		if last == "*":
			return self.under.get(parent, [])
		if last == "**":
			lo = bisect.bisect_left(self.sorted, parent + "/")
			hi = bisect.bisect_left(self.sorted, parent + "0")  # ("0" follows "/")
			return self.sorted[lo:hi]
		return [single] if single in self.all else []


def test_names(roots):
	names = []
	for root in roots:
		for path in glob.glob(os.path.join(root, "**", "*.cpp"), recursive=True):
			with open(path, encoding="utf-8") as f:
				names += [n.replace('\\"', '"') for n in TEST_CASE.findall(f.read())]
		for path in glob.glob(os.path.join(root, "**", "test_*.gd"), recursive=True):
			with open(path, encoding="utf-8") as f:
				names += GUT_TEST.findall(f.read())
	return names


def check_terms(label, entry, kind, licences):
	"""(Stage 510, T-LIC-1) the failures of an entry's terms."""
	licence = entry.get("licence")
	if licence is None:
		return [] if kind == "design" else [f"{label}: a {kind} value says the terms its source is used under: \"licence\", one of {', '.join(licences)}"]
	if licence not in licences:
		return [f"{label}: '{licence}' is no licence of data/{REGISTRY} ({', '.join(licences)})"]
	if licences[licence].get("status") == "restricted" and not str(entry.get("kept", "")).strip():
		return [f"{label}: its source's terms are restricted ({licence}): leave the value out, or say why it is kept (\"kept\")"]
	return []


def check(files, registry, names, doc, where=""):
	"""The failures, as sentences. (Stage 1207) `where`: a model's folder under data/ ("models/dev/"), its own registry's."""
	errors = []
	entries = registry.get("entries", [])
	licences, methods = registry.get("licences", {}), registry.get("methods", {})
	for name, licence in licences.items():
		if licence.get("status") not in STATUSES or not licence.get("terms"):
			errors.append(f"licence '{name}': its terms, and a status of {', '.join(STATUSES)}")
	first = {}  # each value's entry
	values = data_leaves(files)
	index, sorted_names = Values(values), sorted(names)
	covered = set()
	for n, entry in enumerate(entries):
		label = f"entry {n} ({(entry.get('data') or ['?'])[0]})"
		kinds = [k for k in KINDS if k in entry]
		if len(kinds) != 1 or not isinstance(entry[kinds[0]], str) or not entry[kinds[0]].strip():
			errors.append(f"{label}: exactly one of {', '.join(KINDS)}, saying where it comes from")
			continue
		kind = kinds[0]
		if kind != "design":
			phrases = entry.get("doc", [])
			if not phrases:
				errors.append(f"{label}: a {kind} value is documented: give the phrases of its row in docs/DATA_SOURCES.md")
			for phrase in phrases:
				if phrase not in doc:
					errors.append(f"{label}: docs/DATA_SOURCES.md does not contain '{phrase}'")
		if kind == "estimated":
			if entry.get("method") not in methods:
				errors.append(f"{label}: an estimated value names its method, one of {', '.join(methods)}")
			if not str(entry.get("error", "")).strip():
				errors.append(f"{label}: an estimated value says the error expected of it (\"error\")")
		errors += check_terms(label, entry, kind, licences)
		tests = entry.get("tests", [])
		if kind == "measured" and not tests:
			errors.append(f"{label}: a measured value is held to its source by a test: name it")
		for t in tests:
			at = bisect.bisect_left(sorted_names, t)
			if at == len(sorted_names) or not sorted_names[at].startswith(t):
				errors.append(f"{label}: no test is named '{t}...'")
		for pattern in entry.get("data", []):
			regex, why = compile_pattern(pattern)
			if regex is None:
				errors.append(f"{label}: {why}")
				continue
			singles = {single: index.matches(single) for single in expand(pattern)}
			for v in sorted(set().union(*singles.values())):
				covered.add(v)
				if first.setdefault(v, n) != n:
					errors.append(f"data/{where}{v}: two entries say where it comes from ({first[v]} and {n}): a value has one")
			part = pattern.split("/")[0]
			if part in PARTS and not any(f.startswith(part + "/") for f in files):
				continue
			# each of its names, alone: a misspelt or vanished one is stale too
			for single, matched in singles.items():
				if not matched:
					errors.append(f"{label}: '{single}' matches no value in data/{where} (stale)")
	for v in sorted(values - covered):
		errors.append(f"data/{where}{v}: no entry in data/{where}{REGISTRY} says where it comes from")
	return errors


def models():
	"""(Stage 1207) each model's folder, data/models/<id>/: (its place under data/, its files, its registry or None)."""
	out = []
	for folder in sorted(glob.glob(os.path.join(DATA, MODELS, "*"))):
		if not os.path.isdir(folder):
			continue
		where = MODELS + "/" + os.path.basename(folder) + "/"
		registry = None
		if os.path.exists(os.path.join(folder, REGISTRY)):
			with open(os.path.join(folder, REGISTRY), encoding="utf-8") as f:
				registry = json.load(f)
		out.append((where, read_data(folder, False), registry))
	return out


def check_models(scopes, names, doc):
	"""(Stage 1207) each model's folder against its own registry: a model's numbers are its own, the official's are data/'s."""
	errors = []
	for where, files, registry in scopes:
		if registry is None:
			errors.append(f"data/{where}: a model's folder holds its own {REGISTRY}, saying where each of its numbers comes from")
			continue
		errors += check(files, registry, names, doc, where)
	return errors


def repository():
	files = read_data()
	with open(os.path.join(DATA, REGISTRY), encoding="utf-8") as f:
		registry = json.load(f)
	with open(os.path.join(ROOT, "docs", "DATA_SOURCES.md"), encoding="utf-8") as f:
		doc = f.read()
	names = test_names([os.path.join(ROOT, "native", "tests"), os.path.join(ROOT, "engines", "godot", "tests")])
	return files, registry, names, doc


def self_test():
	files, registry, names, doc = repository()
	assert not check(files, registry, names, doc), "the repository itself must pass first"
	cases = []
	# a new measured value with no entry
	f = copy.deepcopy(files)
	f["species.json"]["species"].append({"id": "ozone", "formula": "O3", "phase": "g", "thermo": {"hf_kj": 142.7, "cp": 39.2, "s0": 238.9}})
	cases.append(("a new species", f, registry, names, doc, "data/species.json/species/ozone/thermo/hf_kj: no entry"))
	# a new table
	f = copy.deepcopy(files)
	f["optics/ozone.csv"] = None
	cases.append(("a new table", f, registry, names, doc, "data/optics/ozone.csv: no entry"))
	# a new field of a known item
	f = copy.deepcopy(files)
	f["benches/demo.json"]["items"][0]["lip_mm"] = 2.0
	cases.append(("a new field", f, registry, names, doc, "lip_mm: no entry"))
	# a named test removed
	cases.append(("a missing test", files, registry, [n for n in names if not n.startswith("measured: malachite at Koga")], doc, "no test is named 'measured: malachite at Koga"))
	# the doc's row removed
	cases.append(("a missing row", files, registry, names, doc.replace("GDS801", "G"), "does not contain 'GDS801'"))
	# a measured entry with no test
	r = copy.deepcopy(registry)
	next(e for e in r["entries"] if "Majima" in e.get("measured", ""))["tests"] = []
	cases.append(("a measured value untested", files, r, names, doc, "held to its source by a test"))
	# a wildcard over items
	r = copy.deepcopy(registry)
	r["entries"].append({"data": ["species.json/species/*/thermo/*"], "design": "everything"})
	cases.append(("a wildcard over items", files, r, names, doc, "only as the last segment"))
	# a stale entry
	r = copy.deepcopy(registry)
	r["entries"].append({"data": ["species.json/species/ozone/thermo/*"], "design": "gone"})
	cases.append(("a stale entry", files, r, names, doc, "matches no value in data/ (stale)"))
	# a misspelt name among others that match
	r = copy.deepcopy(registry)
	r["entries"].append({"data": ["species.json/species/{water,watr}/density"], "design": "a typo"})
	cases.append(("a misspelt name", files, r, names, doc, "'species.json/species/watr/density' matches no value"))
	# (Stage 510) a value with two entries
	r = copy.deepcopy(registry)
	r["entries"].append({"data": ["species.json/species/water/density"], "design": "again"})
	cases.append(("a value with two entries", files, r, names, doc, "data/species.json/species/water/density: two entries"))
	# an estimate with no method, and with no error
	r = copy.deepcopy(registry)
	del next(e for e in r["entries"] if "estimated" in e)["method"]
	cases.append(("an estimate with no method", files, r, names, doc, "names its method"))
	r = copy.deepcopy(registry)
	del next(e for e in r["entries"] if "estimated" in e)["error"]
	cases.append(("an estimate with no error", files, r, names, doc, "says the error expected of it"))
	# a measured value with no terms, with terms nobody declared, and restricted with no reason
	r = copy.deepcopy(registry)
	del next(e for e in r["entries"] if "measured" in e)["licence"]
	cases.append(("a source with no terms", files, r, names, doc, "says the terms its source is used under"))
	r = copy.deepcopy(registry)
	next(e for e in r["entries"] if "measured" in e)["licence"] = "free"
	cases.append(("terms not declared", files, r, names, doc, "'free' is no licence"))
	r = copy.deepcopy(registry)
	e = next(e for e in r["entries"] if "measured" in e and "kept" not in e)
	r["licences"]["shut"] = {"status": "restricted", "terms": "all rights reserved"}  # (the data has none since Stage 520)
	e["licence"] = "shut"
	cases.append(("restricted with no reason", files, r, names, doc, "its source's terms are restricted"))
	# (Stage 684) an entry of a part a copy may leave out: stale where the part is there without the value, not where it is not
	r = copy.deepcopy(registry)
	r["entries"] = [e for e in r["entries"] if not any(p.split("/")[0] in PARTS for p in e["data"])]
	r["entries"].append({"data": ["smell/table.json/gone/#"], "design": "a value that is not there"})
	f = {k: v for k, v in files.items() if k.split("/")[0] not in PARTS}
	assert not check(f, r, names, doc), "a copy without data/smell passes"
	cases.append(("a stale entry of a part that is there", {**f, "smell/table.json": {}}, r, names, doc, "'smell/table.json/gone/#' matches no value"))
	# (Stage 1207) a model's number with no entry in its own registry, and a model's folder with no registry
	scopes = models()
	assert scopes and not check_models(scopes, names, doc), "the models' folders pass first"
	where, mf, mr = scopes[0]
	mf = copy.deepcopy(mf)
	mf["model.json"]["version_n"] = 2
	model_cases = [("a model's new number", [(where, mf, mr)], f"data/{where}model.json/version_n: no entry in data/{where}{REGISTRY}"),
		("a model's folder with no registry", [(where, scopes[0][1], None)], f"data/{where}: a model's folder holds its own {REGISTRY}")]
	assert not any(k.split("/")[0] == MODELS for k in files), "the official model's files leave data/models/ out"
	failed = 0
	for what, s, expected in model_cases:
		errors = check_models(s, names, doc)
		if not any(expected in e for e in errors):
			print(f"self-test: {what} was not detected (expected '{expected}'; got {errors})")
			failed += 1
	for what, f, r, n, d, expected in cases:
		errors = check(f, r, n, d)
		if not any(expected in e for e in errors):
			print(f"self-test: {what} was not detected (expected '{expected}'; got {errors})")
			failed += 1
	total = len(cases) + len(model_cases)
	print(f"check_sources self-test: {total - failed} of {total} corruptions detected")
	return 1 if failed else 0


def print_terms():
	"""The entries a review of the data's terms reads: restricted first, then those not read, then those that say nothing of their numbers."""
	registry = repository()[1]
	for status in ("restricted", "unread", "unsaid"):
		for entry in registry["entries"]:
			licence = entry.get("licence")
			if licence and registry["licences"][licence]["status"] == status:
				kind = next(k for k in KINDS if k in entry)
				print(f"{status:10} {licence:16} {', '.join(entry['data'])[:70]}\n           {entry[kind][:150]}" + (f"\n           kept: {entry['kept']}" if "kept" in entry else ""))
	return 0


def twin(tool):
	"""The game's reader against this one: the same values, each with the same entry."""
	files, registry, _, _ = repository()
	values, mine = data_leaves(files), {}
	for n, entry in enumerate(registry["entries"]):
		for pattern in entry["data"]:
			regex, _ = compile_pattern(pattern)
			for v in values:
				if regex.match(v):
					mine[v] = n
	run = subprocess.run([tool, "tables", "--provenance", "--paths", "--data", DATA], capture_output=True, text=True, check=False)
	theirs = {}
	for line in run.stdout.splitlines():
		path, _, n = line.rpartition("\t")
		theirs[path] = int(n)
	errors = [f"{v}: the game's reader says {theirs.get(v, 'no value')}, this one {mine.get(v, 'no value')}" for v in sorted(mine.keys() | theirs.keys()) if mine.get(v) != theirs.get(v)]
	if run.returncode != 0:
		errors.append(f"{tool} exited {run.returncode}: {run.stderr.strip()[:300]}")
	print("\n".join(errors[:20] + [f"check_sources --twin: {len(mine)} values, {len(errors)} read otherwise by the game"]))
	return 1 if errors else 0


def main():
	if "--self-test" in sys.argv[1:]:
		return self_test()
	if "--terms" in sys.argv[1:]:
		return print_terms()
	if "--twin" in sys.argv[1:]:
		return twin(sys.argv[sys.argv.index("--twin") + 1])
	files, registry, names, doc = repository()
	scopes = models()
	errors = check(files, registry, names, doc) + check_models(scopes, names, doc)
	for e in errors:
		print(e)
	values = data_leaves(files)
	print(f"check_sources: {len(values)} values in data/, {len(registry.get('entries', []))} entries; {len(scopes)} models' folders; {len(errors)} failures")
	return 1 if errors else 0


if __name__ == "__main__":
	sys.exit(main())
