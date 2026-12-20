"""Every molecule of the rows as inputs and targets, made once and kept.

Inputs: the student's features (features.py), a formula's alone, and the teacher's (RDKit's descriptors and circular
fingerprint counts, which the game does not compute).

Targets, each over `molecules()` with NaN where a molecule has none:

- `labels` (n x 138, 0/1): GS-LF's descriptors;
- `flags` (n x 2, 0..1): odourless, irritant;
- `scalars` (n x 4): pleasantness (Keller's mean over its two dilutions, scaled to [-1, 1]), log_odt (Abraham's,
  log10 ppm), log_odt_hsdb (the hazard data's, which run higher: a scale of its own), hedonic (the sign hazard
  data's words give);
- `character` (n x 384): the sentence embedding of how the molecule's odour is described (S3, SMELL.md §4).
"""

from __future__ import annotations

import re

import numpy as np
import pandas as pd
from rdkit.Chem import Descriptors, rdFingerprintGenerator

from . import cache, datasets, pubchem
from .features import COUNTS, Shape, features_of
from .graph import graph_of, mol_of

# what a formula alone gives: the atoms by element, the hydrogens, the charges, the mass
FORMULA = [c for c in COUNTS if c.startswith("n_")] + ["heavy", "plus", "minus", "mass", "log_heavy"]
FLAGS = ["odourless", "irritant"]
SCALARS = ["pleasantness", "log_odt", "log_odt_hsdb", "hedonic"]
KINDS = {"labels": "bce", "flags": "bce", "scalars": "mse", "character": "mse"}


def molecules() -> pd.Index:
    """Every molecule any set holds, in one fixed order."""
    idx = datasets.labels().index
    for t in (datasets.keller(), datasets.dravnieks(), datasets.thresholds(), pubchem.odour_rows(), pubchem.threshold_rows()):
        idx = idx.union(t.index)
    return pd.Index(sorted(idx), name="smiles")


def _kept(name: str, make) -> np.ndarray:
    path = cache.made("inputs", name + ".npy")
    if path.exists():
        return np.load(path)
    x = make()
    np.save(path, x)
    return x


def student(shape: Shape = Shape()) -> np.ndarray:
    def make():
        return np.stack([features_of(graph_of(s), shape) for s in molecules()])

    return _kept(f"student_r{shape.radius}_b{shape.buckets}_n{len(molecules())}", make)


def formula() -> np.ndarray:
    cols = [COUNTS.index(c) for c in FORMULA]
    return student()[:, cols]


def teacher() -> np.ndarray:
    """RDKit's descriptors (clipped, a missing one 0) beside Morgan counts (radius 2, 2048)."""

    def make():
        gen = rdFingerprintGenerator.GetMorganGenerator(radius=2, fpSize=2048)
        rows = []
        for s in molecules():
            m = mol_of(s)
            d = np.array(list(Descriptors.CalcMolDescriptors(m).values()), dtype=np.float64)
            d = np.nan_to_num(np.clip(d, -1e6, 1e6), nan=0.0, posinf=1e6, neginf=-1e6)
            rows.append(np.concatenate([d, gen.GetCountFingerprintAsNumPy(m).astype(np.float64)]))
        return np.stack(rows).astype(np.float32)

    return _kept(f"teacher_n{len(molecules())}", make)


_NOTE = re.compile(r"\[[^\]]*\]|/[^/]*/|\([^)]*\)")
_FILLER = re.compile(r"\b(?:odou?rs?|smell(?:s|ing)?|characteristic|distinctive|typical|has|having|with)\b", re.I)
# how strong and how pleasant are channels of their own (SMELL.md §3): the character is what the smell is like
_STRENGTH = re.compile(
    r"\b(?:very|extremely|slight(?:ly)?|faint(?:ly)?|mild(?:ly)?|strong(?:ly)?|weak(?:ly)?|powerful|intense(?:ly)?|"
    r"practically|almost|nearly|essentially|somewhat|rather|quite|highly|moderate(?:ly)?|distinct|detectable|"
    r"perceptible|noticeable|pronounced)\b", re.I)  # fmt: skip
_VALENCE = re.compile(
    r"\b(?:not\s+)?(?:(?:un)?pleasant(?:ly)?|(?:dis)?agreeable|offensive|objectionable|obnoxious|repulsive|repellent)\b",
    re.I)  # fmt: skip


def clean(text: str) -> str:
    """A hazard statement as what the smell is like: its notes in brackets, the word "odor" itself, and the words
    for how strong and how pleasant taken out."""
    text = _VALENCE.sub(" ", _STRENGTH.sub(" ", _FILLER.sub(" ", _NOTE.sub(" ", text))))
    text = re.sub(r"\s+", " ", text)
    while True:  # a separator left with nothing after it
        cut = re.sub(r"\s*[;,.]\s*(?=[;,.])", "", text)
        if cut == text:
            break
        text = cut
    return text.strip(" ;,.-").lower()


def descriptions() -> pd.Series:
    """How each molecule's odour is described in words; "" where it is not, or where it has none."""
    idx = molecules()
    lab = datasets.labels().reindex(idx)
    words = lab.columns[lab.columns != "odorless"]
    haz = pubchem.odour_rows().reindex(idx)
    out = []
    for i, s in enumerate(idx):
        parts = []
        row = lab.iloc[i]
        if not np.isnan(row.iloc[0]):
            parts.append(", ".join(w for w in words if row[w] == 1))
        t = haz["text"].iloc[i]
        if isinstance(t, str) and t:
            parts.append(clean(t))
        out.append("; ".join(p for p in parts if p))
    return pd.Series(out, index=idx)


def character() -> np.ndarray:
    """Each description's sentence embedding (384 wide, unit length); NaN rows where there is no description."""

    def make():
        from sentence_transformers import SentenceTransformer

        texts = descriptions()
        has = (texts != "").to_numpy()
        model = SentenceTransformer(str(cache.path_of("minilm", "config.json").parent), device="cpu")
        emb = model.encode(texts[has].tolist(), normalize_embeddings=True, batch_size=128, show_progress_bar=False)
        out = np.full((len(texts), emb.shape[1]), np.nan, dtype=np.float32)
        out[has] = emb
        return out

    return _kept(f"character_minilm_v2_n{len(molecules())}", make)


def targets() -> dict[str, np.ndarray]:
    idx = molecules()
    lab = datasets.labels().reindex(idx)
    haz = pubchem.odour_rows().reindex(idx)
    # odourless: hazard data's share of statements that say so; else GS-LF's "odorless" label
    odourless = haz["odourless"].where(haz["odourless"].notna(), lab["odorless"]).to_numpy(dtype=np.float32)
    flags = np.stack([odourless, haz["irritant"].to_numpy(dtype=np.float32)], axis=1)
    k = datasets.keller().reindex(idx)
    pleasant = ((k["pleasantness_high"] + k["pleasantness_low"]) / 2.0 - 50.0) / 50.0
    scalars = np.stack(
        [
            pleasant.to_numpy(dtype=np.float32),
            datasets.thresholds().reindex(idx)["log_odt_ppm"].to_numpy(dtype=np.float32),
            pubchem.threshold_rows().reindex(idx)["log_odt_ppm"].to_numpy(dtype=np.float32),
            haz["hedonic"].to_numpy(dtype=np.float32),
        ],
        axis=1,
    )
    return {"labels": lab.to_numpy(dtype=np.float32), "flags": flags, "scalars": scalars, "character": character()}
