#!/usr/bin/env python3
"""(Stage 1819) The vessels' titles, held to compositions whose name common sense gives.

data/names_cases.json: rows of {id, kind, name, also, g, source}. g is grams of each species (species.json's ids), only the
shares count. name is the right title, "also" the others that are right too. kind: sourced (a label, a handbook, a safety
sheet), near_miss (beside a name's edge: its right name is a neighbour's, or a general one), reasoned (a plain case of a
name), game (what a bench holds), end (Stage 1821: what a puzzle's written solution leaves in a vessel).
An end with "of" was taken before its bench changed, and says so (Stage 1893).
data/names_cases_held.json: a quarter of every kind, drawn by SEED; all the ends of one vessel on one side. Whoever tunes the names does not open it: this tool
gives its totals alone.

    names_cases.py                        # the rows' rules (ctest names_cases)
    names_cases.py --bench-rows           # the benches' different compositions, no names given, as JSON lines
    names_cases.py --end-rows LOG         # the same of the ends of the puzzles' written solutions (docs/TDD_1821_NAMES_ENDS.md)
    names_cases.py --split ROWS           # ROWS (a file of all rows) written as the two files
    names_cases.py --ask                  # every row's id and composition, no name, as JSON lines: what a namer is given
    names_cases.py --score SAID [--before SAID0] [--gate]
                                          # SAID: JSON lines {id, name}. Accuracy, and each name's false positives and
                                          # negatives; --before: what changed since SAID0; --gate: fails under the limits
    names_cases.py --self-test
"""
import argparse
import collections
import glob
import json
import os
import random
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "data")
OPEN, HELD = os.path.join(DATA, "names_cases.json"), os.path.join(DATA, "names_cases_held.json")
KINDS = ("sourced", "near_miss", "reasoned", "game", "end")  # (each drawn alone: a new kind moves no older row between the two files)
SEED = 1819
LEAST_ROWS = 5  # a name's own rows (the Judge, 2026-12-31), a near miss among those beside it
# The limits, set before any number was read (the Judge, 2026-12-31): no sourced row named wrongly; 95 % of the held rows.
HELD_LEAST = 0.95
VAGUE = "mixture"  # never another right name unless a taste (the Judge, 2027-01-01): it must not win by saying nothing
LEARNT_BY_HEART = 0.05  # held this far under the open rows: said in the ask


def read(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def species():
    return {s["id"]: s for s in read(os.path.join(DATA, "species.json"))["species"]}


MASSES = {"H": 1.008, "C": 12.011, "N": 14.007, "O": 15.999, "Na": 22.990, "Mg": 24.305, "Al": 26.982, "P": 30.974,
          "S": 32.06, "Cl": 35.45, "K": 39.098, "Ca": 40.078, "Mn": 54.938, "Fe": 55.845, "Ni": 58.693, "Cu": 63.546,
          "Zn": 65.38, "Ag": 107.868, "I": 126.904, "Ba": 137.327, "Li": 6.94, "Sr": 87.62, "Cr": 51.996, "Co": 58.933,
          "Br": 79.904, "Pb": 207.2, "Cs": 132.905, "Hg": 200.592, "Si": 28.085, "Ti": 47.867, "F": 18.998, "B": 10.81}


def molar(formula):
    """A formula's molar mass (IUPAC's abridged atomic weights); None where it is no plain formula."""
    import re
    text = re.sub(r"[+-]\d*$", "", formula)
    total = 0.0
    for part in re.split(r"[.·*]", text):
        lead = re.match(r"^(\d+)(?=[A-Z(\[])", part)
        times, part = (int(lead.group(1)), part[lead.end():]) if lead else (1, part)
        stack = [0.0]
        for m in re.finditer(r"([A-Z][a-z]?)(\d*)|([(\[])|[)\]](\d*)|(.)", part):
            if m.group(5):
                return None
            if m.group(1):
                if m.group(1) not in MASSES:
                    return None
                stack[-1] += MASSES[m.group(1)] * int(m.group(2) or 1)
            elif m.group(3):
                stack.append(0.0)
            else:
                if len(stack) < 2:
                    return None
                inner = stack.pop()
                stack[-1] += inner * int(m.group(4) or 1)
        if len(stack) != 1:
            return None
        total += times * stack[0]
    return total


def key(g):
    """A composition to three figures of its shares: two vessels with the same one are one case."""
    total = sum(g.values())
    return tuple(sorted((s, float("%.3g" % (v / total))) for s, v in g.items()))


def middle(v):
    """An amount; a range, drawn once by the seed (chem-bench/2), is its middle."""
    return sum(v) / 2 if isinstance(v, list) else v


def bench_rows():
    """The benches' different compositions. A bench with a secret gives none: a row would tell its answer, and a hidden
    vessel has no title from its contents."""
    known, seen, left = species(), {}, collections.Counter()
    for path in sorted(glob.glob(os.path.join(DATA, "puzzles", "*.json")) + glob.glob(os.path.join(DATA, "benches", "*.json"))):
        bench = read(path)
        if (bench.get("limits") or {}).get("secret"):
            continue
        for item in bench.get("items", []):
            g = {}
            for s, amount in (item.get("contents") or {}).items():
                if "g" in amount:
                    g[s] = middle(amount["g"])
                else:
                    m = molar(known[s]["formula"]) if s in known else None
                    if m is None:
                        left[s] += 1
                        g = {}
                        break
                    g[s] = middle(amount["mol"]) * m
            g = {s: v for s, v in g.items() if v > 0}
            if g:
                seen.setdefault(key(g), (g, []))[1].append("%s/%s" % (os.path.splitext(os.path.basename(path))[0], item.get("id")))
    return [{"g": {s: float("%.4g" % v) for s, v in g.items()}, "where": where} for g, where in seen.values()], left


def end_rows(lines, had=()):
    """LINES: a log with "ENDROW {puzzle, way, items: {id: {kind, g}}}". The different compositions a written solution ends
    with, to two figures, that neither a bench begins with nor HAD (keys so rounded) holds. Gas over the contents is no
    part of a title, nor is a trace under a millionth; a puzzle with a secret gives none."""
    gas = {i for i, s in species().items() if s.get("phase") in ("g", "gas")}
    secret, seen, old = secrets(), {}, {coarse(r["g"]) for r in bench_rows()[0]} | set(had)
    for line in lines:
        if "ENDROW " not in line:
            continue
        end = json.loads(line.split("ENDROW ", 1)[1])
        if end["puzzle"] in secret:
            continue
        for item, held in sorted(end["items"].items()):
            g = {s: v for s, v in held["g"].items() if s not in gas}
            total = sum(g.values())
            g = {s: float("%.4g" % v) for s, v in g.items() if v > 1e-6 * total}
            if g and coarse(g) not in old:
                seen.setdefault(coarse(g), (g, []))[1].append("%s/%s" % (end["puzzle"], item))
    return [{"g": g, "where": where} for g, where in seen.values()]


def coarse(g):
    total = sum(g.values())
    return tuple(sorted((s, float("%.2g" % (v / total))) for s, v in g.items() if v > 1e-5 * total))


def secrets():
    paths = glob.glob(os.path.join(DATA, "puzzles", "*.json")) + glob.glob(os.path.join(DATA, "benches", "*.json"))
    return {os.path.splitext(os.path.basename(p))[0] for p in paths if (read(p).get("limits") or {}).get("secret")}


def split(rows):
    """A quarter of each kind held out, by SEED: a row's side does not depend on the order of the file."""
    kept, held = [], []
    for kind in KINDS:
        of = sorted((r for r in rows if r["kind"] == kind), key=lambda r: r["id"])
        out = set(random.Random("%d/%s" % (SEED, kind)).sample([r["id"] for r in of], round(len(of) / 4)))
        kept += [r for r in of if r["id"] not in out]
        held += [r for r in of if r["id"] in out]
    # (Stage 1893) two ends of one vessel are near copies: one drawn of a vessel the open rows have is open too (none the other way:
    # a row once open has been seen)
    seen = ends_of(kept)
    near = {r["id"] for r in held if seen & ends_of([r])}
    return sorted(kept + [r for r in held if r["id"] in near], key=lambda r: (KINDS.index(r["kind"]), r["id"])), [r for r in held if r["id"] not in near]


def ends_of(rows):
    return {w for r in rows if r.get("kind") == "end" for w in r.get("where", [])}


def elements(formula):
    import re
    return set(re.findall(r"[A-Z][a-z]?", formula))


AIR = {"N", "O", "C", "Ar", "H"}  # what the room brings to any bench


def bench_elements():
    """Each bench's elements: of every species its file names, and the air's."""
    known, out = species(), {}

    def walk(j, got):
        if isinstance(j, dict):
            for k, v in j.items():
                walk(k, got)
                walk(v, got)
        elif isinstance(j, list):
            for v in j:
                walk(v, got)
        elif isinstance(j, str) and j in known:
            got |= elements(known[j].get("formula", ""))
    for path in glob.glob(os.path.join(DATA, "puzzles", "*.json")) + glob.glob(os.path.join(DATA, "benches", "*.json")):
        got = set(AIR)
        walk(read(path), got)
        out.setdefault(os.path.splitext(os.path.basename(path))[0], set()).update(got)
    return out


def stale(rows, benches, holds, known):
    """(Stage 1893) a `game` row is what its bench holds now; an `end` has no element its bench has not, or says "of" when it was taken."""
    said = []
    for r in rows:
        for w in r.get("where", []):
            if r.get("kind") == "game" and w not in benches:
                said.append("%s: no vessel %s with anything in it" % (r["id"], w))
            elif r.get("kind") == "game" and key(benches[w]) != key(r["g"]):
                said.append("%s: %s holds something else now" % (r["id"], w))
            elif r.get("kind") == "end" and not r.get("of"):
                more = set().union(*(elements(known[s].get("formula", "")) for s in r["g"] if s in known)) - holds.get(w.split("/")[0], set())
                if more:
                    said.append("%s: an end of %s with %s, which its bench has not" % (r["id"], w, ", ".join(sorted(more))))
    return said


def faults(kept, held, names, known, secret=frozenset()):
    """names: those with a logic of their own; any other ("zinc nitrate solution", "mixture", a pure substance's) is a general form."""
    rows, said = kept + held, []
    ids = collections.Counter(r.get("id") for r in rows)
    said += ["%s: %d rows have this id" % (i, n) for i, n in ids.items() if n > 1]
    own, near, at = collections.Counter(), collections.Counter(), {}
    for r in rows:
        i = r.get("id")
        if r.get("kind") not in KINDS or not r.get("name") or not r.get("g"):
            said.append("%s: a row needs a kind of %s, a name and a composition" % (i, ", ".join(KINDS)))
            continue
        said += ["%s: no species %s" % (i, s) for s in r["g"] if s not in known]
        if any(not v > 0 for v in r["g"].values()):
            said.append("%s: an amount that is not above nought" % i)
            continue
        if r["kind"] == "sourced" and not r.get("source"):
            said.append("%s: sourced, and no source" % i)
        if r["kind"] == "near_miss" and right(r, r.get("beside")) and not r.get("taste"):
            said.append("%s: a near miss of %s that may be called so tests nothing" % (i, r["beside"]))
        if r["kind"] == "near_miss" and not r.get("beside"):
            said.append("%s: a near miss says which name it is beside" % i)
        own[r["name"]] += 1
        near[r.get("beside")] += 1
        first = at.setdefault(key(r["g"]), r)
        if first is not r:
            said.append("%s: the composition of %s again" % (i, first["id"]))
        if VAGUE in r.get("also", []) and not r.get("taste"):
            said.append('%s: "%s" is right only as a first name or as a taste: it says nothing' % (i, VAGUE))
        said += ["%s: stands on a bench with a secret (%s)" % (i, w) for w in r.get("where", []) if w.split("/")[0] in secret]
    said += ["%s: an end held of a vessel whose other end is open" % r["id"] for r in held if ends_of([r]) & ends_of(kept)]
    for name in sorted(names):
        if own[name] < LEAST_ROWS:
            said.append('"%s": %d rows of its own, at least %d' % (name, own[name], LEAST_ROWS))
        if not near[name]:
            said.append('"%s": no near miss beside it' % name)
    return said


def right(row, name):
    return name == row["name"] or name in row.get("also", [])


def measure(rows, said):
    """(right, all, names' false positives, false negatives, sourced rows named wrongly); a row not answered is wrong."""
    fp, fn, wrong, good = collections.Counter(), collections.Counter(), [], 0
    for r in rows:
        name = said.get(r["id"], "")
        if right(r, name):
            good += 1
            continue
        fn[r["name"]] += 1
        fp[name or "(no name)"] += 1
        if r["kind"] == "sourced":
            wrong.append((r["id"], name))
    return good, len(rows), fp, fn, wrong


def lines(path):
    with open(path, encoding="utf-8") as f:
        return {r["id"]: r["name"] for r in map(json.loads, filter(str.strip, f))}


def report(kept, held, said, before=None):
    """The words, and whether the limits hold."""
    out, a, b = [], measure(kept, said), measure(held, said)
    share = [m[0] / m[1] if m[1] else 1.0 for m in (a, b)]
    out.append("open rows: %d of %d right (%.1f %%); held rows: %d of %d (%.1f %%)" % (a[0], a[1], 100 * share[0], b[0], b[1], 100 * share[1]))
    first = sum(said.get(r["id"]) == r["name"] for r in kept + held)
    every = a[1] + b[1]
    out.append("all rows: %.1f %% by their first name, %.1f %% by any accepted one (the limit is on the second)" % (100 * first / max(every, 1), 100 * (a[0] + b[0]) / max(every, 1)))
    fp, fn = a[2], a[3]  # (Stage 1893: the open rows' alone; with the held ones' in, what they missed could be told by subtraction)
    old = (collections.Counter(), collections.Counter())
    if before is not None:
        c, d = measure(kept, before), measure(held, before)
        old = (c[2], c[3])
        out.append("held rows before: %d of %d" % (d[0], d[1]))
    for name in sorted(set(fp) | set(fn) | set(old[0]) | set(old[1])):
        was = " (before: %d, %d)" % (old[0][name], old[1][name]) if before is not None else ""
        out.append("  %s: said wrongly %d, missed %d%s" % (name, fp[name], fn[name], was))
    for r in kept:  # (the held rows' names and ids are never written)
        if not right(r, said.get(r["id"], "")):
            out.append('  %s: "%s", and it is "%s"' % (r["id"], said.get(r["id"], ""), r["name"]))
    ok = not a[4] and not b[4] and share[1] >= HELD_LEAST
    if a[4] or b[4]:
        out.append("LIMIT: %d sourced rows named wrongly, none allowed (%d of them held)" % (len(a[4]) + len(b[4]), len(b[4])))
    if share[1] < HELD_LEAST:
        out.append("LIMIT: the held rows at %.1f %%, at least %.0f %%" % (100 * share[1], 100 * HELD_LEAST))
    if share[0] - share[1] > LEARNT_BY_HEART:
        out.append("learnt by heart: the held rows stand %.1f points under the open ones; say so in the ask" % (100 * (share[0] - share[1])))
    return out, ok


def self_test():
    known = {"water": {}, "salt": {}}
    rows = [{"id": "r%02d" % i, "kind": "sourced", "name": "brine", "g": {"water": 90.0 - i, "salt": 10.0 + i}, "source": "s"} for i in range(8)]
    rows += [{"id": "n%02d" % i, "kind": "near_miss", "name": "mixture", "beside": "brine", "g": {"water": 99.0, "salt": 1.0 + i / 10}} for i in range(4)]
    kept, held = split(rows)
    assert (len(kept), len(held)) == (9, 3) and split(rows[::-1]) == (kept, held)
    names = {"brine"}
    assert faults(kept, held, names, known) == []

    def broken(change, words, names=names):
        bad = json.loads(json.dumps(rows))
        change(bad)
        got = faults(bad, [], names, known, {"riddle"})
        assert any(words in g for g in got), (words, got)
    broken(lambda b: b[0].pop("source"), "no source")
    broken(lambda b: b[0]["g"].update(nothing=1.0), "no species")
    broken(lambda b: b[0]["g"].update(salt=0.0), "above nought")
    broken(lambda b: b[0].update(also=["mixture"]), "says nothing")
    broken(lambda b: b[0].update(where=["riddle/cup"]), "a secret")
    broken(lambda b: b[1].update(id="r00"), "2 rows have this id")
    broken(lambda b: b[1].update(g=dict(b[0]["g"])), "again")
    broken(lambda b: b[9].pop("beside"), "which name")
    broken(lambda b: b[9].update(also=["brine"]), "tests nothing")
    broken(lambda b: b.__delitem__(slice(0, 4)), "4 rows of its own")
    broken(lambda b: b.__delitem__(slice(8, 12)), "no near miss")
    broken(lambda b: None, '"mixture": 4 rows', {"brine", "mixture"})
    broken(lambda b: None, '"vinegar": 0 rows', {"brine", "vinegar"})
    truth = {r["id"]: r["name"] for r in rows}
    assert report(kept, held, truth)[1]
    for side in (kept, held):  # one sourced row named wrongly, open or held, fails; a held row's id is not told
        r = next(r for r in side if r["kind"] == "sourced")
        words, ok = report(kept, held, dict(truth, **{r["id"]: "mixture"}), truth)
        assert not ok and any("LIMIT" in w for w in words) and any("before: 0, 0" in w for w in words) == (side is kept)
        assert any(r["id"] in w for w in words) == (side is kept)
        assert any("  brine: " in w for w in words) == (side is kept), words  # (nor is the name a held row missed)
    r = next(r for r in held if r["kind"] == "near_miss")  # one of three held near misses: under 95 %
    assert not report(kept, held, dict(truth, **{r["id"]: "brine"}))[1]
    assert not report(kept, held, {})[1]
    assert abs(molar("CuSO4.5H2O") - 249.68) < 0.02 and abs(molar("Ca(OH)2") - 74.09) < 0.01 and molar("SO4-2") is not None
    # an end: its gas is left out, one a bench begins with (or within its two figures) and a secret puzzle's give no row
    start, hidden = bench_rows()[0][0], sorted(secrets())[0]
    log = ["x ENDROW " + json.dumps({"puzzle": p, "way": "", "items": {i: {"kind": "vessel", "g": g}}}) for p, i, g in (
        ("open", "a", {"water": 7.0, "sodium_chloride_aq": 0.123, "nitrogen": 0.5}), ("open", "b", start["g"]),
        ("open", "c", {"water": 14.0, "sodium_chloride_aq": 0.2461}), (hidden, "a", {"water": 1.0, "sodium_chloride_aq": 0.9}))]
    assert "nitrogen" in species() and end_rows(log) == [{"g": {"water": 7.0, "sodium_chloride_aq": 0.123}, "where": ["open/a", "open/c"]}], end_rows(log)
    # two ends of one vessel fall on one side, and are told where they do not; a bench changed since its row is told
    ends = [{"id": "s%02d" % i, "kind": "end", "name": "brine", "g": {"water": 50.0 + i, "salt": 1.0}, "where": ["open/v%d" % (i // 2 if i < 20 else i)]} for i in range(40)]
    kept, held = split(ends)
    assert held and not ends_of(kept) & ends_of(held) and len(kept) + len(held) == 40
    assert any("other end is open" in w for w in faults(ends[:1], ends[1:2], set(), known))
    made = {"water": {"formula": "H2O"}, "salt": {"formula": "NaCl"}}
    row = {"id": "g1", "kind": "game", "g": {"water": 9.0, "salt": 1.0}, "where": ["open/cup"]}
    assert stale([row], {"open/cup": {"water": 90.0, "salt": 10.0}}, {}, made) == []
    assert "something else" in stale([row], {"open/cup": {"water": 9.0, "salt": 2.0}}, {}, made)[0] and "no vessel" in stale([row], {}, {}, made)[0]
    assert stale(ends[:1], {}, {"open": {"H", "O", "Na", "Cl"}}, made) == [] and "with Cl, Na" in stale(ends[:1], {}, {"open": {"H", "O"}}, made)[0]
    assert stale([dict(ends[0], of="before")], {}, {"open": set()}, made) == []
    print("names_cases: self-test passed")


def main():
    p = argparse.ArgumentParser()
    for flag in ("--bench-rows", "--ask", "--gate", "--self-test"):
        p.add_argument(flag, action="store_true")
    for flag in ("--split", "--score", "--before", "--end-rows"):
        p.add_argument(flag)
    a = p.parse_args()
    if a.self_test:
        return self_test()
    if a.bench_rows:
        rows, left = bench_rows()
        for r in rows:
            print(json.dumps(r, ensure_ascii=False))
        print("%d compositions; not read, no plain formula: %s" % (len(rows), dict(left)), file=sys.stderr)
        return 0
    if a.end_rows:
        with open(a.end_rows, encoding="utf-8") as f:
            for r in end_rows(f, {coarse(r["g"]) for p in (OPEN, HELD) for r in read(p)["rows"]}):
                print(json.dumps(r, ensure_ascii=False))
        return 0
    if a.split:
        whole = read(a.split)
        for path, rows, note in zip((OPEN, HELD), split(whole["rows"]), (whole["note"], "The quarter kept aside (Stage 1819): whoever tunes the names does not open it. tools/names_cases.py gives its totals.")):
            with open(path, "w", encoding="utf-8") as f:
                head = {"format": "chem-names-cases/1", "note": note, "names": whole["names"]}
                f.write(json.dumps(head, ensure_ascii=False, indent="\t")[:-2] + ',\n\t"rows": [\n' + ",\n".join("\t\t" + json.dumps(r, ensure_ascii=False) for r in rows) + "\n\t]\n}\n")
        return 0
    kept, held = read(OPEN), read(HELD)
    if a.ask:
        for r in kept["rows"] + held["rows"]:
            print(json.dumps({"id": r["id"], "g": r["g"]}))
        return 0
    if a.score:
        words, ok = report(kept["rows"], held["rows"], lines(a.score), lines(a.before) if a.before else None)
        print("\n".join(words))
        return 1 if a.gate and not ok else 0
    said = faults(kept["rows"], held["rows"], set(kept["names"]), species(), secrets())
    benches = {w: r["g"] for r in bench_rows()[0] for w in r["where"]}
    said += stale(kept["rows"] + held["rows"], benches, bench_elements(), species())
    print("\n".join(said) if said else "names_cases: %d rows, %d held, %d names" % (len(kept["rows"]), len(held["rows"]), len({r["name"] for r in kept["rows"] + held["rows"]})))
    return 1 if said else 0


if __name__ == "__main__":
    sys.exit(main())
