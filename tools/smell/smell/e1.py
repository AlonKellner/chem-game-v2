"""E1: is a smell predicted from a structure? (docs/roadmap/SMELL.md §7)

Each model on each split, every fitted part fitted on the training rows alone:

- splits: `grouped` (five folds, near copies together: the honest one), `random` (five folds at random: only to set
  beside published numbers made that way), `small` (every molecule with no carbon or at most four heavy atoms held
  out at once: what a compound unlike a fragrance gets);
- models: the null, the clean teacher (forests), a network on the teacher's features, the student (a network on what
  the game can count), the student's formula tier;
- measures: the descriptors' AUROC (macro over those with at least five of each kind in the test rows),
  pleasantness's r and error, the threshold's r and error in log units.

A fold's predictions are kept under the cache, so a run takes up where it stopped.
"""

from __future__ import annotations

import json
import time

import numpy as np
from sklearn.metrics import roc_auc_score

from . import cache, folds, inputs, models
from .features import Shape

SPLITS = ("grouped", "random", "small")


def model_table(jobs: int) -> dict:
    return {
        "null": ("student", lambda: models.Mean()),
        "forest": ("teacher", lambda: models.Forest(jobs=jobs)),
        "net_teacher": ("teacher", lambda: models.Net(hidden=(512, 256))),
        "student": ("student", lambda: models.Net()),
        "student_small": ("student", lambda: models.Net(hidden=(128,))),
        "formula": ("formula", lambda: models.Net(hidden=(64, 64))),
    }


def split_of(name: str, smiles: list[str], seed: int = 0) -> np.ndarray:
    """Each row's fold (0..k-1); for `small`, 0 the held-out rows and -1 the training rows."""
    path = cache.made("folds", f"{name}_n{len(smiles)}_s{seed}.npy")
    if path.exists():
        return np.load(path)
    if name == "grouped":
        f = folds.grouped(folds.clusters(smiles), seed=seed)
    elif name == "random":
        f = folds.random(len(smiles), seed=seed)
    elif name == "small":
        f = np.where(folds.small_or_inorganic(smiles), 0, -1)
    else:
        raise ValueError(name)
    np.save(path, f)
    return f


def _pearson(a: np.ndarray, b: np.ndarray) -> float:
    if a.size < 3 or a.std() == 0 or b.std() == 0:
        return float("nan")
    return float(np.corrcoef(a, b)[0, 1])


def score(targets: dict, pred: dict, test: np.ndarray, least: int = 5) -> dict:
    out = {}
    y = targets["labels"]
    rows = test & ~np.isnan(y[:, 0])
    aucs = []
    for j in range(y.shape[1]):
        t = y[rows, j]
        pos = int(t.sum())
        if pos >= least and rows.sum() - pos >= least:
            aucs.append(roc_auc_score(t, pred["labels"][rows, j]))
    out["labels_auroc"] = float(np.mean(aucs)) if aucs else float("nan")
    out["labels_scored"] = len(aucs)
    out["labels_n"] = int(rows.sum())
    for k in models.SCALARS:
        rows = test & ~np.isnan(targets[k])
        t, p = targets[k][rows], np.asarray(pred[k])[rows]
        out[k + "_r"] = _pearson(t, p)
        out[k + "_rmse"] = float(np.sqrt(np.mean((t - p) ** 2))) if rows.any() else float("nan")
        out[k + "_n"] = int(rows.sum())
    return out


def run(names: list[str], splits: list[str], jobs: int = 4, seed: int = 0, verbose: bool = True) -> dict:
    smiles = list(inputs.molecules())
    targets = inputs.targets()
    xs = {"student": inputs.student(Shape()), "teacher": None, "formula": inputs.formula()}
    table = model_table(jobs)
    results: dict = {}
    for split in splits:
        f = split_of(split, smiles, seed)
        fold_ids = [0] if split == "small" else sorted(set(f.tolist()))
        for name in names:
            feature, make = table[name]
            if xs[feature] is None:
                xs[feature] = inputs.teacher()
            x = xs[feature]
            per_fold = []
            for k in fold_ids:
                test = f == k
                train = ~test
                kept = cache.made("e1", f"{name}_{split}_f{k}_s{seed}_n{len(smiles)}.npz")
                if kept.exists():
                    pred = dict(np.load(kept))
                else:
                    t0 = time.time()
                    model = make().fit(x, targets, train)
                    pred = {key: np.asarray(v) for key, v in model.predict(x[test]).items()}
                    np.savez_compressed(kept, **pred)
                    if verbose:
                        print(f"  {name} {split} fold {k}: {time.time() - t0:.1f} s", flush=True)
                full = {}
                for key, v in pred.items():
                    whole = np.full((len(smiles),) + v.shape[1:], np.nan, dtype=np.float32)
                    whole[test] = v
                    full[key] = whole
                per_fold.append(score(targets, full, test))
            keys = [key for key in per_fold[0] if not key.endswith(("_n", "_scored"))]
            results[f"{split}/{name}"] = {
                "folds": per_fold,
                "mean": {key: float(np.nanmean([p[key] for p in per_fold])) for key in keys},
                "sd": {key: float(np.nanstd([p[key] for p in per_fold])) for key in keys},
            }
    return results


def table_of(results: dict) -> str:
    cols = ["labels_auroc", "pleasantness_r", "pleasantness_rmse", "log_odt_r", "log_odt_rmse"]
    lines = [f"{'split/model':<24}" + "".join(f"{c:>20}" for c in cols)]
    for key, r in results.items():
        cells = "".join(f"{r['mean'][c]:>12.3f} ±{r['sd'][c]:<6.3f}" for c in cols)
        lines.append(f"{key:<24}{cells}")
    return "\n".join(lines)


def record(results: dict, path: str) -> None:
    doc = {
        "format": "smell-e1/1",
        "about": "E1 (docs/roadmap/SMELL.md §7): each model's hold-out, by split. tools/smell/smell/e1.py",
        "results": {
            key: {"mean": {k: round(v, 4) for k, v in r["mean"].items()}, "sd": {k: round(v, 4) for k, v in r["sd"].items()},
                  "n": {k: [p[k] for p in r["folds"]] for k in r["folds"][0] if k.endswith(("_n", "_scored"))}}
            for key, r in results.items()
        },
    }  # fmt: skip
    with open(path, "w", encoding="utf-8") as f:
        json.dump(doc, f, indent="\t")
        f.write("\n")
