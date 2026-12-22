"""The lab's smell rows, and the one procedure that adds a compound's (Stage 637; docs/roadmap/SMELL.md §9).

The game ships a table of smells, not a model (the user, 2026-12-20): a compound's smell is a **row**, settled by a
person from what sources say, and looked up. `tools/smell/lab_smells.json` holds the rows that are settled by hand:
the compounds the user named, the game's own gases, a lab's classics. The user: "There should be a standard procedure
of adding new compounds with smells into this table ... the process of adding it should be streamlined to be very
obvious, even if it might require research and finding smell info resources which might not exist."

The procedure, each step a function here:

1. `uncovered`: the game's species that can be in the air and have no settled row (a test holds it at none).
2. `found` (`make smell-row ID=`): what every source in the cache says of the compound, each statement with its
   reference, and `ELSEWHERE`, where to look when they are silent. `draft` makes a row of it, marked a draft.
3. The author settles the row as one of three (`DECISIONS`), each with its source or with what was searched:
   **described** (its words, threshold, pleasantness), **odourless**, **relatives** (no public description: its
   smell is its relatives', altered, when the table is made).
4. `faults`: every reason a row is not settled (`make smell-table` refuses while there is one).

A row is keyed by the compound, not by its constitution: mirror images are two rows (the carvones).
"""

from __future__ import annotations

import json
import math
import re
from functools import lru_cache
from pathlib import Path

import numpy as np

from . import experience
from .graph import canonical, mol_of

HERE = Path(__file__).resolve().parent
FILE = HERE.parent / "lab_smells.json"
SPECIES = HERE.parent.parent.parent / "data" / "species.json"
FORMAT = "smell-rows/1"
DECISIONS = ("described", "odourless", "relatives")
DRAFT = "draft"
GROUPS = ("game", "foul", "sharp", "sweet", "classic")  # foul, sharp, sweet: the user's three; the page groups by them
KINDS = ("measured", "calibrated", "estimated")  # a threshold's: read from a source as it is; a source's value moved to
# another's scale; or, where no source has one, read from the structure by Stage 593's student (off by a factor of ten)
STRETCH = 1.4  # Keller's pleasantness lies in -0.79 to 0.70: stretched to the scale's -1 to 1 (as final.py's)
SIGN = 0.7  # what a description's "pleasant" or "foul" alone says of how much (as final.py's)
SMELLED = 40.0  # Keller's raters' intensity (0 to 100) from which their pleasantness is of the smell: below it they
# rated something they hardly smelled, and their mean sits at the scale's middle whatever the compound

ELSEWHERE = [
    "the supplier's safety data sheet, section 9 (appearance and odour; an odour threshold where one is known)",
    "NIOSH Pocket Guide to Chemical Hazards (cdc.gov/niosh/npg): the physical description",
    "the Merck Index: the monograph's first lines",
    "Nagata 2003, Measurement of odor threshold by triangle odor bag method (223 compounds' thresholds in air)",
    "Devos et al. 1990, Standardized Human Olfactory Thresholds; van Gemert 2011, Odour Thresholds",
    "Fenaroli's Handbook of Flavor Ingredients; Arctander, Perfume and Flavor Chemicals (aroma chemicals)",
    "a paper that smelled it (search the compound's name with: odor, odour threshold, olfactory)",
]


def load(path: Path | None = None) -> dict:
    with open(path or FILE, encoding="utf-8") as f:
        return json.load(f)


def save(doc: dict, path: Path | None = None) -> None:
    with open(path or FILE, "w", encoding="utf-8") as f:
        json.dump(doc, f, indent="\t", ensure_ascii=False)
        f.write("\n")


def airborne(path: Path | None = None) -> list[str]:
    """The game's species that can be in the air: its gases and vapours (`data/species.json`, phase g)."""
    with open(path or SPECIES, encoding="utf-8") as f:
        doc = json.load(f)
    rows = doc["species"] if isinstance(doc, dict) else doc
    return [r["id"] for r in rows if r.get("phase") == "g" and not r.get("retired")]


def uncovered(doc: dict, species: list[str]) -> list[str]:
    """The species no settled row names."""
    named = {s for r in doc["rows"] if r.get("decision") in DECISIONS for s in r.get("species", [])}
    return [s for s in species if s not in named]


def _sourced(entry) -> bool:
    """A statement with its source, and what it says: quoted (`text`), or in this project's own words (`says`), for a
    source whose terms do not allow a quotation or are not known (Stage 684)."""
    return isinstance(entry, dict) and bool(str(entry.get("source", "")).strip()) and bool(str(entry.get("text") or entry.get("says") or "").strip())


UNREAD = "Haz-Map"  # a source PubChem quotes whose terms could not be read (2026-12-21): no number of it is taken


STEM = 5  # the letters two forms of a word share ("sulfurous" and "sulfur", "rancid" and "rancidity")


def unsaid(row: dict) -> list[str]:
    """The words of a row that none of its own sources says (each of the word's parts by its first letters, in any
    statement): the author's judgement, which a row names as such (`judged`; Stage 684)."""
    told = " ".join(str(s.get("text") or s.get("says") or "") for s in row.get("said", [])).lower()
    words = [w.strip().lower() for w in str(row.get("words", "")).split(",") if w.strip()]
    return [w for w in words if not all(p[:STEM] in told for p in w.split())]


def faults(doc: dict, species: list[str] | None = None) -> list[str]:
    """Every reason the rows are not settled, a line each; none where they are."""
    out: list[str] = []
    if doc.get("format") != FORMAT:
        out.append(f"the file's format is not {FORMAT}")
    rows = doc.get("rows", [])
    ids = [r.get("id") for r in rows]
    for i in sorted({i for i in ids if ids.count(i) > 1}, key=str):
        out.append(f"{i}: two rows of one id")
    by_constitution: dict[str, list[dict]] = {}
    for r in rows:
        name = r.get("id") or "(a row with no id)"
        key = canonical(r.get("smiles", ""))
        if key is None:
            out.append(f"{name}: its structure is not read ({r.get('smiles')!r})")
        else:
            by_constitution.setdefault(key, []).append(r)
        if r.get("group") not in GROUPS:
            out.append(f"{name}: its group is none of {', '.join(GROUPS)}")
        decision = r.get("decision")
        if decision == DRAFT:
            out.append(f"{name}: a draft: settle it as one of {', '.join(DECISIONS)} (tools/smell/README.md, \"A compound's smell\")")
            continue
        if decision not in DECISIONS:
            out.append(f"{name}: its decision is none of {', '.join(DECISIONS)}")
            continue
        said = r.get("said", [])
        if not all(_sourced(s) for s in said):
            out.append(f"{name}: a statement without its source or its text")
        if decision == "described":
            if not said:
                out.append(f"{name}: described, and no source says how it smells")
            words = str(r.get("words", "")).strip()
            if not words:
                out.append(f"{name}: described, and no words")
            elif not experience.words(words):
                out.append(f"{name}: its words name only things: none is a family or a quality of experience.json ({words!r})")
            judged, alone = r.get("judged", []), unsaid(r)
            if said and all(_sourced(s) for s in said) and experience.words(words) and sorted(judged) != sorted(alone):
                out.append(f"{name}: the words no source of the row says are not the ones it names as judged (unsaid: {', '.join(alone) or 'none'}; judged: {', '.join(judged) or 'none'})")
            t = r.get("threshold") or {}
            ppm = t.get("ppm")
            if not (isinstance(ppm, (int, float)) and math.isfinite(ppm) and ppm > 0.0):
                out.append(f"{name}: no odour threshold in air (ppm)")
            if t.get("kind") not in KINDS or not str(t.get("source", "")).strip():
                out.append(f"{name}: its threshold without its source or its kind ({', '.join(KINDS)})")
            p = r.get("pleasantness") or {}
            v = p.get("value")
            if not (isinstance(v, (int, float)) and -1.0 <= v <= 1.0) or not str(p.get("basis", "")).strip():
                out.append(f"{name}: no pleasantness in -1 to 1 with its basis")
            if not isinstance(r.get("irritant"), bool):
                out.append(f"{name}: whether it irritates is not said")
        elif decision == "odourless":
            if not said and not str(r.get("searched", "")).strip():
                out.append(f"{name}: odourless, by no source and no search")
        elif decision == "relatives":
            if not str(r.get("searched", "")).strip():
                out.append(f"{name}: by its relatives, and what was searched is not said")
            unknown = [x for x in r.get("relatives", []) if x not in ids]
            if not r.get("relatives") or unknown:
                out.append(f"{name}: by its relatives, and they are not rows here ({', '.join(unknown) or 'none named'})")
    # two rows of one constitution are mirror images (or forms): they are there because they smell differently
    for key, same in by_constitution.items():
        described = [r for r in same if r.get("decision") == "described"]
        texts = [str(r.get("words", "")).strip().lower() for r in described]
        if len(set(texts)) < len(texts):
            out.append(f"{', '.join(str(r.get('id')) for r in described)}: one constitution ({key}) and the same words")
    if species is not None:
        for s in uncovered(doc, species):
            out.append(f"{s}: the game's species can be in the air and has no settled row: make smell-row ID={s}")
    return out


# ---- what the sources in the cache say (step 2)


@lru_cache(maxsize=1)
def _by_cid() -> dict:
    """PubChem's annotations by compound: its odour statements and its threshold statements, each with its reference."""
    from . import pubchem, pubchem_fetch

    out: dict[int, dict] = {}
    for source, heading in (("pubchem_odor", "odour"), ("pubchem_odor_threshold", "threshold")):
        for r in pubchem_fetch.annotations(source):
            cid = pubchem_fetch.one_cid(r)
            if cid is None:
                continue
            for d in r.get("Data", []):
                ref = "; ".join(d.get("Reference", []) or [])
                for s in d.get("Value", {}).get("StringWithMarkup", []):
                    text = s.get("String", "").strip()
                    if text:
                        out.setdefault(cid, {"odour": [], "threshold": [], "name": r.get("Name", "")})[heading].append(
                            {"source": source, "text": text, "reference": ref, "by": r.get("SourceName", "")}
                        )
    _ = pubchem  # the readers of these statements are pubchem.py's
    return out


@lru_cache(maxsize=1)
def _cids() -> dict:
    """PubChem's compounds that have an annotation, by constitution."""
    from . import pubchem

    st, notes, out = pubchem.structures(), _by_cid(), {}
    for c, s in st["smiles"].items():
        if int(c) in notes and (key := canonical(s)) is not None:
            out.setdefault(key, []).append(int(c))
    return out


def address(cid: int, heading: str = "Odor") -> str:
    return f"https://pubchem.ncbi.nlm.nih.gov/compound/{cid}#section={heading.replace(' ', '-')}"


@lru_cache(maxsize=1)
def hsdb_offset() -> float:
    """How far PubChem's thresholds (old, of many methods) read above Abraham's where both have a compound: the
    median of the difference of the logs. A threshold taken from PubChem alone is moved down by it."""
    from . import datasets, pubchem

    a, h = datasets.thresholds()["log_odt_ppm"], pubchem.threshold_rows(pubchem.READ_637)["log_odt_ppm"]
    both = a.index.intersection(h.index)
    return float(np.median(h.loc[both].to_numpy() - a.loc[both].to_numpy()))


def found(smiles: str, cid: int | None = None) -> dict:
    """What every source in the cache says of a compound. `smiles` with its stereo; `cid` where the author knows
    it (else every PubChem compound of the constitution that has an annotation)."""
    from . import datasets, pubchem

    key = canonical(smiles)
    if key is None:
        raise ValueError(f"the structure is not read: {smiles!r}")
    st = pubchem.structures()
    notes = _by_cid()
    cids = [int(cid)] if cid is not None else _cids().get(key, [])
    said, thresholds = [], []
    for c in cids:
        n = notes.get(c, {"odour": [], "threshold": []})
        mass = float(st.at[c, "mass"]) if c in st.index else float("nan")
        for s in n["odour"]:
            said.append({**s, "address": address(c), "odourless": pubchem.is_odourless(s["text"]), "hedonic": pubchem.hedonic_of(s["text"])})
        for s in n["threshold"]:
            ppm = pubchem.amounts_ppm(s["text"], mass) if math.isfinite(mass) else []
            hurts = pubchem.amounts_ppm(s["text"], mass, irritation=True) if math.isfinite(mass) else []
            thresholds.append({**s, "address": address(c, "Odor Threshold"), "ppm": ppm, "irritation_ppm": hurts})
    out = {"smiles": smiles, "constitution": key, "cids": cids, "said": said, "thresholds": thresholds}
    ab = datasets.thresholds()
    out["abraham_ppm"] = float(10.0 ** ab.at[key, "log_odt_ppm"]) if key in ab.index else None
    # (Stage 684) of PubChem's threshold statements the ones whose terms are known: the hazard databank's (HSDB, the
    # National Library of Medicine's). Haz-Map's terms could not be read: shown (`told`), and in no row's number
    in_air = [math.log10(v) for t in thresholds for v in t["ppm"] if not t["by"].startswith(UNREAD)]
    out["pubchem_ppm"] = float(10.0 ** np.mean(in_air)) if in_air else None
    hurts = [(v, t) for t in thresholds for v in t["irritation_ppm"]]
    out["irritation"] = {"ppm": float(f"{min(v for v, _ in hurts):.3g}"), "source": "pubchem_odor_threshold",
                         "reference": next(t["reference"] for v, t in hurts if v == min(v for v, _ in hurts)),
                         "address": hurts[0][1]["address"]} if hurts else None  # fmt: skip
    out["keller"] = _keller(datasets.keller(), key)
    if out["keller"] is not None:
        # the raters smelled one compound: of mirror images, a measurement is the image's whose PubChem compound it was
        mirror = "@" in smiles and out["keller"]["cid"] is not None
        out["keller"]["this"] = (not mirror) or (cid is not None and int(cid) == out["keller"]["cid"])
    out["student_ppm"] = _student(key)
    lab = datasets.labels()
    # (the user, 2026-12-21: the fragrance data is allowed; `described` reads them with the other sources)
    out["fragrance_labels"] = [w for w in lab.columns if lab.at[key, w] == 1] if key in lab.index else []
    return out


def _keller(k, key: str) -> dict | None:
    """Keller's raters on a constitution: at the dilution they smelled more strongly, its intensity (0 to 100) and
    its pleasantness (-1 to 1)."""
    if key not in k.index:
        return None
    which = "high" if k.at[key, "intensity_high"] >= k.at[key, "intensity_low"] else "low"
    return {
        "intensity": float(k.at[key, f"intensity_{which}"]), "pleasantness": float((k.at[key, f"pleasantness_{which}"] - 50.0) / 50.0),
        "cid": int(k.at[key, "cid"]) if "cid" in k.columns and math.isfinite(k.at[key, "cid"]) else None,
    }  # fmt: skip


@lru_cache(maxsize=1)
def _read() -> tuple[dict, np.ndarray] | None:
    """Stage 593's student on every molecule of the rows, each read by the fit that never saw it: log10 ppm."""
    from . import inputs, predict

    try:
        read = predict.held_out("student_trees")
    except (FileNotFoundError, SystemExit):
        return None
    return {s: i for i, s in enumerate(inputs.molecules())}, read["scalars"][:, inputs.SCALARS.index("log_odt")]


def _student(key: str) -> float | None:
    got = _read()
    if got is None or key not in got[0] or not math.isfinite(got[1][got[0][key]]):
        return None
    return float(10.0 ** got[1][got[0][key]])


def pleasantness_of(seen: dict, estimate: float | None = None) -> tuple[float | None, str]:
    """A row's pleasantness from what was found, and its basis: measured (Keller's raters where they plainly
    smelled it, stretched); else what its description says outright (pleasant, foul) with what its words' vector
    says (`estimate`), in equal parts; else the estimate alone; None where there is nothing."""
    k = seen.get("keller")
    if k is not None and k["intensity"] >= SMELLED and k.get("this", True):
        return round(float(np.clip(STRETCH * k["pleasantness"], -1.0, 1.0)), 2), f"measured: Keller & Vosshall 2016, the raters' mean where they smelled it at {k['intensity']:.0f} of 100, stretched by {STRETCH}"
    signs = [s["hedonic"] for s in seen["said"] if s.get("hedonic") is not None and not s.get("odourless")]
    sign = float(np.sign(np.mean(signs))) if signs and np.mean(signs) != 0.0 else None
    if sign is not None and estimate is not None:
        return round(float(np.clip(0.5 * SIGN * sign + 0.5 * estimate, -1.0, 1.0)), 2), "its description's own word (pleasant or foul) and its words' estimate, in equal parts"
    if sign is not None:
        return round(SIGN * sign, 2), "its description's own word (pleasant or foul)"
    if estimate is not None:
        return round(float(np.clip(estimate, -1.0, 1.0)), 2), "estimated from its words (a ridge on Keller's ratings)"
    return None, ""


def draft(name: str, smiles: str, seen: dict, group: str = "classic", species: list[str] | None = None, estimate: float | None = None) -> dict:
    """A row made of what was found, for its author to settle: a draft says so and is refused by `faults`."""
    from . import inputs, pubchem

    described = [s for s in seen["said"] if not s["odourless"]]
    words = "; ".join(dict.fromkeys(w for s in described if (w := inputs.clean(s["text"]))))
    row: dict = {"id": name, "group": group, "smiles": smiles}
    if seen["cids"]:
        row["cid"] = seen["cids"][0]
    if species:
        row["species"] = list(species)
    row["decision"] = DRAFT
    row["words"] = words
    row["said"] = [{"source": s["source"], "text": s["text"], "reference": s["reference"], "address": s["address"]} for s in seen["said"]]
    if seen["abraham_ppm"] is not None:
        row["threshold"] = {"ppm": float(f"{seen['abraham_ppm']:.3g}"), "kind": "measured", "source": "abraham_2012"}
        if seen["pubchem_ppm"] is not None:
            row["threshold"]["also"] = {"pubchem_odor_threshold": float(f"{seen['pubchem_ppm']:.3g}")}
    elif seen["pubchem_ppm"] is not None:
        row["threshold"] = {
            "ppm": float(f"{seen['pubchem_ppm'] * 10.0 ** -hsdb_offset():.3g}"), "kind": "calibrated", "source": "pubchem_odor_threshold",
            "said_ppm": float(f"{seen['pubchem_ppm']:.3g}"),
        }  # fmt: skip
    elif seen.get("student_ppm") is not None:
        row["threshold"] = {"ppm": float(f"{seen['student_ppm']:.2g}"), "kind": "estimated", "source": "the student's reading of its structure (Stage 593)"}
    value, basis = pleasantness_of(seen, estimate)
    if value is not None:
        row["pleasantness"] = {"value": value, "basis": basis}
    if described:
        row["irritant"] = bool(any(pubchem.IRRITANT.search(s["text"]) for s in described))
    if seen.get("irritation"):
        row["irritation"] = seen["irritation"]
    return row


def told(name: str, seen: dict) -> str:
    """What was found, as lines for its author to read."""
    lines = [f"{name}: {seen['smiles']}  (PubChem compounds with an annotation: {', '.join(map(str, seen['cids'])) or 'none'})"]
    lines.append("  How it smells, as the sources in the cache say:")
    for s in seen["said"]:
        mark = "odourless" if s["odourless"] else {1.0: "pleasant", -1.0: "foul"}.get(s["hedonic"], "")
        lines.append(f"    - {s['text']}" + (f"  [{mark}]" if mark else ""))
        lines.append(f"        {s['by']}: {s['reference'] or 'no reference given'}; {s['address']}")
    if not seen["said"]:
        lines.append("    (nothing: PubChem has no statement under Odor for it)")
    lines.append("  Its odour threshold in air:")
    if seen["abraham_ppm"] is not None:
        lines.append(f"    - Abraham et al. 2012 (measured, one family of methods): {seen['abraham_ppm']:.3g} ppm")
    for t in seen["thresholds"]:
        lines.append(f"    - {t['text']}" + (f"  [in air: {', '.join(f'{v:.3g}' for v in t['ppm'])} ppm]" if t["ppm"] else "  [no amount in air read]")
                     + (f"  [irritates at: {', '.join(f'{v:.3g}' for v in t['irritation_ppm'])} ppm]" if t["irritation_ppm"] else ""))
        lines.append(f"        {t['by']}: {t['reference'] or 'no reference given'}")
    if seen["pubchem_ppm"] is not None:
        lines.append(f"    PubChem's values together: {seen['pubchem_ppm']:.3g} ppm; on Abraham's scale ({hsdb_offset():.2f} in the logarithm lower): {seen['pubchem_ppm'] * 10.0 ** -hsdb_offset():.3g} ppm")
    if seen["abraham_ppm"] is None and seen["pubchem_ppm"] is None:
        lines.append("    (nothing measured)")
    if seen.get("student_ppm") is not None:
        lines.append(f"    For want of a source: read from its structure by Stage 593's student, held out (off by a factor of ten): {seen['student_ppm']:.2g} ppm")
    if seen["keller"] is not None:
        k = seen["keller"]
        lines.append(f"  Its pleasantness, measured (Keller & Vosshall 2016, -1 to 1): {k['pleasantness']:.2f}, smelled at {k['intensity']:.0f} of 100"
                     + ("" if k["intensity"] >= SMELLED else f" (under {SMELLED:.0f}: hardly smelled, not taken)")
                     + (f"; the compound rated was PubChem's {k['cid']}" if k.get("cid") else "")
                     + ("" if k.get("this", True) else ": not this mirror image (or CID= was not given): not taken"))
    if seen["fragrance_labels"]:
        lines.append(f"  The fragrance labels (GoodScents, Leffingwell): {', '.join(seen['fragrance_labels'])}")
    from . import described

    d = described.of(seen, described.lab_rows(load()))
    if d["words"]:
        lines.append("  Every source together (the words most said, each source by its trust): " + ", ".join(d["words"])
                     + (f"; its sources agree at {d['agreement']:.2f}" if d["agreement"] is not None else "")
                     + (f"; borrowed from what it is compared to: {', '.join(d['like'])}" if d["like"] else ""))
        for source, words in d["sources"].items():
            lines.append(f"    {source}: {', '.join(words)}")
    silent = not any(not s["odourless"] for s in seen["said"]) or (seen["abraham_ppm"] is None and seen["pubchem_ppm"] is None)
    if silent:
        lines.append("  Where the cache is silent, look in this order (and record the source in the row, or what was searched):")
        lines += [f"    {i + 1}. {w}" for i, w in enumerate(ELSEWHERE)]
    return "\n".join(lines)


def row_for(doc: dict, name: str, smiles: str | None = None, cid: int | None = None, group: str | None = None,
            species_file: Path | None = None, estimate=None) -> tuple[dict, dict, bool]:  # fmt: skip
    """`make smell-row`: the row of this name (a compound's, or one of the game's species' ids) with what was found
    for it, and whether a draft was written into `doc`. A settled row is left as it is."""
    with open(species_file or SPECIES, encoding="utf-8") as f:
        game = json.load(f)
    game = {r["id"]: r for r in (game["species"] if isinstance(game, dict) else game)}
    species = None
    have = next((r for r in doc["rows"] if r["id"] == name or name in r.get("species", [])), None)
    if name in game and have is None:
        species = [name]
        smiles = smiles or game[name].get("smiles")
        name = re.sub(r"_(vapour|l)$", "", name).replace("_", " ")
        have = next((r for r in doc["rows"] if r["id"] == name), None)
    smiles = smiles or (have or {}).get("smiles")
    if not smiles:
        raise SystemExit(f"{name}: no structure known: give SMILES='...' (with its stereo marks, where mirror images smell differently)")
    if mol_of(smiles) is None:
        raise SystemExit(f"{name}: the structure is not read: {smiles!r}")
    seen = found(smiles, cid if cid is not None else (have or {}).get("cid"))
    if have is not None and have.get("decision") in DECISIONS:
        if species and species[0] not in have.get("species", []):
            have.setdefault("species", []).append(species[0])
            return have, seen, True
        return have, seen, False
    words = "; ".join(s["text"] for s in seen["said"] if not s["odourless"])
    row = draft(name, smiles, seen, group or (have or {}).get("group") or "classic", species or (have or {}).get("species"),
                estimate(words) if estimate is not None and words else None)  # fmt: skip
    if have is not None:
        doc["rows"][doc["rows"].index(have)] = row
    else:
        doc["rows"].append(row)
    return row, seen, True


# ---- the rows as smells (step 4): each described row's point, the table


@lru_cache(maxsize=1)
def _encoder():
    from sentence_transformers import SentenceTransformer

    from . import cache

    return SentenceTransformer(str(cache.path_of("minilm", "config.json").parent), device="cpu")


def vectors(texts: list[str]) -> np.ndarray:
    """Each description's sentence vector (unit length), by the encoder the smell space is made with."""
    from . import inputs

    return _encoder().encode([inputs.clean(t) for t in texts], normalize_embeddings=True, batch_size=128, show_progress_bar=False)


def pleasantness_fit():
    """Pleasantness from a description's vector: a ridge on Keller's ratings (stretched to -1 to 1), and how well it
    tells molecules it did not see (five folds)."""
    from sklearn.linear_model import RidgeCV
    from sklearn.model_selection import KFold

    from . import inputs

    from . import datasets

    t = inputs.targets()
    k = datasets.keller()
    y = np.full(len(t["character"]), np.nan)
    for i, key in enumerate(inputs.molecules()):
        seen = _keller(k, key)
        if seen is not None and seen["intensity"] >= SMELLED:
            y[i] = seen["pleasantness"]
    has = np.isfinite(y) & np.isfinite(t["character"][:, 0])
    x, y = t["character"][has].astype(float), STRETCH * y[has].astype(float)
    alphas = np.logspace(-2, 2, 13)
    held = np.zeros_like(y)
    for train, test in KFold(5, shuffle=True, random_state=0).split(x):
        held[test] = RidgeCV(alphas=alphas).fit(x[train], y[train]).predict(x[test])
    model = RidgeCV(alphas=alphas).fit(x, y)
    return model, {"molecules": int(has.sum()), "held_out_r": float(np.corrcoef(held, y)[0, 1])}


def estimator():
    """`estimate(words) -> pleasantness` for a draft, by the ridge above."""
    model, _ = pleasantness_fit()
    return lambda words: float(np.clip(model.predict(vectors([words]))[0], -1.0, 1.0))


def table(doc: dict) -> dict:
    """The settled rows as smells: each described row's vector, and how the rows lie to each other.

    `nearest`: each described row's three nearest by its words' vector (cosine); `groups`: of the user's three
    groups, the share of rows whose nearest row is of their own group; `mirror`: pairs of one constitution and how
    far apart their vectors are (0 the same, 2 opposite)."""
    rows = [r for r in doc["rows"] if r.get("decision") == "described"]
    v = vectors([r["words"] for r in rows])
    sim = v @ v.T
    np.fill_diagonal(sim, -np.inf)
    nearest = {r["id"]: [rows[j]["id"] for j in np.argsort(-sim[i])[:3]] for i, r in enumerate(rows)}
    three = [i for i, r in enumerate(rows) if r["group"] in ("foul", "sharp", "sweet")]
    own = [rows[i]["group"] == rows[max(three, key=lambda j, i=i: sim[i, j])]["group"] for i in three] if len(three) > 1 else []
    by: dict[str, list[int]] = {}
    for i, r in enumerate(rows):
        by.setdefault(canonical(r["smiles"]), []).append(i)
    mirror = [
        {"rows": [rows[i]["id"], rows[j]["id"]], "apart": float(1.0 - v[i] @ v[j])}
        for same in by.values() for a, i in enumerate(same) for j in same[a + 1 :]
    ]  # fmt: skip
    return {
        "rows": len(doc["rows"]),
        "described": len(rows),
        "odourless": sum(r.get("decision") == "odourless" for r in doc["rows"]),
        "relatives": sum(r.get("decision") == "relatives" for r in doc["rows"]),
        "asked": {r["id"]: experience.prompt(r["words"]) for r in rows},
        "nearest": nearest,
        "groups": {"rows": len(three), "nearest_is_own_group": float(np.mean(own)) if own else None},
        "mirror": mirror,
        "vectors": v,
        "ids": [r["id"] for r in rows],
    }


def wide(doc: dict) -> dict:
    """Every other compound PubChem describes, drafted by the procedure alone and settled by rule, to see how far
    the sources reach without a person: **odourless** where every statement says so; **described** where the draft
    has words of experience, a threshold and a pleasantness; else what it lacks. Nothing of it is committed: the
    rows a person has not read are the table's second part, made when the table is baked (`rows`).

    (Stage 659) A row's words are **every permitted source's together** (`described.of`: the six most said, each
    source by its trust), and where no source says a word of experience, those of the chemical its statements
    compare it to; the row says its `sources`, their `agreement` and what it is `like`."""
    from . import described, inputs, pubchem

    here = {canonical(r["smiles"]) for r in doc["rows"]}
    st, notes = pubchem.structures(), _by_cid()
    keys = [k for k in _cids() if k not in here]
    seen = {k: found(st.at[_cids()[k][0], "smiles"]) for k in keys}
    own = described.lab_rows(doc)
    told_ = {k: described.of(v, own) for k, v in seen.items()}
    words = {k: ", ".join(d["words"]) for k, d in told_.items()}
    _ = inputs
    with_words = [k for k in keys if words[k]]
    model, _ = pleasantness_fit()
    guess = dict(zip(with_words, np.clip(model.predict(vectors([words[k] for k in with_words])), -1.0, 1.0))) if with_words else {}
    rows, count = [], {"compounds": len(keys), "odourless": 0, "described": 0, "no statement of odour": 0, "no word of experience": 0, "no threshold": 0}
    count |= {"described by what it is like": 0, "odourless by PubChem, words by another source": 0}
    by_kind = {k: 0 for k in KINDS}
    for k in keys:
        name = notes[_cids()[k][0]]["name"].lower()
        row = draft(name, st.at[_cids()[k][0], "smiles"], seen[k], "classic", None, float(guess[k]) if k in guess else None)
        said, d = seen[k]["said"], told_[k]
        if words[k]:
            row["words"] = words[k]
            row["sources"], row["like"] = d["sources"], d["like"]
            if d["agreement"] is not None:
                row["agreement"] = d["agreement"]
        if said and all(s["odourless"] for s in said):
            row["decision"] = "odourless"
            count["odourless by PubChem, words by another source"] += bool(words[k])
        elif not said and not words[k]:
            row["lacks"] = "no statement of odour"
        elif not experience.words(row["words"]):
            row["lacks"] = "no word of experience"
        elif "threshold" not in row:
            row["lacks"] = "no threshold"
        else:
            row["decision"] = "described"
            by_kind[row["threshold"]["kind"]] += 1
            count["described by what it is like"] += bool(d["like"])
        count[row.get("lacks") or row["decision"]] += 1
        rows.append(row)
    return {"rows": rows, "count": count, "thresholds": by_kind}
