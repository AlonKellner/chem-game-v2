"""E0, the go or no-go: does a picture's encoder carry any signal for a smell's words? (docs/roadmap/SMELL.md §7)

Asked before any mapping is trained against it. `tools/smell/known_answers.json` holds what people are published to
match to a smell's words: a colour's region for some, round or spiky for others. For each pair the encoder scores
every picture of a grid against the words (both sides centred: the pictures on the grid's mean, the words on a
neutral prompt), and the pair's score is the chance a picture inside the expected region outscores one outside it
(an AUROC: 0.5 is nothing, 1 is the published match).

- colour: the flat swatch (V0) over a grid of OKLab;
- shape: every look with a harshness parameter, over a grid of its harshness and fineness at several colours.

**The rule, decided before it was run.** An encoder passes **colour** where the pairs' mean AUROC is at least 0.65
and no more than 1 in 100 dealings of the pairs' words to other pairs' regions does as well (every way they can be
dealt apart, or 2,000 at random). It passes **shape on a look** where the mean is at least 0.65 and every pair is on
its published side of 0.5 (five pairs: 1 chance in 32). Colour is the go or no-go for training a mapping against
the encoder; shape says which looks' harshness it can read.
"""

from __future__ import annotations

import itertools
import json
from pathlib import Path

import numpy as np
from sklearn.metrics import roc_auc_score

from . import cache, looks

FILE = Path(__file__).resolve().parent.parent / "known_answers.json"
PASS_AUROC, PASS_P = 0.65, 0.01


def known() -> dict:
    return json.loads(FILE.read_text(encoding="utf-8"))


def _linear(lab: np.ndarray) -> np.ndarray:
    l_ = (lab[:, 0] + 0.3963377774 * lab[:, 1] + 0.2158037573 * lab[:, 2]) ** 3
    m_ = (lab[:, 0] - 0.1055613458 * lab[:, 1] - 0.0638541728 * lab[:, 2]) ** 3
    s_ = (lab[:, 0] - 0.0894841775 * lab[:, 1] - 1.2914855480 * lab[:, 2]) ** 3
    return np.stack([
        4.0767416621 * l_ - 3.3077115913 * m_ + 0.2309699292 * s_,
        -1.2684380046 * l_ + 2.6097574011 * m_ - 0.3413193965 * s_,
        -0.0041960863 * l_ - 0.7034186147 * m_ + 1.7076147010 * s_,
    ], axis=1)  # fmt: skip


def lab_of(c: np.ndarray) -> np.ndarray:
    """The colour parameters as the OKLab colour that is shown: viz/common.glsl's colour_lab, its chroma drawn in
    until the screen can show it (oklab_to_srgb's eight halvings)."""
    lab = np.stack([0.30 + 0.65 * c[:, 0], (c[:, 1] - 0.5) * 0.5, (c[:, 2] - 0.5) * 0.5], axis=1).astype(np.float64)

    def shown(k):
        lin = _linear(np.column_stack([lab[:, 0], lab[:, 1] * k, lab[:, 2] * k]))
        return (lin >= -0.0005).all(axis=1) & (lin <= 1.0005).all(axis=1)

    lo, hi = np.zeros(len(lab)), np.ones(len(lab))
    for _ in range(8):
        mid = 0.5 * (lo + hi)
        ok = shown(mid)
        lo, hi = np.where(ok, mid, lo), np.where(ok, hi, mid)
    k = np.where(shown(np.ones(len(lab))), 1.0, lo)
    return np.column_stack([lab[:, 0], lab[:, 1] * k, lab[:, 2] * k])


def inside(region: dict, lab: np.ndarray | None = None, harshness: np.ndarray | None = None) -> np.ndarray:
    """Which grid points lie in a region."""
    if "harshness_min" in region:
        return harshness >= region["harshness_min"]
    if "harshness_max" in region:
        return harshness <= region["harshness_max"]
    chroma = np.hypot(lab[:, 1], lab[:, 2])
    hue = np.degrees(np.arctan2(lab[:, 2], lab[:, 1])) % 360.0
    ok = np.ones(len(lab), dtype=bool)
    if "hue" in region:
        lo, hi = region["hue"]
        ok &= (hue >= lo) & (hue <= hi) if lo <= hi else (hue >= lo) | (hue <= hi)
    ok &= chroma >= region.get("chroma_min", 0.0)
    ok &= chroma <= region.get("chroma_max", 9.0)
    ok &= lab[:, 0] >= region.get("lightness_min", 0.0)
    ok &= lab[:, 0] <= region.get("lightness_max", 9.0)
    return ok


def colour_grid() -> np.ndarray:
    steps = np.linspace(0.0, 1.0, 9)
    return np.array(list(itertools.product(np.linspace(0.0, 1.0, 6), steps, steps)), dtype=np.float32)


def shape_grid(look_id: str) -> tuple[np.ndarray, np.ndarray]:
    """A look's parameter points and each one's harshness: harshness by fineness at four plain colours."""
    ch = looks.channels(look_id)
    points, harsh = [], []
    for colour in ((0.9, 0.5, 0.5), (0.15, 0.5, 0.5), (0.7, 0.75, 0.6), (0.7, 0.3, 0.4)):
        for hv in np.linspace(0.0, 1.0, 9):
            for fv in np.linspace(0.1, 0.9, 4):
                p = np.full(len(ch), 0.5, dtype=np.float32)
                for i, (name, sense) in enumerate(ch):
                    if name in ("lightness", "green_red", "blue_yellow"):
                        p[i] = colour[("lightness", "green_red", "blue_yellow").index(name)]
                    elif name == "harshness":
                        p[i] = hv if sense > 0 else 1.0 - hv
                    elif name == "fineness":
                        p[i] = fv if sense > 0 else 1.0 - fv
                points.append(p)
                harsh.append(hv)
    return np.array(points), np.array(harsh)


def _frames(look_id: str, points: np.ndarray, size: int, phases=(0.0,)) -> np.ndarray:
    """Each point's frames, kept in the cache by what was asked."""
    import hashlib

    from . import render

    text = looks.source(look_id) + points.tobytes().hex() + str((size, phases))
    kept = cache.made("frames", f"{look_id}_{hashlib.sha256(text.encode()).hexdigest()[:16]}.npy")
    if kept.exists():
        return np.load(kept)
    r = render.Renderer(look_id, (size, size))
    out = np.stack([np.stack([r.frame(p, phase=ph) for ph in phases]) for p in points])
    np.save(kept, out)
    return out


def _auroc(scores: np.ndarray, region: np.ndarray) -> float:
    if region.sum() < 3 or (~region).sum() < 3:
        return float("nan")
    return float(roc_auc_score(region, scores))


def _family(sims: np.ndarray, regions: list[np.ndarray], rounds: int = 2000, seed: int = 0) -> dict:
    """sims[pair, picture]; regions[pair] the pictures expected. The pairs' mean AUROC and how the dealings do."""
    n = len(regions)
    table = np.array([[_auroc(sims[i], regions[j]) for j in range(n)] for i in range(n)])
    own = np.diag(table)
    # the words dealt to other regions: only dealings that give no pair a region equal to its own
    same = np.array([[np.array_equal(regions[i], regions[j]) for j in range(n)] for i in range(n)])
    rng = np.random.default_rng(seed)
    perms = list(itertools.permutations(range(n))) if n <= 7 else [tuple(rng.permutation(n)) for _ in range(rounds * 4)]
    null = [float(np.mean([table[i, p[i]] for i in range(n)])) for p in perms if not any(same[i, p[i]] for i in range(n))]
    null = np.array(null[:rounds] if n > 7 else null)
    mean = float(np.nanmean(own))
    p = float((1 + (null >= mean).sum()) / (1 + len(null)))
    return {
        "auroc": round(mean, 3), "each": [round(float(v), 3) for v in own], "null_mean": round(float(null.mean()), 3),
        "dealings": len(null), "p": round(p, 4), "passes": bool(mean >= PASS_AUROC and p <= PASS_P),
    }  # fmt: skip


def run(encoder_name: str = "siglip2", device: str = "cpu") -> dict:
    from .encoders import Encoder

    k = known()
    enc = Encoder(encoder_name, device)
    neutral = enc.prompts([k["neutral"]], k["templates"])[0]
    out: dict = {"encoder": encoder_name, "pass_rule": {"auroc": PASS_AUROC, "p": PASS_P}}

    def sims_of(words: list[str], pictures: np.ndarray) -> np.ndarray:
        t = enc.prompts(words, k["templates"]) - neutral
        v = pictures - pictures.mean(axis=0)
        t /= np.linalg.norm(t, axis=1, keepdims=True)
        v /= np.linalg.norm(v, axis=1, keepdims=True)
        return t @ v.T

    # colour, on the swatch
    grid = colour_grid()
    pictures = enc.clips(_frames("V0", grid, enc.size))
    lab = lab_of(grid)
    pairs = k["colour"]
    regions = [inside(k["regions"][p["expect"]], lab=lab) for p in pairs]
    out["colour"] = _family(sims_of([p["words"] for p in pairs], pictures), regions)
    out["colour"]["pairs"] = [f"{p['words']} -> {p['expect']}" for p in pairs]

    # shape, on each look that has a harshness
    pairs = k["shape"]
    out["shape"] = {"pairs": [f"{p['words']} -> {p['expect']}" for p in pairs], "looks": {}}
    for entry in looks.looks():
        if "harshness" not in [c for c, _ in looks.channels(entry["id"])]:
            continue
        points, harsh = shape_grid(entry["id"])
        pictures = enc.clips(_frames(entry["id"], points, enc.size, phases=(0.0, 1.3)))
        sims = sims_of([p["words"] for p in pairs], pictures)
        # one question a look: does a spiky word prefer its harsh pictures and a round word its mild ones?
        keep = (harsh >= 0.65) | (harsh <= 0.35)
        each = []
        for i, pair in enumerate(pairs):
            a = float(roc_auc_score(harsh[keep] >= 0.65, sims[i][keep]))
            each.append(a if pair["expect"] == "spiky" else 1.0 - a)
        mean = float(np.mean(each))
        out["shape"]["looks"][entry["id"]] = {
            "auroc": round(mean, 3), "each": [round(v, 3) for v in each],
            "passes": bool(mean >= PASS_AUROC and min(each) > 0.5),
        }  # fmt: skip
    out["shape"]["passes"] = [look_id for look_id, v in out["shape"]["looks"].items() if v["passes"]]
    out["go"] = bool(out["colour"]["passes"])
    return out


def table_of(report: dict) -> str:
    c = report["colour"]
    lines = [
        f"E0 by {report['encoder']}: colour AUROC {c['auroc']:.3f} (dealt apart {c['null_mean']:.3f}, p {c['p']}): "
        + ("passes" if c["passes"] else "fails")
    ]
    for name, v in zip(c["pairs"], c["each"]):
        lines.append(f"    {name:<40} {v:.3f}")
    lines.append("  shape (a spiky word prefers the harsh pictures, a round word the mild), by look: " + ", ".join(report["shape"]["pairs"]))
    for look_id, v in report["shape"]["looks"].items():
        lines.append(f"    {look_id}  {v['auroc']:.3f}  each {v['each']}  " + ("passes" if v["passes"] else "fails"))
    lines.append("  " + ("GO: mappings may be trained against it" if report["go"] else "NO-GO for colour"))
    return "\n".join(lines)
