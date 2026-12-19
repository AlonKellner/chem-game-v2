"""The models that predict a smell from a structure (docs/roadmap/SMELL.md §4).

- `Forest`: the clean teacher, random forests on RDKit's descriptors and fingerprint counts (what the DREAM
  olfaction challenge's winners used; Keller et al. 2017).
- `Net`: a small multi-task network, the student's shape: one trunk, a head a target. On the student's features it
  is what the game would run.
- `Trees`: forests for the targets few rows have (the flags, the scalars); on the student's features, what the game
  could run as well (a tree is comparisons alone).
- `Mixed`: a network for the words and the character, trees for the rest.
- `Taught`: a network alone, taught by trees: where a row lacks a flag or a scalar, it takes the trees' reading.
- `Mean`: the null, each target's training mean.

Each has `fit(x, targets, train)` and `predict(x) -> dict`, the targets as inputs.targets() gives them: a table a
target, NaN wherever a molecule has no value. A target of kind "bce" holds shares in [0, 1], one of kind "mse"
numbers (inputs.KINDS).
"""

from __future__ import annotations

import numpy as np
import torch
from sklearn.ensemble import RandomForestClassifier, RandomForestRegressor

from .inputs import KINDS


def has(y: np.ndarray) -> np.ndarray:
    return ~np.isnan(y)


class Mean:
    def fit(self, x, targets, train):
        self.mean = {k: np.nanmean(v[train], axis=0) for k, v in targets.items()}
        return self

    def predict(self, x):
        return {k: np.broadcast_to(m, (x.shape[0],) + np.shape(m)).copy() for k, m in self.mean.items()}


class Trees:
    """A forest for each flag and each scalar, fitted on the rows that have it."""

    NAMES = ("flags", "scalars")

    def __init__(self, trees: int = 300, jobs: int = 4, seed: int = 0, leaf: int = 2):
        self.trees, self.jobs, self.seed, self.leaf = trees, jobs, seed, leaf

    def _reg(self, leaf=None, oob=False):
        return RandomForestRegressor(
            n_estimators=self.trees, min_samples_leaf=leaf or self.leaf, max_features=0.33, n_jobs=self.jobs,
            random_state=self.seed, oob_score=oob,
        )  # fmt: skip

    def fit(self, x, targets, train, oob: bool = False):
        self.models, self.width, self.rows = {}, {k: targets[k].shape[1] for k in self.NAMES}, {}
        for name in self.NAMES:
            for j in range(targets[name].shape[1]):
                rows = train & has(targets[name][:, j])
                self.models[name, j] = self._reg(oob=oob).fit(x[rows], targets[name][rows, j])
                self.rows[name, j] = rows
        return self

    def predict(self, x):
        return {n: np.stack([self.models[n, j].predict(x) for j in range(self.width[n])], axis=1) for n in self.NAMES}

    def readings(self, x):
        """Every row's reading; a row a forest was fitted on gets the reading of the trees that never saw it."""
        out = self.predict(x)
        for (name, j), rows in self.rows.items():
            out[name][rows, j] = self.models[name, j].oob_prediction_
        return out

    def nodes(self) -> int:
        return sum(t.tree_.node_count for m in self.models.values() for t in m.estimators_)


class Forest(Trees):
    """The clean teacher: forests throughout. The labels together, the character's first components together."""

    def __init__(self, trees: int = 300, jobs: int = 4, seed: int = 0, character_k: int = 16):
        super().__init__(trees, jobs, seed)
        self.character_k = character_k

    def fit(self, x, targets, train):
        super().fit(x, targets, train)
        rows = train & has(targets["labels"][:, 0])
        clf = RandomForestClassifier(n_estimators=self.trees, max_features="sqrt", n_jobs=self.jobs, random_state=self.seed)
        self.labels = clf.fit(x[rows], targets["labels"][rows].astype(np.int8))
        rows = train & has(targets["character"][:, 0])
        y = targets["character"][rows]
        self.c_mu = y.mean(axis=0)
        _, _, vt = np.linalg.svd(y - self.c_mu, full_matrices=False)
        self.c_basis = vt[: self.character_k]
        self.character = self._reg(leaf=3).fit(x[rows], (y - self.c_mu) @ self.c_basis.T)
        return self

    def predict(self, x):
        out = super().predict(x)
        cols = []
        for p, classes in zip(self.labels.predict_proba(x), self.labels.classes_):
            # a label with no positive in the training rows has one class: its probability is 0
            cols.append(p[:, list(classes).index(1)] if 1 in classes else np.zeros(x.shape[0]))
        out["labels"] = np.stack(cols, axis=1)
        out["character"] = self.character.predict(x) @ self.c_basis + self.c_mu
        return out


class _Body(torch.nn.Module):
    def __init__(self, width: int, heads: dict[str, int], hidden: tuple[int, ...], drop: float):
        super().__init__()
        layers, last = [], width
        for h in hidden:
            layers += [torch.nn.Linear(last, h), torch.nn.SiLU(), torch.nn.Dropout(drop)]
            last = h
        self.trunk = torch.nn.Sequential(*layers)
        self.heads = torch.nn.ModuleDict({k: torch.nn.Linear(last, n) for k, n in heads.items()})

    def forward(self, x):
        z = self.trunk(x)
        return {k: head(z) for k, head in self.heads.items()}


class Net:
    """One trunk, a head a target; trained on every row for whatever targets that row has.

    The character (384 wide) is learned as its first `character_k` principal components, fitted on the training
    rows; a prediction is given back in the full space.
    """

    def __init__(
        self,
        hidden: tuple[int, ...] = (256, 128),
        epochs: int = 60,
        drop: float = 0.2,
        lr: float = 2e-3,
        decay: float = 1e-4,
        weights: dict[str, float] | None = None,
        character_k: int = 32,
        seed: int = 0,
    ):
        self.hidden, self.epochs, self.drop, self.lr, self.decay = hidden, epochs, drop, lr, decay
        self.loss_weights = {"labels": 1.0, "flags": 0.5, "scalars": 1.0, "character": 1.0} | (weights or {})
        self.character_k, self.seed = character_k, seed

    def _scale(self, x):
        x = np.asarray(x, dtype=np.float32)
        x = np.sign(x) * np.log1p(np.abs(x))
        # clipped: an input far outside the training rows (a bucket none of them filled, a salt of forty atoms) must
        # not be extrapolated along
        return np.clip((x - self.mu) / self.sd, -6.0, 6.0)

    def fit(self, x, targets, train):
        torch.manual_seed(self.seed)
        rng = np.random.default_rng(self.seed)
        raw = np.asarray(x, dtype=np.float32)
        base = np.sign(raw) * np.log1p(np.abs(raw))
        self.mu = base[train].mean(axis=0)
        self.sd = np.maximum(base[train].std(axis=0), 0.25)  # a floor: a column the training rows hardly fill
        xs = torch.from_numpy(self._scale(raw))

        # each target as the numbers its head learns, and where a row has them
        self.t_mu, self.t_sd = {}, {}
        ys, masks = {}, {}
        for name, y in targets.items():
            y = np.asarray(y, dtype=np.float32)
            if name == "character":
                rows = train & has(y[:, 0])
                self.c_mu = y[rows].mean(axis=0)
                _, s, vt = np.linalg.svd(y[rows] - self.c_mu, full_matrices=False)
                self.c_basis = vt[: self.character_k]
                self.c_sd = (s[: self.character_k] / np.sqrt(max(1, rows.sum() - 1))).astype(np.float32)
                m = has(y[:, :1]).repeat(self.character_k, axis=1)
                y = np.nan_to_num((np.nan_to_num(y) - self.c_mu) @ self.c_basis.T / self.c_sd)
            elif KINDS[name] == "mse":
                m = has(y)
                self.t_mu[name] = np.nanmean(np.where(train[:, None], y, np.nan), axis=0)
                self.t_sd[name] = np.nanstd(np.where(train[:, None], y, np.nan), axis=0) + 1e-6
                y = np.nan_to_num((y - self.t_mu[name]) / self.t_sd[name])
            else:
                m = has(y)
                y = np.nan_to_num(y)
            ys[name], masks[name] = torch.from_numpy(y.astype(np.float32)), torch.from_numpy(m)

        self.net = _Body(raw.shape[1], {k: v.shape[1] for k, v in ys.items()}, self.hidden, self.drop)
        opt = torch.optim.AdamW(self.net.parameters(), lr=self.lr, weight_decay=self.decay)
        idx = np.flatnonzero(train)
        few = np.flatnonzero(train & masks["scalars"].numpy().any(axis=1))  # a rating or a threshold: few rows
        steps = self.epochs * max(1, len(idx) // 128)
        sched = torch.optim.lr_scheduler.OneCycleLR(opt, max_lr=self.lr, total_steps=steps)
        bce = torch.nn.BCEWithLogitsLoss(reduction="none")
        self.net.train()
        for _ in range(steps):
            rows = torch.from_numpy(np.concatenate([rng.choice(idx, 128), rng.choice(few, 64)]))
            out = self.net(xs[rows])
            loss = 0.0
            for name, y in ys.items():
                m = masks[name][rows].float()
                each = bce(out[name], y[rows]) if KINDS[name] == "bce" else (out[name] - y[rows]) ** 2
                # the mean over the values the rows have, each column weighing the same
                per_col = (each * m).sum(dim=0) / m.sum(dim=0).clamp(min=1.0)
                loss = loss + self.loss_weights[name] * per_col.mean()
            opt.zero_grad()
            loss.backward()
            opt.step()
            sched.step()
        self.net.eval()
        return self

    def predict(self, x):
        with torch.no_grad():
            raw = {k: v.numpy() for k, v in self.net(torch.from_numpy(self._scale(x))).items()}
        out = {}
        for name, v in raw.items():
            if name == "character":
                out[name] = (v * self.c_sd) @ self.c_basis + self.c_mu
            elif KINDS[name] == "mse":
                out[name] = v * self.t_sd[name] + self.t_mu[name]
            else:
                out[name] = 1.0 / (1.0 + np.exp(-v))
        return out

    def weights(self) -> int:
        return sum(p.numel() for p in self.net.parameters())


class Mixed:
    """A network for what thousands of rows teach (the words, the character), trees for what hundreds do."""

    def __init__(self, net: Net, trees: Trees):
        self.net, self.trees = net, trees

    def fit(self, x, targets, train):
        self.net.fit(x, targets, train)
        self.trees.fit(x, targets, train)
        return self

    def predict(self, x):
        return self.net.predict(x) | self.trees.predict(x)


class Taught:
    """A network alone, taught by trees: a row with no value of a flag or a scalar takes the trees' reading of it."""

    def __init__(self, net: Net, trees: Trees):
        self.net, self.trees = net, trees

    def fit(self, x, targets, train):
        soft = self.trees.fit(x, targets, train, oob=True).readings(x)
        filled = dict(targets)
        for name, reading in soft.items():
            filled[name] = np.where(has(targets[name]), targets[name], reading).astype(np.float32)
        self.net.fit(x, filled, train)
        return self

    def predict(self, x):
        return self.net.predict(x)
