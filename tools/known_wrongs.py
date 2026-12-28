#!/usr/bin/env python3
"""Every known-wrong test, in one registry, with the user's word and an owner (Stage 1475, docs/TDD_1475_KNOWN_WRONGS.md).

A known-wrong is a test whose limit is printed and not held, or held looser than written: a doctest WARN, a test case
marked doctest::may_fail, a "known wrong" said in its comments (a point skipped, a time printed), or a `known_wrong`
list of looser limits. Marking one is the user's alone (the Inbox, 2026-12-25), so each test case that holds one has a
row in native/tests/known_wrongs.json: its id (a GAME_SPEC §20 id where the simplification is declared), its owner,
the user's word (`decided`) and what ends it (`until`, or none: kept). The ledger reads the rows (tools/errors.py,
kind known_wrong).

  known_wrongs.py              (make known-wrongs) the rows, by owner, with their sites
  known_wrongs.py --check      (ctest known_wrongs) every site's test case has its row, every row a site, the id named
                               in the test case, the user's word given
  known_wrongs.py --json       the rows with their sites, for tools/errors.py
  known_wrongs.py --self-test  (ctest known_wrongs_self_test)
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TESTS = os.path.join("native", "tests")
REGISTRY = os.path.join(TESTS, "known_wrongs.json")
CASE = re.compile(r'^\s*TEST_CASE\s*\(\s*"((?:[^"\\]|\\.)*)"')
WARN = re.compile(r"\bWARN\w*\s*\(")
KINDS = ("warn", "may_fail", "said", "list")
DECIDED = re.compile(r"^the user, \d{4}-\d\d-\d\d\b")
ID = re.compile(r"^[a-z][a-z0-9_]*$")


def code_of(line):
	"""The line without its // comment (a // inside a string kept: good enough for test sources)."""
	out, quoted, i = [], False, 0
	while i < len(line):
		ch = line[i]
		if ch == '"' and (i == 0 or line[i - 1] != "\\"):
			quoted = not quoted
		if not quoted and line.startswith("//", i):
			break
		out.append(ch)
		i += 1
	return "".join(out)


def sites_of(path, text):
	"""[(case, line, kind)] of one test source."""
	out, case = [], None
	for n, line in enumerate(text.splitlines(), 1):
		m = CASE.match(line)
		if m:
			case = m.group(1)
			if "doctest::may_fail" in line:
				out.append((case, n, "may_fail"))
		code = code_of(line)
		if WARN.search(code):
			out.append((case, n, "warn"))
		if re.search(r"\bknown wrong\b", line, re.I):
			out.append((case, n, "said"))
		if re.search(r"\bknown_wrong\b", code) and re.search(r"\bknown_wrong\s*=", code):
			out.append((case, n, "list"))
	return out


def scan(root=ROOT):
	"""{(file, case): {"lines": [...], "kinds": [...], "text": the case's text}}."""
	found = {}
	for d, _, files in os.walk(os.path.join(root, TESTS)):
		for f in sorted(files):
			if not f.endswith(".cpp"):
				continue
			p = os.path.join(d, f)
			rel = os.path.relpath(p, root)
			text = open(p, encoding="utf-8", errors="replace").read()
			for case, n, kind in sites_of(rel, text):
				g = found.setdefault((rel, case), {"lines": [], "kinds": set()})
				g["lines"].append(n)
				g["kinds"].add(kind)
	for (rel, case), g in found.items():
		g["kinds"] = sorted(g["kinds"])
		g["text"] = case_text(open(os.path.join(root, rel), encoding="utf-8", errors="replace").read(), case)
	for rel in TOOL_SITES: # (Stage 1597) a tool's own known-wrong rows: each its case, kind "list", its line the text
		p = os.path.join(root, rel)
		if os.path.exists(p):
			for case, n, line in tool_sites_of(open(p, encoding="utf-8", errors="replace").read()):
				found[(rel, case)] = {"lines": [n], "kinds": ["list"], "text": line}
	return found


# (Stage 1597) tools whose checks hold known-wrong rows of their own (carry_record.py's KNOWN_WRONG: a mark's O50
# frames), each row a line `"mark": {"id": "...", ...}` inside the KNOWN_WRONG dict; its case "<tool>: <mark>"
TOOL_SITES = (os.path.join("tools", "carry_record.py"),)
TOOL_ROW = re.compile(r'^\s*"(\w+)":\s*\{"id":\s*"(\w+)"')


def tool_sites_of(text):
	"""[(case, line, text)] of a tool's KNOWN_WRONG rows."""
	out, inside = [], False
	for n, line in enumerate(text.splitlines(), 1):
		if line.startswith("KNOWN_WRONG = {"):
			inside = True
			continue
		if inside and line.startswith("}"):
			break
		m = TOOL_ROW.match(line) if inside else None
		if m:
			out.append(("carry_record: " + m.group(1), n, line))
	return out


def case_text(text, case):
	"""The test case's own lines, from its TEST_CASE to the next."""
	lines, out, inside = text.splitlines(), [], False
	for line in lines:
		m = CASE.match(line)
		if m:
			if inside:
				break
			inside = m.group(1) == case
		if inside:
			out.append(line)
	return "\n".join(out)


def load(root=ROOT):
	with open(os.path.join(root, REGISTRY)) as f:
		return json.load(f)["rows"]


def check(rows, found):
	"""[why] the registry and the tests disagree."""
	bad, keyed = [], {}
	for i, r in enumerate(rows):
		where = f"row {i} ({r.get('id', '?')}, {r.get('file', '?')})"
		for k in ("id", "file", "case", "owner", "decided", "why"):
			if not isinstance(r.get(k), str) or not r[k].strip():
				bad.append(f"{where}: no {k}")
		if isinstance(r.get("id"), str) and not ID.match(r["id"]):
			bad.append(f"{where}: its id is not snake_case: {r['id']}")
		if isinstance(r.get("decided"), str) and not DECIDED.match(r["decided"]):
			bad.append(f"{where}: decided must be the user's word (\"the user, YYYY-MM-DD ...\"): marking a test known wrong "
			           f"is the user's alone; ask the Inbox (make ask KIND=question)")
		key = (r.get("file"), r.get("case"))
		if key in keyed:
			bad.append(f"{where}: a second row for the same test case")
		keyed[key] = r
	for key, g in sorted(found.items(), key=lambda kv: (kv[0][0], str(kv[0][1]))):
		rel, case = key
		at = f"{rel}:{g['lines'][0]}"
		if case is None:
			if g["kinds"] != ["said"]:  # a file's own header may say what its known wrongs are; a WARN outside a case may not
				bad.append(f"{at}: a known-wrong outside any TEST_CASE")
			continue
		r = keyed.get(key)
		if r is None:
			bad.append(f"{at}: {', '.join(g['kinds'])} in \"{case[:90]}\" with no row in {REGISTRY}: the user's word and "
			           f"an owner first (ask the Inbox), or hold it (CHECK)")
			continue
		if sorted(r.get("kinds", [])) != g["kinds"]:
			bad.append(f"{at}: its row says {sorted(r.get('kinds', []))}, the test holds {g['kinds']}")
		if isinstance(r.get("id"), str) and r["id"] not in g["text"]:
			bad.append(f"{at}: the test case does not name its id {r['id']} (say it in the comment above the site)")
	for key, r in keyed.items():
		if key not in found or key[1] is None:
			bad.append(f"{REGISTRY}: {r.get('id')} in {r.get('file')}: no known-wrong left in \"{str(r.get('case'))[:90]}\": "
			           f"held again or gone; drop its row")
	return bad


def joined(rows, found):
	out = []
	for r in rows:
		g = found.get((r.get("file"), r.get("case")), {})
		out.append(dict(r, lines=g.get("lines", [])))
	return out


def show(rows, found):
	by = {}
	for r in joined(rows, found):
		by.setdefault(r["owner"], []).append(r)
	print(f"known wrongs: {len(rows)} test cases, {len({r['id'] for r in rows})} ids ({REGISTRY})")
	for owner in sorted(by):
		print(f"\n{owner}:")
		for r in by[owner]:
			print(f"  {r['id']}  {r['file']}:{','.join(map(str, r['lines']))}  [{', '.join(r['kinds'])}]")
			print(f"    {r['why']}")
			print(f"    until: {r.get('until') or 'kept'}; {r['decided']}")
			if r.get("follow_up"):
				print(f"    follow-up: {r['follow_up']}")


def self_test():
	src = '\n'.join([
		'TEST_CASE("a: held (Stage 1)") {', '\tCHECK(1 == 1); // WARN( in a comment is no site', '}',
		'TEST_CASE("b: warned (Stage 2)") {', '\t// known wrong (b_id)', '\tWARN(1 == 2);', '}',
		'TEST_CASE("c: may fail (Stage 3)" * doctest::may_fail()) {', '\tCHECK(1 == 2);', '}',
		'TEST_CASE("d: a list (Stage 4)") {', '\tconst std::map<int, int> known_wrong = { { 1, 2 } };', '}',
	])
	sites = sites_of("t.cpp", src)
	assert [(c[:1], k) for c, _, k in sites] == [("b", "said"), ("b", "warn"), ("c", "may_fail"), ("d", "list")], sites
	found = {}
	for case, n, kind in sites:
		g = found.setdefault(("t.cpp", case), {"lines": [], "kinds": set()})
		g["lines"].append(n)
		g["kinds"].add(kind)
	for (rel, case), g in found.items():
		g["kinds"], g["text"] = sorted(g["kinds"]), case_text(src, case)
	user = "the user, 2026-12-25 (via the Inbox): kept"
	row = lambda case, kinds, id_, **kw: dict({"id": id_, "file": "t.cpp", "case": case, "kinds": kinds, "owner": "QA",
	                                           "decided": user, "why": "w"}, **kw)
	rows = [row("b: warned (Stage 2)", ["said", "warn"], "b_id"), row("c: may fail (Stage 3)", ["may_fail"], "c_id"),
	        row("d: a list (Stage 4)", ["list"], "d_id")]
	bad = check(rows, found)
	assert len(bad) == 2 and all("does not name its id" in b for b in bad), bad  # c and d name no id
	src2 = src.replace("CHECK(1 == 2);\n}", "CHECK(1 == 2); // c_id\n}", 1).replace("{ { 1, 2 } };", "{ { 1, 2 } }; // d_id")
	for (rel, case), g in found.items():
		g["text"] = case_text(src2, case)
	assert check(rows, found) == [], check(rows, found)
	assert any("no row in" in b for b in check(rows[1:], found)), "a site with no row fails"
	assert any("drop its row" in b for b in check(rows + [row("a: held (Stage 1)", ["warn"], "a_id")], found)), "a row with no site fails"
	assert any("the user's word" in b for b in check([dict(rows[0], decided="Torch says so")] + rows[1:], found)), "no peer's word"
	assert any("test holds" in b for b in check([dict(rows[0], kinds=["warn"])] + rows[1:], found)), "kinds as the test holds them"
	# (Stage 1597) a tool's rows: found in its KNOWN_WRONG dict alone
	tool = 'X = {\n\t"a": {"id": "no"},\n}\nKNOWN_WRONG = {\n\t"across": {"id": "carry_x", "frames": (1, 2)}, # w\n}\n'
	assert [(c, n) for c, n, _ in tool_sites_of(tool)] == [("carry_record: across", 5)], tool_sites_of(tool)
	assert any("second row" in b for b in check(rows + [rows[0]], found)), "one row a test case"
	assert any("no owner" in b for b in check([dict(rows[0], owner="")] + rows[1:], found)), "an owner"
	print("known_wrongs: self-test ok")
	return 0


def main(argv):
	if "--self-test" in argv:
		return self_test()
	rows, found = load(), scan()
	if "--json" in argv:
		json.dump(joined(rows, found), sys.stdout, indent=1)
		print()
		return 0
	bad = check(rows, found)
	if "--check" in argv:
		if bad:
			print(f"known_wrongs: !! {len(bad)}:\n" + "\n".join(f"  {b}" for b in bad))
			return 1
		print(f"known_wrongs: {len(rows)} test cases known wrong, each with its row, its id, its owner and the user's word")
		return 0
	show(rows, found)
	if bad:
		print(f"\n!! {len(bad)} disagree (known_wrongs.py --check)")
	return 0


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
