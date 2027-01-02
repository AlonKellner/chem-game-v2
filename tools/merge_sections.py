#!/usr/bin/env python3
"""(Stage 1937, docs/WORKFLOW.md "Merging main") The merge driver `sections`, for a document whose headings each start an entry of their own
(docs/roadmap/PUZZLE_WALKTHROUGHS.md, a heading a puzzle): a three-way merge by section, in the order and by the rules of
tools/merge_tables.py (beside it), which merges data/puzzles.json. A section is its heading and the text to the next heading; who it is: a
numbered puzzle by its number ("### 42. ..."), anything else by its heading.

- a section one side changed is taken; one both added at one place, both kept, main's first; one a side moved stays moved;
- one both sides changed is merged by its paragraphs, a table's by its rows: two notes added to one puzzle are both kept. A paragraph both
  changed, unlike, always stops, even where their lines lie apart (a puzzle's Asked, First, Then and Solved are one paragraph).

- a list (a .txt: native/tests/data/puzzle_*.txt), a row a line, its first word who it is: merged by the same rules, a row both changed
  stopping; sorted again where both sides were.

    merge_sections.py BASE OURS THEIRS PATH     (git: %O %A %B %P; the result written to OURS; exit 1 on a conflict)
    merge_sections.py --self-test
"""
import hashlib
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # (python3 -I leaves it out)
import merge_tables

HEADING = re.compile(r"^#{1,6} .*$", re.M)
NUMBERED = re.compile(r"^### (\d+[a-z]?)\. ")


def rows(text):
    """[(who, its line)] of a list: a row by its first word, a note by itself; a blank line goes with the one before."""
    out = []
    for line in text.splitlines(keepends=True):
        if line.strip():
            out.append((line.strip() if line.startswith("#") else "row " + line.split()[0], line))
    return unlike(out)


def unlike(out):
    who = [w for w, _ in out]
    if len(set(who)) != len(who):
        raise ValueError(f"two sections are {next(w for w in who if who.count(w) > 1)!r}")
    return out


def sections(text):
    """[(who, its text)], the text before the first heading as "". ValueError where two are the same one."""
    at = [0] + [m.start() for m in HEADING.finditer(text) if m.start() > 0] + [len(text)]
    out = []
    for a, b in zip(at, at[1:]):
        head = text[a:b].split("\n", 1)[0]
        n = NUMBERED.match(head)
        out.append((f"puzzle {n[1]}" if n else head if head.startswith("#") else "", text[a:b]))
    return unlike(out)


def paragraphs(text):
    """TEXT's paragraphs, each with the blank lines after it; each row of a table is one."""
    out = []
    for p in re.findall(r"(?:[^\n]*\S[^\n]*(?:\n|\Z))+(?:[^\S\n]*\n)*|\n+", text):
        out += re.findall(r"[^\n]*\n(?:[^\S\n]*\n)*|[^\n]+\Z", p) if p.startswith("|") else [p]
    assert "".join(out) == text
    return out


def in_order(who):
    """A list's rows by their first words, its notes first, as they stand."""
    return [w for w in who if not w.startswith("row ")] + sorted(w for w in who if w.startswith("row "))


def digest(text):
    """TEXT as one word, so that the tables' merge never merges within it."""
    return hashlib.sha256(text.encode()).hexdigest()


def within(base, ours, theirs, main_is_ours):
    """One section changed on both sides, merged by its paragraphs; None where both changed one."""
    sides = [paragraphs(t) for t in (base, ours, theirs)]
    text_of = {digest(p): p for side in sides for p in side}
    merged = merge_tables.merge_texts(*(json.dumps([digest(p) for p in side]) for side in sides), main_is_ours=main_is_ours)
    return None if merged is None else "".join(text_of[d] for d in json.loads(merged))


def merge_texts(base, ours, theirs, main_is_ours=False, a_list=False):
    """(the merged text or None, why not)."""
    try:
        sides = [(rows if a_list else sections)(t) for t in (base, ours, theirs)]
    except ValueError as e:
        return None, str(e)
    b, o, t = (dict(side) for side in sides)
    both = [w for w in b if w in o and w in t and len({b[w], o[w], t[w]}) == 3]
    for w in both:
        got = None if a_list else within(b[w], o[w], t[w], main_is_ours)
        if got is None:
            return None, f"both sides changed {'' if a_list else 'one paragraph of '}{w!r}"
        o[w] = t[w] = got
    text_of = {digest(x): x for side in (b, o, t) for x in side.values()}
    stops = []
    merged = merge_tables.merge_texts(*(json.dumps([{"id": w, "text": digest(x)} for w, x in side.items()]) for side in (b, o, t)),
                                      main_is_ours=main_is_ours, stops=stops)
    if merged is not None:
        out = json.loads(merged)
        if a_list and all(list(side) == in_order(side) for side in (o, t)):
            place = {w: i for i, w in enumerate(in_order([e["id"] for e in out]))}
            out.sort(key=lambda e: place[e["id"]])
        return "".join(text_of[e["text"]] for e in out), ""
    if stops:
        return None, stops[0]
    apart = [w for w in {**b, **o, **t} if o.get(w) != t.get(w) and b.get(w) not in (o.get(w), t.get(w))]
    return None, "added by both, or taken out by one and changed by the other: " + ", ".join(repr(w) for w in apart)


def main(argv):
    base, ours, theirs, path = argv
    read = lambda f: open(f, encoding="utf-8", newline="").read()
    text, why = merge_texts(read(base), read(ours), read(theirs), merge_tables.on_main(), path.endswith(".txt"))
    if text is None:
        subprocess.run(["git", "merge-file", "-L", "ours", "-L", "base", "-L", "theirs", ours, base, theirs])
        print(f"merge_sections: {path}: {why}: settle it by hand, whether or not there are markers", file=sys.stderr)
        return 1
    with open(ours, "w", encoding="utf-8", newline="") as f:
        f.write(text)
    return 0


def self_test():
    doc = lambda *parts: "# The puzzles\n\nIntro.\n\n" + "".join(f"### {p}\n\n" for p in parts)
    a, b, c = "1. One (R)\ntext a\n\nmore a", "2. Two (T)\ntext b", "3. Three (I)\ntext c"
    base = doc(a, b, c)
    assert "".join(t for _, t in sections(base)) == base and [w for w, _ in sections(base)][1:] == ["puzzle 1", "puzzle 2", "puzzle 3"]
    # a puzzle added by both after the same one: main's first; one's edit beside the other's addition
    assert merge_texts(base, doc(a, "1a. Mine\nx", b, c), doc(a, "1b. Main's\ny", b, c))[0] == doc(a, "1b. Main's\ny", "1a. Mine\nx", b, c)
    assert merge_texts(base, doc(a, "1a. Mine\nx", b, c), doc(a.replace("text", "new"), b, c))[0] == doc(a.replace("text", "new"), "1a. Mine\nx", b, c)
    # a heading reworded is the same puzzle, changed
    assert merge_texts(base, doc(a.replace("(R)", "(R) (built)"), b, c), doc(a, b.replace("text", "new"), c))[0] == doc(a.replace("(R)", "(R) (built)"), b.replace("text", "new"), c)
    # moved by one side, changed by the other: both kept, whichever side is main
    for o, t in ((doc(b, c, a), doc(a.replace("more", "most"), b, c)), (doc(a.replace("more", "most"), b, c), doc(b, c, a))):
        assert merge_texts(base, o, t)[0] == doc(b, c, a.replace("more", "most"))
    # one paragraph of a puzzle changed on both sides stops, its lines overlapping or apart; changed alike, it does not
    for mine in (a.replace("text", "mine"), a.replace("(R)", "(T)")):
        got, why = merge_texts(base, doc(mine, b, c), doc(a.replace("text", "theirs"), b, c))
        assert got is None and why == "both sides changed one paragraph of 'puzzle 1'", (got, why)
    # two paragraphs of it: both taken; a note each, main's first (1851 and 1854 in puzzle 11)
    assert merge_texts(base, doc(a.replace("text", "mine"), b, c), doc(a.replace("more", "main's"), b, c))[0] == doc(a.replace("text", "mine").replace("more", "main's"), b, c)
    note = lambda n: a.replace("\n\n", f"\n\n{n}\n\n")
    assert merge_texts(base, doc(note("mine"), b, c), doc(note("main's"), b, c))[0] == doc(note("main's\n\nmine"), b, c)
    # a table's rows, each by itself: two rows side by side taken out, one by each side (1890 and 1900 in the mystery table)
    rows = lambda *r: doc(a, "9. T (I)\n\n| A |\n|---|\n" + "".join(f"| {x} |\n" for x in r) + "\nend")
    assert merge_texts(rows(1, 2, 3, 4), rows(2, 3, 4), rows(1, 3, 4))[0] == rows(3, 4)
    same = doc(a.replace("text", "same"), b, c)
    assert merge_texts(base, same, same)[0] == same
    # one number given to two new puzzles; changed by one and taken out by the other; moved to two places: each stops
    assert merge_texts(base, doc(a, b, c, "4. Mine\nx"), doc(a, b, c, "4. Main's\ny"))[0] is None
    assert merge_texts(base, doc(b, c), doc(a.replace("text", "new"), b, c))[0] is None
    d, e = "4. Four (I)\ntext d", "5. Five (I)\ntext e"
    got, why = merge_texts(doc(a, b, c, d, e), doc(b, c, a, d, e), doc(b, c, d, e, a))
    assert got is None and "moved on both sides" in why, (got, why)
    # two sections of one name: not guessed at
    assert merge_texts(base, doc(a, a, b, c), base)[0] is None
    # a list: two rows added at one place, both kept and in order; one row changed by both stops; a row twice is not guessed at
    lst = lambda *r: "# Notes.\n" + "".join(x + "\n" for x in r)
    both = lambda b_, o_, t_: merge_texts(b_, o_, t_, False, True)
    assert both(lst("a 1", "z 2"), lst("a 1", "b 3", "z 2"), lst("a 1", "c 4 # why", "z 2"))[0] == lst("a 1", "b 3", "c 4 # why", "z 2")
    assert both(lst("a 1", "b 2", "c 3"), lst("a 1", "c 3"), lst("a 9", "b 2", "c 3"))[0] == lst("a 9", "c 3")
    assert both(lst("a 1", "b 2"), lst("a 1", "b 3"), lst("a 1", "b 4")) == (None, "both sides changed 'row b'")
    assert both(lst("a 1"), lst("a 1", "b 3"), lst("a 1", "b 4"))[0] is None
    assert both(lst("a 1"), lst("a 1", "a 2"), lst("a 1", "b 1"))[0] is None
    assert both(lst("z 1", "a 2"), lst("z 1", "m 1", "a 2"), lst("z 1", "a 2", "b 1"))[0] == lst("z 1", "m 1", "a 2", "b 1")  # (unsorted: left so)
    print("merge_sections: self-test ok")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        sys.exit(self_test())
    if len(sys.argv) != 5:
        print(__doc__)
        sys.exit(2)
    sys.exit(main(sys.argv[1:]))
