#!/usr/bin/env python3
"""(Stage 822) GAME_SPEC §18's invariant catalogue, its ids and names, for the lab to name a failure by
(native/game/src/catalogue_names.inc, read by Lab::failure). Checked in, held to GAME_SPEC by ctest `catalogue_names`.

    catalogue_names.py --write     # the file made again from GAME_SPEC.md
    catalogue_names.py --check     # exit 1 where it differs from GAME_SPEC.md (ctest)
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPEC = os.path.join(ROOT, "GAME_SPEC.md")
OUT = os.path.join(ROOT, "native", "game", "src", "catalogue_names.inc")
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
    lines = ["// (Stage 822) GAME_SPEC §18's catalogue: each invariant's id and name. Made by tools/catalogue_names.py",
             "// --write; ctest catalogue_names holds it to GAME_SPEC.md. Do not edit by hand."]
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
    with open(SPEC, encoding="utf-8") as f:
        want = render(rows(f.read()))
    if "--write" in argv:
        with open(OUT, "w", encoding="utf-8") as f:
            f.write(want)
        print(f"catalogue_names: {OUT} written ({want.count(chr(10)) - 2} invariants)")
        return 0
    have = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
    if have != want:
        print("catalogue_names: native/game/src/catalogue_names.inc differs from GAME_SPEC.md §18: "
              "python3 -I tools/catalogue_names.py --write")
        return 1
    print("catalogue_names: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
