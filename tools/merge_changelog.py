#!/usr/bin/env python3
"""CHANGELOG.md's merge driver (Stage 358, docs/WORKFLOW.md "Merging main"): git's union merge, then settled.

Each stage adds its entry at the top, `## Unreleased (DATE, Stage N; ...)`, and the train gives it its version when it
lands. A union merge keeps both sides' lines, which is right for two new entries, and wrong where one side released an
entry the other still holds as Unreleased: the union keeps the Unreleased heading (and whatever of its body differs)
above or below the released entry, and the train's lint refuses it. From 12-07 to 12-09 that left two branches out of
a train (141 minutes for one), held a train 40 minutes, and took seven commits by hand (348's and 352's on 12-09).

Settled (`settle`):
- an Unreleased entry of a stage that also has a released entry goes, where its body is empty or every line of it is
  in the released one (the copy a branch kept of an entry that landed meanwhile, or a heading the union left alone);
- every Unreleased entry of a stage not released goes first, above the released ones, in its order (the train
  versions it the newest);
- one blank line between entries.
An Unreleased entry whose body has a line the released one has not is kept: a person decides (the lint says so).

  merge_changelog.py BASE OURS THEIRS [PATH]    # git's driver (%O %A %B %P): the merge written to OURS
  merge_changelog.py --self-test
"""
import os
import re
import subprocess
import sys


TITLE = "# GAME_SPEC version history"


def entries_of(text):
    """(head, [entry]): each entry its '## ' heading line and the lines to the next. (Stage 1607) The title is the head's
    alone: a union that left it among the entries made it a part of the one above, moved and kept twice with it (main,
    2026-12-26: at lines 372 and 386)."""
    if TITLE in (lines := text.splitlines()) and (lines[0] != TITLE or lines.count(TITLE) > 1):
        text = TITLE + "\n\n" + "\n".join(l for l in lines if l != TITLE).lstrip("\n") + "\n"
    parts = re.split(r"(?m)^(?=## )", text)
    return parts[0], parts[1:]


def stage_of(entry):
    m = re.match(r"## \S+ \(.*?Stages? (\d+)", entry)
    return int(m.group(1)) if m else None


def body_lines(entry):
    rest = entry.split("\n", 1)[1] if "\n" in entry else ""
    return [l.rstrip() for l in rest.splitlines() if l.strip()]


def settle(text, own=None):
    """TEXT settled as a merge leaves it: (text, [what was done]). OWN: the stage whose entry goes first of all (the
    train's landing one), else the Unreleased entries keep their order."""
    head, entries = entries_of(text)
    released = {}
    for e in entries:
        if not e.startswith("## Unreleased "):
            released.setdefault(stage_of(e), set()).update(body_lines(e))
    done, unreleased, versioned = [], [], []
    for e in entries:
        if e.startswith("## Unreleased "):
            n = stage_of(e)
            if n in released and set(body_lines(e)) <= released[n]:
                done.append(f"Stage {n}'s Unreleased entry dropped: " +
                            ("a heading alone" if not body_lines(e) else "a copy of its versioned one"))
                continue
            if n in released:
                versioned.append(e)  # (a released stage's entry with something new: where it is, for a person)
            else:
                unreleased.append(e)
        else:
            versioned.append(e)
    if own is not None:
        mine = [e for e in unreleased if stage_of(e) == own]
        unreleased = mine + [e for e in unreleased if stage_of(e) != own]
    kept = unreleased + versioned
    if kept != [e for e in entries if e in kept]:
        moved_own = own is not None and kept and stage_of(kept[0]) == own and kept[0].startswith("## Unreleased ") and \
            [e for e in entries if e in kept].index(kept[0]) != 0
        done.append(f"Stage {own}'s entry moved first" if moved_own else "the Unreleased entries put first")
    out = (head + "".join(e.rstrip("\n") + "\n\n" for e in kept)).rstrip("\n") + "\n"
    if out != text and not done:
        done.append("a blank line put between entries")
    return out, done


def driver(base, ours, theirs, path=None):
    r = subprocess.run(["git", "merge-file", "-p", "--union", ours, base, theirs], capture_output=True, text=True)
    if r.returncode < 0:
        print(f"merge_changelog: git merge-file failed: {r.stderr.strip()}", file=sys.stderr)
        return 1
    text, done = settle(r.stdout)
    with open(ours, "w") as f:
        f.write(text)
    for d in done:
        print(f"merge_changelog: {path or 'CHANGELOG.md'}: {d}", file=sys.stderr)
    return 0


def self_test():
    import tempfile
    head = "# GAME_SPEC version history\n\n"
    # (Stage 1607) the title left among the entries, and twice: first, once, and nothing else of the text lost
    one, two = "## 0.2.0 (2026-12-01, Stage 2; b)\n\n- b.\n", "## 0.1.0 (2026-12-01, Stage 1; a)\n\n- a.\n"
    assert settle(one + "\n" + head + two)[0] == settle(one + "\n" + head + head + two)[0] == head + one + "\n" + two
    assert settle(head + one + "\n" + two) == (head + one + "\n" + two, []), "as it was where it is right"
    e346u = "## Unreleased (2026-12-08, Stage 346; flakes)\n\n- flakes do not fail a train\n"
    e346 = "## 0.346.0 (2026-12-08, Stage 346; flakes)\n\n- flakes do not fail a train\n"
    e265 = "## 0.346.1 (2026-12-08, Stage 265; puddles)\n\n- the floor\n"
    e348u = "## Unreleased (2026-12-09, Stage 348; costs)\n\n- a train's cost\n"
    old = "## 0.337.0 (2026-12-08, Stage 337; culprits)\n\n- a culprit\n"
    # the rules alone
    text, done = settle(head + "## Unreleased (2026-12-08, Stage 346; flakes)\n" + e265 + "\n" + e346 + "\n" + old)
    assert text == head + e265 + "\n" + e346 + "\n" + old, text
    assert done == ["Stage 346's Unreleased entry dropped: a heading alone"], done
    text, done = settle(head + e348u + "\n" + e346u + "\n" + e346 + "\n" + old)
    assert text == head + e348u + "\n" + e346 + "\n" + old and "a copy of its versioned one" in done[0], (text, done)
    more = "## Unreleased (2026-12-08, Stage 346; flakes)\n\n- flakes do not fail a train\n- and something new\n"
    text, done = settle(head + more + "\n" + e346 + "\n" + old)
    assert text == head + more + "\n" + e346 + "\n" + old and done == [], (text, done)  # (kept: a person decides)
    text, done = settle(head + e346 + "\n" + e348u + "\n" + old)
    assert text == head + e348u + "\n" + e346 + "\n" + old and done == ["the Unreleased entries put first"], (text, done)
    two = head + e348u + "\n" + "## Unreleased (2026-12-09, Stage 352; compile)\n\n- cut\n" + "\n" + old
    assert settle(two, own=352)[0].index("Stage 352") < settle(two, own=352)[0].index("Stage 348")
    assert settle(two) == (two, [])
    assert settle(head + e348u + old)[1] == ["a blank line put between entries"]
    # as git's driver: 348's case of 2026-12-09 (the branch held 346 Unreleased, main released it with 265 after)
    with tempfile.TemporaryDirectory() as d:
        files = {"base": head + e346u + "\n" + old, "ours": head + e348u + "\n" + e346u + "\n" + old,
                 "theirs": head + e265 + "\n" + e346 + "\n" + old}
        for k, v in files.items():
            open(os.path.join(d, k), "w").write(v)
        assert driver(*(os.path.join(d, k) for k in ("base", "ours", "theirs"))) == 0
        got = open(os.path.join(d, "ours")).read()
        assert got == head + e348u + "\n" + e265 + "\n" + e346 + "\n" + old, got
    print("merge_changelog: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if len(argv) < 3:
        print(__doc__)
        return 2
    return driver(*argv[:4])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
