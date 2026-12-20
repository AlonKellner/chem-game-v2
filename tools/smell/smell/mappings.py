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
- M3n (Stage 607): the same two steps, the second learned: a small network from a picture's embedding to its
  parameters, fitted on the render table (the user's first design: "learn the parameters from the embedded
  picture, and the embedding from the smell, then join them"). M3 reads the second step off the table instead.
- M4: end to end: a network trained so that each smell's picture, through the surrogate, is the one its prompt
  picks among a batch's (a contrast both ways).
- M5: both: M2's answer, and a learned remainder under M4's loss, kept small and with near smells kept near.
"""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np

from . import looks, priors

K = 32
IDS = ["M0r", "M0s", "M1", "M2", "M3", "M3n", "M4", "M5"]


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


class TwoStepsLearned(TwoSteps):
    """M3n: the second step a network from a picture's vector to its parameters, fitted on the render table; noise
    is added to the vectors as it is fitted, since a prompt's vector is not a picture's and lies off the table."""

    def fit(self, tr: Train, ridge: float = 10.0, noise: float = 0.5, epochs: int = 600):
        import torch

        super().fit(tr, ridge)
        torch.manual_seed(tr.seed)
        z, at = torch.tensor(self.z.astype(np.float32)), torch.tensor(self.points.astype(np.float32))
        self.net = torch.nn.Sequential(torch.nn.Linear(z.shape[1], 256), torch.nn.SiLU(), torch.nn.Linear(256, at.shape[1]))
        opt = torch.optim.AdamW(self.net.parameters(), lr=2e-3, weight_decay=1e-2)
        for _ in range(epochs):
            i = torch.randint(0, len(z), (256,))
            seen = torch.nn.functional.normalize(z[i] + noise * torch.randn(256, z.shape[1]) / z.shape[1] ** 0.5, dim=1)
            loss = ((torch.sigmoid(self.net(seen)) - at[i]) ** 2).mean()
            opt.zero_grad()
            loss.backward()
            opt.step()
        return self

    def params(self, x, irritant=None):
        import torch

        said = _unit((x - self.mean_x) @ self.w).astype(np.float32)
        with torch.no_grad():
            return torch.sigmoid(self.net(torch.tensor(said))).numpy().astype(np.float64)


class EndToEnd:
    """M4; with `prior` M5; with `shuffle` M0s. The look is a black box to it: parameters go in, a picture's vector
    comes out (the surrogate), and one network gives every parameter at once; it is told nothing of which parameter
    is a colour and which a shape (Stage 607, the user's design restated)."""

    def __init__(self, prior: bool = False, shuffle: bool = False, steps: int = 500, hold: float = 0.3, near: float = 0.3):
        self.prior, self.shuffle, self.steps, self.hold, self.near = prior, shuffle, steps, hold, near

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
        "M0r": Random, "M0s": lambda: EndToEnd(shuffle=True), "M1": Components, "M2": Literature, "M3": TwoSteps, "M3n": TwoStepsLearned,
        "M4": EndToEnd, "M5": lambda: EndToEnd(prior=True),
    }[mapping]()  # fmt: skip
