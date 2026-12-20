"""A look as an encoder sees it, as a function (docs/roadmap/SMELL.md §6): parameters to the picture's vector.

A small network fitted to a look's render table, so a mapping can be trained through it (M4, M5) and every
combination scored without rendering (the funnel's first step, §7). The vectors are the table's, centred on its mean
(what every picture of the look shares is nothing a smell is told by) and scaled to unit mean length. Its fidelity
is measured on rows held out and said with every use: the cosine of what it says to what was rendered, and how
often the rendered picture's own row is the nearest of the held-out rows.
"""

from __future__ import annotations

import hashlib

import numpy as np

from . import cache, looks, tables

HIDDEN, EPOCHS, HELD = 384, 1500, 0.15


class Surrogate:
    def __init__(self, weights: dict[str, np.ndarray]):
        import torch

        self.w = {k: torch.tensor(v) for k, v in weights.items()}
        self.fidelity = {"cosine": float(weights["cosine"]), "nearest": float(weights["nearest"])}
        self.centre = weights["centre"]

    def torch(self, params):
        """Parameters (n, P), a tensor in 0 to 1, as centred vectors (n, d); differentiable."""
        import torch

        h = torch.nn.functional.silu(params @ self.w["w0"] + self.w["b0"])
        h = torch.nn.functional.silu(h @ self.w["w1"] + self.w["b1"])
        return h @ self.w["w2"] + self.w["b2"]

    def __call__(self, params: np.ndarray) -> np.ndarray:
        import torch

        with torch.no_grad():
            return self.torch(torch.tensor(np.asarray(params, dtype=np.float32))).numpy()


def centred(z: np.ndarray, centre: np.ndarray) -> np.ndarray:
    c = z - centre
    return c / np.linalg.norm(c, axis=1).mean()


def fit(look_id: str, encoder: str, n: int = 2048, seed: int = 0) -> Surrogate:
    """The look's surrogate for an encoder, from its render table (in the cache: `make smell-tables`)."""
    import torch

    from . import e0

    class Named:
        name = encoder

        def clips(self, *_):
            raise FileNotFoundError(f"{encoder}'s render table of {look_id} is not whole: make smell-tables")

    tag = hashlib.sha256((encoder + looks.source(look_id) + str((n, seed, HIDDEN, EPOCHS))).encode()).hexdigest()[:16]
    kept = cache.made("surrogate", f"{look_id}_{encoder}_{tag}.npz")
    if kept.exists():
        return Surrogate(dict(np.load(kept)))
    enc = Named()
    enc.size = 224
    at, z = tables.table(enc, look_id, n)
    rng = np.random.default_rng(seed)
    order = rng.permutation(n)
    held, train = order[: int(HELD * n)], order[int(HELD * n) :]
    centre = z[train].mean(axis=0)
    y = centred(z, centre).astype(np.float32)
    torch.manual_seed(seed)
    d, p = y.shape[1], at.shape[1]
    net = torch.nn.Sequential(torch.nn.Linear(p, HIDDEN), torch.nn.SiLU(), torch.nn.Linear(HIDDEN, HIDDEN), torch.nn.SiLU(), torch.nn.Linear(HIDDEN, d))
    opt = torch.optim.AdamW(net.parameters(), lr=2e-3, weight_decay=1e-4)
    sched = torch.optim.lr_scheduler.OneCycleLR(opt, max_lr=2e-3, total_steps=EPOCHS)
    xt, yt = torch.tensor(at[train]), torch.tensor(y[train])
    for _ in range(EPOCHS):
        batch = torch.randint(0, len(train), (512,))
        out = net(xt[batch])
        loss = ((out - yt[batch]) ** 2).sum(dim=1).mean() + (1.0 - torch.nn.functional.cosine_similarity(out, yt[batch])).mean()
        opt.zero_grad()
        loss.backward()
        opt.step()
        sched.step()
    with torch.no_grad():
        said = net(torch.tensor(at[held])).numpy()
    a = said / np.linalg.norm(said, axis=1, keepdims=True)
    b = y[held] / np.linalg.norm(y[held], axis=1, keepdims=True)
    cos = a @ b.T
    weights = {
        "w0": net[0].weight.detach().numpy().T, "b0": net[0].bias.detach().numpy(),
        "w1": net[2].weight.detach().numpy().T, "b1": net[2].bias.detach().numpy(),
        "w2": net[4].weight.detach().numpy().T, "b2": net[4].bias.detach().numpy(),
        "centre": centre, "cosine": np.float32(np.diag(cos).mean()),
        "nearest": np.float32((cos.argmax(axis=1) == np.arange(len(held))).mean()),
    }  # fmt: skip
    np.savez(kept, **weights)
    return Surrogate(weights)
