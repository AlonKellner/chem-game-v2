#!/usr/bin/env python3
"""data/CREDITS.md written from data/sources.json (Stage 674, docs/TDD_674_LICENCES.md).

Every source the game's numbers come from, under the terms each is used under, in the data's own folder so that a
package carries it. Edit data/sources.json, then `--write`.

  tools/credits.py              check: data/CREDITS.md is what the sources write (ctest credits_drift), and data/LICENSE.md
                                names each file with values under restricted terms; exit 1 where not
  tools/credits.py --write      write it
  tools/credits.py --self-test  a source with no credit is found, and so is a line changed by hand
"""
import copy
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCES = ROOT / "data" / "sources.json"
CREDITS = ROOT / "data" / "CREDITS.md"
LICENCE = ROOT / "data" / "LICENSE.md"
REFERENCES = ROOT / "data" / "references.json"  # (Stage 1040) the works, by id (tools/references.py)
KINDS = ("measured", "calibrated", "estimated")
OWN = "own"  # the licence of what the game made itself: nobody's to credit
FILE = re.compile(r".+?\.(?:json|csv)")  # a pattern's file


def references_section(registry, refs):
	"""(Stage 1040) The works the entries cite by id (data/references.json), sorted by id: one line each."""
	sys.path.insert(0, str(ROOT / "tools"))
	import references
	cited = references.cited_refs(registry, refs, references.data_cites()[0])  # (Stage 1510) and the labels' refs
	if not cited:
		return []
	return ["## References", "", "(Written from `references.json`: each work a data/sources.json entry cites by id.)", ""] + \
		[f"- [{i['id']}] {references.rendered(i)}" for i in cited] + [""]


def written(registry, refs=None):
	"""CREDITS.md's text: a section for each of the file's licences that an entry has, its sources in the file's order."""
	out = ["# Where the data comes from", "",
		"(Written from `sources.json` by `tools/credits.py --write`: edit that. `docs/DATA_SOURCES.md` has each source in full,",
		"with what was read of it and the tests that hold the game to it.)", "", registry["given"]["words"], ""]
	for name, licence in registry["licences"].items():
		if name == OWN:
			continue
		said = {}  # each source's words, with the files its values are in
		for entry in registry["entries"]:
			kind = next((k for k in KINDS if k in entry), None)
			if kind is None or entry.get("licence") != name:
				continue
			files = said.setdefault(entry[kind], [])
			files += [f for f in dict.fromkeys(FILE.match(p).group(0) for p in entry["data"]) if f not in files]
		if not said:
			continue
		out += [f"## {licence.get('title', name)}", "", licence["terms"][0].upper() + licence["terms"][1:] + ".", ""]
		out += [f"- {', '.join(f'`{f}`' for f in files)}: {words}" for words, files in said.items()]
		out.append("")
	out += references_section(registry, refs or {"references": []})
	return "\n".join(out)


def uncredited(registry, text):
	"""The sources (no design, nothing of the game's own) whose words the text lacks."""
	return [e[k] for e in registry["entries"] for k in KINDS if k in e and e.get("licence") != OWN and e[k] not in text]


def unlisted(registry, text):
	"""The files with values under restricted terms that the data's licence does not except by name."""
	shut = {n for n, l in registry["licences"].items() if l["status"] == "restricted"}
	return sorted({FILE.match(p).group(0) for e in registry["entries"] if e.get("licence") in shut for p in e["data"]
		if f"`{FILE.match(p).group(0)}`" not in text})


def self_test():
	registry = json.loads(SOURCES.read_text(encoding="utf-8"))
	text = written(registry)
	assert not uncredited(registry, text), uncredited(registry, text)[:2]
	more = copy.deepcopy(registry)
	more["entries"].append({"data": ["species.json/species/ozone/density"], "measured": "Nobody 1900", "licence": "facts"})
	assert uncredited(more, text) == ["Nobody 1900"] and written(more) != text
	assert "`species.json`: Nobody 1900" in written(more)
	unknown = copy.deepcopy(more)
	unknown["entries"][-1]["licence"] = "free"  # (terms the file does not declare: no section takes it)
	assert uncredited(unknown, written(unknown)) == ["Nobody 1900"]
	more["entries"][-1]["licence"] = next(n for n, l in more["licences"].items() if l["status"] == "restricted")
	assert unlisted(more, LICENCE.read_text(encoding="utf-8")) == ["species.json"]
	# (Stage 1040) the references the entries cite, by id, sorted; none cited: no section
	refs = {"references": [{"id": "zed2001b", "type": "book", "title": "Z", "issued": {"date-parts": [[2001]]}, "author": [{"family": "Zed"}]},
	                       {"id": "abe1999a", "type": "book", "title": "A", "issued": {"date-parts": [[1999]]}, "author": [{"family": "Abe"}]}]}
	cites = copy.deepcopy(registry)
	cites["entries"].append({"data": ["x.json/y"], "measured": "Zed 2001; Abe 1999", "licence": "facts", "refs": ["zed2001b", "abe1999a"]})
	got = written(cites, refs)
	assert got.index("- [abe1999a] Abe (1999). A.") < got.index("- [zed2001b] Zed (2001). Z."), got[-300:]
	assert "## References" not in written(registry, {"references": refs["references"]}) or any("refs" in e and e["refs"] for e in registry["entries"])
	print(f"credits self-test: ok ({len(text.splitlines())} lines)")


def main():
	if "--self-test" in sys.argv:
		self_test()
		return 0
	registry = json.loads(SOURCES.read_text(encoding="utf-8"))
	refs = json.loads(REFERENCES.read_text(encoding="utf-8")) if REFERENCES.exists() else None
	text = written(registry, refs)
	if "--write" in sys.argv:
		CREDITS.write_text(text, encoding="utf-8")
		return 0
	if not CREDITS.exists() or CREDITS.read_text(encoding="utf-8") != text:
		print("data/CREDITS.md is not what data/sources.json writes: tools/credits.py --write")
		return 1
	if missing := unlisted(registry, LICENCE.read_text(encoding="utf-8")):
		print("data/LICENSE.md gives as CC BY 4.0 what is under restricted terms: name there " + ", ".join(missing))
		return 1
	return 0


if __name__ == "__main__":
	sys.exit(main())
