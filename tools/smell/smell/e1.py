"""E1: is a smell predicted from a structure? (docs/roadmap/SMELL.md §7)

Each model on each split, every fitted part fitted on the training rows alone:

- splits: `grouped` (five folds, near copies together: the honest one), `random` (five folds at random: only to set
  beside published numbers made that way), `small` (every molecule with no carbon or at most four heavy atoms held
  out at once: what a compound unlike a fragrance gets);
- models: the null, the clean teacher (forests on RDKit's features), the student on what the game can count (a
  network alone in two sizes, a network with trees for the few-row targets, a network taught by those trees), the
  student's formula tier;
- measures: the descriptors' AUROC (macro over those with at least five of each kind in the test rows), odourless
  and irritant AUROC, pleasantness's r, the hedonic sign's AUROC, the threshold's r and error in log units on each
  of its two scales, and the character: its cosine to the truth (both centred on the training mean) and how often
  the true description is among the nearest tenth of the test rows'.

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
VERSION = 3  # of the targets and the models: a kept prediction of another version is not read


def model_table(jobs: int) -> dict:
    return {
        "null": ("student", lambda: models.Mean()),
        "forest": ("teacher", lambda: models.Forest(jobs=jobs)),
        "student": ("student", lambda: models.Net()),
        "student_trees": ("student", lambda: models.Mixed(models.Net(), models.Trees(jobs=jobs))),
        "student_taught": ("student", lambda: models.Taught(models.Net(), models.Trees(jobs=jobs))),
        "formula_trees": ("formula", lambda: models.Mixed(models.Net(hidden=(64, 64)), models.Trees(jobs=jobs))),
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


def sums() -> list[str]:
    """A hash of the molecules in their order, of the targets, and of each split's folds."""
    import hashlib

    smiles = list(inputs.molecules())
    out = ["molecules " + hashlib.sha256("\n".join(smiles).encode()).hexdigest()[:16]]
    t = inputs.targets()
    for name in ("labels", "flags", "scalars"):
        out.append(f"{name} " + hashlib.sha256(np.nan_to_num(t[name], nan=-9.0).round(4).tobytes()).hexdigest()[:16])
    described = "\n".join(inputs.descriptions())
    out.append("descriptions " + hashlib.sha256(described.encode()).hexdigest()[:16])
    for split in SPLITS:
        out.append(f"{split} " + hashlib.sha256(split_of(split, smiles).astype(np.int64).tobytes()).hexdigest()[:16])
    return out


def _pearson(a: np.ndarray, b: np.ndarray) -> float:
    if a.size < 3 or a.std() == 0 or b.std() == 0:
        return float("nan")
    return float(np.corrcoef(a, b)[0, 1])


def _auroc(truth: np.ndarray, pred: np.ndarray, least: int = 5) -> float:
    """AUROC of a 0/1 truth (a share is rounded; exactly a half is left out); NaN with too few of either kind."""
    keep = truth != 0.5
    t, p = (truth[keep] > 0.5).astype(int), pred[keep]
    if t.sum() < least or (1 - t).sum() < least:
        return float("nan")
    return float(roc_auc_score(t, p))


def score(targets: dict, pred: dict, test: np.ndarray, train_mean: np.ndarray) -> dict:
    out = {}
    y = targets["labels"]
    rows = test & ~np.isnan(y[:, 0])
    aucs = [a for j in range(y.shape[1]) if not np.isnan(a := _auroc(y[rows, j], pred["labels"][rows, j]))]
    out["labels_auroc"] = float(np.mean(aucs)) if aucs else float("nan")
    out["labels_scored"] = len(aucs)
    for j, name in enumerate(inputs.FLAGS):
        rows = test & ~np.isnan(targets["flags"][:, j])
        out[name + "_auroc"] = _auroc(targets["flags"][rows, j], pred["flags"][rows, j])
        out[name + "_n"] = int(rows.sum())
    for j, name in enumerate(inputs.SCALARS):
        rows = test & ~np.isnan(targets["scalars"][:, j])
        t, p = targets["scalars"][rows, j], pred["scalars"][rows, j]
        out[name + "_n"] = int(rows.sum())
        if name == "hedonic":
            keep = t != 0
            out["hedonic_auroc"] = _auroc((t[keep] > 0).astype(float), p[keep])
            continue
        out[name + "_r"] = _pearson(t, p)
        out[name + "_rmse"] = float(np.sqrt(np.mean((t - p) ** 2))) if rows.any() else float("nan")
    y = targets["character"]
    rows = test & ~np.isnan(y[:, 0])
    out["character_n"] = int(rows.sum())
    if rows.sum() >= 10:
        t, p = y[rows] - train_mean, pred["character"][rows] - train_mean
        tn = t / np.maximum(np.linalg.norm(t, axis=1, keepdims=True), 1e-9)
        pn = p / np.maximum(np.linalg.norm(p, axis=1, keepdims=True), 1e-9)
        sims = pn @ tn.T  # each prediction against every test row's true description
        own = np.diag(sims)
        out["character_cos"] = float(own.mean())
        # how many other descriptions are nearer than its own, a tie counted as half
        rank = (sims > own[:, None]).sum(axis=1) + 0.5 * ((sims == own[:, None]).sum(axis=1) - 1)
        out["character_top10"] = float((rank < 0.1 * rows.sum()).mean())
    else:
        out["character_cos"] = out["character_top10"] = float("nan")
    return out


def run(names: list[str], splits: list[str], jobs: int = 4, seed: int = 0, verbose: bool = True) -> dict:
    smiles = list(inputs.molecules())
    n = len(smiles)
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
                kept = cache.made("e1", f"v{VERSION}_{name}_{split}_f{k}_s{seed}_n{n}.npz")
                if kept.exists():
                    pred = dict(np.load(kept))
                else:
                    t0 = time.time()
                    model = make().fit(x, targets, train)
                    pred = {key: np.asarray(v, dtype=np.float32) for key, v in model.predict(x[test]).items()}
                    np.savez_compressed(kept, **pred)
                    if verbose:
                        print(f"  {name} {split} fold {k}: {time.time() - t0:.1f} s", flush=True)
                full = {}
                for key, v in pred.items():
                    whole = np.full((n,) + v.shape[1:], np.nan, dtype=np.float32)
                    whole[test] = v
                    full[key] = whole
                c = targets["character"]
                train_mean = c[train & ~np.isnan(c[:, 0])].mean(axis=0)
                per_fold.append(score(targets, full, test, train_mean))
            keys = [key for key in per_fold[0] if not key.endswith(("_n", "_scored"))]
            with np.errstate(all="ignore"):
                results[f"{split}/{name}"] = {
                    "folds": per_fold,
                    "mean": {key: float(np.nanmean([p[key] for p in per_fold])) for key in keys},
                    "sd": {key: float(np.nanstd([p[key] for p in per_fold])) for key in keys},
                }
    return results


COLUMNS = [
    ("labels_auroc", "words"), ("odourless_auroc", "odourless"), ("irritant_auroc", "irritant"),
    ("pleasantness_r", "pleasant r"), ("hedonic_auroc", "hedonic"), ("log_odt_r", "odt r"),
    ("log_odt_rmse", "odt err"), ("log_odt_hsdb_rmse", "odt2 err"), ("character_cos", "char cos"),
    ("character_top10", "char top10"),
]  # fmt: skip


def table_of(results: dict) -> str:
    lines = [f"{'split/model':<22}" + "".join(f"{title:>12}" for _, title in COLUMNS)]
    for key, r in results.items():
        lines.append(f"{key:<22}" + "".join(f"{r['mean'][c]:>12.3f}" for c, _ in COLUMNS))
    return "\n".join(lines)


def record(results: dict, path: str) -> None:
    doc = {
        "format": "smell-e1/2",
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
