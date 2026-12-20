"""The mappings from a smell point to a look's parameters (docs/roadmap/SMELL.md §6).

Each is fitted on the training folds' smells and asked of the others: `fit(Train)` then `params(x, irritant)`, a
row a smell, each parameter in 0 to 1. What a mapping reads of a smell is `x`: the character's vector on the
training smells' principal components (`Reduce`), and the irritancy.

- M0r: a random smooth map, the zero no meaning reaches.
- M0s: M4 with the smells' prompts dealt to other smells, the zero of a trained mapping.
- M1: the smell space's own components laid on the parameters, no meaning.
- M2: the literature's table (`priors.py`): the smell's words, each one's source colour, harshness and fineness.
- M3: the user's two steps: a smell to its prompt's embedding (a ridge), an embedding to the parameters whose
  picture lies there (read from the render table).
- M4: end to end: a network trained so that each smell's picture, through the surrogate, is the one its prompt
  picks among a batch's (a contrast both ways).
- M5: both: M2's answer, and a learned remainder under M4's loss, kept small and with near smells kept near.
- M6 (Stage 607, the user: the training follows the whole picture, its shape too): M4, and the same contrast asked
  again of the shape alone: every picture of a batch given one colour, drawn at random, so that only the shape tells
  one smell's picture from another's. A colour is most of what an encoder's vector says of a picture, so M4's
  contrast is met by the colour and leaves the shape nearly free; M6 holds the shape to the words as well.
"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np

from . import looks, priors, tables

K = 32
IDS = ["M0r", "M0s", "M1", "M2", "M3", "M4", "M5", "M6"]


class Reduce:
    """The character's vector on the training smells' first K principal components, each to unit spread."""

    def fit(self, q: np.ndarray) -> "Reduce":
        self.mean = q.mean(axis=0)
        _, s, vt = np.linalg.svd(q - self.mean, full_matrices=False)
        self.axes = vt[:K].T
        self.scale = s[:K] / np.sqrt(len(q))
        return self

    def __call__(self, q: np.ndarray) -> np.ndarray:
        return ((q - self.mean) @ self.axes / self.scale).astype(np.float32)


@dataclass
class Train:
    look: str
    x: np.ndarray  # (n, K) the training smells
    irritant: np.ndarray  # (n,)
    texts: list[str]
    t: np.ndarray  # (n, d) the prompts' vectors by the encoder trained against, centred on the training mean
    surrogate: object  # the look's, for that encoder
    table: tuple[np.ndarray, np.ndarray]  # the look's render table: points, centred vectors
    seed: int = 0


def _unit(a):
    return a / np.maximum(np.linalg.norm(a, axis=1, keepdims=True), 1e-9)


class Random:
    def fit(self, tr: Train):
        rng = np.random.default_rng(tr.seed + 17)
        self.w = rng.standard_normal((K, looks.width(tr.look))) / np.sqrt(8.0)
        return self

    def params(self, x, irritant=None):
        return 1.0 / (1.0 + np.exp(-(x @ self.w)))


class Components:
    def fit(self, tr: Train):
        self.p = looks.width(tr.look)
        self.sorted = np.sort(tr.x[:, : self.p], axis=0)
        return self

    def params(self, x, irritant=None):
        cols = [np.searchsorted(self.sorted[:, i], x[:, i]) / len(self.sorted) for i in range(self.p)]
        return np.column_stack(cols)


class Literature:
    def fit(self, tr: Train):
        self.look = tr.look
        self.table = priors.table()
        self.decoder = priors.Decoder().fit(tr.x, tr.texts)
        return self

    def params(self, x, irritant=None):
        canon = priors.channels(self.decoder.weights(x), self.table, irritant)
        return priors.to_look(self.look, canon)


class TwoSteps:
    def fit(self, tr: Train, ridge: float = 10.0, near: int = 8):
        self.near = near
        self.points, z = tr.table
        self.z = _unit(z)
        self.mean_x = tr.x.mean(axis=0)
        a = tr.x - self.mean_x
        self.w = np.linalg.solve(a.T @ a + ridge * np.eye(K), a.T @ tr.t)
        return self

    def params(self, x, irritant=None):
        said = _unit((x - self.mean_x) @ self.w)  # where the smell's prompt would lie
        cos = said @ self.z.T
        idx = np.argpartition(-cos, self.near, axis=1)[:, : self.near]
        w = np.take_along_axis(cos, idx, axis=1)
        w = np.exp((w - w.max(axis=1, keepdims=True)) / 0.02)
        return (self.points[idx] * (w / w.sum(axis=1, keepdims=True))[:, :, None]).sum(axis=1)


class EndToEnd:
    """M4; with `prior` M5; with `shuffle` M0s; with `shape` (the shape-alone contrast's weight) M6."""

    def __init__(self, prior: bool = False, shuffle: bool = False, steps: int = 500, hold: float = 0.3, near: float = 0.3,
                 shape: float = 0.0, apart: bool = True, colour_share: float = 0.99):  # fmt: skip
        self.prior, self.shuffle, self.steps, self.hold, self.near, self.shape = prior, shuffle, steps, hold, near, shape
        self.apart, self.colour_share = apart, colour_share

    def _in(self, x, irritant):
        import torch

        g = np.nan_to_num(np.asarray(irritant, dtype=np.float32), nan=0.0)[:, None]
        return torch.tensor(np.column_stack([x, g]).astype(np.float32))

    def _prior(self, x, irritant):
        import torch

        p = np.clip(self.lit.params(x, irritant), 0.02, 0.98)
        return torch.tensor(np.log(p / (1.0 - p)).astype(np.float32))

    def fit(self, tr: Train):
        import torch

        torch.manual_seed(tr.seed)
        rng = np.random.default_rng(tr.seed)
        p = looks.width(tr.look)
        self.net = torch.nn.Sequential(torch.nn.Linear(K + 1, 128), torch.nn.SiLU(), torch.nn.Linear(128, p))
        if self.prior:
            self.lit = Literature().fit(tr)
            torch.nn.init.zeros_(self.net[2].weight)
            torch.nn.init.zeros_(self.net[2].bias)
        t = tr.t[rng.permutation(len(tr.t))] if self.shuffle else tr.t
        xs, ts = self._in(tr.x, tr.irritant), torch.tensor(_unit(t).astype(np.float32))
        base = self._prior(tr.x, tr.irritant) if self.prior else None
        opt = torch.optim.AdamW(self.net.parameters(), lr=2e-3, weight_decay=1e-3)
        n = len(xs)
        colour = torch.tensor(tables.colour_of(tr.look))
        shaped = self.shape > 0 and bool((~colour).any())
        if shaped:
            # what a colour alone moves of a picture's vector (the shape at its middle): taken out of both sides of
            # the shape's contrast, so the shape is not asked to say what the words say of the colour
            with torch.no_grad():
                at = torch.tensor(np.where(tables.colour_of(tr.look), rng.uniform(0, 1, (1024, p)), 0.5).astype(np.float32))
                v = tr.surrogate.torch(at)
                _, s, vt = torch.linalg.svd(v - v.mean(dim=0, keepdim=True), full_matrices=False)
                k = int(torch.searchsorted(torch.cumsum(s**2, 0) / (s**2).sum(), torch.tensor(self.colour_share))) + 1
                axes = vt[: min(k, 32)].T if self.apart else vt[:0].T

            def less(a):
                return a - (a @ axes) @ axes.T
        for _ in range(self.steps):
            i = torch.tensor(rng.integers(0, n, 256))
            j = torch.tensor(rng.integers(0, n, 256))
            mix = torch.tensor((rng.random(256) < 0.25).astype(np.float32))[:, None] * 0.5  # a quarter are mixtures
            x = (1 - mix) * xs[i] + mix * xs[j]
            want = torch.nn.functional.normalize((1 - mix) * ts[i] + mix * ts[j], dim=1)
            raw = self.net(x)
            if self.prior:
                raw_all = (1 - mix) * base[i] + mix * base[j] + raw
            else:
                raw_all = raw
            params = torch.sigmoid(raw_all)
            seen = torch.nn.functional.normalize(tr.surrogate.torch(params), dim=1)
            logits = seen @ want.T / 0.07
            target = torch.arange(256)
            loss = 0.5 * (torch.nn.functional.cross_entropy(logits, target) + torch.nn.functional.cross_entropy(logits.T, target))
            if shaped:  # the shape alone: one colour for the whole batch, the pictures centred on the batch's own mean
                one = torch.tensor(rng.uniform(0.15, 0.85, params.shape[1]).astype(np.float32))
                alone = tr.surrogate.torch(torch.where(colour, one, params))
                alone = torch.nn.functional.normalize(less(alone - alone.mean(dim=0, keepdim=True)), dim=1)
                logits = alone @ torch.nn.functional.normalize(less(want), dim=1).T / 0.07
                loss = loss + self.shape * 0.5 * (torch.nn.functional.cross_entropy(logits, target) + torch.nn.functional.cross_entropy(logits.T, target))
            if self.prior:
                loss = loss + self.hold * (raw**2).mean()
                dx = torch.cdist(x[:, :K], x[:, :K]).flatten()
                dp = torch.cdist(params, params).flatten()
                dx, dp = dx - dx.mean(), dp - dp.mean()
                loss = loss + self.near * (1.0 - (dx * dp).sum() / (dx.norm() * dp.norm() + 1e-9))
            opt.zero_grad()
            loss.backward()
            opt.step()
        return self

    def params(self, x, irritant=None):
        import torch

        irritant = np.zeros(len(x)) if irritant is None else irritant
        with torch.no_grad():
            raw = self.net(self._in(x, irritant))
            if self.prior:
                raw = raw + self._prior(x, irritant)
            return torch.sigmoid(raw).numpy().astype(np.float64)


def make(mapping: str):
    return {
        "M0r": Random, "M0s": lambda: EndToEnd(shuffle=True), "M1": Components, "M2": Literature, "M3": TwoSteps,
        "M4": EndToEnd, "M5": lambda: EndToEnd(prior=True), "M6": lambda: EndToEnd(shape=1.0),
    }[mapping]()  # fmt: skip
