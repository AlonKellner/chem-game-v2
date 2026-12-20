"""The words a smell's character is read back in (docs/roadmap/SMELL.md §4, S3).

The vocabulary is the rows' own: every phrase between the commas and semicolons of the molecules' descriptions that
at least `least` molecules share. Each is a point of the same space as a description (its sentence embedding), so a
predicted character is read as the words nearest to it, both centred on the descriptions' mean.
"""

from __future__ import annotations

import json
import re
from collections import Counter

import numpy as np

from . import cache, inputs

_SPLIT = re.compile(r"[;,:.]| and | or | with | but | when ")
_NOT_A_SMELL = re.compile(r"odou?rless|threshold|hedonic|ppm|concn|\d")
_LEAD = re.compile(r"^(?:slight(?:ly)?|faint(?:ly)?|mild(?:ly)?|strong(?:ly)?|weak(?:ly)?|very|a|an|the|of|like|somewhat|"
                   r"rather|intense(?:ly)?|extremely|practically|almost|nearly|essentially)\s+")  # fmt: skip


def phrases(text: str) -> list[str]:
    out = []
    for part in _SPLIT.split(text):
        part = part.strip(" .-")
        while True:
            cut = _LEAD.sub("", part)
            if cut == part:
                break
            part = cut
        if 2 < len(part) <= 30 and not _NOT_A_SMELL.search(part):
            out.append(part)
    return out


def vocabulary(least: int = 3) -> list[str]:
    path = cache.made("words", f"vocabulary_v5_n{len(inputs.molecules())}_l{least}.json")
    if path.exists():
        return json.loads(path.read_text(encoding="utf-8"))
    counts: Counter = Counter()
    for text in inputs.descriptions():
        counts.update(set(phrases(text)))
    words = sorted(w for w, c in counts.items() if c >= least)
    path.write_text(json.dumps(words), encoding="utf-8")
    return words


def embedded(least: int = 3) -> np.ndarray:
    """The vocabulary's embeddings (unit length), a row a word."""
    path = cache.made("words", f"embedded_v5_n{len(inputs.molecules())}_l{least}.npy")
    if path.exists():
        return np.load(path)
    from sentence_transformers import SentenceTransformer

    model = SentenceTransformer(str(cache.path_of("minilm", "config.json").parent), device="cpu")
    emb = model.encode(vocabulary(least), normalize_embeddings=True, batch_size=128, show_progress_bar=False)
    np.save(path, emb)
    return emb


def nearest(character: np.ndarray, centre: np.ndarray, k: int = 4) -> list[list[str]]:
    """Each character's k nearest words, by cosine about `centre`."""
    words, emb = vocabulary(), embedded() - centre
    emb = emb / np.linalg.norm(emb, axis=1, keepdims=True)
    c = np.atleast_2d(character) - centre
    c = c / np.maximum(np.linalg.norm(c, axis=1, keepdims=True), 1e-9)
    order = np.argsort(-(c @ emb.T), axis=1)[:, :k]
    return [[words[j] for j in row] for row in order]
