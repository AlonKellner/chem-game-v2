#!/usr/bin/env python3
"""(Stage 456, docs/TDD_456_PENDING_STAYS_OUT.md) The merge driver `pending` for bench/verify/shares_pending.txt: the
list merged by experiment, a line an id (its first word; '#' a note, tools/shares.py pending_ids). An id either side
took out stays out; an id either side added, or marked again (its line not the base's), is kept. Notes and other lines
are ours. Never a conflict.

git's union (Stage 416's driver) kept both sides of a hunk: where main took an id out (a train wrote its shares in)
and a branch added a line beside it, the id came back, and its shares were measured again on main after the next land
(battery after Stage 438's, 2026-12-13, its golden record unchanged).

    merge_lines.py BASE OURS THEIRS PATH     (git: %O %A %B %P; the result written to OURS)
    merge_lines.py --self-test
"""
import os
import sys
import tempfile


def id_of(line):
    words = line.split("#", 1)[0].split()
    return words[0] if words else None


def by_id(text):
    out = {}
    for line in text.splitlines(keepends=True):
        i = id_of(line)
        if i is not None:
            out.setdefault(i, line)
    return out


def merged(base, ours, theirs):
    """The pending list merged: ours's lines in their order, less an id theirs took out that ours left as the base
    had it, then theirs's ids added or marked again that ours does not hold."""
    b, o, t = by_id(base), by_id(ours), by_id(theirs)
    out = []
    for line in ours.splitlines(keepends=True):
        i = id_of(line)
        if i is not None and i in b and i not in t and line == b[i]:
            continue  # theirs took it out, ours left it as it was: out
        out.append(line)
    if out and not out[-1].endswith("\n"):
        out[-1] += "\n"
    for i, line in t.items():
        if i not in o and (i not in b or line != b[i]):
            out.append(line if line.endswith("\n") else line + "\n")  # theirs added it, or marked it again
    return "".join(out)


def read(path):
    with open(path) as f:
        return f.read()


def merge(base, ours, theirs, path):
    text = merged(read(base), read(ours), read(theirs))
    with open(ours, "w") as f:
        f.write(text)
    return 0


def self_test():
    head = "# the experiments whose shares wait for main\n"
    cases = [
        # (Stage 438's merge, 2026-12-13) main took battery out; the branch added bell_jar beside it: battery stays out
        (head + "battery  # moved on stage-427\n", head + "battery  # moved on stage-427\nbell_jar  # moved on stage-438\n",
         head, head + "bell_jar  # moved on stage-438\n"),
        # the same the other way round (main is ours: the train's merge of a branch)
        (head + "battery  # moved on stage-427\n", head, head + "battery  # moved on stage-427\nbell_jar  # moved on stage-438\n",
         head + "bell_jar  # moved on stage-438\n"),
        # both added: both kept, ours first; the same id added by both: once, ours's line
        (head, head + "a  # moved on x\n", head + "b  # moved on y\na  # moved on y\n", head + "a  # moved on x\nb  # moved on y\n"),
        # ours took it out, theirs marked it again (its record moved again): kept, theirs's line
        (head + "c  # moved on x\n", head, head + "c  # moved on z\n", head + "c  # moved on z\n"),
        # theirs took it out, ours marked it again: kept
        (head + "c  # moved on x\n", head + "c  # moved on w\n", head, head + "c  # moved on w\n"),
        # both took it out: out; neither touched it: kept
        (head + "d\ne\n", head + "e\n", head + "e\n", head + "e\n"),
        # no newline at ours's end
        (head, head + "f", head + "g\n", head + "f\ng\n"),
    ]
    with tempfile.TemporaryDirectory() as d:
        for n, (base, ours, theirs, want) in enumerate(cases):
            got = merged(base, ours, theirs)
            assert got == want, (n, got, want)
            paths = [os.path.join(d, k) for k in ("base", "ours", "theirs")]
            for p, text in zip(paths, (base, ours, theirs)):
                with open(p, "w") as f:
                    f.write(text)
            assert merge(*paths, "bench/verify/shares_pending.txt") == 0 and read(paths[1]) == want, n
    print("merge_lines: self-test ok")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        sys.exit(self_test())
    if len(sys.argv) != 5:
        print(__doc__)
        sys.exit(2)
    sys.exit(merge(*sys.argv[1:]))
