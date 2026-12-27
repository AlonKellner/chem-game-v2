#!/usr/bin/env python3
"""ctest changelog_form (Stage 118, docs/WORKFLOW.md, "Merging main"): CHANGELOG.md as git's union merge leaves it
well formed. Two stages each add their entry at the top and the union keeps both; this holds what it cannot judge:
- every entry's heading is `## VERSION (DATE, Stage N...)`, `## Stage N (DATE; GAME_SPEC stays ...)` or, on a
  branch before it lands, `## Unreleased (DATE, Stage N...)` (`make land` gives it its version);
- no stage heads two entries (a union of one entry edited on both sides keeps both copies);
- no conflict markers;
- the newest version is GAME_SPEC.md's (its Version line), unless an Unreleased entry waits above it.
- (Stage 318) an Unreleased entry stands above every versioned one: the train gives it the next version, which must be
  the newest (2026-12-08: Stage 299's entry, put by hand below two newer versions, stopped the train for every stage).

  lint_changelog.py [CHANGELOG.md [GAME_SPEC.md]]
  lint_changelog.py --markers [ROOT]   # (Stage 1300) no conflict marker in any tracked file: Stage 1249's merge left two in
                                       # GAME_SPEC.md, and only CHANGELOG.md was read (2026-12-25)
  lint_changelog.py --self-test
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEADING = re.compile(r"^## (?:(?P<version>\d+\.\d+\.\d+)|(?P<unreleased>Unreleased)|Stage (?P<own>\d+)) \((?P<rest>.*)\)$")


def lint(changelog, spec_version=None):
    errors = []
    seen = {}
    newest = None
    released = None  # (Stage 318) the first versioned entry's line
    # (Stage 1607) the title first, and once
    titles = [n for n, line in enumerate(changelog.splitlines(), 1) if line == "# GAME_SPEC version history"]
    if titles and titles != [1]:
        errors.append(f"line {titles[-1]}: the title stands at line {', '.join(map(str, titles))}: at line 1 alone "
                      "(tools/merge_changelog.py settles it)")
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
        # (Stage 132) a stage landed in parts heads an entry for each, each naming its part ("part 2"); one part twice
        # is a union's
        part = re.search(r"\bpart (\d+)\b", m.group("rest"))
        key = (own, part.group(1) if part else None)
        if key in seen or (own, None) in seen or (part is None and any(k[0] == own for k in seen)):
            first = seen.get(key) or seen.get((own, None)) or next(v for k, v in seen.items() if k[0] == own)
            errors.append(f"line {n}: Stage {own} heads a second entry (the first at line {first}): an entry "
                          "edited on both sides of a merge, kept twice by the union (a stage landed in parts names "
                          "each: 'part 2')")
        seen[key] = n
        if m.group("version") and released is None:
            released = n
        if m.group("unreleased") and released is not None:
            errors.append(f"line {n}: an Unreleased entry below a released one (line {released}): it goes first, above "
                          "every version (the train gives it the newest)")
        if newest is None and (m.group("version") or m.group("unreleased")):
            newest = m.group("version") or "Unreleased"
    if spec_version and newest not in (None, "Unreleased") and newest != spec_version:
        errors.append(f"the newest entry is {newest}, GAME_SPEC.md's Version line {spec_version}")
    return errors


def spec_version_of(text):
    m = re.search(r"^Version (\d+\.\d+\.\d+)", text, re.M)
    return m.group(1) if m else None


def marked(root=ROOT):
    """(Stage 1300) The lines of ROOT's tracked files that begin a conflict's side or end it: ["FILE:LINE:TEXT"]. (Not the bare
    ======= between them, which underlines a heading as well.)"""
    r = subprocess.run(["git", "grep", "-nIE", r"^(<<<<<<< |>>>>>>> |\|\|\|\|\|\|\| )"], cwd=root, capture_output=True, text=True)
    if r.returncode not in (0, 1):
        raise RuntimeError(f"git grep: {r.stderr.strip()}")  # (not read is not clean)
    return r.stdout.splitlines()


def self_test_marked():
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(["git", "init", "-q", d], check=True)
        with open(os.path.join(d, "a.md"), "w") as f:
            f.write("Title\n=======\ntext <<<<<<< ours\n")
        subprocess.run(["git", "add", "-A"], cwd=d, check=True)
        assert marked(d) == [], marked(d)
        with open(os.path.join(d, "a.md"), "a") as f:
            f.write("kept\n=======\nkept too\n>>>>>>> theirs\n")
        assert marked(d) == ["a.md:7:>>>>>>> theirs"], marked(d)


def self_test():
    self_test_marked()
    good = "# h\n\n## Unreleased (2026-11-29, Stage 118; x)\n\n- a\n\n## 0.114.0 (2026-11-29, Stage 114; y)\n\n- b\n"
    assert lint(good, "0.114.0") == [], lint(good, "0.114.0")
    assert lint(good.replace("Unreleased", "0.118.0"), "0.118.0") == []
    assert any("second entry" in e for e in lint(good + "\n## 0.113.0 (2026, Stage 114; again)\n"))
    parts = good + "\n## 0.113.0 (2026, Stage 114, part 2; again)\n"
    assert any("second entry" in e for e in lint(parts))  # (the first names no part)
    parts = good.replace("Stage 114; y", "Stage 114, part 1; y") + "\n## 0.113.0 (2026, Stage 114, part 2; again)\n"
    assert lint(parts) == [], lint(parts)
    assert any("second entry" in e for e in lint(parts + "\n## 0.112.0 (2026, Stage 114, part 2; again)\n"))
    assert any("conflict marker" in e for e in lint(good + "<<<<<<< ours\n"))
    assert any("a heading is" in e for e in lint(good + "## Notes\n"))
    assert any("GAME_SPEC" in e for e in lint(good.replace("Unreleased", "0.118.0"), "0.114.0"))
    # (Stage 318) an Unreleased entry below a released one
    below = "# h\n\n## 0.119.0 (2026-11-29, Stage 119; z)\n\n- c\n\n" + good[4:]
    assert any("below a released one" in e for e in lint(below, "0.119.0")), lint(below, "0.119.0")
    assert lint(good + "\n## Stage 113 (2026; GAME_SPEC stays)\n", "0.114.0") == []
    print("lint_changelog: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if argv[:1] == ["--markers"]:
        said = marked(*argv[1:2])
        print("\n".join(f"a conflict marker: {x}" for x in said) or "no conflict marker in a tracked file")
        return 1 if said else 0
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
