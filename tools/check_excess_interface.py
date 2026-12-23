#!/usr/bin/env python3
"""The excess models stand behind their interface (Stage 552, T-FND-6, GAME_SPEC §10 "One excess, its models"): no
source of the core but the models' own files reads a model's parameters. Two do by their nature: species.cpp makes the
table (and empties what a knob leaves out), invariants.cpp works two liquids' equilibrium out apart from the model, to
check it.

  check_excess_interface.py [--self-test]
"""
import pathlib
import re
import sys

CORE = pathlib.Path(__file__).resolve().parent.parent / "native" / "core" / "src"
OWN = re.compile(r"^(excess(_\w+)?|species|invariants)\.(cpp|hpp)$")
PARAMETERS = re.compile(r"\b(a_phi\w*|thetas|psis|unsymmetrical|liquid_pairs|volume_pairs|liquid_volumes|a_v|born_radius|"
                        r"water_dielectric|PairDef|ThetaDef|PsiDef|NeutralDef|LiquidPairDef|VolumePairDef|LiquidVolumeDef)\b"
                        r"|\b(solution\(\)|solution|model)\.(pairs|b|neutrals)\b")


def named(text):
    """the lines that read a model's parameters, comments aside"""
    return [(n, line.strip()) for n, line in enumerate(text.splitlines(), 1) if PARAMETERS.search(line.split("//")[0])]


def main():
    if "--self-test" in sys.argv:
        assert named("for (const PairDef &p : all) {") and named("x = model.a_phi * 2;") and named("table.solution().pairs.size()")
        assert not named("y = 1; // PairDef") and not named("excess::first(table, mix);")
        assert OWN.match("excess_pitzer.cpp") and not OWN.match("thermo.cpp")
        print("excess_behind_interface: the rule fires")
        return 0
    files = sorted(p for p in CORE.iterdir() if p.suffix in (".cpp", ".hpp") and not OWN.match(p.name))
    bad = [f"{p.name}:{n}: {line}" for p in files for n, line in named(p.read_text())]
    for line in bad:
        print("a model's parameters read outside its file (ask chem::excess): " + line, file=sys.stderr)
    print(f"excess_behind_interface: {len(files)} sources, {len(bad)} that read a model's parameters")
    return 1 if bad or not files else 0


if __name__ == "__main__":
    sys.exit(main())
