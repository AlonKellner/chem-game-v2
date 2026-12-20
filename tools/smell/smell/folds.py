"""How molecules are held out (docs/roadmap/SMELL.md §7): folds grouped so that near copies share a fold.

A random split lets a homologue of a training molecule into the test fold, and a model then scores by remembering.
Here molecules are clustered by structure (Butina's clustering on circular fingerprints) and whole clusters are
dealt to folds. A random split is kept beside it, only to compare with published numbers made that way.
"""

from __future__ import annotations

import numpy as np
from rdkit import DataStructs
from rdkit.Chem import rdFingerprintGenerator
from rdkit.ML.Cluster import Butina

from .graph import mol_of

_MORGAN = rdFingerprintGenerator.GetMorganGenerator(radius=2, fpSize=2048)


def clusters(smiles: list[str], cutoff: float = 0.6) -> np.ndarray:
    """Each molecule's cluster: molecules within `cutoff` Tanimoto distance of a cluster's centre share it."""
    fps = [_MORGAN.GetFingerprint(mol_of(s)) for s in smiles]
    dists: list[float] = []
    for i in range(1, len(fps)):
        sims = DataStructs.BulkTanimotoSimilarity(fps[i], fps[:i])
        dists.extend(1.0 - x for x in sims)
    groups = Butina.ClusterData(dists, len(fps), cutoff, isDistData=True)
    out = np.empty(len(fps), dtype=np.int64)
    for k, members in enumerate(groups):
        out[list(members)] = k
    return out


def grouped(groups: np.ndarray, k: int = 5, seed: int = 0) -> np.ndarray:
    """Each row's fold, whole groups together, the folds near equal: the largest groups dealt first."""
    rng = np.random.default_rng(seed)
    ids, counts = np.unique(groups, return_counts=True)
    order = np.lexsort((rng.random(ids.size), -counts))
    size = np.zeros(k, dtype=np.int64)
    fold_of = {}
    for i in order:
        f = int(np.argmin(size))
        fold_of[ids[i]] = f
        size[f] += counts[i]
    return np.array([fold_of[g] for g in groups], dtype=np.int64)


def random(n: int, k: int = 5, seed: int = 0) -> np.ndarray:
    rng = np.random.default_rng(seed)
    out = np.arange(n) % k
    rng.shuffle(out)
    return out


def small_or_inorganic(smiles: list[str], heavy: int = 4) -> np.ndarray:
    """The molecules a fragrance set hardly holds: no carbon, or at most `heavy` atoms other than hydrogen."""
    out = np.zeros(len(smiles), dtype=bool)
    for i, s in enumerate(smiles):
        m = mol_of(s)
        symbols = [a.GetSymbol() for a in m.GetAtoms()]
        out[i] = "C" not in symbols or len(symbols) <= heavy
    return out
