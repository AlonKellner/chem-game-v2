#!/usr/bin/env python3
"""(Stage 488, docs/TDD_488_CONVERGED_FLAMES.md) A study of the flame solver's settings on GitHub's runners: each
variant of data/flame.json's "field" (cells a bore's radius, the settle and the average, any of its numbers) solved
for every free rung (no floors), a rung a shard, and read back as a table: each rung's height on its axis against
Roper's, its puffing (its frequency, what its first harmonics hold), its steps and its seconds.

  flame_study.py run VARIANT... [--kinds bunsen,spirit] [--no-wait]
      VARIANT: field keys and values, e.g. "cells=8,settle_s=0.8,average_s=1.0" ("base": data/flame.json as it is)
  flame_study.py read RUN          the run's table (waits for it)
  flame_study.py shard ITEM        (on a runner) one item, VARIANT@KIND:PARAM, into $OUT
  flame_study.py --self-test
"""
import glob
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REMOTE = os.path.join(ROOT, "tools", "remote.py")


def parse_variant(text):
    """'cells=8,settle_s=0.8' -> {'cells': 8, 'settle_s': 0.8}; 'base' -> {}."""
    if text == "base":
        return {}
    out = {}
    for part in re.split(r"[,+]", text):
        k, v = part.split("=")
        out[k] = int(v) if re.fullmatch(r"-?\d+", v) else float(v)
    return out


def variant_data(data, variant):
    """data/flame.json with the variant's field keys set (a dotted key a nested one: fuels.methane.adiabatic_k) and no
    floors (the study's rungs are free)."""
    d = json.loads(json.dumps(data))
    for k, v in variant.items():
        *path, last = k.split(".")
        at = d["field"]
        for part in path:
            at = at[part]
        if last not in at:
            raise SystemExit(f"flame_study: no field key {k}")
        at[last] = v
    for kind in ("bunsen", "spirit"):
        d["field"][kind].pop("floors", None)
    return d



def columns(data, kinds):
    """Each free rung's column, as chem_flamegen names it (KIND:its parameter in C's %a)."""
    out = []
    for kind in kinds:
        for p in data["field"][kind]["ladder"]:
            out.append(f"{kind}:{c_hex(p)}")
    return out


def c_hex(x):
    """C's %a of a double (Python's float.hex keeps trailing zeros C drops)."""
    h = float(x).hex()  # e.g. 0x1.3333333333333p-2, 0x1.0000000000000p+0
    m = re.fullmatch(r"(-?0x[01])\.([0-9a-f]+)p([+-]\d+)", h)
    if not m:
        return h
    frac = m.group(2).rstrip("0")
    return f"{m.group(1)}{'.' + frac if frac else ''}p{m.group(3)}"


LINE = re.compile(r"chem_flamegen: (\w+) ([\d.]+): ([\d.]+) x ([\d.]+) mm, ([\d.]+) Hz, stoichiometric ([\d.]+) mm "
                  r"\(Roper's ([\d.]+)\), (\d+) steps in ([\d.]+) s; its first harmonics hold (.*)")


def parse_log(text):
    rows = []
    for line in text.splitlines():
        m = LINE.search(line)
        if m:
            held = m.group(10).strip()
            rows.append({"kind": m.group(1), "param": float(m.group(2)), "width_mm": float(m.group(3)),
                         "height_mm": float(m.group(4)), "hz": float(m.group(5)), "stoich_mm": float(m.group(6)),
                         "roper_mm": float(m.group(7)), "steps": int(m.group(8)), "seconds": float(m.group(9)),
                         "held": [] if held == "(steady)" else [float(x) for x in held.split()]})
    return rows


def shard(item):
    variant_text, column = item.split("@")
    out = os.environ.get("OUT", ".")
    os.makedirs(out, exist_ok=True)
    gen = sorted(glob.glob(os.path.join(ROOT, "native", "build*", "chem_flamegen")))[0]
    # (Stage 1293) the build's data/flame.json worked out (its fuels' and air's numbers from the tables, chem_datagen's)
    data = variant_data(json.load(open(os.path.join(os.path.dirname(gen), "generated", "flame.json"))), parse_variant(variant_text))
    path = os.path.join(out, "flame.json")
    json.dump(data, open(path, "w"))
    r = subprocess.run([gen, "--column", column, "--data", path, "--cache", os.path.join(out, "rungs"), "--root", ROOT],
                       capture_output=True, text=True)
    open(os.path.join(out, "log.txt"), "w").write(f"variant {variant_text}\n" + r.stderr)
    sys.stderr.write(r.stderr)
    return r.returncode


def table(rows_by_variant):
    lines = []
    for variant, rows in rows_by_variant.items():
        lines.append(f"\n== {variant}")
        lines.append(f"{'rung':<14}{'stoich mm':>10}{'Roper mm':>10}{'short':>8}{'box mm':>9}{'Hz':>7}{'held':>18}{'steps':>8}{'s':>8}")
        errs = []
        for r in sorted(rows, key=lambda r: (r["kind"], r["param"])):
            short = 1.0 - r["stoich_mm"] / r["roper_mm"] if r["roper_mm"] > 0 else None
            if short is not None:
                errs.append((r["kind"], short))
            held = " ".join(f"{h:.2f}" for h in r["held"]) or "steady"
            lines.append(f"{r['kind'] + ' ' + format(r['param'], '.2f'):<14}{r['stoich_mm']:>10.1f}"
                         f"{r['roper_mm'] if r['roper_mm'] else float('nan'):>10.1f}"
                         f"{(format(short * 100, '.0f') + '%') if short is not None else '-':>8}{r['height_mm']:>9.1f}"
                         f"{r['hz']:>7.1f}{held:>18}{r['steps']:>8}{r['seconds']:>8.0f}")
        for kind in ("bunsen", "spirit"):
            e = [x for k, x in errs if k == kind]
            if e:
                lines.append(f"  {kind}: short of Roper's by {min(e) * 100:.0f} to {max(e) * 100:.0f} %")
        lines.append(f"  CPU: {sum(r['seconds'] for r in rows) / 60:.1f} min on a runner; the longest rung "
                     f"{max(r['seconds'] for r in rows) / 60:.1f} min")
    return "\n".join(lines)


def read(run):
    out = subprocess.run([sys.executable, "-I", REMOTE, "wait", run], text=True)
    d = os.path.expanduser(os.path.join("~/Library/Caches/chem-game-v2/wip/remote", run.replace("/", "_")))
    by = {}
    for log in sorted(glob.glob(os.path.join(d, "**", "log.txt"), recursive=True)):
        text = open(log).read()
        variant = text.splitlines()[0].replace("variant ", "") if text.startswith("variant ") else "?"
        by.setdefault(variant, []).extend(parse_log(text))
    print(table(by))
    return out.returncode


def run(variants, kinds, no_wait):
    data = json.load(open(os.path.join(ROOT, "data", "flame.json")))
    # remote.py splits items on commas: a variant's keys go joined by '+'
    items = [f"{v.replace(',', '+')}@{c}" for v in variants for c in columns(data, kinds)]
    cmd = [sys.executable, "-I", REMOTE, "cmd", "--build", "chem_flamegen", "--items", " ".join(items),
           "--shards", str(min(len(items), 20)), "--no-wait", "--", 'python3 -I tools/flame_study.py shard "{item}"']
    r = subprocess.run(cmd, capture_output=True, text=True)
    sys.stderr.write(r.stdout + r.stderr)
    m = re.search(r"pushed (run/\S+?);?\s", r.stdout + r.stderr)
    if r.returncode != 0 or not m:
        raise SystemExit("flame_study: the run did not start")
    print(f"flame_study: {len(items)} items on {m.group(1)}")
    return 0 if no_wait else read(m.group(1))


def self_test():
    assert parse_variant("base") == {}
    assert parse_variant("cells=8,settle_s=0.8") == {"cells": 8, "settle_s": 0.8}
    assert parse_variant("cells=8+settle_s=0.8") == {"cells": 8, "settle_s": 0.8}
    d = {"field": {"cells": 6, "bunsen": {"ladder": [0.05, 1.0], "floors": [0.5]}, "spirit": {"ladder": [1.35]}}}
    v = variant_data(d, {"cells": 8})
    assert variant_data({"field": {"fuels": {"m": {"k": 1}}, "bunsen": {}, "spirit": {}}}, {"fuels.m.k": 2})["field"]["fuels"]["m"]["k"] == 2
    assert v["field"]["cells"] == 8 and "floors" not in v["field"]["bunsen"] and d["field"]["cells"] == 6
    assert columns(d, ["bunsen", "spirit"]) == ["bunsen:0x1.999999999999ap-5", "bunsen:0x1p+0", "spirit:0x1.599999999999ap+0"]
    line = ("chem_flamegen: bunsen 0.30: 41.0 x 154.9 mm, 11.8 Hz, stoichiometric 100.2 mm (Roper's 146.0), "
            "3501 steps in 61.2 s; its first harmonics hold 0.310 0.400 0.440")
    r = parse_log(line)[0]
    assert r["kind"] == "bunsen" and r["param"] == 0.3 and r["roper_mm"] == 146.0 and r["steps"] == 3501
    assert r["held"] == [0.31, 0.4, 0.44] and r["seconds"] == 61.2
    assert parse_log(line.replace("0.310 0.400 0.440", "(steady)"))[0]["held"] == []
    assert "short of Roper's by 31 to 31 %" in table({"base": [r]})
    print("ok: flame_study")


def main(argv):
    if argv[:1] == ["--self-test"]:
        self_test()
        return 0
    if argv[:1] == ["shard"] and len(argv) == 2:
        return shard(argv[1])
    if argv[:1] == ["read"] and len(argv) == 2:
        return read(argv[1])
    if argv[:1] == ["run"] and len(argv) >= 2:
        kinds = ["bunsen", "spirit"]
        rest = argv[1:]
        if "--kinds" in rest:
            i = rest.index("--kinds")
            kinds = rest[i + 1].split(",")
            del rest[i:i + 2]
        no_wait = "--no-wait" in rest
        wrong = [v for v in rest if v.startswith("-") and v != "--no-wait"]
        if wrong:  # (Stage 682)
            print(__doc__ if wrong[0] in ("--help", "-h") else f"flame_study: run does not know {wrong[0]}: nothing was run", file=sys.stderr)
            return 2
        return run([v for v in rest if v != "--no-wait"], kinds, no_wait)
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
