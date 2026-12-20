"""The rows the smell models learn from (docs/roadmap/SMELL.md §2.4), each as a table indexed by one spelling of a
molecule (`graph.canonical`: stereo dropped), so the sets join.

- `labels()`: GS-LF, a molecule's descriptors as 0/1 (138 columns).
- `keller()`: Keller & Vosshall 2016, a molecule's mean ratings at its stronger and its weaker dilution.
- `dravnieks()`: Dravnieks 1985, a molecule's applicability by descriptor (146 columns, 0 to 100).
- `thresholds()`: Abraham et al. 2012, a molecule's odour detection threshold, log10 of ppm.

Each is made once and kept under the cache's `made/`.
"""

from __future__ import annotations

import numpy as np
import pandas as pd

from . import cache
from .graph import canonical

KELLER_SCALES = {
    "HOW STRONG IS THE SMELL?": "intensity",
    "HOW PLEASANT IS THE SMELL?": "pleasantness",
    "HOW FAMILIAR IS THE SMELL?": "familiarity",
}
KELLER_WORDS = [
    "EDIBLE", "BAKERY", "SWEET", "FRUIT", "FISH", "GARLIC", "SPICES", "COLD", "SOUR", "BURNT", "ACID", "WARM",
    "MUSKY", "SWEATY", "AMMONIA/URINOUS", "DECAYED", "WOOD", "GRASS", "FLOWER", "CHEMICAL",
]  # fmt: skip

# the structures the molecules' file lacks, by PubChem CID: isobutyl acetate, geranylacetone
KELLER_STRUCTURES = {8038: "CC(C)COC(C)=O", 1549778: "CC(C)=CCCC(C)=CCCC(C)=O"}


def _kept(name: str, make) -> pd.DataFrame:
    path = cache.made("rows", name + ".pkl")
    if path.exists():
        return pd.read_pickle(path)
    table = make()
    table.to_pickle(path)
    return table


def _keyed(table: pd.DataFrame, smiles: pd.Series, what: str) -> pd.DataFrame:
    """The table indexed by canonical spelling; rows RDKit cannot read are dropped and counted."""
    key = smiles.map(canonical)
    lost = int(key.isna().sum())
    table = table.loc[key.notna().to_numpy()].copy()
    table.index = pd.Index(key.dropna().to_numpy(), name="smiles")
    table.attrs["unreadable"] = lost
    table.attrs["what"] = what
    return table


def labels() -> pd.DataFrame:
    def make():
        raw = pd.read_csv(cache.fetch("gs_lf", "curated_GS_LF_merged_4983.csv"))
        t = _keyed(raw.drop(columns=["nonStereoSMILES", "descriptors"]).astype(np.int8), raw["nonStereoSMILES"], "GS-LF")
        # two spellings of one constitution: a label either has is the molecule's
        return t.groupby(level=0).max()

    return _kept("labels", make)


def keller() -> pd.DataFrame:
    """A molecule's mean ratings over the 55 people, at its stronger (`_high`) and weaker (`_low`) dilution.

    Intensity counts "I can't smell anything" as 0, as the challenge built on these data did; pleasantness,
    familiarity and the words are means over those who smelled something. All on the study's 0 to 100.
    """

    def make():
        b = pd.read_csv(cache.fetch("keller_2016", "behavior.csv"), index_col=0)
        st = pd.read_csv(cache.fetch("keller_2016", "stimuli.csv"), index_col=0)
        mol = pd.read_csv(cache.fetch("keller_2016", "molecules.csv"), index_col=0)
        b["Value"] = pd.to_numeric(b["Value"], errors="coerce")
        smelled = b[b.MeasurementValue == "CAN OR CAN'T SMELL"]
        keep = b[b.MeasurementValue.isin(list(KELLER_SCALES) + KELLER_WORDS)]
        wide = keep.pivot_table(index=["Stimulus", "Subject"], columns="MeasurementValue", values="Value", aggfunc="mean")
        wide = wide.rename(columns=KELLER_SCALES)
        # a rating by someone who smelled nothing: intensity 0, the rest not a rating
        n_asked = smelled.groupby("Stimulus").size()
        per = wide.groupby(level="Stimulus").mean()
        per["intensity"] = wide["intensity"].groupby(level="Stimulus").sum() / n_asked.reindex(per.index)
        per["detected"] = wide["intensity"].groupby(level="Stimulus").count() / n_asked.reindex(per.index)
        st = st.set_index("Stimulus")
        # two molecules are named by their CAS number in the stimuli and have no structure in the molecules' file
        by_cas = mol.dropna(subset=["CAS"]).set_index("CAS")["CID"].astype(int).to_dict()
        st["CIDs"] = st["CIDs"].astype(str).map(lambda c: int(c) if c.isdigit() else by_cas[c])
        mol = mol.assign(CID=mol["CID"].astype(int))
        for cid, smiles in KELLER_STRUCTURES.items():
            mol.loc[mol["CID"] == cid, "CanonicalSMILES"] = smiles
        per["cid"] = st["CIDs"].astype(int).reindex(per.index)
        per["dilution"] = st["Concentration"].reindex(per.index)
        rows = []
        for cid, group in per.groupby("cid"):
            group = group.sort_values("dilution")
            low, high = group.iloc[0], group.iloc[-1]
            row = {"cid": cid, "dilution_low": low["dilution"], "dilution_high": high["dilution"]}
            for col in ["intensity", "pleasantness", "familiarity", "detected"] + KELLER_WORDS:
                row[col + "_low"] = low[col]
                row[col + "_high"] = high[col]
            rows.append(row)
        t = pd.DataFrame(rows)
        # the molecules' file lists a few twice: the row with a structure first
        one = mol.sort_values("CanonicalSMILES", na_position="last").drop_duplicates("CID")
        smiles = t["cid"].map(one.set_index("CID")["CanonicalSMILES"])
        t = _keyed(t, smiles, "Keller & Vosshall 2016")
        return t.groupby(level=0).mean()

    return _kept("keller", make)


def dravnieks() -> pd.DataFrame:
    def make():
        d = pd.read_csv(cache.fetch("dravnieks_1985", "behavior_1.csv"), index_col=0)
        st = pd.read_csv(cache.fetch("dravnieks_1985", "stimuli.csv")).set_index("Stimulus")
        mol = pd.read_csv(cache.fetch("dravnieks_1985", "molecules.csv")).set_index("CID")
        st = st.loc[d.index]
        high = (st["Conc"] == "high").to_numpy()  # a molecule's stronger sample where it has two
        d, st = d[high], st[high]
        t = _keyed(d.reset_index(drop=True), st["CID"].map(mol["IsomericSMILES"]).reset_index(drop=True), "Dravnieks 1985")
        return t.groupby(level=0).mean()

    return _kept("dravnieks", make)


def thresholds() -> pd.DataFrame:
    """`log_odt_ppm`: log10 of the odour detection threshold in ppm by volume (the source gives log(1/ODT))."""

    def make():
        b = pd.read_csv(cache.fetch("abraham_2012", "behavior.csv"))
        st = pd.read_csv(cache.fetch("abraham_2012", "stimuli.csv"))
        mol = pd.read_csv(cache.fetch("abraham_2012", "molecules.csv"))
        j = b.merge(st, on="Stimulus").merge(mol, on="CID")
        t = pd.DataFrame({"log_odt_ppm": -j["Log (1/ODT)"].to_numpy(), "name": j["name"].to_numpy()})
        t = _keyed(t, j["IsomericSMILES"].reset_index(drop=True), "Abraham et al. 2012")
        return t.groupby(level=0).agg({"log_odt_ppm": "mean", "name": "first"})

    return _kept("thresholds", make)


def summary() -> str:
    """How many molecules each set holds and how they overlap: what there is to learn from."""
    sets = {"labels": labels(), "keller": keller(), "dravnieks": dravnieks(), "thresholds": thresholds()}
    lines = [f"{name}: {len(t)} molecules, {t.shape[1]} columns" for name, t in sets.items()]
    names = list(sets)
    for i, a in enumerate(names):
        for b in names[i + 1 :]:
            lines.append(f"  {a} and {b}: {len(sets[a].index.intersection(sets[b].index))} shared")
    everything = sets["labels"].index
    for t in list(sets.values())[1:]:
        everything = everything.union(t.index)
    lines.append(f"all together: {len(everything)} molecules")
    return "\n".join(lines)
