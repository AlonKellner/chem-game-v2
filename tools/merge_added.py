#!/usr/bin/env python3
"""(Stage 275, docs/WORKFLOW.md "Merging main") The merge driver `added` for the documents every stage adds its lines
to (docs/ARCHITECTURE.md, docs/roadmap/REQUIREMENTS.md): git's own three-way merge, and where both sides added lines
at one place (the base had none there), both kept, ours first (the same lines added by both, once). A hunk where
either side changed or removed a line the base had stays a conflict, marked as git marks it: an edit of the same
row by two stages is a person's to merge.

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


def resolve(text, theirs_first=False):
    """git merge-file --diff3's output with every both-added hunk resolved: (text, conflicts left)."""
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
            out += first + [l for l in then if l not in first]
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
    text, left = resolve(r.stdout, path in WRITTEN)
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
    print("merge_added: self-test ok")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        sys.exit(self_test())
    if len(sys.argv) != 5:
        print(__doc__)
        sys.exit(2)
    sys.exit(merge(*sys.argv[1:]))
