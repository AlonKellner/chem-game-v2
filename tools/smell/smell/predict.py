"""A model's reading of any molecule, never one it was fitted on.

A molecule of the rows is read by the model of the grouped fold that held it out (E1's kept predictions); a molecule
of no set by a model fitted on every row.
"""

from __future__ import annotations

import hashlib

import numpy as np

from . import cache, e1, inputs
from .features import Shape, features_of
from .graph import canonical, graph_of


def held_out(model: str = "student", seed: int = 0) -> dict[str, np.ndarray]:
    """Every molecule of the rows as read by the fold that never saw it (the grouped split's folds, from E1)."""
    smiles = list(inputs.molecules())
    n = len(smiles)
    f = e1.split_of("grouped", smiles, seed)
    out: dict[str, np.ndarray] = {}
    for k in sorted(set(f.tolist())):
        kept = cache.made("e1", f"v{e1.VERSION}_{model}_grouped_f{k}_s{seed}_n{n}.npz")
        if not kept.exists():
            raise FileNotFoundError(f"E1 has not kept {model}'s fold {k}: make smell-e1 MODELS={model} SPLITS=grouped")
        for key, v in np.load(kept).items():
            if key not in out:
                out[key] = np.full((n,) + v.shape[1:], np.nan, dtype=np.float32)
            out[key][f == k] = v
    return out


def outside(smiles: list[str], model: str = "student", jobs: int = 4) -> dict[str, np.ndarray]:
    """Molecules of no set, read by the model fitted on every row. Kept by what was asked."""
    smiles = [canonical(s) for s in smiles]
    tag = hashlib.sha256("\n".join(smiles).encode()).hexdigest()[:12]
    kept = cache.made("outside", f"v{e1.VERSION}_{model}_{tag}_n{len(inputs.molecules())}.npz")
    if kept.exists():
        return dict(np.load(kept))
    feature, make = e1.model_table(jobs)[model]
    if feature != "student":
        raise ValueError("only the student's features are counted for a molecule outside the rows")
    x = inputs.student()
    fitted = make().fit(x, inputs.targets(), np.ones(x.shape[0], dtype=bool))
    pred = fitted.predict(np.stack([features_of(graph_of(s), Shape()) for s in smiles]))
    pred = {k: np.asarray(v, dtype=np.float32) for k, v in pred.items()}
    np.savez_compressed(kept, **pred)
    return pred


def of(smiles: list[str], model: str = "student") -> dict[str, np.ndarray]:
    """Each molecule's reading, by `held_out` where the rows hold it and `outside` where they do not."""
    smiles = [canonical(s) for s in smiles]
    where = {s: i for i, s in enumerate(inputs.molecules())}
    inside = held_out(model)
    new = sorted({s for s in smiles if s not in where})
    extra = outside(new, model) if new else {}
    at = {s: i for i, s in enumerate(new)}
    return {
        key: np.stack([inside[key][where[s]] if s in where else extra[key][at[s]] for s in smiles])
        for key in inside
    }
