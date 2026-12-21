"""Odour as hazard data describes it (docs/roadmap/SMELL.md §2.4, §4): PubChem's annotations under "Odor" and "Odor
Threshold", mostly the Hazardous Substances Data Bank's, for some 2,400 compounds that are not fragrances: solvents,
inorganic gases, salts, and what has no odour at all.

- `odour_rows()`: a compound's statements joined, whether it is odourless, and two weak labels read from the words:
  a hedonic sign (pleasant against disagreeable, foul) and an irritancy flag (pungent, suffocating, acrid).
- `threshold_rows()`: its odour threshold in air, parsed from free text, log10 of ppm.

The parsing is by rules written here, not by hand a row: how well they read is measured (thresholds against Abraham
et al.'s where both have a compound: `threshold_agreement()`).
"""

from __future__ import annotations

import math
import re

import numpy as np
import pandas as pd

from . import cache
from .graph import canonical
from .pubchem_fetch import annotations as _annotations
from .pubchem_fetch import one_cid as _one_cid

ODOURLESS = re.compile(
    r"\b(?:odou?rless|non-?odorous|(?:no|without|lacks?|free of|free from)\s+(?:\w+\s+){0,2}odou?r)\b", re.I
)
SMELLS = re.compile(r"odou?r|-like|smell|scent|aroma|fragran", re.I)
UNPLEASANT = re.compile(
    r"unpleasant|disagreeable|offensive|foul|nauseating|nauseous|repulsive|obnoxious|stench|putrid|\brank\b|fetid|"
    r"rotten|sickening|repugnant|\bvile\b|objectionable|stinking|stink\b|malodorous|decay|rancid",
    re.I,
)
PLEASANT = re.compile(r"(?<!un)pleasant|(?<!dis)agreeable|fragrant|sweet[- ]smelling", re.I)
IRRITANT = re.compile(r"pungent|irritat|suffocat|acrid|\bsharp|chok|penetrating|biting|stinging|piercing", re.I)

def _statements(row: dict) -> list[str]:
    return [
        s.get("String", "").strip()
        for d in row.get("Data", [])
        for s in d.get("Value", {}).get("StringWithMarkup", [])
        if s.get("String", "").strip()
    ]


def structures() -> pd.DataFrame:
    """Each CID's structure and molar mass, as `make smell-fetch` left them in the cache."""
    return pd.read_csv(cache.hold("pubchem_structures", "structures.csv")).set_index("cid")


def is_odourless(statement: str) -> bool:
    """A statement that says no odour and describes none ("Odorless", "Practically odorless"; not "odorless or
    with a slight fat-like odor")."""
    if not ODOURLESS.search(statement):
        return False
    return not SMELLS.search(ODOURLESS.sub("", statement))


def hedonic_of(statement: str) -> float | None:
    """+1 where the words call it pleasant, -1 disagreeable; None where they say neither or both."""
    bad, good = bool(UNPLEASANT.search(statement)), bool(PLEASANT.search(statement))
    return None if bad == good else (-1.0 if bad else 1.0)


def odour_rows() -> pd.DataFrame:
    """By molecule: `text` (its odour as described), `odourless` (1 every statement says so, 0 none, between: some),
    `hedonic` (the mean sign of the statements that give one, NaN none), `irritant` (0/1, NaN where odourless)."""
    path = cache.made("rows", "pubchem_odour.pkl")
    if path.exists():
        return pd.read_pickle(path)
    st = structures()
    by_cid: dict[int, list[str]] = {}
    for r in _annotations("pubchem_odor"):
        cid = _one_cid(r)
        if cid is not None and cid in st.index:
            by_cid.setdefault(cid, []).extend(_statements(r))
    rows = []
    for cid, statements in by_cid.items():
        key = canonical(st.at[cid, "smiles"])
        if key is None or not statements:
            continue
        none = [is_odourless(s) for s in statements]
        described = [s for s, n in zip(statements, none) if not n]
        signs = [h for s in described if (h := hedonic_of(s)) is not None]
        rows.append(
            {
                "smiles": key,
                "cid": cid,
                "text": "; ".join(dict.fromkeys(s.rstrip(". ") for s in described)),
                "odourless": float(np.mean(none)),
                "hedonic": float(np.mean(signs)) if signs else np.nan,
                "irritant": float(any(IRRITANT.search(s) for s in described)) if described else np.nan,
            }
        )
    t = pd.DataFrame(rows)
    # two CIDs of one constitution (a salt's forms, stereoisomers): the first's words, the means of the numbers
    agg = {"cid": "first", "text": "first", "odourless": "mean", "hedonic": "mean", "irritant": "max"}
    t = t.groupby("smiles").agg(agg)
    t.to_pickle(path)
    return t


# a number: thousands by commas ("2,500", "36,000": Stage 637, read before as 2.5 and 36), else a decimal point or comma
_NUMBER = r"((?:\d{1,3}(?:,\d{3})+(?:\.\d+)?|\d+(?:[.,]\d+)?)(?:\s*[xX×]\s*10\s*[-+]?\s*\d+)?)"
_UNIT = r"(ppm|ppb|[uµμ]l\s*/\s*l\b|mg\s*/\s*(?:cu\.?\s*m|m\s*3|m³|m\^3)|[uµμ]g\s*/\s*(?:cu\.?\s*m|m\s*3|m³|m\^3)|\[ppm\]|\[mg/m3\])"
_AMOUNT = re.compile(_NUMBER + r"(?:\s*(?:to|-|–)\s*" + _NUMBER + r")?\s*" + _UNIT, re.I)
_NOT_AIR = re.compile(r"water|aqueous|solution|taste|mg\s*/\s*l\b|mg/kg|[uµμ]g\s*/\s*l\b|in oil|in milk", re.I)


def _number(text: str) -> float:
    text = text.replace(" ", "")
    text = text.replace(",", "") if re.match(r"\d{1,3}(?:,\d{3})+(?!\d)", text) else text.replace(",", ".")
    m = re.fullmatch(r"(\d+(?:\.\d+)?)[xX×]10([-+]?\d+)", text)
    return float(m.group(1)) * 10.0 ** int(m.group(2)) if m else float(text)


_IRRITATES = re.compile(r"irritat\w*\s+(?:odou?r\s+)?conc", re.I)  # "Irritating concn = 72 mg/cu m": not an odour threshold


def amounts_ppm(statement: str, mass: float, irritation: bool = False) -> list[float]:
    """Every concentration in air a statement gives as an odour threshold, as ppm by volume at 25 C (mg/m3 times
    24.45 over the molar mass). `irritation`: instead, the amounts it gives as the concentration that irritates
    (Stage 637: these were read as odour thresholds before)."""
    out = []
    for clause in re.split(r";|\.\s+(?=[A-Z])|,\s*(?=in\s)", statement):
        if _NOT_AIR.search(clause) or bool(_IRRITATES.search(clause)) != irritation:
            continue
        for m in _AMOUNT.finditer(clause):
            values = [_number(m.group(1))] + ([_number(m.group(2))] if m.group(2) else [])
            unit = m.group(3).lower().replace(" ", "")
            for v in values:
                if v <= 0.0:
                    continue
                if "ppm" in unit or unit.endswith("l/l"):  # microlitres a litre of air: parts per million by volume
                    out.append(v)
                elif "ppb" in unit:
                    out.append(v * 1e-3)
                elif unit.startswith("mg"):
                    out.append(v * 24.45 / mass)
                else:  # micrograms a cubic metre
                    out.append(v * 1e-3 * 24.45 / mass)
    return out


READ_637 = "pubchem_thresholds_v2.pkl"


def threshold_rows(kept: str = "pubchem_thresholds.pkl") -> pd.DataFrame:
    """By molecule: `log_odt_ppm`, the mean of the logs of every threshold in air its statements give; `values`,
    how many; `spread`, their standard deviation in log units (the sources' own disagreement).

    `kept`: the cache's file. The default is Stage 593's reading, which every kept fit and fold of Stages 593 to
    619 was made with (before Stage 637 read thousands with commas, microlitres a litre, and the concentration
    that irritates apart: some 20 statements); `READ_637` is the reading with them, the lab rows' (`lab.py`)."""
    path = cache.made("rows", kept)
    if path.exists():
        return pd.read_pickle(path)
    st = structures()
    by_cid: dict[int, list[float]] = {}
    for r in _annotations("pubchem_odor_threshold"):
        cid = _one_cid(r)
        if cid is None or cid not in st.index:
            continue
        mass = float(st.at[cid, "mass"])
        for s in _statements(r):
            by_cid.setdefault(cid, []).extend(amounts_ppm(s, mass))
    rows = []
    for cid, values in by_cid.items():
        key = canonical(st.at[cid, "smiles"])
        if key is None or not values:
            continue
        logs = [math.log10(v) for v in values]
        rows.append({"smiles": key, "log_odt_ppm": float(np.mean(logs)), "values": len(logs), "spread": float(np.std(logs))})
    t = pd.DataFrame(rows).groupby("smiles").agg({"log_odt_ppm": "mean", "values": "sum", "spread": "max"})
    t.to_pickle(path)
    return t


def threshold_agreement() -> dict:
    """The parsed thresholds against Abraham et al.'s on the compounds both hold: how well the rules read."""
    from . import datasets

    a, b = datasets.thresholds()["log_odt_ppm"], threshold_rows()["log_odt_ppm"]
    both = a.index.intersection(b.index)
    d = (b[both] - a[both]).to_numpy()
    return {
        "shared": int(len(both)),
        "r": float(np.corrcoef(a[both], b[both])[0, 1]),
        "bias": float(d.mean()),
        "rmse": float(np.sqrt((d**2).mean())),
        "median_abs": float(np.median(np.abs(d))),
    }
