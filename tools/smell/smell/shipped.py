"""The table of smells the game ships (docs/roadmap/SMELL.md, step 4; Stage 684): `data/smell/table.json`, baked from the
settled rows (`lab_smells.json`), the wide rows (every other compound the sources describe, settled by rule) and a found
table of looks. A part of its own, under CC BY-NC 4.0 (`data/smell/LICENSE.md`, `CREDITS.md`): the game loads it as a file
beside itself, and is whole without it.

What a compound's row says: how it smells in words (at most six, chosen by trust from every source together,
`described`), the chemicals its words are borrowed from (`like`), which sources its words came from, and by columns, so
that every number stands under the source it is of: its look, its odour threshold in air (ppm by volume), its
pleasantness (-1 to 1). An odourless compound is listed as one. A compound settled "by its relatives" has its nearest
relative's look, altered (`relatives`), and no words.

What is not in it: any source's own list of labels, any quotation, any dataset. `tools/smell_rows.py` holds the file (the
ctest `smell_rows`), with no more than Python's own library.
"""

from __future__ import annotations

import json
import math
from pathlib import Path

import numpy as np

from . import lab, learned

ROOT = Path(__file__).resolve().parents[3]
FILE = ROOT / "data" / "smell" / "table.json"
FORMAT = "chem-smells-1"
THRESHOLDS = {"abraham_2012": "abraham_2012", "pubchem_odor_threshold": "hsdb", "Nagata 2003": "nagata_2003", "OECD SIDS 1996": "oecd_1996", "the student": "structure"}
NOTE = ("How each compound smells (docs/roadmap/SMELL.md; tools/smell/README.md, \"A compound's smell\"), baked by make smell-bake: never edited by hand. "
        "Under CC BY-NC 4.0, apart from the rest of data/: LICENSE.md, CREDITS.md. A row: words (how it smells; none where no source says), by (hand: settled by a "
        "person; relatives: by those it names; none said: by the procedure alone, read by no one), of (the sources its words are from; none said: PubChem's alone), like (the rows its words, or its look, are borrowed from). "
        "looks: the numbers of each look, each 0 to 1, in the order of `numbers`; look_of: a row's. thresholds: ppm by volume in air, each under its source. "
        "pleasantness: -1 foul to 1 pleasant.")


def _threshold(t: dict) -> str:
    return next(v for k, v in THRESHOLDS.items() if t["source"].startswith(k))


def _pleasant(p: dict) -> str:
    return "keller_2016" if p["basis"].startswith("measured: Keller") else "author" if p["basis"].startswith("the author") else "words"


def relatives_look(model, rows: list[dict], of: dict, row: dict, strength: float) -> tuple[np.ndarray, dict]:
    """A row settled by its relatives: the look of the most alike of those it names, altered as relatives' looks differ
    (what is at its nothing in the relative stays so), and the relative."""
    from . import features, graph, relatives

    f = np.array([features.features_of(graph.graph_of(r["smiles"])) for r in rows], dtype=np.float32)
    numbers = model.of([of[r["id"]] for r in rows])
    x, by = relatives.units(numbers)
    rule = relatives.fit(f, x, k=1, shift=False)
    mine = features.features_of(graph.graph_of(row["smiles"]))[None].astype(np.float32)
    named = [i for i, r in enumerate(rows) if r["id"] in row["relatives"]]
    like = relatives.likeness(mine, f)
    best = max(named, key=lambda i: like[0, i])
    got = relatives.altered(rule, mine, [relatives.key_of(row["smiles"])], strength=strength, shift=False, like=like, named=[[best]])
    out = relatives.rows_of(got["x"], by)[0]
    for k, name in enumerate(learned.numbers_of(model.look)):
        if name in learned.NOTHING and numbers[best, k] == learned.NOTHING[name]:
            out[k] = learned.NOTHING[name]
    return out, rows[best]


def bake(model, doc: dict, wide: list[dict], strength: float) -> dict:
    """The table. `model`: a found table kept by words; `wide`: `lab.wide`'s rows."""
    here = {r["id"] for r in doc["rows"]}
    wide = [r for r in wide if r["id"] not in here]  # (hydrogen, spelled another way: the settled row's)
    settled = [r for r in doc["rows"] if r["decision"] == "described"]
    more = [r for r in wide if r["decision"] == "described"]
    of = {r["id"]: r["words"] for r in settled + more}
    looks: list[np.ndarray] = []
    at: dict[str, int] = {}
    out: dict = {"format": FORMAT, "note": NOTE, "licence": "CC-BY-NC-4.0", "numbers": learned.numbers_of(model.look), "looks": [], "look_of": {},
                 "thresholds": {k: {} for k in dict.fromkeys(THRESHOLDS.values())}, "pleasantness": {k: {} for k in ("keller_2016", "author", "words")},
                 "irritants": [], "rows": [], "odourless": []}  # fmt: skip

    def add(r: dict, by: str) -> None:
        if of[r["id"]] not in at:
            at[of[r["id"]]] = len(looks)
            looks.append(model.of([of[r["id"]]])[0])
        out["look_of"][r["id"]] = at[of[r["id"]]]
        out["thresholds"][_threshold(r["threshold"])][r["id"]] = r["threshold"]["ppm"]
        out["pleasantness"][_pleasant(r["pleasantness"])][r["id"]] = r["pleasantness"]["value"]
        if r.get("irritant"):
            out["irritants"].append(r["id"])
        row = {"id": r["id"], "smiles": r["smiles"], **({"species": r["species"]} if r.get("species") else {}), "words": r["words"]}
        if by != "rule":
            row["by"] = by
        else:
            of_ = sorted(r.get("sources") or {}) or ["pubchem"]
            if of_ != ["pubchem"]:
                row["of"] = of_
        if r.get("like"):
            row["like"] = list(r["like"])
        out["rows"].append(row)

    for r in settled:
        add(r, "hand")
    for r in sorted(more, key=lambda r: r["id"]):
        add(r, "rule")
    for r in doc["rows"]:
        if r["decision"] == "relatives":
            look, near = relatives_look(model, settled + more, of, r, strength)
            out["look_of"][r["id"]] = len(looks)
            looks.append(look)
            out["thresholds"][_threshold(r["threshold"])][r["id"]] = r["threshold"]["ppm"]
            out["pleasantness"]["words"][r["id"]] = near["pleasantness"]["value"]
            out["rows"].append({"id": r["id"], "smiles": r["smiles"], **({"species": r["species"]} if r.get("species") else {}), "by": "relatives", "like": [near["id"]]})
    for r in list(doc["rows"]) + sorted((r for r in wide if r["decision"] == "odourless"), key=lambda r: r["id"]):
        if r["decision"] == "odourless":
            out["odourless"].append({"id": r["id"], "smiles": r["smiles"], **({"species": r["species"]} if r.get("species") else {})})
    out["looks"] = [[round(float(v), 4) for v in look] for look in looks]
    assert all(math.isfinite(v) and 0.0 <= v <= 1.0 for look in out["looks"] for v in look)
    return out


def text_of(table: dict) -> str:
    """The file's text: a look, a row and a column's entries a line each, so a change reads as what changed."""

    def one(v) -> str:
        return json.dumps(v, ensure_ascii=False)

    def lines(vs, depth: int) -> str:
        pad = "\t" * depth
        return ("\n" + ",\n".join(pad + v for v in vs) + "\n" + "\t" * (depth - 1)) if vs else ""

    parts = []
    for k, v in table.items():
        if k in ("looks", "rows", "odourless"):
            parts.append(f"{one(k)}: [{lines([one(x) for x in v], 2)}]")
        elif k == "look_of":
            parts.append(f"{one(k)}: {{{lines([f'{one(i)}: {one(x)}' for i, x in v.items()], 2)}}}")
        elif k in ("thresholds", "pleasantness"):
            inner = [f"{one(s)}: {{{lines([f'{one(i)}: {one(x)}' for i, x in col.items()], 3)}}}" for s, col in v.items() if col]
            parts.append(f"{one(k)}: {{{lines(inner, 2)}}}")
        else:
            parts.append(f"{one(k)}: {one(v)}")
    return "{" + lines(parts, 1) + "}\n"


def counts(table: dict) -> dict:
    rows = table["rows"]
    return {"rows": len(rows), "with words": sum(1 for r in rows if r.get("words")), "settled by hand": sum(1 for r in rows if r.get("by") == "hand"),
            "with a fragrance label among their words' sources": sum(1 for r in rows if "gs_lf" in r.get("of", [])),
            "of the fragrance labels alone": sum(1 for r in rows if r.get("of") == ["gs_lf"]), "borrowed": sum(1 for r in rows if r.get("like")),
            "odourless": len(table["odourless"]), "looks": len(table["looks"]), "bytes": len(text_of(table).encode("utf-8"))}  # fmt: skip
