#!/usr/bin/env python3
"""(Stage 1674) What a landed stage was: "game", "fix" or "tooling": the one rule of tools/efficiency.py and
tools/review_audit.py (the Judge's own, of 2026-12-27; the user, that day: stages of tools, documents or tests alone were
counted as the game's). By the files its merge changed: with none of the game's own it is tooling, whatever its subject says.

  python3 -I tools/landing_kind.py --self-test
"""
import re
import sys

TOOLING = re.compile(r"tooling only|tools only|no behaviour|tooling:|\(tooling", re.I)
# (Stage 1938, the audit's idea 24) only words that say the stage mends a landed one: "red", "wrong", "fail", "leak" and "broke" are the game's own too
FIX = re.compile(r"\bfix(?:es|ed)?\b|fix[- ]forward|\bmend(?:s|ed)?\b|\brepair(?:s|ed)?\b|\bbugs?\b|\bregression|\bbroke main\b|\bknown failure|\bfinding C-|\bledger [A-Z]-", re.I)
FIX_BEFORE = re.compile(r"fix|mend|repair|restor|put back|fail|regression|broke|\bbug|wrong|finding C-|ledger [A-Z]-|leak|known failure|\bred\b", re.I)  # (the rule until 2027-01-02: told beside the new one in trend.tsv until 2027-01-09)
GAME = re.compile(r"^(native/(core|game|capi|tables|datagen|hosts/godot)/|engines/godot/|data/)")
NOT_GAME = re.compile(r"^data/(pace|sources|times|shares)\.json|^engines/godot/(tests|tools)/|/tests/|\.md$|\.jsonl$")
WORDS = re.compile(r"^data/(puzzles/|tutorials/|labels\.json|names\.json|experiments\.json|puzzles\.json)")
SAID = re.compile(r'^[+-]\s*(?:"[^"]*"\s*:\s*)?(?:\[\s*)?"(?:[^"\\]|\\.)*\s(?:[^"\\]|\\.)*"\s*(?:\]\s*)?,?\s*$')  # a line whose value is a sentence: it has a space, no id has
ARGS = ["-m", "--name-only", "--format=%x01%ct%x02%s%x02"]  # git log origin/main --first-parent --merges ... with these


def kind(subject, files, fix=FIX):
	if not any(GAME.search(f) and not NOT_GAME.search(f) for f in files):
		return "tooling"
	return "tooling" if TOOLING.search(subject) else "fix" if fix.search(subject) else "game"


def words_files(files):
	"""(Stage 1938) The game's own of FILES where each of them holds words: the puzzles', the tutorials', the labels' and the names' data. Else none."""
	own = [f for f in files if GAME.search(f) and not NOT_GAME.search(f)]
	return own if all(WORDS.match(f) for f in own) else []


def words_alone(diff):
	"""(Stage 1938) Whether the DIFF of such files changes sentences alone: no number, no id, nothing put on a bench or taken off it."""
	changed = [line for line in diff.splitlines() if line[:1] in "+-" and not line.startswith(("+++", "---")) and line[1:].strip(" \t[]{},")]
	return bool(changed) and all(SAID.match(line) for line in changed)


def rows(out):
	"""[(time, stage, kind)] of the stages' merges in git log's output, newest first, each stage once."""
	seen, got = set(), []
	for block in out.split("\x01")[1:]:
		t, s, files = block.split("\x02", 2)
		m = re.match(r"Merge Stage (\d+)", s)
		if m and m.group(1) not in seen:
			seen.add(m.group(1))
			got.append((int(t), int(m.group(1)), kind(s, files.split())))
	return got


def self_test():
	assert kind("x", ["tools/a.py", "docs/b.md"]) == "tooling"
	assert kind("x", ["data/pace.json", "native/tests/game/t.cpp", "GAME_SPEC.md"]) == "tooling"
	assert kind("a new tap", ["native/game/src/ui.cpp"]) == "game"
	assert kind("a new tap (no behaviour)", ["native/game/src/ui.cpp"]) == "tooling"
	assert kind("mends the tap", ["data/puzzles.json"]) == "fix"
	native = ["native/game/src/ui.cpp", "data/puzzles/a.json"]
	for subject in ("Merge Stage 1760: Three puzzles: Only the red (warm acid takes the black), Red copper out of blue crystals", "Merge Stage 1758: a limit that began within and broke reads 0 %",
			"Merge Stage 1772: a goal's row and its label are one drawing; lost red", "Merge Stage 1902: a cracked beaker leaks only under itself"):
		assert kind(subject, native) == "game", subject
	for subject in ("Merge Stage 1749: Mended (the Judge's pictures): the outline of a vessel in the hand", "Merge Stage 1775: Fix forward of Stage 1764: burner_air_knob waits", "fixes the tap", "A repair: a tap used a second time (Stage 1894)", "a regression of Stage 9"):
		assert kind(subject, native) == "fix", subject
	assert words_files(["data/puzzles/a.json", "native/tests/t.cpp", "docs/b.md"]) == ["data/puzzles/a.json"] and words_files(native) == [] == words_files(["docs/b.md"])
	assert words_alone('--- a/x\n+++ b/x\n@@ -1 +1 @@\n-\t"hint": "Pour it all.",\n+\t"hint": "Pour \\"half\\" of it.",\n+\t"One more line."\n+\t],\n')
	for line in ('"ml": 50,', '"item": "beaker",', '"x": [1, 2]', '{"text": "Pour it", "ml": 3}', '"kept": true'):
		assert not words_alone("+\t" + line) and not words_alone('+"a b"\n+' + line), line
	assert not words_alone("")
	assert rows("\x015\x02Merge Stage 7: a\x02\n\ndata/x.json\n\x014\x02Merge Stage 7: a\x02\n\x013\x02Merge main\x02\n") == [(5, 7, "game")]
	print("landing_kind: self-test ok")


if __name__ == "__main__":
	if sys.argv[1:] != ["--self-test"]:
		sys.exit(__doc__)
	self_test()
