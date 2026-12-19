"""Every molecule of the rows as inputs, made once and kept: the student's features (features.py), a formula's
alone, and the teacher's (RDKit's descriptors and circular fingerprint counts, which the game does not compute).
"""

from __future__ import annotations

import numpy as np
import pandas as pd
from rdkit.Chem import Descriptors, rdFingerprintGenerator

from . import cache, datasets
from .features import COUNTS, Shape, features_of
from .graph import graph_of, mol_of

# what a formula alone gives: the atoms by element, the hydrogens, the charges, the mass
FORMULA = [c for c in COUNTS if c.startswith("n_")] + ["heavy", "plus", "minus", "mass", "log_heavy"]


def molecules() -> pd.Index:
    """Every molecule any set holds, in one fixed order."""
    idx = datasets.labels().index
    for t in (datasets.keller(), datasets.dravnieks(), datasets.thresholds()):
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


def targets() -> dict[str, np.ndarray]:
    """Each target over `molecules()`, NaN where a molecule has none.

    labels: n x 138 (0/1); pleasantness: Keller's mean over its two dilutions, scaled to [-1, 1];
    log_odt: log10 ppm.
    """
    idx = molecules()
    lab = datasets.labels().reindex(idx).to_numpy(dtype=np.float32)
    k = datasets.keller().reindex(idx)
    pleasant = ((k["pleasantness_high"] + k["pleasantness_low"]) / 2.0 - 50.0) / 50.0
    odt = datasets.thresholds().reindex(idx)["log_odt_ppm"]
    return {
        "labels": lab,
        "pleasantness": pleasant.to_numpy(dtype=np.float32),
        "log_odt": odt.to_numpy(dtype=np.float32),
    }
