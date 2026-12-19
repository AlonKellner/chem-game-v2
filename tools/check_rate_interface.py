#!/usr/bin/env python3
"""The rate laws stand behind their interface (Stage 574, T-FND-6, GAME_SPEC §7 "Rate laws"): no source of the core but
the laws' own files names a rated law. The step asks a reaction's law through the list (src/rates.hpp: its driver, its
extent, its nuclei, what it is: at a surface, of a solid's whole, among gases), so a law added later is a file and a row.
species.cpp names them by its nature: it makes a reaction, and checks that its kinetics give what its law reads; the
public header's constructors (species.hpp) make a reaction's kinetics by law.

  check_rate_interface.py [--self-test]
"""
import pathlib
import re
import sys

CORE = pathlib.Path(__file__).resolve().parent.parent / "native" / "core" / "src"
OWN = re.compile(r"^(rates|rate_\w+|species)\.(cpp|hpp)$")
NAMED = re.compile(r"\bLaw::(FirstOrder|Surface|Solution|Gas)\b")


def named(text):
    """the lines that name a rated law, comments aside"""
    return [(n, line.strip()) for n, line in enumerate(text.splitlines(), 1) if NAMED.search(line.split("//")[0])]


def main():
    if "--self-test" in sys.argv:
        assert named("if (kinetics.law == Kinetics::Law::Surface) {") and named("x = k.law != Kinetics::Law::Gas;")
        assert not named("y = 1; // Kinetics::Law::Surface") and not named("if (law.surface) {") and not named("Kinetics::Law::Equilibrium")
        assert OWN.match("rate_surface.cpp") and OWN.match("rates.hpp") and not OWN.match("sim.cpp")
        print("rates_behind_interface: the rule fires")
        return 0
    files = sorted(p for p in CORE.iterdir() if p.suffix in (".cpp", ".hpp") and not OWN.match(p.name))
    bad = [f"{p.name}:{n}: {line}" for p in files for n, line in named(p.read_text())]
    for line in bad:
        print("a rated law named outside its file (ask it through chem::rates): " + line, file=sys.stderr)
    print(f"rates_behind_interface: {len(files)} sources, {len(bad)} that name a rated law")
    return 1 if bad or not files else 0


if __name__ == "__main__":
    sys.exit(main())
