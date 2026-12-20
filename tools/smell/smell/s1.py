"""S1: OpenPOM's embedding as the character's space (docs/roadmap/SMELL.md §4), the user's proposal.

`make smell-openpom` asks OpenPOM's published ensemble on a runner (DGL has no wheel for this Mac) and
`run.py s1 --take FILE` keeps its answers in the cache: for each molecule of the rows the ten models' mean of the 138
label probabilities and of the 256-wide embedding. Three things are measured of it here:

- how many molecules it can place at all (its graph needs a bond between two heavy atoms);
- how its own labels do on molecules it was not fitted on (the hazard data's "no odour");
- whether the student can predict the embedding from a structure it never saw: the game cannot run OpenPOM, so in
  play S1 would be the student's reading of it. Scored as the character is in E1 (the cosine about the training
  mean, and how often the true embedding is among the nearest tenth).

The weights were fitted on GS-LF (non-commercial labels): research only (`sources.json`, `ships` false).
"""

from __future__ import annotations

import shutil

import numpy as np
from sklearn.metrics import roc_auc_score

from . import cache, datasets, e1, inputs, models, panel


def take(path: str) -> None:
    z = np.load(path, allow_pickle=False)
    rows = list(inputs.molecules())
    if [str(s) for s in z["smiles"][: len(rows)]] != rows:
        raise SystemExit("s1 take: the file's molecules are not this machine's rows; nothing taken")
    shutil.copyfile(path, cache.made("openpom", "openpom.npz"))


def answers() -> dict[str, np.ndarray]:
    """OpenPOM's labels and embedding over `inputs.molecules()`; NaN rows where it could not read the molecule."""
    path = cache.made("openpom", "openpom.npz")
    if not path.exists():
        raise FileNotFoundError("OpenPOM's answers are not in the cache: make smell-openpom, then run.py s1 --take")
    z = np.load(path, allow_pickle=False)
    n = len(inputs.molecules())
    return {"labels": z["labels"][:n], "latent": z["latent"][:n]}


def run(jobs: int = 4) -> dict:
    a = answers()
    smiles = list(inputs.molecules())
    where = {s: i for i, s in enumerate(smiles)}
    read = ~np.isnan(a["latent"][:, 0])
    t = inputs.targets()
    out: dict = {"molecules": len(smiles), "read": int(read.sum())}
    out["panel_not_read"] = [n for _, n, s in panel.members() if s in where and not read[where[s]]]

    # its labels where it was fitted, and its "odorless" on molecules it never saw
    y = t["labels"]
    rows = read & ~np.isnan(y[:, 0])
    aucs = [roc_auc_score(y[rows, j], a["labels"][rows, j]) for j in range(y.shape[1]) if y[rows, j].sum() >= 5]
    out["labels_auroc_fitted_on"] = round(float(np.mean(aucs)), 3)
    j = list(datasets.labels().columns).index("odorless")
    flag = t["flags"][:, 0]
    outside = read & np.isnan(y[:, 0]) & ~np.isnan(flag) & (flag != 0.5)
    out["odourless_outside_gs_lf"] = {
        "molecules": int(outside.sum()),
        "auroc": round(float(roc_auc_score(flag[outside] > 0.5, a["labels"][outside, j])), 3),
    }

    # the student's reading of the embedding, on molecules held out: the embedding in the character's place
    x = inputs.student()
    f = e1.split_of("grouped", smiles)
    asked = {"labels": t["labels"], "flags": t["flags"], "scalars": t["scalars"], "character": a["latent"]}
    folds = []
    for k in sorted(set(f.tolist())):
        test = f == k
        kept = cache.made("s1", f"v{e1.VERSION}_student_latent_f{k}_n{len(smiles)}.npy")
        if kept.exists():
            pred = np.load(kept)
        else:
            pred = models.Net().fit(x, asked, ~test).predict(x[test])["character"].astype(np.float32)
            np.save(kept, pred)
        full = {
            "labels": np.zeros_like(t["labels"]), "flags": np.zeros_like(t["flags"]),
            "scalars": np.zeros_like(t["scalars"]), "character": np.full(a["latent"].shape, np.nan, dtype=np.float32),
        }  # fmt: skip
        full["character"][test] = pred
        centre = a["latent"][~test & read].mean(axis=0)
        s = e1.score(asked, full, test, centre)
        folds.append({"cos": s["character_cos"], "top10": s["character_top10"], "n": s["character_n"]})
    out["student_reads_the_embedding"] = {
        "cos": round(float(np.mean([p["cos"] for p in folds])), 3),
        "top10": round(float(np.mean([p["top10"] for p in folds])), 3),
        "folds": folds,
    }
    return out


def table_of(report: dict) -> str:
    s, o = report["student_reads_the_embedding"], report["odourless_outside_gs_lf"]
    return "\n".join([
        f"S1, OpenPOM's embedding: {report['read']} of {report['molecules']} molecules placed",
        f"  of the lab panel not placed: {', '.join(report['panel_not_read']) or 'none'}",
        f"  its labels on GS-LF, which it was fitted on: AUROC {report['labels_auroc_fitted_on']}",
        f"  its 'odorless' on {o['molecules']} molecules outside GS-LF, against the hazard data: AUROC {o['auroc']}",
        f"  the student's reading of the embedding, held out: cosine {s['cos']}, in the nearest tenth {s['top10']}",
    ])  # fmt: skip
