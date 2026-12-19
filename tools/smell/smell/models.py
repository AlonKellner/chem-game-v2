"""The models that predict a smell from a structure (docs/roadmap/SMELL.md §4).

- `Forest`: the clean teacher, random forests on RDKit's descriptors and fingerprint counts (what the DREAM
  olfaction challenge's winners used; Keller et al. 2017).
- `Net`: a small multi-task network, the student's shape: one trunk, a head a target. On the student's features it
  is what the game would run; on the teacher's features it is a second teacher.
- `Mean`: the null, each target's training mean.

Each has `fit(x, targets, train)` and `predict(x) -> dict`, the targets as inputs.targets() gives them (NaN where a
molecule has none).
"""

from __future__ import annotations

import numpy as np
import torch
from sklearn.ensemble import RandomForestClassifier, RandomForestRegressor

SCALARS = ("pleasantness", "log_odt")


def _has(y: np.ndarray) -> np.ndarray:
    return ~np.isnan(y if y.ndim == 1 else y[:, 0])


class Mean:
    def fit(self, x, targets, train):
        self.mean = {k: np.nanmean(v[train], axis=0) for k, v in targets.items()}
        return self

    def predict(self, x):
        return {k: np.broadcast_to(m, (x.shape[0],) + np.shape(m)).copy() for k, m in self.mean.items()}


class Forest:
    def __init__(self, trees: int = 300, jobs: int = 4, seed: int = 0):
        self.trees, self.jobs, self.seed = trees, jobs, seed

    def fit(self, x, targets, train):
        self.models = {}
        rows = train & _has(targets["labels"])
        clf = RandomForestClassifier(
            n_estimators=self.trees, min_samples_leaf=1, max_features="sqrt", n_jobs=self.jobs, random_state=self.seed
        )
        self.models["labels"] = clf.fit(x[rows], targets["labels"][rows].astype(np.int8))
        for k in SCALARS:
            rows = train & _has(targets[k])
            reg = RandomForestRegressor(
                n_estimators=self.trees, min_samples_leaf=2, max_features=0.33, n_jobs=self.jobs, random_state=self.seed
            )
            self.models[k] = reg.fit(x[rows], targets[k][rows])
        return self

    def predict(self, x):
        out = {}
        proba = self.models["labels"].predict_proba(x)
        clf = self.models["labels"]
        cols = []
        for p, classes in zip(proba, clf.classes_):
            # a label with no positive in the training rows has one class: its probability is 0
            cols.append(p[:, list(classes).index(1)] if 1 in classes else np.zeros(x.shape[0]))
        out["labels"] = np.stack(cols, axis=1)
        for k in SCALARS:
            out[k] = self.models[k].predict(x)
        return out


class _Body(torch.nn.Module):
    def __init__(self, width: int, labels: int, hidden: tuple[int, ...], drop: float):
        super().__init__()
        layers, last = [], width
        for h in hidden:
            layers += [torch.nn.Linear(last, h), torch.nn.SiLU(), torch.nn.Dropout(drop)]
            last = h
        self.trunk = torch.nn.Sequential(*layers)
        self.labels = torch.nn.Linear(last, labels)
        self.scalars = torch.nn.Linear(last, len(SCALARS))

    def forward(self, x):
        z = self.trunk(x)
        return self.labels(z), self.scalars(z)


class Net:
    """One trunk, a head a target; trained on every row for the targets that row has."""

    def __init__(
        self,
        hidden: tuple[int, ...] = (256, 128),
        epochs: int = 60,
        drop: float = 0.2,
        lr: float = 2e-3,
        decay: float = 1e-4,
        scalar_weight: float = 1.0,
        log_inputs: bool = True,
        seed: int = 0,
    ):
        self.hidden, self.epochs, self.drop, self.lr, self.decay = hidden, epochs, drop, lr, decay
        self.scalar_weight, self.log_inputs, self.seed = scalar_weight, log_inputs, seed

    def _scale(self, x):
        x = np.asarray(x, dtype=np.float32)
        if self.log_inputs:
            x = np.sign(x) * np.log1p(np.abs(x))
        # clipped: an input far outside the training rows (a bucket none of them filled, a salt of forty atoms) must
        # not be extrapolated along
        return np.clip((x - self.mu) / self.sd, -6.0, 6.0)

    def fit(self, x, targets, train):
        torch.manual_seed(self.seed)
        rng = np.random.default_rng(self.seed)
        raw = np.asarray(x, dtype=np.float32)
        base = np.sign(raw) * np.log1p(np.abs(raw)) if self.log_inputs else raw
        self.mu = base[train].mean(axis=0)
        self.sd = np.maximum(base[train].std(axis=0), 0.25)  # a floor: a column the training rows hardly fill
        xs = torch.from_numpy(self._scale(raw))
        lab = torch.from_numpy(np.nan_to_num(targets["labels"], nan=0.0))
        has_lab = torch.from_numpy(_has(targets["labels"]))
        self.t_mu, self.t_sd = {}, {}
        sc = np.zeros((raw.shape[0], len(SCALARS)), dtype=np.float32)
        has_sc = np.zeros_like(sc, dtype=bool)
        for j, k in enumerate(SCALARS):
            rows = train & _has(targets[k])
            self.t_mu[k] = float(targets[k][rows].mean())
            self.t_sd[k] = float(targets[k][rows].std() + 1e-6)
            sc[:, j] = np.nan_to_num((targets[k] - self.t_mu[k]) / self.t_sd[k], nan=0.0)
            has_sc[:, j] = _has(targets[k])
        sc, has_sc = torch.from_numpy(sc), torch.from_numpy(has_sc)
        self.net = _Body(raw.shape[1], lab.shape[1], self.hidden, self.drop)
        opt = torch.optim.AdamW(self.net.parameters(), lr=self.lr, weight_decay=self.decay)
        idx = np.flatnonzero(train)
        few = np.flatnonzero(train & has_sc.numpy().any(axis=1))  # the rows with a rating or a threshold: few
        steps = self.epochs * max(1, len(idx) // 128)
        sched = torch.optim.lr_scheduler.OneCycleLR(opt, max_lr=self.lr, total_steps=steps)
        bce = torch.nn.BCEWithLogitsLoss(reduction="none")
        self.net.train()
        for _ in range(steps):
            rows = np.concatenate([rng.choice(idx, 128), rng.choice(few, 64)]) if len(few) else rng.choice(idx, 128)
            rows = torch.from_numpy(rows)
            out_lab, out_sc = self.net(xs[rows])
            m = has_lab[rows].float()
            loss = (bce(out_lab, lab[rows]).mean(dim=1) * m).sum() / m.sum().clamp(min=1.0)
            ms = has_sc[rows].float()
            loss = loss + self.scalar_weight * (((out_sc - sc[rows]) ** 2) * ms).sum() / ms.sum().clamp(min=1.0)
            opt.zero_grad()
            loss.backward()
            opt.step()
            sched.step()
        self.net.eval()
        return self

    def predict(self, x):
        with torch.no_grad():
            out_lab, out_sc = self.net(torch.from_numpy(self._scale(x)))
        out = {"labels": torch.sigmoid(out_lab).numpy()}
        for j, k in enumerate(SCALARS):
            out[k] = out_sc[:, j].numpy() * self.t_sd[k] + self.t_mu[k]
        return out

    def weights(self) -> int:
        return sum(p.numel() for p in self.net.parameters())
