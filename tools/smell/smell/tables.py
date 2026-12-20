"""A look's render table (docs/roadmap/SMELL.md §6): parameter points, each one's picture as an encoder's vector.

What a mapping is trained against and scored on: a surrogate from parameters to an embedding is fitted to it (M4,
M5), an inverse from an embedding to parameters read from it (M3), and a look's reach measured on it. The points
are a scrambled Sobol sequence (even cover of the cube); the pictures two frames each, averaged, at full presence and
with no mark, so a table holds a smell's character alone.

Made in chunks kept in the cache, so a run that stops goes on where it was, and on the GPU where there is one (the
answers are the CPU's to 2e-7 of a cosine).
"""

from __future__ import annotations

import numpy as np

from . import e0, looks

CHUNK = 256
PHASES = (0.0, 1.3)


def points(look_id: str, n: int, seed: int = 0) -> np.ndarray:
    from scipy.stats import qmc

    return qmc.Sobol(looks.width(look_id), scramble=True, seed=seed).random(n).astype(np.float32)


def table(enc, look_id: str, n: int = 2048, seed: int = 0, said=None) -> tuple[np.ndarray, np.ndarray]:
    """The look's points (n, P) and their unit vectors (n, d) by the encoder."""
    at = points(look_id, n, seed)
    z = []
    for i in range(0, n, CHUNK):
        z.append(e0.embedded(enc, look_id, at[i : i + CHUNK], PHASES))
        if said:
            said(f"{enc.name} {look_id}: {min(i + CHUNK, n)} of {n}")
    return at, np.concatenate(z)


def run(encoders: list[str], n: int = 2048, device: str = "cpu", only: list[str] | None = None) -> None:
    from .encoders import Encoder

    for name in encoders:
        enc = Encoder(name, device)
        for entry in looks.looks():
            if only and entry["id"] not in only:
                continue
            table(enc, entry["id"], n, said=lambda line: print(line, flush=True))
