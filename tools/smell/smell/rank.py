"""The mappings and looks ranked by cross-validation (docs/roadmap/SMELL.md §7: E2 to E5, E7, E9).

Five folds over molecules, grouped so near copies share a fold (E1's split). In each, every fitted part (the
components, the words' decoder, the mapping) is fitted on the other four folds' smells, as the rows say them; the
fold's own smells are then mapped twice, **as the rows say them** (what the mapping can do) and **as the student
reads them from the structure alone** (what a compound never seen gets), and their pictures scored. A mapping is
trained against one encoder and scored by another (`TRAINED_ON`, `SCORED_BY`), through each look's surrogate (the
funnel's first step; `rendered` scores frames truly rendered).

The measures, each with its zero said (M0r and M0s give them measured):

- `words` (E2): a smell's picture against every held-out smell's prompt: the share of the others' prompts its own
  beats (0.5: nothing). `labels`: each descriptor's AUROC, pictures of smells that have it above those that do not.
- `near` (E3): the rank correlation, over pairs of smells, of how unlike their descriptors are (Jaccard) with how
  unlike their pictures are (0: nothing).
- `apart` (E4): the chance that two smells with no descriptor in common look less alike than two that share most
  (0.5: nothing). `dims`: the share of the look's parameters in use (the participation ratio over P).
- `between` (E5): a half-and-half mixture's parameters, how far from the middle of its parts' as a share of their
  distance (0: straight between). `steady`: how far the structure's reading moves the picture from the rows', as a
  share of the distance between two smells (0: not at all; 1: as far as another smell).
- `people_colour`, `people_shape` (E7): the published matches (`known_answers.json`), measured and not imposed: the
  chance that a smell whose words a pair names is shown nearer the pair's colour (the middle of its region, in
  OKLab) than a smell without them (0.5: no nearer), and the AUROC of the look's harshness, smells with spiky words
  above smells with round ones. (Nearness and not "inside the region": a smell has some four words and its colour
  is all of theirs, so even the table's own colours for a smell's true words put few lemon smells inside yellow:
  0.55 by that count, with 1 the most.)
- (Stage 607, the user: the whole picture, its shape too) `words_shape`: `words` again with the colour taken out of
  the question: every held-out smell's picture given one plain colour (E0's four, the mean), so only its shape
  tells it from the others (0.5: the shape says nothing of the words; a look with no shape has 0.5).
  `words_colour`: the same with every shape parameter at its middle, the colour alone. `shape_spread`: the spread
  of the shape parameters over the smells (0.29 is even use of the range; near 0, one shape for every smell).
"""

from __future__ import annotations

import json

import numpy as np
from scipy.stats import rankdata, spearmanr
from sklearn.metrics import roc_auc_score

from . import cache, e0, looks, mappings, priors, space, surrogate, tables

VERSION = 3
# (Stage 607) trained against CLIP ViT-H/14 on still pictures, scored by SigLIP 2 (Stage 602: SigLIP 2, then LAION's CLIP ViT-B/32)
TRAINED_ON, SCORED_BY = "clip_h14", "siglip2"
N = 2048
# the measures the ranking reads, and which way is better
RANKED = {"words_read": 1, "labels_read": 1, "near_read": 1, "apart_read": 1, "between": -1, "steady": -1, "people_colour_read": 1, "people_shape_read": 1,
          "words_shape_read": 1}  # fmt: skip


def use(on: str | None = None, by: str | None = None) -> None:
    """(Stage 607) The encoder the mappings are trained against and the one they are scored by."""
    global TRAINED_ON, SCORED_BY
    TRAINED_ON, SCORED_BY = on or TRAINED_ON, by or SCORED_BY
    if TRAINED_ON == SCORED_BY:
        raise SystemExit("a mapping is scored by another encoder than the one it was trained against")


def _unit(a):
    return a / np.maximum(np.linalg.norm(a, axis=1, keepdims=True), 1e-9)


class _Kept:
    """An encoder by name alone: what the cache holds of it, nothing computed."""

    def __init__(self, name):
        from .encoders import SIZE

        self.name, self.size = name, SIZE[name]

    def clips(self, *_):
        raise FileNotFoundError(f"{self.name}'s table or prompts are not in the cache: make smell-tables")

    prompts = clips


def _auroc(pos: np.ndarray, neg: np.ndarray) -> float:
    if len(pos) < 5 or len(neg) < 5:
        return float("nan")
    return float(roc_auc_score(np.r_[np.ones(len(pos)), np.zeros(len(neg))], np.r_[pos, neg]))


PLAIN = ((0.9, 0.5, 0.5), (0.15, 0.5, 0.5), (0.7, 0.75, 0.6), (0.7, 0.3, 0.4))  # E0's four plain colours


def _words(picture: np.ndarray, t: np.ndarray) -> float:
    """The share of the other smells' prompts a smell's own beats at its picture, the mean."""
    sim = _unit(picture) @ _unit(t).T
    own = np.diag(sim)
    return float(((sim < own[:, None]).sum(axis=1) / (len(sim) - 1)).mean())


def plain(look_id: str, params: np.ndarray, colour: tuple) -> np.ndarray:
    """The parameters with every colour replaced by one plain colour (a second colour takes its opposite, so a look
    of two colours still shows its shape)."""
    out = np.array(params, dtype=np.float32, copy=True)
    for i, (name, _) in enumerate(looks.channels(look_id)):
        if name in tables.COLOUR:
            v = colour[("lightness", "green_red", "blue_yellow").index(name.removesuffix("_2"))]
            out[:, i] = 1.0 - v if name.endswith("_2") else v
    return out


def shape_words(look_id: str, params: np.ndarray, t: np.ndarray, see) -> dict:
    """`words` by the shape alone and by the colour alone (`see`: parameters to the scoring encoder's vectors)."""
    is_colour = tables.colour_of(look_id)
    if is_colour.all():
        return {"words_shape": 0.5, "words_colour": _words(see(params), t), "shape_spread": 0.0}
    each = []
    for colour in PLAIN:
        v = see(plain(look_id, params, colour))
        each.append(_words(v - v.mean(axis=0), t))
    middle = np.array(params, dtype=np.float32, copy=True)
    middle[:, ~is_colour] = 0.5
    return {"words_shape": float(np.mean(each)), "words_colour": _words(see(middle), t),
            "shape_spread": float(params[:, ~is_colour].std(axis=0).mean())}  # fmt: skip


def core(s: space.Space, held: np.ndarray, picture: np.ndarray, t: np.ndarray, label_t: np.ndarray, seed: int = 0) -> dict:
    """What any pictures can be asked, whatever drew them (`picture`: the held-out smells' vectors by the scoring
    encoder, centred; `t`: their prompts', centred; `label_t`: the descriptors'): words, labels, near, apart."""
    rng = np.random.default_rng(seed)
    out: dict[str, float] = {}
    img = _unit(picture)
    out["words"] = _words(picture, t)
    # each descriptor
    lab = s.labels[held]
    known = np.isfinite(lab).all(axis=1)
    score = img[known] @ _unit(label_t).T
    each = [_auroc(score[lab[known][:, j] > 0.5, j], score[lab[known][:, j] < 0.5, j]) for j in range(lab.shape[1]) if (lab[known][:, j] > 0.5).sum() >= 15]
    out["labels"] = float(np.nanmean(each))
    # pairs of smells with descriptors
    at = np.flatnonzero(known)
    i, j = at[rng.integers(0, len(at), 20000)], at[rng.integers(0, len(at), 20000)]
    keep = i != j
    i, j = i[keep], j[keep]
    both = (lab[i] * lab[j]).sum(axis=1)
    either = np.maximum(lab[i], lab[j]).sum(axis=1)
    unlike = 1.0 - both / np.maximum(either, 1.0)
    far = 1.0 - (img[i] * img[j]).sum(axis=1)
    out["near"] = float(spearmanr(unlike, far).statistic)
    out["apart"] = _auroc(far[unlike >= 0.999], far[unlike <= 0.5])
    return out


def measures(s: space.Space, held: np.ndarray, look_id: str, params: np.ndarray, picture: np.ndarray, t: np.ndarray,
             label_t: np.ndarray, seed: int = 0, see=None) -> dict:  # fmt: skip
    """One fold's measures of one set of pictures (`picture`: the held-out smells' vectors by the scoring encoder,
    centred; `t`: their prompts', centred; `label_t`: the descriptors'; `see`: parameters to such vectors, for the
    measures that ask the shape and the colour apart)."""
    out = core(s, held, picture, t, label_t, seed)
    if see is not None:
        out.update(shape_words(look_id, params, t, see))
    # the parameters in use
    eig = np.clip(np.linalg.eigvalsh(np.cov(params.T)), 0.0, None)
    out["dims"] = float(eig.sum() ** 2 / max((eig**2).sum(), 1e-12) / params.shape[1])
    # the published matches
    canon = priors.from_look(look_id, params)
    k = e0.known()
    has = [s.texts[h] for h in held]

    def carriers(words: str) -> np.ndarray:
        """The smells whose description holds one of the words (within a word too: "caramel" in caramellic)."""
        ws = [w.strip() for w in words.split(",")]
        return np.array([any(w in said for w in ws) for said in has])

    lab_colour = looks.colour_lab(canon[:, :3])
    grid = e0.lab_of(e0.colour_grid())
    each = []
    for pair in k["colour"]:
        c = carriers(pair["words"])
        if c.sum() >= 10:
            middle = grid[e0.inside(k["regions"][pair["expect"]], lab=grid)].mean(axis=0)  # the region's own colour
            near = -np.linalg.norm(lab_colour - middle, axis=1)
            each.append(_auroc(near[c], near[~c]))
    out["people_colour"] = float(np.mean(each)) if each else float("nan")
    harsh = canon[:, priors.CHANNELS.index("harshness")]
    if np.isfinite(harsh).all():
        spiky = np.any([carriers(p["words"]) for p in k["shape"] if p["expect"] == "spiky"], axis=0)
        round_ = np.any([carriers(p["words"]) for p in k["shape"] if p["expect"] == "round"], axis=0)
        out["people_shape"] = _auroc(harsh[spiky & ~round_], harsh[round_ & ~spiky])
    else:
        out["people_shape"] = 0.5  # a look with no harshness shows none
    return out


def fold_of(s: space.Space, look_id: str, mapping: str, fold: int, seed: int = 0, tag: str = "") -> dict:
    """One fold of one mapping on one look: the held-out smells' parameters both ways and their measures."""
    kept = cache.made("rank", f"v{VERSION}_{TRAINED_ON}_{SCORED_BY}_{look_id}_{mapping}_f{fold}_s{seed}_n{len(s)}{tag}{space.asked_tag()}.json")
    if kept.exists():
        return json.loads(kept.read_text(encoding="utf-8"))
    train, held = np.flatnonzero(s.fold != fold), np.flatnonzero(s.fold == fold)
    red = mappings.Reduce().fit(s.q[train])
    x, x_read = red(s.q), red(np.nan_to_num(s.q_read))
    on, by = _Kept(TRAINED_ON), _Kept(SCORED_BY)
    t_on = space.prompts_of(on, s.asked)
    t_on = t_on - t_on[train].mean(axis=0)
    sur_on, sur_by = surrogate.fit(look_id, TRAINED_ON, N), surrogate.fit(look_id, SCORED_BY, N)
    at, z = tables.table(on, look_id, N)
    tr = mappings.Train(look_id, x[train], s.irritant[train], [s.texts[i] for i in train], t_on[train], sur_on,
                        (at, surrogate.centred(z, sur_on.centre)), seed)  # fmt: skip
    m = mappings.make(mapping).fit(tr)
    p_rows = np.clip(m.params(x[held], s.irritant[held]), 0.0, 1.0)
    p_read = np.clip(m.params(x_read[held], s.irritant[held]), 0.0, 1.0)
    t_by = space.prompts_of(by, s.asked)
    centre = t_by[train].mean(axis=0)
    label_t = space.prompts(by, s.label_names) - centre
    out = {"n": int(len(held)), "surrogate": {TRAINED_ON: sur_on.fidelity, SCORED_BY: sur_by.fidelity}}
    if "harshness" in [c for c, _ in looks.channels(look_id)]:
        out["surrogate_shape"] = {e: surrogate.shape_fidelity(look_id, e, N) for e in (TRAINED_ON, SCORED_BY)}
    for tag, p in (("", p_rows), ("_read", p_read)):
        for name, v in measures(s, held, look_id, p, sur_by(p), t_by[held] - centre, label_t, seed, see=sur_by).items():
            out[name + tag] = v
    # E5: a mixture between its parts, and the reading's steadiness
    rng = np.random.default_rng(seed)
    i, j = rng.integers(0, len(held), 2000), rng.integers(0, len(held), 2000)
    keep = i != j
    i, j = i[keep], j[keep]
    g = 0.5 * (s.irritant[held][i] + s.irritant[held][j])
    mixed = np.clip(m.params(0.5 * (x[held][i] + x[held][j]), g), 0.0, 1.0)
    span = np.linalg.norm(p_rows[i] - p_rows[j], axis=1)
    out["between"] = float(np.median(np.linalg.norm(mixed - 0.5 * (p_rows[i] + p_rows[j]), axis=1) / np.maximum(span, 1e-6)))
    out["steady"] = float(np.linalg.norm(p_read - p_rows, axis=1).mean() / max(span.mean(), 1e-9))
    out["params_rows"] = np.round(p_rows, 4).tolist()
    out["params_read"] = np.round(p_read, 4).tolist()
    kept.write_text(json.dumps(out), encoding="utf-8")
    return out


def rendered(look_id: str, mapping: str, enc, seed: int = 0, each: int = 400, said=print) -> dict:
    """The funnel's second step: one combination's held-out smells (`each` a fold, drawn by the seed) truly
    rendered and embedded by the scoring encoder; each measure by the surrogate and by the frames, on the same
    smells. `enc` is the scoring encoder, loaded."""
    s = space.load()
    by = _Kept(SCORED_BY)
    sur_by = surrogate.fit(look_id, SCORED_BY, N)
    t_by = space.prompts_of(by, s.asked)
    rows = []
    for fold in sorted(set(s.fold.tolist())):
        kept = fold_of(s, look_id, mapping, fold, seed)
        train, held = np.flatnonzero(s.fold != fold), np.flatnonzero(s.fold == fold)
        pick = np.sort(np.random.default_rng(seed + fold).choice(len(held), min(each, len(held)), replace=False))
        p = np.array(kept["params_read"], dtype=np.float32)[pick]
        def frames(q):
            q = np.asarray(q, dtype=np.float32)
            z = np.concatenate([e0.embedded(enc, look_id, q[i : i + tables.CHUNK], tables.PHASES) for i in range(0, len(q), tables.CHUNK)])
            return surrogate.centred(z, sur_by.centre)

        centre = t_by[train].mean(axis=0)
        label_t = space.prompts(by, s.label_names) - centre
        a = measures(s, held[pick], look_id, p, sur_by(p), t_by[held[pick]] - centre, label_t, seed, see=sur_by)
        b = measures(s, held[pick], look_id, p, frames(p), t_by[held[pick]] - centre, label_t, seed, see=frames)
        rows.append({name: [a[name], b[name]] for name in ("words", "labels", "near", "apart", "words_shape", "words_colour")})
        said(f"{look_id} {mapping} fold {fold}: " + ", ".join(f"{k} {u:.3f} -> {v:.3f}" for k, (u, v) in rows[-1].items()))
    return {name: [round(float(np.mean([r[name][i] for r in rows])), 4) for i in (0, 1)] for name in rows[0]}


def run(only_looks=None, only_mappings=None, folds=None, said=print, kind: str = "S3", common: bool = False) -> dict:
    s = space.load(kind=kind, common=common)
    tag = "" if (kind, common) == ("S3", False) else f"_{kind}{'c' if common else ''}"
    report = {"format": "smell-leaderboard/3", "trained_on": TRAINED_ON, "scored_by": SCORED_BY, "space": kind, "smells": len(s), "asked": space.ASKED, "rows": []}
    for entry in looks.looks():
        if only_looks and entry["id"] not in only_looks:
            continue
        for mapping in mappings.IDS:
            if only_mappings and mapping not in only_mappings:
                continue
            each = [fold_of(s, entry["id"], mapping, f, tag=tag) for f in (folds or sorted(set(s.fold.tolist())))]
            row = {"look": entry["id"], "mapping": mapping, "P": looks.width(entry["id"]), "folds": len(each), "surrogate": each[0]["surrogate"], "by_fold": {}}
            if "surrogate_shape" in each[0]:
                row["surrogate_shape"] = each[0]["surrogate_shape"]
            for name in each[0]:
                if isinstance(each[0][name], float):
                    v = np.array([e[name] for e in each])
                    row[name] = [round(float(np.nanmean(v)), 4), round(float(np.nanstd(v)), 4)]
                    row["by_fold"][name] = [round(float(x), 4) for x in v]
            report["rows"].append(row)
            said(line_of(row))
    rank(report)
    return report


def alike(p: np.ndarray, q: np.ndarray, cols: np.ndarray) -> float:
    """The mean over the named parameters of the correlation, across smells, of two sets of parameters."""
    each = [np.corrcoef(p[:, i], q[:, i])[0, 1] if p[:, i].std() > 1e-6 and q[:, i].std() > 1e-6 else 0.0 for i in np.flatnonzero(cols)]
    return float(np.mean(each)) if each else float("nan")


def agreement(a: str, b: str, only_looks=None, only_mappings=None, said=print) -> dict:
    """(Stage 607) Do two encoders lead a mapping to the same picture? Each mapping is trained twice, against `a`
    and against `b`, on the same folds; for the smells held out, the correlation across smells of the two runs'
    parameters, the colour's and the shape's apart (the mean over the folds). A shape an encoder chose by chance
    is not the one another encoder chooses: M0s (the prompts dealt to other smells) says what chance gives."""
    s = space.load()
    kept = (TRAINED_ON, SCORED_BY)
    out = {"format": "smell-agreement/1", "encoders": [a, b], "smells": len(s), "rows": []}
    try:
        for entry in looks.looks():
            if only_looks and entry["id"] not in only_looks:
                continue
            is_colour = tables.colour_of(entry["id"])
            for mapping in only_mappings or ["M0s", "M3", "M3n", "M4"]:
                each = {"colour": [], "shape": []}
                for fold in sorted(set(s.fold.tolist())):
                    use(a, b)
                    p = np.array(fold_of(s, entry["id"], mapping, fold)["params_read"])
                    use(b, a)
                    q = np.array(fold_of(s, entry["id"], mapping, fold)["params_read"])
                    each["colour"].append(alike(p, q, is_colour))
                    each["shape"].append(alike(p, q, ~is_colour))
                row = {"look": entry["id"], "mapping": mapping, "colour": round(float(np.mean(each["colour"])), 3),
                       "shape": round(float(np.nanmean(each["shape"])), 3) if (~is_colour).any() else None}  # fmt: skip
                out["rows"].append(row)
                said(f"{row['look']} {row['mapping']:<4} the two encoders' pictures alike: colour {row['colour']:.3f}, shape {row['shape'] if row['shape'] is not None else '  -  '}")
    finally:
        use(*kept)
    return out


def _ranks(rows: list[dict], value) -> np.ndarray:
    """Each row's mean rank over the ranked measures (1 the best), by `value(row, name)`."""
    total = np.zeros(len(rows))
    for name, sense in RANKED.items():
        v = np.array([value(r, name) for r in rows], dtype=float)
        total += rankdata(np.where(np.isfinite(v), -sense * v, np.inf), method="average")
    return total / len(RANKED)


def rank(report: dict) -> None:
    """Each row's mean rank over the ranked measures, the rows sorted by it; and, where the folds are kept, the
    spread of that mean rank from fold to fold (each fold ranked by itself): what an order's difference is worth."""
    rows = report["rows"]
    for r, m in zip(rows, _ranks(rows, lambda r, name: r[name][0] if name in r else np.nan)):
        r["mean_rank"] = round(float(m), 2)
    if rows and all("by_fold" in r for r in rows):
        k = min(len(r["by_fold"][next(iter(RANKED))]) for r in rows)
        per = np.array([_ranks(rows, lambda r, name, f=f: r["by_fold"][name][f]) for f in range(k)])
        for r, sd in zip(rows, per.std(axis=0)):
            r["mean_rank_sd"] = round(float(sd), 2)
    rows.sort(key=lambda r: r["mean_rank"])


def line_of(row: dict) -> str:
    def v(name):
        return f"{row[name][0]:.3f}" if name in row else "  -  "

    return (f"{row['look']} {row['mapping']:<4} words {v('words')}/{v('words_read')}  labels {v('labels')}/{v('labels_read')}  "
            f"near {v('near')}/{v('near_read')}  apart {v('apart')}/{v('apart_read')}  dims {v('dims_read')}  between {v('between')}  "
            f"steady {v('steady')}  colour {v('people_colour')}/{v('people_colour_read')}  shape {v('people_shape')}/{v('people_shape_read')}  "
            f"by shape {v('words_shape')}/{v('words_shape_read')}  by colour {v('words_colour_read')}  spread {v('shape_spread_read')}")  # fmt: skip
