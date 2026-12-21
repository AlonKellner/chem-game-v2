"""Each look's parameters, measured before any mapping is trained (docs/roadmap/SMELL.md §5).

For each look, over random parameter points and along each parameter's own axis:

- **seen by the encoder**: the share of the pictures' embedding variance each parameter explains by itself (the
  between-bin variance of the embedding over the parameter's six bins, less what six bins of noise would show);
- **told apart**: how far apart two random points' pictures lie (the mean cosine distance), the swatch's beside it:
  what a look adds to colour alone;
- **redundancy**: how alike two parameters' effects are (the cosine of their directions in the embedding, from a
  linear fit): near 1, the encoder cannot tell which of the two moved;
- **even steps**: along each axis in eight equal steps (the others held, at four points), the change a step makes, to the encoder (cosine distance) and
  to the eye's stand-in (the mean OKLab difference of the two frames, blurred): the largest step over the smallest.
  An axis whose steps are far from even is re-scaled before a mapping uses it.

The eye's stand-in is plain colour difference, with no learned weights; a learned perceptual distance (DreamSim) is
T-SMELL-3's, for E3.
"""

from __future__ import annotations

import numpy as np

from . import cache, e0, looks

BINS = 6
BASES = 4


def _embedded(enc, look_id: str, points: np.ndarray, phases=(0.0, 1.3)) -> np.ndarray:
    return e0.embedded(enc, look_id, points, phases)


def oklab_of(f: np.ndarray) -> np.ndarray:
    """sRGB in 0 to 1 (..., 3) as OKLab."""
    f = np.asarray(f, dtype=np.float64)
    lin = np.where(f <= 0.04045, f / 12.92, ((f + 0.055) / 1.055) ** 2.4)
    l_ = np.cbrt(0.4122214708 * lin[..., 0] + 0.5363325363 * lin[..., 1] + 0.0514459929 * lin[..., 2])
    m_ = np.cbrt(0.2119034982 * lin[..., 0] + 0.6806995451 * lin[..., 1] + 0.1073969566 * lin[..., 2])
    s_ = np.cbrt(0.0883024619 * lin[..., 0] + 0.2817188376 * lin[..., 1] + 0.6299787005 * lin[..., 2])
    return np.stack([
        0.2104542553 * l_ + 0.7936177850 * m_ - 0.0040720468 * s_,
        1.9779984951 * l_ - 2.4285922050 * m_ + 0.4505937099 * s_,
        0.0259040371 * l_ + 0.7827717662 * m_ - 0.8086757660 * s_,
    ], axis=-1)  # fmt: skip


def _oklab(frames: np.ndarray) -> np.ndarray:
    """sRGB bytes as OKLab, after a 4x4 box blur (what the eye pools)."""
    f = frames.astype(np.float64) / 255.0
    h, w = f.shape[-3] // 4 * 4, f.shape[-2] // 4 * 4
    return oklab_of(f[..., :h, :w, :].reshape(f.shape[:-3] + (h // 4, 4, w // 4, 4, 3)).mean(axis=(-4, -2)))


def measure(look_id: str, enc, n: int = 256, seed: int = 0) -> dict:
    p = looks.width(look_id)
    names = [entry[0] for entry in looks.look(look_id)["params"]]
    rng = np.random.default_rng(seed)
    points = rng.uniform(0.0, 1.0, (n, p)).astype(np.float32)
    z = _embedded(enc, look_id, points)
    zc = z - z.mean(axis=0)
    total = (zc**2).sum() / n
    floor = (BINS - 1) / (n - 1)
    seen = []
    for i in range(p):
        bins = np.minimum((points[:, i] * BINS).astype(int), BINS - 1)
        between = sum((bins == b).sum() * (zc[bins == b].mean(axis=0) ** 2).sum() for b in range(BINS) if (bins == b).any()) / n
        seen.append(max(0.0, float(between / total - floor)))
    # two random pictures' distance
    apart = float(1.0 - (z @ z.T)[np.triu_indices(n, 1)].mean())
    # each parameter's direction in the embedding
    design = np.column_stack([points - 0.5, np.ones(n)])
    beta = np.linalg.lstsq(design, zc, rcond=None)[0][:p]
    unit = beta / np.maximum(np.linalg.norm(beta, axis=1, keepdims=True), 1e-12)
    alike = np.abs(unit @ unit.T)
    worst = max(((float(alike[i, j]), names[i], names[j]) for i in range(p) for j in range(i)), default=(0.0, "", ""))
    # along each axis, the others held: at their middle, and at three points of their own (at the middle alone a
    # look of two colours shows one grey, and its bands are not seen at all)
    steps = np.linspace(0.0, 1.0, 9)
    bases = np.vstack([np.full((1, p), 0.5), np.random.default_rng(seed + 1).uniform(0.15, 0.85, (BASES - 1, p))])
    even = []
    for i in range(p):
        d_enc, d_eye = np.zeros(len(steps) - 1), np.zeros(len(steps) - 1)
        for base in bases:
            walk = np.tile(base.astype(np.float32), (len(steps), 1))
            walk[:, i] = steps
            zw = _embedded(enc, look_id, walk)
            d_enc += (1.0 - (zw[1:] * zw[:-1]).sum(axis=1)) / BASES
            lab = _oklab(e0._frames(look_id, walk, enc.size, phases=(0.0, 1.3)))
            d_eye += np.sqrt(((lab[1:] - lab[:-1]) ** 2).sum(axis=-1)).mean(axis=(1, 2, 3)) / BASES
        even.append({
            "encoder_length": round(float(d_enc.sum()), 4),
            "encoder_uneven": round(float(d_enc.max() / max(d_enc.min(), 1e-9)), 1),
            "eye_length": round(float(d_eye.sum()), 4),
            "eye_uneven": round(float(d_eye.max() / max(d_eye.min(), 1e-9)), 1),
            "eye_steps": [round(float(v), 4) for v in d_eye],
        })  # fmt: skip
    return {
        "params": names, "seen": [round(v, 3) for v in seen], "seen_together": round(float(sum(seen)), 3),
        "apart": round(apart, 4), "most_alike": [round(worst[0], 2), worst[1], worst[2]], "even": even,
    }  # fmt: skip


def run(encoder_name: str = "siglip2", only: list[str] | None = None, n: int = 256) -> dict:
    from .encoders import Encoder

    enc = Encoder(encoder_name)
    out = {"format": "smell-axes/2", "encoder": encoder_name, "points": n, "looks": {}}
    for entry in looks.looks():
        if only and entry["id"] not in only:
            continue
        out["looks"][entry["id"]] = measure(entry["id"], enc, n)
        print(row_of(entry["id"], out["looks"][entry["id"]]), flush=True)
    return out


def row_of(look_id: str, m: dict) -> str:
    seen = ", ".join(f"{name} {v:.2f}" for name, v in zip(m["params"], m["seen"]))
    eye = ", ".join(f"{e['eye_length']:.2f}" for e in m["even"])
    return (
        f"{look_id}: apart {m['apart']:.3f}; seen {seen} (together {m['seen_together']:.2f}); "
        f"most alike {m['most_alike'][1]}~{m['most_alike'][2]} {m['most_alike'][0]:.2f}; the eye's length by axis {eye}"
    )
