#!/usr/bin/env python3
"""ctest changelog_form (Stage 118, docs/WORKFLOW.md, "Merging main"): CHANGELOG.md as git's union merge leaves it
well formed. Two stages each add their entry at the top and the union keeps both; this holds what it cannot judge:
- every entry's heading is `## VERSION (DATE, Stage N...)`, `## Stage N (DATE; GAME_SPEC stays ...)` or, on a
  branch before it lands, `## Unreleased (DATE, Stage N...)` (`make land` gives it its version);
- no stage heads two entries (a union of one entry edited on both sides keeps both copies);
- no conflict markers;
- the newest version is GAME_SPEC.md's (its Version line), unless an Unreleased entry waits above it.

  lint_changelog.py [CHANGELOG.md [GAME_SPEC.md]]
  lint_changelog.py --self-test
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEADING = re.compile(r"^## (?:(?P<version>\d+\.\d+\.\d+)|(?P<unreleased>Unreleased)|Stage (?P<own>\d+)) \((?P<rest>.*)\)$")


def lint(changelog, spec_version=None):
    errors = []
    seen = {}
    newest = None
    for n, line in enumerate(changelog.splitlines(), 1):
        if re.match(r"^(<<<<<<<|=======$|>>>>>>>|\|\|\|\|\|\|\|)", line):
            errors.append(f"line {n}: a conflict marker")
        if not line.startswith("## "):
            continue
        m = HEADING.match(line)
        if not m:
            errors.append(f"line {n}: a heading is '## VERSION (DATE, Stage N ...)', '## Stage N (DATE; ...)' "
                          f"or '## Unreleased (DATE, Stage N ...)': {line[:100]}")
            continue
        own = m.group("own")
        if own is None:
            s = re.search(r"Stages? (\d+)", m.group("rest"))
            own = s.group(1) if s else None
            if own is None:
                errors.append(f"line {n}: the heading names no stage: {line[:100]}")
                continue
        if own in seen:
            errors.append(f"line {n}: Stage {own} heads a second entry (the first at line {seen[own]}): an entry "
                          "edited on both sides of a merge, kept twice by the union")
        seen[own] = n
        if newest is None and (m.group("version") or m.group("unreleased")):
            newest = m.group("version") or "Unreleased"
    if spec_version and newest not in (None, "Unreleased") and newest != spec_version:
        errors.append(f"the newest entry is {newest}, GAME_SPEC.md's Version line {spec_version}")
    return errors


def spec_version_of(text):
    m = re.search(r"^Version (\d+\.\d+\.\d+)", text, re.M)
    return m.group(1) if m else None


def self_test():
    good = "# h\n\n## Unreleased (2026-11-29, Stage 118; x)\n\n- a\n\n## 0.114.0 (2026-11-29, Stage 114; y)\n\n- b\n"
    assert lint(good, "0.114.0") == [], lint(good, "0.114.0")
    assert lint(good.replace("Unreleased", "0.118.0"), "0.118.0") == []
    assert any("second entry" in e for e in lint(good + "\n## 0.113.0 (2026, Stage 114; again)\n"))
    assert any("conflict marker" in e for e in lint(good + "<<<<<<< ours\n"))
    assert any("a heading is" in e for e in lint(good + "## Notes\n"))
    assert any("GAME_SPEC" in e for e in lint(good.replace("Unreleased", "0.118.0"), "0.114.0"))
    print("lint_changelog: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    changelog = argv[0] if argv else os.path.join(ROOT, "CHANGELOG.md")
    spec = argv[1] if len(argv) > 1 else os.path.join(ROOT, "GAME_SPEC.md")
    errors = lint(open(changelog, encoding="utf-8").read(), spec_version_of(open(spec, encoding="utf-8").read()))
    for e in errors:
        print(f"CHANGELOG.md: {e}")
    if not errors:
        print("CHANGELOG.md: well formed")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
