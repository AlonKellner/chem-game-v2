#!/usr/bin/env python3
"""(Stage 275, docs/WORKFLOW.md "Merging main") The merge driver `added` for the documents every stage adds its lines
to (docs/ARCHITECTURE.md, docs/roadmap/REQUIREMENTS.md): git's own three-way merge, and where both sides added lines
at one place (the base had none there), both kept, ours first (the same lines added by both, once). A hunk where
either side changed or removed a line the base had stays a conflict, marked as git marks it: an edit of the same
row by two stages is a person's to merge. (Stage 1640) But GAME_SPEC.md's Version line: the land writes it, so what is
merged in (main, or the train's tip: theirs) has the right one, as the train settles it (train.version_hunks_settled).

    merge_added.py BASE OURS THEIRS PATH     (git: %O %A %B %P; the result written to OURS; exit 1 on a conflict)
    merge_added.py --self-test
"""
import os
import re
import subprocess
import sys
import tempfile

START, BASE, MID, END = "<<<<<<< ", "||||||| ", "=======", ">>>>>>> "
# (Stage 947) the documents written from the data (tools/credits.py, tools/simplifications.py): both sides' added rows
# theirs first, as merge_tables.py puts theirs' additions to the data first, so the merge is what the merged data writes
# (by the path: a copy of this driver from before it merges them ours first, and its drift test says so)
WRITTEN = ("data/CREDITS.md", "GAME_SPEC.md")


# (Stage 1516) a line that says nothing of its own: blank, no letter or digit (`}`, `)`, `---`), or a block's close
CLOSING = re.compile(r"^\s*(?:end\w*\s*\(.*\)|else\s*\(.*\)|fi|done|esac|end|endif|endfor|endwhile)\s*[;,]?\s*$", re.I)


def says_nothing(line):
    """Whether LINE (its newline aside) is blank, has no letter or digit, or only closes a block (endforeach(), fi, done)."""
    t = line.strip()
    return not re.search(r"[A-Za-z0-9]", t) or bool(CLOSING.match(t))


def holds(big, small):
    """(Stage 1516, the driver's and tools/land.py's merge check's one rule) Whether BIG holds SMALL whole, in order and
    together, SMALL saying something of its own: a lone endforeach(), brace or blank is never held (it was dropped)."""
    return any(not says_nothing(l) for l in small) and runs_in(small, big)


def runs_in(small, big):
    """Whether SMALL is a run of BIG's lines, in order and together."""
    if not small:
        return True
    n = len(small)
    return any(big[i:i + n] == small for i, l in enumerate(big) if l == small[0])


def combined(first, then, lines_alone=False):
    """(Stage 1516) Two sides' lines added at one place: one block where the two are the same whole, or one holds the
    other whole; else both whole. A line of THEN dropped for being in FIRST only in a list whose every line stands alone
    (LINES_ALONE: named by .gitattributes' `added-lines`), and never one that says nothing (`says_nothing`): a shared closing line or blank was
    dropped (1475's merge lost an endforeach() of native/CMakeLists.txt)."""
    if holds(first, then):
        return list(first)
    if holds(then, first):
        return list(then)
    if lines_alone:
        return first + [l for l in then if says_nothing(l) or l not in first]
    return first + then


def lines_alone_at(path):
    """Whether .gitattributes gives PATH `added-lines` (its every line a row of its own)."""
    r = subprocess.run(["git", "check-attr", "added-lines", "--", path], capture_output=True, text=True)
    return r.returncode == 0 and r.stdout.strip().endswith(": set")


VERSION = re.compile(r"^Version \d+\.\d+\.\d+\b")


def resolve(text, theirs_first=False, lines_alone=False, versions=False):
    """git merge-file --diff3's output with every both-added hunk resolved, and with VERSIONS one of the Version line alone:
    (text, conflicts left)."""
    out, left = [], 0
    lines = text.splitlines(keepends=True)
    i = 0
    while i < len(lines):
        if not lines[i].startswith(START):
            out.append(lines[i])
            i += 1
            continue
        ours, base, theirs, part = [], [], [], "ours"
        start = lines[i]
        i += 1
        marks = {}
        while i < len(lines) and not lines[i].startswith(END):
            line = lines[i]
            if part == "ours" and line.startswith(BASE):
                part, marks["base"] = "base", line
            elif part in ("ours", "base") and line.rstrip("\r\n") == MID:
                part, marks["mid"] = "theirs", line
            else:
                {"ours": ours, "base": base, "theirs": theirs}[part].append(line)
            i += 1
        end = lines[i] if i < len(lines) else END + "\n"
        i += 1
        if not base:
            first, then = (theirs, ours) if theirs_first else (ours, theirs)
            out += combined(first, then, lines_alone)
        elif versions and [len(x) for x in (ours, base, theirs)] == [1, 1, 1] and all(VERSION.match(x) for x in ours + base + theirs):
            out += theirs
        else:
            left += 1
            out += [start] + ours + [marks.get("base", BASE + "base\n")] + base + [marks.get("mid", MID + "\n")] + theirs + [end]
    return "".join(out), left


def merge(base, ours, theirs, path):
    r = subprocess.run(["git", "merge-file", "-p", "--diff3", "-L", "ours", "-L", "base", "-L", "theirs", ours, base,
                        theirs], capture_output=True, text=True)
    if r.returncode < 0 or r.returncode > 127:
        print(f"merge_added: git merge-file failed on {path}", file=sys.stderr)
        return 2
    text, left = resolve(r.stdout, path in WRITTEN, lines_alone_at(path), path == "GAME_SPEC.md")
    with open(ours, "w") as f:
        f.write(text)
    if left:
        print(f"merge_added: {path}: {left} place(s) both sides changed: merge them by hand", file=sys.stderr)
    return 1 if left else 0


def self_test():
    base = "# A\n- one\n- two\n\n# B\n- three\n"
    ours = "# A\n- one\n- two\n- ours added\n\n# B\n- three\n"
    theirs = "# A\n- one\n- two\n- theirs added\n\n# B\n- three\n- theirs at B\n"
    with tempfile.TemporaryDirectory() as d:
        def files(b, o, t):
            paths = [os.path.join(d, n) for n in ("base", "ours", "theirs")]
            for p, text in zip(paths, (b, o, t)):
                open(p, "w").write(text)
            return paths
        b, o, t = files(base, ours, theirs)
        assert merge(b, o, t, "doc") == 0
        got = open(o).read()
        assert got == "# A\n- one\n- two\n- ours added\n- theirs added\n\n# B\n- three\n- theirs at B\n", got
        # the same line added by both: once
        b, o, t = files(base, base + "- same\n", base + "- same\n")
        assert merge(b, o, t, "doc") == 0 and open(o).read() == base + "- same\n"
        # (Stage 1516) two blocks that end alike: each kept whole (theirs' closing line was dropped, being in ours' block:
        # 1475's merge with main lost an endforeach() of native/CMakeLists.txt, and CMake failed)
        blocks = "foreach(a)\n  one(a)\nendforeach()\n", "foreach(b)\n  two(b)\nendforeach()\n"
        b, o, t = files(base, base + blocks[0], base + blocks[1])
        assert merge(b, o, t, "doc") == 0 and open(o).read() == base + blocks[0] + blocks[1], open(o).read()
        # and blank lines between rows: kept
        b, o, t = files(base, base + "\n- x\n", base + "\n- y\n")
        assert merge(b, o, t, "doc") == 0 and open(o).read() == base + "\n- x\n\n- y\n", open(o).read()
        # one side's block inside the other's (both took the same lines, one more): once
        b, o, t = files(base, base + "- same\n- more\n", base + "- same\n")
        assert merge(b, o, t, "doc") == 0 and open(o).read() == base + "- same\n- more\n", open(o).read()
        # in a list whose lines stand alone (`added-lines`), a row both added kept once, a blank never taken for one
        assert combined(["| a |\n", "\n", "| b |\n"], ["| a |\n", "\n", "| c |\n"], True) == ["| a |\n", "\n", "| b |\n", "\n", "| c |\n"]
        assert combined(["| a |\n", "| b |\n"], ["| a |\n", "| c |\n"]) == ["| a |\n", "| b |\n", "| a |\n", "| c |\n"]
        # a lone closing line, brace or blank on one side, held inside the other's block: kept both times
        for lone in ("endforeach()\n", "}\n", "\n"):
            assert combined(["foreach(a)\n", "  one(a)\n", lone], [lone]) == ["foreach(a)\n", "  one(a)\n", lone, lone], lone
            assert combined([lone], ["foreach(a)\n", lone]) == [lone, "foreach(a)\n", lone], lone
            assert combined(["| a |\n", lone], ["| b |\n", lone], True) == ["| a |\n", lone, "| b |\n", lone], lone
        assert says_nothing("    endforeach()\n") and says_nothing("}\n") and says_nothing("\n") and says_nothing("fi\n")
        assert not says_nothing("- same\n") and not says_nothing("end of the list\n")
        # an edit of one line by both: a conflict, marked
        b, o, t = files(base, base.replace("- two", "- two (ours)"), base.replace("- two", "- two (theirs)"))
        assert merge(b, o, t, "doc") == 1
        got = open(o).read()
        assert re.search(r"<<<<<<< ours\n- two \(ours\)\n\|\|\|\|\|\|\| base\n- two\n=======\n- two \(theirs\)\n>>>>>>> theirs\n", got), got
        # (Stage 947) a document written from the data: theirs' rows first, as the data's merge puts them
        b, o, t = files(base, ours, theirs)
        assert merge(b, o, t, "data/CREDITS.md") == 0
        assert open(o).read() == "# A\n- one\n- two\n- theirs added\n- ours added\n\n# B\n- three\n- theirs at B\n"
        # one side's edit, the other's addition elsewhere: git's own merge
        b, o, t = files(base, base.replace("- one", "- one!"), base + "- end\n")
        assert merge(b, o, t, "doc") == 0 and open(o).read() == base.replace("- one", "- one!") + "- end\n"
        # (Stage 1640) the Version line changed on both sides: what is merged in has it; in another file, or with another line
        # changed beside it, a conflict as before
        spec = lambda v, more="": f"# Spec\n\nVersion 0.{v}.0 (history: `CHANGELOG.md`).{more}\n\n# A\n- one\n"
        b, o, t = files(spec(1), spec(3) + "- ours\n", spec(2) + "- theirs\n")
        assert merge(b, o, t, "GAME_SPEC.md") == 0 and open(o).read() == spec(2) + "- theirs\n- ours\n", open(o).read()
        b, o, t = files(spec(1), spec(3), spec(2))
        assert merge(b, o, t, "docs/ARCHITECTURE.md") == 1
        b, o, t = files(spec(1), spec(3).replace("# A", "# B"), spec(2).replace("# A", "# C"))
        assert merge(b, o, t, "GAME_SPEC.md") == 1 and "<<<<<<<" in open(o).read()
    print("merge_added: self-test ok")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        sys.exit(self_test())
    if len(sys.argv) != 5:
        print(__doc__)
        sys.exit(2)
    sys.exit(merge(*sys.argv[1:]))
