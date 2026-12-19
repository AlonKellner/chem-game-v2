"""The smells a mapping is fitted and scored on (docs/roadmap/SMELL.md §6, §7).

Every molecule of the rows that has a description: its smell point as the rows say (the character's vector), as the
student reads it from the structure alone (the fold that never saw it), its descriptors where it has them, its
irritancy, its fold of the grouped split, and its prompt. A prompt is the user's: "An abstract representation of a
smell. <descriptors>." among the templates of `known_answers.json`; its embedding by an encoder is the mean over
them, kept in the cache.
"""

from __future__ import annotations

import hashlib
from dataclasses import dataclass

import numpy as np

from . import cache, e0, e1, inputs, predict

MODEL = "student_trees"


@dataclass
class Space:
    smiles: list[str]
    q: np.ndarray  # (n, 384) the rows' own smell point
    q_read: np.ndarray  # (n, 384) the student's, from the structure, held out
    irritant: np.ndarray  # (n,) the student's probability
    labels: np.ndarray  # (n, 138), NaN where a molecule has no descriptors
    label_names: list[str]
    texts: list[str]  # the cleaned description
    fold: np.ndarray  # (n,) the grouped split's fold

    def __len__(self) -> int:
        return len(self.smiles)


def load(model: str = MODEL, seed: int = 0) -> Space:
    from . import datasets

    smiles = list(inputs.molecules())
    t = inputs.targets()
    said = inputs.descriptions()
    keep = np.isfinite(t["character"]).all(axis=1)
    read = predict.held_out(model, seed)
    fold = e1.split_of("grouped", smiles, seed)
    at = np.flatnonzero(keep)
    return Space(
        smiles=[smiles[i] for i in at], q=t["character"][at], q_read=read["character"][at],
        irritant=read["flags"][at, inputs.FLAGS.index("irritant")], labels=t["labels"][at],
        label_names=list(datasets.labels().columns), texts=[inputs.clean(str(said.iloc[i])) for i in at], fold=fold[at],
    )  # fmt: skip


def prompts(enc, texts: list[str], batch: int = 256) -> np.ndarray:
    """Each text's embedding by the encoder: the mean over the templates, unit length. Kept by what was asked."""
    k = e0.known()
    tag = hashlib.sha256((enc.name + "|".join(k["templates"]) + "\n".join(texts)).encode()).hexdigest()[:16]
    kept = cache.made("texts", f"{enc.name}_{tag}.npy")
    if kept.exists():
        return np.load(kept)
    out = np.concatenate([enc.prompts(texts[i : i + batch], k["templates"]) for i in range(0, len(texts), batch)])
    np.save(kept, out)
    return out


def neutral(enc) -> np.ndarray:
    k = e0.known()
    return prompts(enc, [k["neutral"]])[0]


def run_texts(encoders: list[str], device: str = "cpu") -> None:
    """Every molecule's prompt, every descriptor's and every vocabulary word's, embedded by each encoder."""
    from . import priors
    from .encoders import Encoder

    s = load()
    for name in encoders:
        enc = Encoder(name, device)
        neutral(enc)
        prompts(enc, s.texts)
        prompts(enc, s.label_names)
        prompts(enc, priors.table()["words"])
        print(f"{name}: {len(s)} prompts, {len(s.label_names)} descriptors, the vocabulary", flush=True)
