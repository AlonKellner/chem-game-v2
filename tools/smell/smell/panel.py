"""The lab panel: the game's gases and a lab's classic smells, each predicted by a model that never saw it.

`tools/smell/panel.json` names them. A model is fitted on every row but the panel's, then asked about each: whether
it smells at all, whether it irritates, how pleasant, at what amount it is first smelled, and which words. What the
rows hold of each is the truth beside it (docs/roadmap/SMELL.md §4).
"""

from __future__ import annotations

import json
from pathlib import Path

import numpy as np

from . import e1, inputs, words
from .graph import canonical

FILE = Path(__file__).resolve().parent.parent / "panel.json"


def members() -> list[tuple[str, str, str]]:
    """(group, name, canonical smiles) for each."""
    doc = json.loads(FILE.read_text(encoding="utf-8"))
    return [(g, m["name"], canonical(m["smiles"])) for g in ("game", "classic") for m in doc[g]]


def run(model_name: str = "student", jobs: int = 4, seeds: int = 3) -> dict:
    """The panel's predictions (the mean of `seeds` fits) and its scores."""
    idx = inputs.molecules()
    where = {s: i for i, s in enumerate(idx)}
    panel = members()
    known = [(g, n, s) for g, n, s in panel if s in where]
    rows = np.array([where[s] for _, _, s in known])
    test = np.zeros(len(idx), dtype=bool)
    test[rows] = True
    targets = inputs.targets()
    feature, make = e1.model_table(jobs)[model_name]
    x = {"student": inputs.student, "formula": inputs.formula, "teacher": inputs.teacher}[feature]()
    preds = []
    for seed in range(seeds):
        model = make()
        for part in (model, getattr(model, "net", None), getattr(model, "trees", None)):
            if part is not None:
                part.seed = seed
        preds.append(model.fit(x, targets, ~test).predict(x[test]))
    pred = {k: np.mean([p[k] for p in preds], axis=0) for k in preds[0]}
    full = {}
    for key, v in pred.items():
        whole = np.full((len(idx),) + v.shape[1:], np.nan, dtype=np.float32)
        whole[test] = v
        full[key] = whole
    c = targets["character"]
    centre = c[~test & ~np.isnan(c[:, 0])].mean(axis=0)
    order = {int(r): i for i, r in enumerate(np.flatnonzero(test))}
    near = words.nearest(pred["character"], centre)
    texts = inputs.descriptions()
    out = []
    for g, n, s in known:
        r = where[s]
        i = order[r]
        out.append({
            "group": g, "name": n, "smiles": s,
            "said": texts.iloc[r],
            "odourless": [_num(targets["flags"][r, 0]), _num(pred["flags"][i, 0])],
            "irritant": [_num(targets["flags"][r, 1]), _num(pred["flags"][i, 1])],
            "pleasantness": [_num(targets["scalars"][r, 0]), _num(pred["scalars"][i, 0])],
            "hedonic": [_num(targets["scalars"][r, 3]), _num(pred["scalars"][i, 3])],
            "log_odt": [_num(targets["scalars"][r, 1]), _num(pred["scalars"][i, 1])],
            "log_odt_hsdb": [_num(targets["scalars"][r, 2]), _num(pred["scalars"][i, 2])],
            "words": near[i],
        })  # fmt: skip
    return {
        "model": model_name,
        "absent": [n for _, n, s in panel if s not in where],
        "scores": e1.score(targets, full, test, centre),
        "members": out,
    }


def _num(v) -> float | None:
    return None if np.isnan(v) else round(float(v), 3)


REMOVED = ("What the rows say of each molecule (\"said\") is left out of this record: for many it is a third party's label list "
           "word for word (tools/smell/TERMS.md). Each member keeps how many characters it had. Made again from the cache, on "
           "the screen: tools/smell/run.py panel.")


def recorded(report: dict) -> dict:
    """The report as it is committed: with no source's words (Stage 684; the repository is public)."""
    members = [{**{k: v for k, v in m.items() if k != "said"}, "said_characters": len(m["said"])} for m in report["members"]]
    return {"removed": REMOVED, **{k: v for k, v in report.items() if k != "members"}, "members": members}


def table_of(report: dict) -> str:
    def pair(p, width=11):
        t = "  -  " if p[0] is None else f"{p[0]:5.2f}"
        return f"{t}/{p[1]:5.2f}".rjust(width)

    lines = [f"{'the panel by ' + report['model']:<20}{'odourless':>11}{'irritant':>11}{'pleasant':>11}{'log odt':>11}  words predicted  |  said"]
    for m in report["members"]:
        odt = m["log_odt"] if m["log_odt"][0] is not None else [m["log_odt_hsdb"][0], m["log_odt_hsdb"][1]]
        lines.append(
            f"{m['name']:<20}{pair(m['odourless'])}{pair(m['irritant'])}{pair(m['pleasantness'])}{pair(odt)}"
            f"  {', '.join(m['words'])}  |  {m['said'][:70]}"
        )
    s = report["scores"]
    lines.append("scores: " + ", ".join(f"{k} {v:.3f}" for k, v in s.items() if isinstance(v, float) and not np.isnan(v)))
    if report["absent"]:
        lines.append("in no set: " + ", ".join(report["absent"]))
    return "\n".join(lines)
