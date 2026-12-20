"""A compound with no smell row takes its relatives' smell, altered as relatives' smells differ (Stage 639).

The user, 2026-12-20, of a compound like one that smells whose own smell nobody has written down: "a noisy alteration
of the similar molecule, sharing some of the parameters, but different on others, so the resemblence is obvious, but
they are not the same. Learn the ways in which similar molecules vary in smells from the data".

What is learned, from rows that have both a structure and a smell:

- **likeness**: how much of two molecules' atoms' surroundings they share (`features`' hashed neighbourhoods, counted;
  the shared count over the larger: 1 the same surroundings, 0 none in common), which the tables layer can count of a
  `chemdata::Molecule` too;
- **the shift**: what a difference of structure (the compound's features less its relatives') says of the difference
  of smell (its point less its relatives'), a ridge;
- **the spread**: what is left, direction by direction of the smell space, at each degree of likeness: how far a
  compound's smell really lies from what its relatives and its structure say. Near relatives differ a little and in
  some directions more than others; far ones differ in all.

A compound with no row is then given: its nearest relatives' points weighted by likeness, plus the shift, plus **an
alteration drawn from the spread at its likeness, direction by direction, by dice seeded with the compound's own
structure**: the same compound has the same smell on every machine at every run, two relatives of one row differ
from each other, and the directions relatives share stay shared. Under a likeness where relatives say no more than
the average smell (`floor`), nothing is a relative.

**How much of the spread is given is a design value** (`STRENGTH`, a half). The rows' own spread is what two
people's words for two relatives differ by, and part of that is the two people: even molecules three quarters alike
and more lie 0.7 of a stranger's distance apart by their descriptions. Given in full, a relative's smell is as far from its
relative as true ones are written, and the resemblance the user asks for ("obvious") is lost; given by half, it is
plainly its relative's and plainly not the same. `score` says both.

The dice are integer arithmetic (a 64-bit mix and a sum of twelve), so the tables layer draws the same numbers.

`score`: rows held out and given this (F1: nearer the row's true smell than another's; F2: as far from its relative
as true relatives are, not a copy and not a stranger; F3: the same every time).
"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np

from . import features

K = 5  # how many relatives a compound's smell is made from
POWER = 4.0  # a relative's weight is its likeness to this power: the nearest by far the most
EDGES = (0.0, 0.3, 0.45, 0.6, 0.75, 0.9, 1.0001)  # the degrees of likeness a spread is learned at
STRENGTH = 0.5  # how much of the learned spread an alteration is given (the module's text)
HASHED = len(features.COUNTS)  # where the hashed neighbourhoods begin in a row of features
_MASK = (1 << 64) - 1


def likeness(a: np.ndarray, b: np.ndarray | None = None, chunk: int = 256) -> np.ndarray:
    """How alike two molecules are (n, m), of their features: the neighbourhoods they share (each bucket's lesser
    count, summed) over the neighbourhoods either has (each bucket's greater)."""
    from scipy.spatial.distance import cdist

    b = a if b is None else b
    ha, hb = a[:, HASHED:].astype(np.float32), b[:, HASHED:].astype(np.float32)
    sa, sb = ha.sum(axis=1), hb.sum(axis=1)
    out = np.zeros((len(ha), len(hb)), dtype=np.float32)
    for at in range(0, len(ha), chunk):
        away = cdist(ha[at : at + chunk], hb, metric="cityblock")
        both = sa[at : at + chunk, None] + sb[None, :]
        out[at : at + chunk] = (both - away) / np.maximum(both + away, 1e-9)
    return out


def key_of(smiles: str) -> int:
    """A compound's own number, of its structure's spelling: what its dice are seeded with."""
    return features.fnv(list(smiles.encode("utf-8")))


def dice(key: int, n: int) -> np.ndarray:
    """`n` numbers of about unit spread about 0 from a 64-bit key, the same in any language: a 64-bit mix
    (splitmix64) stepped 12 times a number, each step's top 24 bits a share of 1, the twelve summed less 6 (a sum
    of twelve even shares has unit spread and is near enough a bell)."""
    out = np.zeros(n)
    state = key & _MASK
    for i in range(n):
        total = 0
        for _ in range(12):
            state = (state + 0x9E3779B97F4A7C15) & _MASK
            z = state
            z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & _MASK
            z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & _MASK
            z ^= z >> 31
            total += z >> 40
        out[i] = total / float(1 << 24) - 6.0
    return out


@dataclass
class Relatives:
    f: np.ndarray  # (n, d) the known rows' features
    x: np.ndarray  # (n, k) their smell points (the reduced space: each direction of unit spread over the rows)
    coef: np.ndarray  # (d, k) the shift: a difference of features to a difference of point
    scale: np.ndarray  # (d,) each feature's spread, the shift's units
    spread: np.ndarray  # (bins, k) what is left, by likeness and direction
    told: np.ndarray  # (bins,) the share of a smell's variance its relatives and its structure tell, by likeness
    floor: float  # the likeness under which relatives tell nothing
    k: int = K

    def spread_at(self, top: np.ndarray) -> np.ndarray:
        """The spread at a likeness (n, k): between the bins' middles by a straight line, so no step."""
        mid = 0.5 * (np.array(EDGES[:-1]) + np.minimum(np.array(EDGES[1:]), 1.0))
        return np.stack([np.interp(top, mid, self.spread[:, j]) for j in range(self.spread.shape[1])], axis=1)


def _nearest(like: np.ndarray, k: int) -> tuple[np.ndarray, np.ndarray]:
    idx = np.argsort(-like, axis=1)[:, :k]
    return idx, np.take_along_axis(like, idx, axis=1)


def _base(f: np.ndarray, x: np.ndarray, idx: np.ndarray, like: np.ndarray) -> tuple[np.ndarray, np.ndarray]:
    w = np.maximum(like, 1e-6) ** POWER
    w = w / w.sum(axis=1, keepdims=True)
    return np.einsum("nk,nkd->nd", w, x[idx]), np.einsum("nk,nkd->nd", w, f[idx])


def fit(f: np.ndarray, x: np.ndarray, k: int = K, alpha: float | None = None) -> Relatives:
    """Learned on rows with a structure (`f`) and a smell (`x`): each row in turn as if it had no smell, its
    relatives among the others."""
    from sklearn.linear_model import RidgeCV

    like = likeness(f)
    np.fill_diagonal(like, -1.0)
    idx, top = _nearest(like, k)
    base, fbase = _base(f, x, idx, top)
    scale = f.std(axis=0) + 1e-6
    df = (f - fbase) / scale
    ridge = RidgeCV(alphas=np.logspace(0, 5, 16) if alpha is None else [alpha], fit_intercept=False).fit(df, x - base)
    left = x - base - df @ ridge.coef_.T
    bins = np.clip(np.searchsorted(EDGES, top[:, 0], side="right") - 1, 0, len(EDGES) - 2)
    whole = np.sqrt((left**2).mean(axis=0))
    spread = np.stack([np.sqrt((left[bins == b] ** 2).mean(axis=0)) if (bins == b).sum() >= 20 else whole for b in range(len(EDGES) - 1)])
    var = x.var(axis=0).sum()
    told = np.array([1.0 - (left[bins == b] ** 2).sum(axis=1).mean() / var if (bins == b).sum() >= 20 else np.nan for b in range(len(EDGES) - 1)])
    under = [EDGES[b + 1] for b in range(len(EDGES) - 1) if np.isfinite(told[b]) and told[b] <= 0.0]
    return Relatives(f=f, x=x, coef=ridge.coef_.T.astype(np.float64), scale=scale, spread=spread, told=told, floor=float(max(under)) if under else 0.0, k=k)


def altered(model: Relatives, f: np.ndarray, keys: list[int], strength: float = STRENGTH, shift: bool = True, like: np.ndarray | None = None,
            named: list[list[int]] | None = None) -> dict:  # fmt: skip
    """Compounds with no row (`f`: their features; `keys`: each one's own number) given a smell from the known
    rows. `named`: each one's relatives said by a person (rows of the model), not found by likeness. `x`: the
    point; `base`, `moved` (with the shift), `top` (the nearest relative's likeness), `idx`, `like`, and `is_relative`
    (its likeness over the floor). `strength` 0: no alteration; `shift` False: the relatives' mean alone."""
    like = likeness(f, model.f) if like is None else like
    if named is not None:
        idx = np.array([(rel + rel[-1:] * model.k)[: model.k] for rel in named])
        near = np.take_along_axis(like, idx, axis=1)
        for i, rel in enumerate(named):
            near[i, len(rel) :] = 0.0
    else:
        idx, near = _nearest(like, model.k)
    base, fbase = _base(model.f, model.x, idx, near)
    top = near.max(axis=1)
    moved = base + (((f - fbase) / model.scale) @ model.coef if shift else 0.0)
    noise = np.stack([dice(key, model.x.shape[1]) for key in keys])
    return {"x": moved + strength * model.spread_at(top) * noise, "base": base, "moved": moved, "top": top, "idx": idx, "like": near,
            "is_relative": top >= model.floor}  # fmt: skip


def _nearer(guess: np.ndarray, truth: np.ndarray) -> float:
    """F1's measure: over rows, the share of the other rows' true smells a guess is nearer its own row's than."""
    from scipy.spatial.distance import cdist

    d = cdist(guess, truth)
    own = np.diag(d)
    return float(((d > own[:, None]).sum(axis=1) / (len(d) - 1)).mean())


def score(model: Relatives, f: np.ndarray, x: np.ndarray, keys: list[int], read: np.ndarray | None = None, seed: int = 0,
          strength: float = STRENGTH) -> dict:  # fmt: skip
    """Rows held out of `model` (their features, their true points, their numbers) given a relative's smell.

    F1 `nearer`: the share of other held-out smells a guess is nearer its own row's true smell than (a half: no
    better than any smell), for the nearest relative's own smell, the relatives' mean, with the shift, and altered
    (what is given); `read`: the same for another way from the structure (Stage 593's student), where given; by
    likeness too. F2 `apart`: how far the given smell is from the nearest relative's, over how far the true one
    is, at each likeness (the medians' ratio: 1 as true relatives differ, 0 a copy; `ratio_in_full`: with the whole
    learned spread, not `strength` of it), and both against two rows taken at random (`stranger`); `directions`: over the smell space's directions, how the given spread goes with
    the true one. F3 `again`: the same asked twice is the same to the bit; `two_differ`: two compounds of the same
    relatives are not given one smell."""
    like = likeness(f, model.f)
    got = altered(model, f, keys, strength=strength, like=like)
    full = altered(model, f, keys, strength=1.0, like=like)
    plain = altered(model, f, keys, strength=0.0, shift=False, like=like)
    first = model.x[got["idx"][:, 0]]
    rng = np.random.default_rng(seed)
    out = {"rows": len(f), "known": len(model.f), "floor": round(model.floor, 3), "strength": strength,
           "told_by_likeness": {f"{EDGES[b]:.2f}": (None if not np.isfinite(t) else round(float(t), 3)) for b, t in enumerate(model.told)}}  # fmt: skip
    out["nearer"] = {"a random row": round(_nearer(x[rng.permutation(len(x))], x), 3), "the nearest relative": round(_nearer(first, x), 3),
                     "the relatives": round(_nearer(plain["base"], x), 3), "with the shift": round(_nearer(got["moved"], x), 3),
                     "altered": round(_nearer(got["x"], x), 3), "altered in full": round(_nearer(full["x"], x), 3)}  # fmt: skip
    if read is not None:
        out["nearer"]["the student"] = round(_nearer(read, x), 3)
    bins = np.clip(np.searchsorted(EDGES, got["top"], side="right") - 1, 0, len(EDGES) - 2)
    true_far, given_far = np.linalg.norm(x - first, axis=1), np.linalg.norm(got["x"] - first, axis=1)
    stranger = float(np.median(np.linalg.norm(x - x[rng.permutation(len(x))], axis=1)))
    out["apart"] = {"stranger": round(stranger, 3)}
    for b in range(len(EDGES) - 1):
        at = bins == b
        if at.sum() >= 15:
            out["apart"][f"{EDGES[b]:.2f}"] = {"rows": int(at.sum()), "true": round(float(np.median(true_far[at])), 3), "given": round(float(np.median(given_far[at])), 3),
                                               "ratio": round(float(np.median(given_far[at]) / max(np.median(true_far[at]), 1e-9)), 3),
                                               "nearer_altered": round(_nearer(got["x"][at], x[at]), 3) if at.sum() >= 30 else None}  # fmt: skip
    out["apart"]["ratio"] = round(float(np.median(given_far) / max(np.median(true_far), 1e-9)), 3)
    out["apart"]["ratio_in_full"] = round(float(np.median(np.linalg.norm(full["x"] - first, axis=1)) / max(np.median(true_far), 1e-9)), 3)
    out["apart"]["ratio_of_a_copy"] = round(float(np.median(np.linalg.norm(plain["base"] - first, axis=1)) / max(np.median(true_far), 1e-9)), 3)
    true_dir, given_dir = np.sqrt(((x - first) ** 2).mean(axis=0)), np.sqrt(((full["x"] - first) ** 2).mean(axis=0))
    out["directions"] = round(float(np.corrcoef(true_dir, given_dir)[0, 1]), 3)
    out["again"] = bool(np.array_equal(altered(model, f[:20], keys[:20], strength=strength, like=like[:20])["x"], got["x"][:20]))
    twin = altered(model, f[:20], [k + 1 for k in keys[:20]], strength=strength, like=like[:20])["x"]
    out["two_differ"] = bool((np.linalg.norm(twin - got["x"][:20], axis=1) > 1e-6).all())
    out["relatives_share"] = round(float(got["is_relative"].mean()), 3)
    return out


def of_space(s, fold: int = 0, seed: int = 0) -> tuple[Relatives, dict, object]:
    """The relatives' rule learned on a smell space's rows outside a fold and scored on the fold's (`s`: a
    `space.Space`). The model, its score, and the reducer its points are of."""
    from . import inputs, mappings

    every = inputs.student()
    at = {smi: i for i, smi in enumerate(inputs.molecules())}
    f = every[[at[smi] for smi in s.smiles]].astype(np.float32)
    train, held = np.flatnonzero(s.fold != fold), np.flatnonzero(s.fold == fold)
    reduce = mappings.Reduce().fit(s.q[train])
    model = fit(f[train], reduce(s.q[train]))
    got = score(model, f[held], reduce(s.q[held]), [key_of(s.smiles[i]) for i in held], read=reduce(np.nan_to_num(s.q_read[held])), seed=seed)
    return model, got, reduce
