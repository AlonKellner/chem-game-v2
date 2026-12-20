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


def load(model: str = MODEL, seed: int = 0, kind: str = "S3", common: bool = False) -> Space:
    """The smells, their points in one of the three spaces (SMELL.md §4): S3 the descriptions' sentence vectors
    (the first choice), S1 OpenPOM's embedding (as the rows say it: OpenPOM's own; as read: the student's, held
    out), S2 the 138 descriptors (the rows' labels; the student's probabilities). `common`: only the molecules all
    three hold, so the spaces are compared on the same smells."""
    from . import datasets, s1

    smiles = list(inputs.molecules())
    n = len(smiles)
    t = inputs.targets()
    said = inputs.descriptions()
    read = predict.held_out(model, seed)
    fold = e1.split_of("grouped", smiles, seed)
    described = np.isfinite(t["character"]).all(axis=1)
    q, q_read = {"S3": (t["character"], read["character"]), "S2": (t["labels"], read["labels"])}.get(kind, (None, None))
    latent = None
    if kind == "S1" or common:
        latent = s1.answers()["latent"]
    if kind == "S1":
        q_read = np.full(latent.shape, np.nan, dtype=np.float32)
        for k in sorted(set(fold.tolist())):
            q_read[fold == k] = np.load(cache.made("s1", f"v{e1.VERSION}_student_latent_f{k}_n{n}.npy"))
        q = latent
    keep = described & np.isfinite(q).all(axis=1)
    if common:
        keep &= np.isfinite(t["labels"]).all(axis=1) & np.isfinite(latent).all(axis=1)
    at = np.flatnonzero(keep)
    return Space(
        smiles=[smiles[i] for i in at], q=q[at].astype(np.float32), q_read=q_read[at].astype(np.float32),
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


def prompts_of(enc, texts: list[str]) -> np.ndarray:
    """Each text's embedding from what the cache holds of every smell's (a part of the smells asked by an encoder
    that is only a name)."""
    whole = load().texts
    kept = prompts(enc, whole)
    at = {text: i for i, text in enumerate(whole)}
    return kept[[at[text] for text in texts]]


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
