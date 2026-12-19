"""Do mixtures that smell alike lie near in a smell space? (docs/roadmap/SMELL.md §4, S1-S3)

Snitz et al. 2013 had people rate how alike two odorant mixtures smell, the components of each diluted to equal
intensity: so a mixture's point is the plain mean of its components' (the mixture rule at equal weights), and the
cosine of two points is set beside the rating over the 312 pairs of different stimuli. The paper's own model, fitted
to these ratings, reaches r = 0.85; a space here is fitted to none of them.

Each space is scored with each molecule read by a model that never saw it (predict.py), which is what a compound new
to the game gets, and, for the spaces that have it, with what the rows say of the molecule where they say anything.
"""

from __future__ import annotations

import csv

import numpy as np

from . import cache, inputs, predict
from .features import Shape, features_of
from .graph import canonical, graph_of


def pairs() -> tuple[list[tuple[list[str], list[str], float]], int]:
    """(a's components, b's components, similarity 0..100) for each pair of different stimuli; and how many were the same."""
    with open(cache.path_of("snitz_2013", "molecules.csv"), newline="", encoding="utf-8") as f:
        smiles = {r["CID"]: canonical(r["IsomericSMILES"]) for r in csv.DictReader(f)}
    out, same = [], 0
    with open(cache.path_of("snitz_2013", "behavior.csv"), newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if r["StimulusA"] == r["StimulusB"]:
                same += 1
                continue
            a = [smiles[c] for c in r["StimulusA"].split(",")]
            b = [smiles[c] for c in r["StimulusB"].split(",")]
            out.append((a, b, float(r["Similarity"])))
    return out, same


def _cosines(points: dict[str, np.ndarray], ps) -> np.ndarray:
    out = []
    for a, b, _ in ps:
        va = np.mean([points[s] for s in a], axis=0)
        vb = np.mean([points[s] for s in b], axis=0)
        out.append(float(va @ vb / max(1e-12, np.linalg.norm(va) * np.linalg.norm(vb))))
    return np.array(out)


def _r(x: np.ndarray, y: np.ndarray, rounds: int = 2000, seed: int = 0) -> tuple[float, float, float]:
    rng = np.random.default_rng(seed)
    r = float(np.corrcoef(x, y)[0, 1])
    boots = []
    for _ in range(rounds):
        i = rng.integers(0, len(x), len(x))
        boots.append(np.corrcoef(x[i], y[i])[0, 1])
    lo, hi = np.percentile(boots, [2.5, 97.5])
    return r, float(lo), float(hi)


def run(model: str = "student_trees") -> dict:
    ps, same = pairs()
    rated = np.array([s for _, _, s in ps])
    mols = sorted({s for a, b, _ in ps for s in a + b})
    where = {s: i for i, s in enumerate(inputs.molecules())}
    read = predict.of(mols, model)
    t = inputs.targets()
    c = t["character"]
    centre = c[~np.isnan(c[:, 0])].mean(axis=0)
    counts = np.stack([features_of(graph_of(s), Shape()) for s in mols])
    counts = np.log1p(counts)
    spaces = {
        "structure (the student's counts)": {s: counts[i] - counts.mean(axis=0) for i, s in enumerate(mols)},
        "S2 words, predicted": {s: read["labels"][i] - np.nanmean(t["labels"], axis=0) for i, s in enumerate(mols)},
        "S3 character, predicted": {s: read["character"][i] - centre for i, s in enumerate(mols)},
    }
    # what the rows say, where they say it; a molecule they do not describe keeps its predicted point
    known_c = {s: (c[where[s]] if s in where and not np.isnan(c[where[s], 0]) else read["character"][i]) - centre
               for i, s in enumerate(mols)}  # fmt: skip
    lab = t["labels"]
    base = np.nanmean(lab, axis=0)
    known_l = {s: (lab[where[s]] if s in where and not np.isnan(lab[where[s], 0]) else read["labels"][i]) - base
               for i, s in enumerate(mols)}  # fmt: skip
    spaces["S2 words, as the rows say"] = known_l
    spaces["S3 character, as the rows say"] = known_c
    described = sum(1 for s in mols if s in where and not np.isnan(c[where[s], 0]))
    out = {
        "pairs": len(ps), "same_stimulus_pairs_left_out": same, "molecules": len(mols),
        "in_the_rows": sum(s in where for s in mols), "described": described, "model": model, "spaces": {},
    }  # fmt: skip
    single = np.array([len(a) == 1 and len(b) == 1 for a, b, _ in ps])
    out["single_pairs"] = int(single.sum())
    for name, points in spaces.items():
        cos = _cosines(points, ps)
        r, lo, hi = _r(cos, rated)
        out["spaces"][name] = {
            "r": round(r, 3), "low": round(lo, 3), "high": round(hi, 3),
            "r_singles": round(float(np.corrcoef(cos[single], rated[single])[0, 1]), 3),
            "r_mixtures": round(float(np.corrcoef(cos[~single], rated[~single])[0, 1]), 3),
        }  # fmt: skip
    try:  # S1, where OpenPOM's answers are in the cache: its embedding as fitted (these molecules are its own rows),
        # over the pairs whose every molecule it placed, the predicted spaces beside it on the same pairs
        from . import s1

        latent = s1.answers()["latent"]
        placed = ~np.isnan(latent[:, 0])
        has = {s for s in mols if s in where and placed[where[s]]}
        keep = [i for i, (a, b, _) in enumerate(ps) if set(a + b) <= has]
        sub = [ps[i] for i in keep]
        middle = latent[placed].mean(axis=0)
        s1_points = {s: latent[where[s]] - middle for s in has}
        out["s1"] = {"pairs": len(keep), "molecules_placed": len(has), "spaces": {}}
        beside = {"S1 OpenPOM's embedding, as fitted": s1_points}
        beside.update({k: v for k, v in spaces.items() if k.endswith("predicted")})
        for name, points in beside.items():
            r, lo, hi = _r(_cosines(points, sub), rated[keep])
            out["s1"]["spaces"][name] = {"r": round(r, 3), "low": round(lo, 3), "high": round(hi, 3)}
    except FileNotFoundError:
        pass
    return out


def table_of(report: dict) -> str:
    lines = [
        f"Snitz 2013: {report['pairs']} pairs of {report['molecules']} molecules ({report['in_the_rows']} in the rows, "
        f"{report['described']} described); cosine of the mixtures' points against the rated similarity"
    ]
    for name, s in report["spaces"].items():
        lines.append(
            f"  {name:<34} r {s['r']:.3f}  [{s['low']:.3f}, {s['high']:.3f}]   two single molecules "
            f"{s['r_singles']:.3f}, a mixture among them {s['r_mixtures']:.3f}"
        )
    if "s1" in report:
        lines.append(f"  over the {report['s1']['pairs']} pairs whose every molecule OpenPOM placed:")
        for name, s in report["s1"]["spaces"].items():
            lines.append(f"    {name:<34} r {s['r']:.3f}  [{s['low']:.3f}, {s['high']:.3f}]")
    return "\n".join(lines)
