#!/usr/bin/env python3
"""(Stage 822) GAME_SPEC §18's invariant catalogue, its ids and names, for the lab to name a failure by
(catalogue_names.inc, read by Lab::failure). Made as the lab builds (native/CMakeLists.txt), written only where it
changes: a checked-in copy went stale whenever a stage added an invariant beside another's.

    catalogue_names.py --out PATH  # the file made from GAME_SPEC.md (left as it is where it is the same)
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPEC = os.path.join(ROOT, "GAME_SPEC.md")
MOST = 160


def name_of(cell):
    """A row's name: its words before their first parenthesis or sentence end, markdown taken out."""
    s = re.sub(r"`([^`]*)`", r"\1", cell).replace("**", "").strip()
    s = re.split(r" \(|\. |; ", s, maxsplit=1)[0].rstrip(".").strip()
    return s if len(s) <= MOST else s[: MOST - 3].rstrip() + "..."


def rows(text):
    got = {}
    for line in text.splitlines():
        m = re.match(r"^\| ([A-Z]+[0-9]+[a-z]?) \| (.*?) \|", line)
        if m:
            got.setdefault(m.group(1), []).append(name_of(m.group(2)))
    return {k: " / ".join(v) for k, v in got.items()}


def render(names):
    def c(s):
        return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'
    lines = ["// (Stage 822) GAME_SPEC §18's catalogue: each invariant's id and name, made from GAME_SPEC.md by",
             "// tools/catalogue_names.py as the lab builds."]
    lines += [f"{{ {c(k)}, {c(v)} }}," for k, v in sorted(names.items())]
    return "\n".join(lines) + "\n"


def self_test():
    t = "| ID | Invariant |\n|---|---|\n| C1 | World total is `constant` (Stage 1) | exact |\n| L1 | One; two | x |\n| L1 | Other. More | x |\n"
    n = rows(t)
    assert n == {"C1": "World total is constant", "L1": "One / Other"}, n
    assert '{ "C1", "World total is constant" },' in render(n)
    print("catalogue_names: self-test ok")
    return 0


def main(argv):
    if "--self-test" in argv:
        return self_test()
    if "--out" not in argv or argv.index("--out") + 1 >= len(argv):
        print(__doc__)
        return 2
    out = argv[argv.index("--out") + 1]
    with open(SPEC, encoding="utf-8") as f:
        want = render(rows(f.read()))
    have = open(out, encoding="utf-8").read() if os.path.exists(out) else None
    if have != want:  # (the same: untouched, so nothing that includes it is built again)
        os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
        with open(out + ".tmp", "w", encoding="utf-8") as f:
            f.write(want)
        os.replace(out + ".tmp", out)
    return 0

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
