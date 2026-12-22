"""A compound described by every permitted source together (Stage 659).

The user, 2026-12-21 (SMELL.md section 9, 21 and 22): the fragrance data is allowed, and a compound's description is
every permitted source's together, weighted by trust, the agreement recorded a row. And of its form (in the smell
session, the same day): "a single prompt with all descriptions from each of the sources at the same time", which
measured (TDD 659 section 8) is right as **one prompt**, and wrong with every word in it: thirty words say a little
of everything and make different smells' descriptions alike. So: one prompt of the words the trusted sources say
most, six at most.

Each source says a compound's words of experience (`experience.words`: families and qualities, no things) with a
weight: PubChem's statements by the share of them that say a word; a fragrance label (GoodScents, Leffingwell) 1;
Keller's raters and Dravnieks' panel by a scale's rating over the compound's highest, the scales from half of it
up. A word's say is its weights times its sources' trust, summed.

A compound whose sources give no word of experience but **compare it to a chemical** ("amine-like", "odour of
chlorine", "mercaptan") takes the words of that chemical's own row (the user, 2026-12-21: approved): the lab's rows
by name, a class by its lab members. Such a description says what it was borrowed from.
"""

from __future__ import annotations

import re
from collections import Counter
from functools import lru_cache

import numpy as np

from . import experience

# How far over chance each source foretells the others' description of the same compound (TDD 659 section 8: the
# 317 compounds more than one describes, each source left out in turn; AUROC 0.78, 0.74, 0.74, 0.59), over
# PubChem's.
TRUST = {"dravnieks": 1.15, "pubchem": 1.0, "gs_lf": 1.0, "keller": 0.37}
MOST = 6  # words a prompt: more foretell a held-out source no better and make different compounds' prompts alike
FROM = 0.5  # of a rated compound's highest scale: the scales that are said of it

# Keller's twenty scales are named by a thing or a family; a scale's name is its family's, not a thing the smell is
# compared to (the others are words of the table as they stand: sweet, sour, burnt, warm, musky, sweaty, chemical).
KELLER = {"FRUIT": "fruity", "FISH": "fishy", "GARLIC": "alliaceous", "SPICES": "spicy", "COLD": "cooling", "AMMONIA/URINOUS": "ammoniacal",
          "DECAYED": "rotten", "WOOD": "woody", "GRASS": "grassy", "FLOWER": "floral", "ACID": "sour"}  # fmt: skip

# A chemical a statement compares a smell to, and the lab's rows whose words it then takes: a compound by its own
# row, a class by its members among the lab's rows. Only chemicals: a thing (garlic, almonds) is no row.
LIKE = {
    "ammonia": ["ammonia"],
    "amine": ["triethylamine", "trimethylamine"],
    "amines": ["triethylamine", "trimethylamine"],
    "mercaptan": ["ethanethiol", "methanethiol"],
    "mercaptans": ["ethanethiol", "methanethiol"],
    "thiol": ["ethanethiol", "methanethiol"],
    "hydrogen sulfide": ["hydrogen sulfide"],
    "sulfur dioxide": ["sulfur dioxide"],
    "carbon disulfide": ["carbon disulfide"],
    "chlorine": ["chlorine"],
    "bromine": ["bromine"],
    "halogen": ["chlorine", "bromine"],
    "hydrogen chloride": ["hydrogen chloride"],
    "hydrochloric acid": ["hydrogen chloride"],
    "ether": ["diethyl ether"],
    "chloroform": ["chloroform"],
    "ester": ["ethyl acetate", "isoamyl acetate", "ethyl butyrate"],
    "esters": ["ethyl acetate", "isoamyl acetate", "ethyl butyrate"],
    "alcohol": ["ethanol", "isopropanol", "methanol"],
    "acetone": ["acetone"],
    "ketone": ["acetone"],
    "acetic acid": ["acetic acid"],
    "butyric acid": ["butyric acid"],
    "benzene": ["benzene"],
    "toluene": ["toluene"],
    "naphthalene": ["naphthalene"],
    "pyridine": ["pyridine"],
    "formaldehyde": ["formaldehyde"],
    "phosphine": ["phosphine"],
    "ozone": ["ozone"],
    "hydrogen cyanide": ["hydrogen cyanide"],
    "cyanide": ["hydrogen cyanide"],
    "terpene": ["(R)-limonene", "(S)-limonene"],
}  # fmt: skip
_LIKE = re.compile(r"(?<![a-z])(" + "|".join(sorted(map(re.escape, LIKE), key=len, reverse=True)) + r")(?![a-z])")


@lru_cache(maxsize=1)
def _tables():
    from . import datasets

    return datasets.labels(), datasets.keller(), datasets.dravnieks()


def _most(pairs) -> dict:
    out: dict[str, float] = {}
    for w, x in pairs:
        if x > 0 and x > out.get(w, 0.0):
            out[w] = float(x)
    return out


def _rated(values: dict, read) -> dict:
    """A panel's scales as words: those rated from `FROM` of the compound's highest, by their share of it."""
    values = {c: float(x) for c, x in values.items() if np.isfinite(x)}
    top = max(values.values(), default=0.0)
    if top <= 0.0:
        return {}
    return _most((w, x / top) for c, x in values.items() if x >= FROM * top for w in read(c))


def bags(seen: dict) -> dict:
    """What each source says of a compound (`lab.found`'s): {source: {word of experience: weight}}, a source that
    says no such word left out."""
    from . import inputs

    labels, kel, drav = _tables()
    key, out = seen["constitution"], {}
    said = [s for s in seen["said"] if not s["odourless"]]
    count = Counter(w for s in said for w in experience.words(inputs.clean(s["text"])))
    if count:
        out["pubchem"] = {w: n / len(said) for w, n in count.items()}
    got = _most((w, 1.0) for name in seen.get("fragrance_labels", []) for w in experience.words(str(name).lower()))
    if got:
        out["gs_lf"] = got
    if key in kel.index and (seen.get("keller") or {}).get("this", True):
        which = "high" if kel.at[key, "intensity_high"] >= kel.at[key, "intensity_low"] else "low"
        scales = [c[: -len(which) - 1] for c in kel.columns if c.endswith("_" + which)]
        scales = [c for c in scales if c == c.upper() and c not in ("EDIBLE", "BAKERY")]  # (the twenty words; two are of no family)
        got = _rated({c: kel.at[key, f"{c}_{which}"] for c in scales}, lambda c: experience.words(KELLER.get(c, c).lower()))
        if got:
            out["keller"] = got
    if key in drav.index:
        got = _rated(drav.loc[key].to_dict(), lambda c: experience.words(str(c).lower().replace("-", " ")))
        if got:
            out["dravnieks"] = got
    return out


def by_say(parts: dict, most: int | None = MOST, trust: dict = TRUST) -> list[str]:
    """The words of several sources' bags from the most said: each word's weights times its sources' trust, summed.
    Words said as much stay in the order they were first said (so a compound likened to one row has that row's
    words in that row's order: the same prompt, and with a table kept by words the same look)."""
    say: dict[str, float] = {}
    for source, bag in parts.items():
        for w, x in bag.items():
            say[w] = say.get(w, 0.0) + trust[source] * x
    return [w for w, _ in sorted(say.items(), key=lambda p: -p[1])][:most]


def agreement(parts: dict) -> float | None:
    """How far a compound's sources agree: the mean cosine of two sources' bags (None with one source)."""
    names = sorted(parts)
    if len(names) < 2:
        return None
    words = sorted({w for b in parts.values() for w in b})
    v = np.array([[parts[s].get(w, 0.0) for w in words] for s in names])
    v /= np.linalg.norm(v, axis=1, keepdims=True)
    c = v @ v.T
    return float(c[np.triu_indices(len(names), 1)].mean())


def likened(seen: dict, rows: dict) -> tuple[dict, list[str]]:
    """The chemicals a compound's statements compare it to, as a bag: the words of those lab rows (`rows`: a lab
    row's words of experience by its name), each by the share of the rows that say it; and the rows' names. A
    compound is not compared to itself."""
    from . import inputs

    names: list[str] = []
    for s in seen["said"]:
        if s["odourless"]:
            continue
        for m in _LIKE.finditer(inputs.clean(s["text"])):
            for row in LIKE[m.group(1)]:
                if row in rows and rows[row].get("constitution") != seen["constitution"] and row not in names:
                    names.append(row)
    if not names:
        return {}, []
    count = Counter(w for n in names for w in rows[n]["words"])
    return {w: c / len(names) for w, c in count.items()}, names


def lab_rows(doc: dict) -> dict:
    """The lab's described rows as `likened` asks: by name, their words of experience and their constitution."""
    from . import lab

    return {r["id"]: {"words": experience.words(r["words"]), "constitution": lab.canonical(r["smiles"])} for r in doc["rows"] if r.get("decision") == "described"}


def of(seen: dict, rows: dict | None = None, most: int = MOST) -> dict:
    """A compound's description: `words` (the prompt's, from the most said, `most` at most), `sources` (each
    source's own words, from its most said), `agreement`, and `like` (the lab's rows its words are borrowed from,
    where no source says a word of experience and its statements compare it to a chemical)."""
    parts = bags(seen)
    out = {"words": by_say(parts, most), "sources": {s: by_say({s: b}, None) for s, b in parts.items()}, "agreement": agreement(parts), "like": []}
    if not parts and rows:
        bag, names = likened(seen, rows)
        if bag:
            out["words"], out["like"] = by_say({"pubchem": bag}, most), names
    if out["agreement"] is not None:
        out["agreement"] = round(out["agreement"], 3)
    return out
