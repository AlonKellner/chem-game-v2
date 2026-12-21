"""The smells a mapping is fitted and scored on (docs/roadmap/SMELL.md §6, §7).

Every molecule of the rows that has a description: its smell point as the rows say (the character's vector), as the
student reads it from the structure alone (the fold that never saw it), its descriptors where it has them, its
irritancy, its fold of the grouped split, and its prompt. A prompt is the user's: "An abstract representation of a
smell. <descriptors>." among the templates of `known_answers.json`; its embedding by an encoder is the mean over
them, kept in the cache.

**What the descriptors of a prompt are (Stage 619).** The user (2026-12-20): "Using smell descriptors detaches the
source from its smelled experience, and that should be the core of our efforts." So a smell is asked for by its
description's words of experience (`experience.py`: the families and the qualities, the things left out), not by
the whole description: `Space.asked`. A smell whose description names only things (some 7 in 100: "rose") borrows
the three words its ten nearest described smells say most (`Space.borrowed`). `use_asked("said")`: the whole
description, as Stages 602 to 607 asked.
"""

from __future__ import annotations

import hashlib
from dataclasses import dataclass

import numpy as np

from . import cache, e0, e1, inputs, predict

MODEL = "student_trees"
ASKED = "experience"


def use_asked(kind: str) -> None:
    """What a smell's prompt is made of: "experience" (its words without the things) or "said" (the description)."""
    global ASKED
    assert kind in ("experience", "said")
    ASKED = kind


def asked_tag() -> str:
    """What a kept result made with prompts is named by ("" for the whole description: the names before Stage 619)."""
    return "" if ASKED == "said" else "_x1"


def asked_of(texts: list[str], q: np.ndarray) -> tuple[list[str], np.ndarray]:
    """Each smell's prompt words and whether they are borrowed (see the module's text)."""
    from collections import Counter

    from . import experience

    if ASKED == "said":
        return list(texts), np.zeros(len(texts), dtype=bool)
    own = [experience.words(t) for t in texts]
    has = np.array([bool(w) for w in own])
    unit = q / np.maximum(np.linalg.norm(q, axis=1, keepdims=True), 1e-9)
    with_words = np.flatnonzero(has)
    for i in np.flatnonzero(~has):
        near = with_words[np.argsort(-(unit[with_words] @ unit[i]))[:10]]
        count = Counter(w for j in near for w in own[j])
        own[i] = [w for w, _ in sorted(count.items(), key=lambda kv: (-kv[1], kv[0]))[:3]]
    return [", ".join(w) for w in own], ~has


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
    asked: list[str] = None  # what its prompt says: its words of experience (or the description: `use_asked`)
    borrowed: np.ndarray = None  # (n,) whether those words are its neighbours', its own naming only things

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
    out = Space(
        smiles=[smiles[i] for i in at], q=q[at].astype(np.float32), q_read=q_read[at].astype(np.float32),
        irritant=read["flags"][at, inputs.FLAGS.index("irritant")], labels=t["labels"][at],
        label_names=list(datasets.labels().columns), texts=[inputs.clean(str(said.iloc[i])) for i in at], fold=fold[at],
    )  # fmt: skip
    out.asked, out.borrowed = asked_of(out.texts, t["character"][at].astype(np.float32))
    return out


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
    s = load()
    for whole in (s.asked, s.texts):
        at = {text: i for i, text in enumerate(whole)}
        if all(text in at for text in texts):
            return prompts(enc, whole)[[at[text] for text in texts]]
    raise KeyError("a prompt that is no smell's")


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
        prompts(enc, s.asked)
        prompts(enc, s.label_names)
        prompts(enc, priors.table()["words"])
        print(f"{name}: {len(s)} prompts, {len(s.label_names)} descriptors, the vocabulary", flush=True)
