#!/usr/bin/env python3
"""(Stage 1450) What a branch changes in data/ it says in data/sources.json: the hole data_sources leaves (a list's rows
are one value to it, `#`, and a CSV file one value, so a row added, removed or changed needed no word of its source;
the findings ledger's Q-5). Watch's and Gate's design, Chem's form (2026-12-25):

- The branch is compared with its merge base with main, by unit: a list whose rows have no name (`#`, a JSON array of
  rows) is one unit, its rows compared as a multiset (a row moved is no change, a value changed in a row is a row
  removed and one added); a CSV file is one unit, its lines its rows; any other value (a name's own) is a unit alone.
- A unit changed (rows added, removed or changed; a value changed; a unit new or gone) whose values an entry that is
  no design covers (measured, calibrated, estimated) needs one such entry changed in the same branch: its kind's text
  different in more than its spacing (a new entry counts). The check prints the changed rows (a CSV: how many, and the
  first twenty) beside the entry's text, for the sign-off to judge. A design entry's changes are printed, not held.
- No base (a shallow checkout, no main): it fails and says so; it never passes unseen. On main itself (the base is the
  head) it has nothing to judge, and says that.
- data/models/<id>/ is held to its own sources.json and is not read here. Rows already on main are not judged.

  check_source_changes.py [--base REV]   # REV: main's commit to compare with (default: the merge base of HEAD and
                                         # origin/main, else main); the ctest data_source_changes
  check_source_changes.py --self-test    # data_source_changes_self_test
"""
import collections
import csv
import importlib.util
import io
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_spec = importlib.util.spec_from_file_location("check_sources", os.path.join(ROOT, "tools", "check_sources.py"))
cs = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(cs)
SHOWN = 20  # a CSV's changed rows printed


def canonical(v):
    return json.dumps(v, sort_keys=True, separators=(",", ":"))


def has_number(value):
    """Whether a row holds a number data_sources counts (a JSON number, or a string that is one; not a boolean)."""
    found = set()
    cs.leaves(value, ["r"], found)
    return bool(found)


def units_of(value, path, out):
    """Each unit under value: a list of unnamed rows (its path ends in '#': a multiset of its rows), or a value alone."""
    if isinstance(value, dict):
        for k, v in value.items():
            units_of(v, path + [k], out)
    elif isinstance(value, list):
        named = [next((v[k] for k in cs.KEYS if isinstance(v, dict) and isinstance(v.get(k), str)), None) for v in value]
        unnamed = [v for v, n in zip(value, named) if n is None]
        for v, n in zip(value, named):
            if n is not None:
                units_of(v, path + [n], out)
        numbered = [v for v in unnamed if has_number(v)]  # (a row of words alone, an author, a step's text: no number of data/)
        if numbered:
            out["/".join(path + ["#"])] = collections.Counter(canonical(v) for v in numbered)
    elif isinstance(value, bool) or value is None:
        return
    elif isinstance(value, (int, float)) or (isinstance(value, str) and cs.NUMBER.match(value)):
        out["/".join(path)] = canonical(value)


def units(files):
    """{unit: rows or value} of files ({rel: parsed JSON, or a CSV's text})."""
    out = {}
    for rel, parsed in files.items():
        if rel == cs.REGISTRY or rel.split("/")[0] == cs.MODELS:
            continue
        if isinstance(parsed, str):  # a CSV: its lines its rows
            out[rel] = collections.Counter(",".join(r) for r in csv.reader(io.StringIO(parsed)) if r)
        else:
            units_of(parsed, [rel], out)
    return out


def leaves_of(files):
    return cs.data_leaves({rel: (None if isinstance(p, str) else p) for rel, p in files.items()
                           if rel.split("/")[0] != cs.MODELS})


def owners(registry, files):
    """{value path: (entry's key, kind, text)} by the checker's own matching: an entry's key is its patterns."""
    vals = cs.Values(leaves_of(files))
    out = {}
    for e in registry.get("entries", []):
        kind = next((k for k in cs.KINDS if k in e), None)
        key = canonical(e.get("data", []))
        for p in e.get("data", []):
            for single in cs.expand(p):
                for v in vals.matches(single):
                    out[v] = (key, kind, e.get(kind) if isinstance(e.get(kind), str) else canonical(e.get(kind)))
    return out


def spaced(text):
    return re.sub(r"\s+", " ", text or "").strip()


def changed_rows(before, after):
    """(added, removed) rows of a unit, or (new value, old value) as one row each."""
    if isinstance(before, collections.Counter) or isinstance(after, collections.Counter):
        b = before if isinstance(before, collections.Counter) else collections.Counter([before] if before else [])
        a = after if isinstance(after, collections.Counter) else collections.Counter([after] if after else [])
        return list((a - b).elements()), list((b - a).elements())
    return ([after] if after is not None else []), ([before] if before is not None else [])


def own_source(row, base_rows):
    """Whether ROW (canonical JSON) holds a non-empty "source" that no row of BASE_ROWS (a Counter of them) had: a
    changed value beside its row's unchanged source does not."""
    try:
        mine = json.loads(row)
    except ValueError:
        return False  # a CSV's line
    if not isinstance(mine, dict) or not isinstance(mine.get("source"), str) or not mine["source"].strip():
        return False
    for other in (base_rows or {}):
        try:
            theirs = json.loads(other)
        except ValueError:
            continue
        if isinstance(theirs, dict) and spaced(str(theirs.get("source", ""))) == spaced(mine["source"]):
            return False
    return True


def judge(base_files, base_registry, head_files, head_registry):
    """(failures, notes): each a list of lines."""
    bu, hu = units(base_files), units(head_files)
    bo, ho = owners(base_registry, base_files), owners(head_registry, head_files)
    base_text = {}
    for e in base_registry.get("entries", []):
        kind = next((k for k in cs.KINDS if k in e), None)
        base_text[canonical(e.get("data", []))] = spaced(e.get(kind) if isinstance(e.get(kind), str) else canonical(e.get(kind)))
    fails, notes = [], []
    for unit in sorted(set(bu) | set(hu)):
        if bu.get(unit) == hu.get(unit):
            continue
        added, removed = changed_rows(bu.get(unit), hu.get(unit))
        if not added and not removed:
            continue
        under = [v for v in ho if v == unit or v.startswith(unit + "/")] or [v for v in bo if v == unit or v.startswith(unit + "/")]
        entries = {}
        for v in under:
            key, kind, text = ho.get(v) or bo.get(v)
            entries[key] = (kind, text)
        held = {k: e for k, e in entries.items() if e[0] != "design"}
        said = [k for k, (kind, text) in held.items() if base_text.get(k) != spaced(text)]
        rows = [f"      + {r}" for r in added[:SHOWN]] + [f"      - {r}" for r in removed[:SHOWN]]
        more = len(added) + len(removed) - len(rows)
        what = (f"    {unit}: {len(added)} row(s) added or changed, {len(removed)} removed or changed"
                + (f" (the first {SHOWN} of each shown, {more} more)" if more > 0 else ""))
        lines = [what] + rows + [f"      its entry ({kind}): {spaced(text)[:300]}" for kind, text in entries.values()]
        # (rows only taken away ask no source: what stays is what was sourced; Chem's rule, 2026-12-25: a row that says
        # its own source, one no row of the list had, says it, so a new row from a paper the list cites names its table)
        unsaid = [r for r in added if not own_source(r, bu.get(unit))]
        if held and not said and unsaid:
            fails += lines + ["      !! its entry is unchanged in this branch: say the rows' source in it, or give each new or "
                              "changed row a \"source\" of its own that no row of this list had (a paper the list "
                              "already cites: name its table or page)"]
        else:
            notes += lines
    return fails, notes


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True)


def files_at(rev, only=None):
    """data/'s JSON (parsed) and CSV (text) files at rev (those of `only`, if given), and its sources.json: read in one
    git cat-file (on a runner's partial clone, its blobs fetched as read)."""
    listing = git("ls-tree", "-r", "--name-only", rev, "--", "data/")
    if listing.returncode:
        raise RuntimeError(listing.stderr.strip())
    paths = [p for p in listing.stdout.split() if p.endswith((".json", ".csv"))
             and (only is None or p in only or p == "data/" + cs.REGISTRY)]
    got = subprocess.run(["git", "cat-file", "--batch"], cwd=ROOT, capture_output=True,
                         input="".join(f"{rev}:{p}\n" for p in paths).encode())
    if got.returncode:
        raise RuntimeError(got.stderr.decode().strip())
    out, at, files = got.stdout, 0, {}
    for path in paths:
        head_end = out.index(b"\n", at)
        header = out[at:head_end].decode().split()
        if len(header) < 3 or header[1] != "blob":
            raise RuntimeError(f"{path}: {' '.join(header)}")
        size = int(header[2])
        text = out[head_end + 1: head_end + 1 + size].decode("utf-8")
        at = head_end + 1 + size + 1
        rel = path[len("data/"):]
        files[rel] = json.loads(text) if path.endswith(".json") else text
    registry = files.pop(cs.REGISTRY, {"entries": []})
    return files, registry


def files_now():
    files = {}
    for rel, parsed in cs.read_data(skip_models=False).items():
        files[rel] = parsed if parsed is not None else open(os.path.join(cs.DATA, rel), encoding="utf-8").read()
    registry = files.pop(cs.REGISTRY, None)
    with open(os.path.join(cs.DATA, cs.REGISTRY), encoding="utf-8") as f:
        registry = json.load(f)
    return files, registry


def base_of(argv):
    if "--base" in argv:
        rev = argv[argv.index("--base") + 1]
        got = git("merge-base", "HEAD", rev)
        return got.stdout.strip() if not got.returncode else None
    for ref in ("origin/main", "main"):
        got = git("merge-base", "HEAD", ref)
        if not got.returncode and got.stdout.strip():
            return got.stdout.strip()
    return None


def self_test():
    water = {"liquids": [{"id": "water", "viscosity": [{"celsius": 0.01, "mpa_s": 1.7902}, {"celsius": 10, "mpa_s": 1.3055}]}]}
    reg = {"entries": [{"data": ["liquids.json/liquids/water/viscosity/#/*"], "measured": "Kestin 1978, 0 to 150 C"},
                       {"data": ["benches/a.json/items/#/at/#"], "design": "where it stands"}]}
    base = {"liquids.json": water, "benches/a.json": {"items": [{"at": [1, 2]}]}, "t.csv": "a,b\n1,2\n"}
    def with_(f):
        out = json.loads(json.dumps(base))
        f(out)
        return out
    def row(o):  # the ledger's Q-5: water at 200 C, 999 mPa s, a row no source has
        o["liquids.json"]["liquids"][0]["viscosity"].append({"celsius": 200, "mpa_s": 999})
    head = with_(row)
    fails, _ = judge(base, reg, head, reg)
    assert any("liquids.json/liquids/water/viscosity/#" in l for l in fails) and any('"mpa_s":999' in l for l in fails), fails
    assert leaves_of(head) == leaves_of(base), "the hole: to data_sources the row is no new value"
    said = json.loads(json.dumps(reg))
    said["entries"][0]["measured"] = "Kestin 1978, 0 to 150 C; 200 C from IAPWS 2008"
    assert judge(base, reg, head, said)[0] == [], "its entry changed: said"
    spaced_only = json.loads(json.dumps(reg))
    spaced_only["entries"][0]["measured"] = "Kestin  1978,\n0 to 150 C"
    assert judge(base, reg, head, spaced_only)[0], "a change of spacing says nothing"
    def changed(o):
        o["liquids.json"]["liquids"][0]["viscosity"][1]["mpa_s"] = 1.4
    assert judge(base, reg, with_(changed), reg)[0], "a value changed in a row is a change"
    def moved(o):
        o["liquids.json"]["liquids"][0]["viscosity"].reverse()
    assert judge(base, reg, with_(moved), reg) == ([], []), "a row moved is none"
    def bench(o):
        o["benches/a.json"]["items"][0]["at"] = [3, 4]
    f, n = judge(base, reg, with_(bench), reg)
    assert f == [] and any("benches/a.json" in l for l in n), (f, n)  # a design's change: printed, not held
    csv_reg = {"entries": reg["entries"] + [{"data": ["t.csv"], "measured": "a table"}]}
    many = with_(lambda o: o.__setitem__("t.csv", "a,b\n" + "".join(f"{i},{i}\n" for i in range(30))))
    f, _ = judge(base, csv_reg, many, csv_reg)
    assert any("30 row(s) added" in l for l in f) and sum(l.startswith("      + ") for l in f) == SHOWN, f
    # a train of two: one branch's sourced rows beside another's sourced ones, judged together on the merged tree
    two = with_(row)
    two["t.csv"] = "a,b\n1,2\n3,4\n"
    both = json.loads(json.dumps(csv_reg))
    both["entries"][0]["measured"] = "Kestin 1978; 200 C from IAPWS 2008"
    both["entries"][2]["measured"] = "a table, and 3,4"
    assert judge(base, csv_reg, two, both)[0] == [], "each change sourced by its own branch: none called unsourced"
    assert "liquids.json/authors/#" not in units(with_(lambda o: o["liquids.json"].update(authors=["Kestin", "Sokolov"]))), \
        "a row of words alone is no data row"
    # no base: a runner's shallow checkout, a rev not there: it fails and says so, never passes unseen
    said_out = io.StringIO()
    stdout, sys.stdout = sys.stdout, said_out
    try:
        code = main(["--base", "0000000000000000000000000000000000000000"])
    finally:
        sys.stdout = stdout
    assert code == 1 and "no merge base" in said_out.getvalue(), said_out.getvalue()
    def gone(o):
        del o["liquids.json"]["liquids"][0]["viscosity"][1]
    failed, _ = judge(base, reg, with_(gone), reg)
    assert not failed, "a row taken away asks no source:\n" + "\n".join(failed)
    pairs = {"solutions.json": {"pairs": [{"cation": "Na+1", "anion": "Cl-1", "beta0": 0.0765, "source": "pitzer.dat"}]}}
    preg = {"entries": [{"data": ["solutions.json/pairs/#/*"], "measured": "PHREEQC v3 pitzer.dat"}]}
    def added(source):
        out = json.loads(json.dumps(pairs))
        out["solutions.json"]["pairs"].append({"cation": "K+1", "anion": "Br-1", "beta0": 0.0569, "source": source})
        return out
    assert not judge(pairs, preg, added("PHREEQC v3 pitzer.dat (Stage 898)"), preg)[0], "Stage 898's rows say their source"
    failed, _ = judge(pairs, preg, added("pitzer.dat"), preg)
    assert failed and "name its table or page" in failed[-1], "a neighbour's source copied says nothing"
    assert judge(pairs, preg, added(""), preg)[0], "an empty source says nothing"
    moved = json.loads(json.dumps(pairs))
    moved["solutions.json"]["pairs"][0]["beta0"] = 0.08
    assert judge(pairs, preg, moved, preg)[0], "a new value beside its row's unchanged source says nothing"
    moved["solutions.json"]["pairs"][0]["source"] = "pitzer.dat, revised 2019"
    assert not judge(pairs, preg, moved, preg)[0], "the value and its row's source changed together"
    print("data_source_changes: self-test ok")
    return 0


def main(argv):
    if "--self-test" in argv:
        return self_test()
    base = base_of(argv)
    if not base:
        print("data_source_changes: !! no merge base with main (a shallow checkout, or no main): nothing judged, and so "
              "failed; fetch main's history (git fetch --unshallow, or --base REV)")
        return 1
    head = git("rev-parse", "HEAD").stdout.strip()
    head_files, head_registry = files_now()
    # the files that differ from the base (committed or not), read at the base; the rest are the same on both sides
    diff = git("diff", "--name-only", base, "--", "data/")
    untracked = git("ls-files", "--others", "--exclude-standard", "--", "data/")
    if diff.returncode or untracked.returncode:
        print(f"data_source_changes: !! data/ could not be compared with {base[:9]} ({diff.stderr.strip()}): failed")
        return 1
    changed = set(diff.stdout.split()) | set(untracked.stdout.split())
    try:
        base_files, base_registry = files_at(base, changed)
    except (RuntimeError, ValueError) as e:
        print(f"data_source_changes: !! data/ at the base {base[:9]} could not be read ({e}): failed")
        return 1
    for rel, parsed in head_files.items():
        if "data/" + rel not in changed:
            base_files.setdefault(rel, parsed)
    fails, notes = judge(base_files, base_registry, head_files, head_registry)
    if notes:
        print("data_source_changes: changed, and said (or design):\n" + "\n".join(notes))
    if fails:
        print("data_source_changes: changed, and its entry not:\n" + "\n".join(fails))
    where = "main itself: " if base == head else ""
    print(f"data_source_changes: {where}data/ against {base[:9]}: {len([l for l in fails if l.startswith('      !!')])} "
          f"unit(s) changed with no word in data/sources.json")
    if fails:  # the last lines name what to mend, so an owner need not open the log
        print("data_source_changes: !! say these rows' source in data/sources.json (data/" + ", data/".join(
            l.split(":")[0].strip() for l in fails if l.startswith("    ") and not l.startswith("      ")) + ")")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
