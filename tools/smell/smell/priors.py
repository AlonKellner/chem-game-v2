"""M2, the literature's mapping (docs/roadmap/SMELL.md §6): a smell's words to a look's canonical channels by
`tools/smell/priors.json`, with no encoder and nothing fitted.

A smell point is a vector of the character's space; the vocabulary's words are points of the same space
(`words.py`). A smell's words are those nearest it, weighted by a softmax of their cosines; its colour is the
weighted mean of their source colours in OKLab, its harshness and fineness the weighted means of theirs, and its
irritancy (the model's own channel) adds to the harshness. A word that says nothing of a channel weighs nothing there.
"""

from __future__ import annotations

import json
from pathlib import Path

import numpy as np

from . import looks

FILE = Path(__file__).resolve().parent.parent / "priors.json"
CHANNELS = ["lightness", "green_red", "blue_yellow", "harshness", "fineness", "lightness_2", "green_red_2", "blue_yellow_2"]
SHARP, TOP = 0.05, 8  # the softmax's temperature over cosines, and how many words are a smell's


def table() -> dict:
    """The words, each one's colour as OKLab (NaN: none), harshness and fineness (NaN: none)."""
    doc = json.loads(FILE.read_text(encoding="utf-8"))
    names = sorted(doc["words"])
    lab = np.full((len(names), 3), np.nan)
    harsh, fine = np.full(len(names), np.nan), np.full(len(names), np.nan)
    for i, name in enumerate(names):
        colour, h, f = doc["words"][name]
        if colour is not None:
            rgb = [int(colour[j : j + 2], 16) / 255.0 for j in (1, 3, 5)]
            lab[i] = looks.oklab_of_srgb(rgb)[0]
        harsh[i] = np.nan if h is None else h
        fine[i] = np.nan if f is None else f
    return {"words": names, "lab": lab, "harshness": harsh, "fineness": fine}


def weights(q: np.ndarray, word_points: np.ndarray, centre: np.ndarray) -> np.ndarray:
    """Each smell's weights over the words (n, w): a softmax of the cosines of what is left of the centre, the
    `TOP` nearest kept."""
    a = q - centre
    b = word_points - centre
    a = a / np.maximum(np.linalg.norm(a, axis=1, keepdims=True), 1e-9)
    b = b / np.maximum(np.linalg.norm(b, axis=1, keepdims=True), 1e-9)
    cos = a @ b.T
    cut = np.partition(cos, -TOP, axis=1)[:, -TOP][:, None]
    w = np.where(cos >= cut, np.exp((cos - cos.max(axis=1, keepdims=True)) / SHARP), 0.0)
    return w / w.sum(axis=1, keepdims=True)


def _mean(w: np.ndarray, values: np.ndarray, default: float) -> np.ndarray:
    known = np.isfinite(values)
    ww = w * known
    total = ww.sum(axis=1)
    return np.where(total > 1e-9, (ww @ np.where(known, values, 0.0)) / np.maximum(total, 1e-9), default)


def channels(w: np.ndarray, t: dict, irritancy: np.ndarray | None = None) -> np.ndarray:
    """Each smell's canonical channels (n, 8), in CHANNELS' order, each in 0 to 1."""
    lab = np.column_stack([_mean(w, t["lab"][:, i], d) for i, d in enumerate((0.75, 0.0, 0.0))])
    # the second colour (a look of two): the same mean without each smell's strongest coloured word
    coloured = np.isfinite(t["lab"][:, 0])
    top = np.argmax(w * coloured, axis=1)
    w2 = w.copy()
    w2[np.arange(len(w)), top] = 0.0
    lab2 = np.column_stack([_mean(w2, t["lab"][:, i], d) for i, d in enumerate((0.75, 0.0, 0.0))])
    lab2 = np.where((w2 * coloured).sum(axis=1, keepdims=True) > 1e-9, lab2, lab)
    harsh = _mean(w, t["harshness"], 0.4)
    if irritancy is not None:
        harsh = np.clip(harsh + 0.5 * np.nan_to_num(irritancy) * (1.0 - harsh), 0.0, 1.0)
    fine = _mean(w, t["fineness"], 0.5)
    return np.column_stack([looks.colour_params(lab), harsh, fine, looks.colour_params(lab2)])


def to_look(look_id: str, canon: np.ndarray) -> np.ndarray:
    """Canonical channels (n, 8) as a look's own parameters (n, P), each in its declared sense."""
    out = []
    for name, sense in looks.channels(look_id):
        v = canon[:, CHANNELS.index(name)]
        out.append(v if sense > 0 else 1.0 - v)
    return np.column_stack(out)


def from_look(look_id: str, params: np.ndarray) -> np.ndarray:
    """A look's parameters as canonical channels (n, 8); a channel the look has not is NaN."""
    canon = np.full((len(params), len(CHANNELS)), np.nan)
    for i, (name, sense) in enumerate(looks.channels(look_id)):
        canon[:, CHANNELS.index(name)] = params[:, i] if sense > 0 else 1.0 - params[:, i]
    return canon


def points() -> np.ndarray:
    """The table's words as points of the character's space (unit length; the sentence model's, as `words.py`)."""
    import hashlib

    from . import cache

    names = table()["words"]
    path = cache.made("words", f"priors_{hashlib.sha256('|'.join(names).encode()).hexdigest()[:12]}.npy")
    if path.exists():
        return np.load(path)
    from sentence_transformers import SentenceTransformer

    model = SentenceTransformer(str(cache.path_of("minilm", "config.json").parent), device="cpu")
    emb = model.encode(names, normalize_embeddings=True, batch_size=128, show_progress_bar=False)
    np.save(path, emb)
    return emb


def bag(texts: list[str]) -> np.ndarray:
    """Which of the table's words each description holds (n, w), 0 or 1."""
    from .words import phrases

    at = {name: i for i, name in enumerate(table()["words"])}
    out = np.zeros((len(texts), len(at)), dtype=np.float32)
    for i, text in enumerate(texts):
        for part in phrases(text):
            if part in at:
                out[i, at[part]] = 1.0
    return out


class Decoder:
    """A smell point's words, read back: a ridge from the point to its description's bag of the table's words,
    fitted on smells (never on an encoder). What is read is weights over the words, the `TOP` largest kept."""

    def __init__(self, ridge: float = 10.0):
        self.ridge = ridge

    def fit(self, x: np.ndarray, texts: list[str]) -> "Decoder":
        y = bag(texts)
        self.mean_x, self.mean_y = x.mean(axis=0), y.mean(axis=0)
        a = x - self.mean_x
        self.w = np.linalg.solve(a.T @ a + self.ridge * np.eye(a.shape[1]), a.T @ (y - self.mean_y))
        return self

    def weights(self, x: np.ndarray) -> np.ndarray:
        raw = np.clip((x - self.mean_x) @ self.w + self.mean_y, 0.0, None)
        cut = np.partition(raw, -TOP, axis=1)[:, -TOP][:, None]
        w = np.where(raw >= cut, raw, 0.0) + 1e-9
        return w / w.sum(axis=1, keepdims=True)
