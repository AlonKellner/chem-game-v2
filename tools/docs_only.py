#!/usr/bin/env python3
"""(Stage 283) Whether the commit gate has anything to gate: exit 0 (nothing) where every change since the last
commit the gate passed (`<git dir>/gate_passed`, gates.sh) is a document (docs/, CHANGELOG.md), committed or not, and
nothing is untracked outside docs/; else 1. `make gate` then takes no slots (2026-12-07: a docs-only gate waited
five minutes for six slots, and was refused). CI's commit gate skips the same changes (stage.yml, Stage 275).

  docs_only.py               # exit 0: documents alone since the gate's last pass (said); 1: gate it
  docs_only.py --self-test
"""
import os
import re
import subprocess
import sys

DOCS = re.compile(r"^(docs/|CHANGELOG\.md$)")


def documents_alone(paths):
    return bool(paths) and all(DOCS.match(p) for p in paths)


def git(*args):
    r = subprocess.run(["git", *args], capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None


def main():
    git_dir = (git("rev-parse", "--path-format=absolute", "--git-dir") or "").strip()
    try:
        passed = open(os.path.join(git_dir, "gate_passed")).read().split()[0]
    except (OSError, IndexError):
        return 1
    changed = git("diff", "--name-only", passed)  # (the working tree against the passed commit: committed or not)
    untracked = git("ls-files", "--others", "--exclude-standard")
    if changed is None or untracked is None:
        return 1
    paths = changed.split() + untracked.split()
    if not paths:
        print(f"gate: nothing changed since the gate passed at {passed[:9]}")
        return 0
    if documents_alone(paths):
        print(f"gate: documents alone since the gate passed at {passed[:9]} ({len(paths)} files): nothing to gate")
        return 0
    return 1


def self_test():
    assert documents_alone(["docs/TDD_1_X.md", "CHANGELOG.md"])
    assert not documents_alone(["docs/a.md", "tools/x.py"])
    assert not documents_alone(["CHANGELOG.md.orig"]) and not documents_alone([])
    assert not documents_alone(["GAME_SPEC.md"])  # (the spec's version line is a land's, and its text the design's)
    print("docs_only: self-test ok")
    return 0


if __name__ == "__main__":
    sys.exit(self_test() if sys.argv[1:] == ["--self-test"] else main())
