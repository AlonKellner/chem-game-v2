#!/usr/bin/env python3
"""(Stage 1674) What a landed stage was: "game", "fix" or "tooling": the one rule of tools/efficiency.py and
tools/review_audit.py (the Judge's own, of 2026-12-27; the user, that day: stages of tools, documents or tests alone were
counted as the game's). By the files its merge changed: with none of the game's own it is tooling, whatever its subject says.

  python3 -I tools/landing_kind.py --self-test
"""
import re
import sys

TOOLING = re.compile(r"tooling only|tools only|no behaviour|tooling:|\(tooling", re.I)
FIX = re.compile(r"fix|mend|repair|restor|put back|fail|regression|broke|\bbug|wrong|finding C-|ledger [A-Z]-|leak|known failure|\bred\b", re.I)
GAME = re.compile(r"^(native/(core|game|capi|tables|datagen|hosts/godot)/|engines/godot/|data/)")
NOT_GAME = re.compile(r"^data/(pace|sources|times|shares)\.json|^engines/godot/(tests|tools)/|/tests/|\.md$|\.jsonl$")
ARGS = ["-m", "--name-only", "--format=%x01%ct%x02%s%x02"]  # git log origin/main --first-parent --merges ... with these


def kind(subject, files):
	if not any(GAME.search(f) and not NOT_GAME.search(f) for f in files):
		return "tooling"
	return "tooling" if TOOLING.search(subject) else "fix" if FIX.search(subject) else "game"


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
	assert rows("\x015\x02Merge Stage 7: a\x02\n\ndata/x.json\n\x014\x02Merge Stage 7: a\x02\n\x013\x02Merge main\x02\n") == [(5, 7, "game")]
	print("landing_kind: self-test ok")


if __name__ == "__main__":
	if sys.argv[1:] != ["--self-test"]:
		sys.exit(__doc__)
	self_test()
