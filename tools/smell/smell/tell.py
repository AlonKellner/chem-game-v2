"""Whether smells are told apart by their looks (Stage 639; the second plan's measures, `docs/roadmap/SMELL.md` §9).

The user, 2026-12-20: "The most important thing is for the player to be able to distinguish different smells, it's
less important to be able to predict the descriptors from the visuals". And: alike smells may look alike. So what is
measured first is not whether a picture says its words (Stage 619's score, here S1) but whether two smells that
differ to the nose differ plainly to the eye, in proportion, on the lab's own smells (`lab_smells.json`) and on
smells held out of the training.

    D1  each lab smell recognised among the others: a sighting of it (a moment of its motion, a part of it, turned,
        at half opacity over the wall or the bench) matched to the nearest lab look by an encoder that took no
        part in training; top-1 (chance: one in the number of smells)
    D2  no two different smells the same to the eye: pairs whose colours are within a just-noticeable difference
        and whose forms are within one look's own moment-to-moment spread, though their smells are not alike
    D3  looking different tracks smelling different: the rank correlation of smell distance with picture
        distance over held-out smells, and by form alone (colourless)
    D4  D1 and D2 again as a red-blind and a green-blind eye see the pictures, and with no hue at all
    D5  the look's range in use: each parameter's spread over the smells, and how many directions they fill
    M1  a mixture between its parts: along the line from one smell to another the look leaves the first and nears
        the second in order
    M2  without a jump: the largest step of that walk as a share of its whole length
    S2  the user's three groups (foul, sharp, sweet): a look's nearest look is of its own group
    P1  pleasantness read at a glance: the tint's pulse over any look: how far it moves the look's colours (in
        just-noticeable differences), more with the magnitude, and which way it goes read by every eye
    P2  the tint and the motion cost no telling apart: D1 with each sighting at its pulse's top, against without

The eye's stand-in is of no learned weights, as Stage 598's: **colour** is the distance between two pictures' pixels
as heaps of colour in OKLab (blurred as the eye pools, wherever in the picture a colour is: the look moves), **form**
the distance between their spectra's shares by size and direction (where a band is does not count, how wide and which
way it runs does). Every measure has a planted test (`tests/test_tell.py`): a mapping that gives two smells one look
fails D2, one with a jump fails M2, one that ignores the smell scores chance on D1.
"""

from __future__ import annotations

import numpy as np

from . import axes, lab, learned, procedural
from .features import features_of

JND = 0.02  # OKLab: about what two colours side by side must differ by to be told apart
ALIKE = 0.2  # two smells whose words' vectors are nearer than this (1 less their cosine) are alike: they may look alike
MOMENTS = 4  # how many moments of a look's motion stand for it
SIZE = 224
WALL, BENCH = (0.86, 0.84, 0.79), (0.20, 0.19, 0.18)  # what a look is seen over (`procedural.screen`'s)
GROUPS = ("foul", "sharp", "sweet")


def lab_smells(doc: dict | None = None) -> dict:
    """The lab's described rows as smells: `ids`, `group`, `q` (each one's words as the smell space's vector),
    `irritant`, `pleasantness`, `apart` (how far two smells are: 1 less the cosine of their vectors)."""
    doc = doc or lab.load()
    rows = [r for r in doc["rows"] if r.get("decision") == "described"]
    q = lab.vectors([r["words"] for r in rows]).astype(np.float32)
    return {
        "ids": [r["id"] for r in rows],
        "group": [r["group"] for r in rows],
        "words": [r["words"] for r in rows],
        "q": q,
        "irritant": np.array([1.0 if r.get("irritant") else 0.0 for r in rows], dtype=np.float32),
        "pleasantness": np.array([float(r["pleasantness"]["value"]) for r in rows], dtype=np.float32),
        "apart": 1.0 - q @ q.T,
    }


def wide_doc(doc: dict | None = None) -> dict:
    """The lab's rows and, after them, every compound the sources describe beside them (`lab.wide`: drafted by the
    procedure alone, no person has read them): the wide table's rows (Stage 654)."""
    doc = doc or lab.load()
    rows = list(doc["rows"]) + [r for r in lab.wide(doc)["rows"] if r.get("decision") == "described"]
    assert len({r["id"] for r in rows}) == len(rows), "two rows of one name"
    return {"rows": rows}


def keys(model, smells: dict) -> list[str]:
    """What a found table's rows are asked by: the smells' names, or their words where the table is kept by words
    (Stage 654: a look is its words', so rows of the same words have one look and a row's look is found by what
    it says)."""
    return smells["words"] if model.config.get("by") == "words" else smells["ids"]


def looks_of(model, q: np.ndarray, irritant: np.ndarray) -> dict:
    """Each smell's look by a trained mapping: `params` (the mapping's own), `knobs` (n, 9: the bands' nine, the
    held ones with their values) and `colours` (n, 2, 3: the background's and the foreground's, sRGB in 0 to 1)."""
    return looks_from(model, model.params(q, irritant))


def looks_from(model, params: np.ndarray) -> dict:
    """A look's own parameters (n, P) as `looks_of` gives them."""
    import torch

    with torch.no_grad():
        p = torch.tensor(np.asarray(params, dtype=np.float32))
        knobs = model.look.knobs(p[:, 6:]).numpy()
        colours = torch.stack([learned.colour_torch(p[:, 3:6]), learned.colour_torch(p[:, 0:3])], dim=1).numpy()
    return {"params": np.asarray(params, dtype=np.float32), "knobs": knobs.astype(np.float32), "colours": colours.astype(np.float32)}


def lab_looks(model, smells: dict) -> dict:
    """The lab's smells' looks: a mapping's of their points, or a found table's own rows."""
    if isinstance(model, learned.Found):
        return looks_from(model, model.of(keys(model, smells)))
    return looks_of(model, smells["q"], smells["irritant"])


def shifts(n: int, moments: int, seed: int = 0) -> np.ndarray:
    """`moments` moments of each of `n` looks' motion (n, moments, 2): how far its pattern has moved, the first
    not at all."""
    out = np.random.default_rng(seed).uniform(0.0, 4.0, (n, moments, 2)).astype(np.float32)
    out[:, 0] = 0.0
    return out


def pictures(looks: dict, pleasantness: np.ndarray | None = None, moments: int = MOMENTS, size: int = SIZE, seed: int = 0) -> np.ndarray:
    """Each look at `moments` moments of its motion (n, moments, size, size, 3) of bytes, at the top of its tint's
    pulse where a pleasantness is given."""
    n = len(looks["knobs"])
    moved = shifts(n, moments, seed)
    return np.stack([procedural.glyph(looks["knobs"], looks["colours"], pleasantness, moved[:, k], size) for k in range(moments)], axis=1)


# ---- the eye's stand-in

_WAYS = np.array([[1, 0, 0], [0, 1, 0], [0, 0, 1], [1, 1, 0], [1, -1, 0], [1, 0, 1], [1, 0, -1], [0, 1, 1], [0, 1, -1], [1, 1, 1], [1, 1, -1],
                  [1, -1, 1], [1, -1, -1]], dtype=np.float64)  # fmt: skip
_WAYS /= np.linalg.norm(_WAYS, axis=1, keepdims=True)


def heaps(pics: np.ndarray, most: int | None = None) -> np.ndarray:
    """Each look's pixels as a heap of colour (n, ways, pixels): every moment's pixels in OKLab after the eye's
    blur (`axes._oklab`), laid along 13 directions of the colour space and sorted along each. `most` (Stage 654:
    hundreds of looks): no more than so many of a heap's sorted pixels kept, evenly through it (a heap is told by
    its quantiles; the looks a few at a time, so a wide table's fit in memory)."""
    out = []
    for at in range(0, len(pics), 32):
        lab_ = axes._oklab(pics[at : at + 32])
        lab_ = np.sort(lab_.reshape(len(lab_), -1, 3) @ _WAYS.T, axis=1).transpose(0, 2, 1)
        if most is not None and lab_.shape[2] > most:
            lab_ = lab_[:, :, np.linspace(0, lab_.shape[2] - 1, most).round().astype(int)]
        out.append(lab_)
    return np.concatenate(out)


def colour_far(a: np.ndarray, b: np.ndarray | None = None) -> np.ndarray:
    """How far apart two looks' heaps of colour are (n, m): the mean a pixel's colour must move to make one heap
    the other, along the direction where that is most (a lower bound on the move in the whole space, in OKLab's
    units: two plain colours are their own difference apart). Where a colour is in the picture does not count."""
    b = a if b is None else b
    out = np.zeros((len(a), len(b)))
    for i in range(len(a)):
        out[i] = np.abs(a[i][None] - b).mean(axis=2).max(axis=1)
    return out


def forms(pics: np.ndarray, rings: int = 6, wedges: int = 6) -> np.ndarray:
    """Each picture's form (..., rings * wedges): the share of its lightness' spectrum in each ring of size (a
    period of the whole picture down to four pixels, by doublings) and each wedge of direction. Where a band is
    does not count (a spectrum's strength is the same wherever its picture is moved), nor which two colours it is
    between (the shares sum to one); how wide the bands are, which way they run and how they are broken does."""
    f = pics.astype(np.float64) / 255.0
    luma = 0.2126 * f[..., 0] + 0.7152 * f[..., 1] + 0.0722 * f[..., 2]
    h, w = luma.shape[-2] // 2 * 2, luma.shape[-1] // 2 * 2
    luma = luma[..., :h, :w].reshape(luma.shape[:-2] + (h // 2, 2, w // 2, 2)).mean(axis=(-3, -1))
    side = luma.shape[-1]
    window = np.hanning(side)[:, None] * np.hanning(side)[None, :]
    power = np.abs(np.fft.fft2((luma - luma.mean(axis=(-2, -1), keepdims=True)) * window)) ** 2
    fy, fx = np.meshgrid(np.fft.fftfreq(side) * side, np.fft.fftfreq(side) * side, indexing="ij")
    radius = np.sqrt(fx**2 + fy**2)
    edges = np.geomspace(1.0, side / 4.0, rings + 1)
    ring = np.clip(np.searchsorted(edges, radius, side="right") - 1, -1, rings)
    wedge = np.minimum((np.mod(np.arctan2(fy, fx), np.pi) / np.pi * wedges).astype(int), wedges - 1)
    ok = (ring >= 0) & (ring < rings)
    which = (ring * wedges + wedge)[ok]
    flat = power[..., ok]
    out = np.zeros(power.shape[:-2] + (rings * wedges,))
    for k in range(rings * wedges):
        out[..., k] = flat[..., which == k].sum(axis=-1)
    return out / np.maximum(out.sum(axis=-1, keepdims=True), 1e-12)


def form_far(a: np.ndarray, b: np.ndarray | None = None) -> np.ndarray:
    """How far apart two forms are (n, m): half the sum of their shares' differences, 0 the same to 1 nothing shared."""
    b = a if b is None else b
    return 0.5 * np.abs(a[:, None, :] - b[None, :, :]).sum(axis=2)


def same_to_the_eye(pics: np.ndarray, apart: np.ndarray, names: list[str], jnd: float = JND, alike: float = ALIKE, most: int | None = None) -> dict:
    """D2. `pics`: each look at some moments (n, moments, h, w, 3). A look's colour is its moments' pixels in one
    heap, its form the mean of its moments' forms; **a form's own spread** is how far one moment's form is from
    the look's mean (its 95th percentile over every look and moment: what moving alone does). Two looks are the
    same to the eye when their colours are within `jnd` and their forms within that spread. `pairs`: every such
    pair with how far apart the smells are; `failures`: those whose smells are not alike (`apart` over `alike`)."""
    n, moments = pics.shape[:2]
    heap = heaps(pics.reshape(n, -1, *pics.shape[3:]), most)
    each = forms(pics)  # (n, moments, bins)
    mean = each.mean(axis=1)
    own = 0.5 * np.abs(each - mean[:, None]).sum(axis=2)
    floor = float(np.percentile(own, 95)) if moments > 1 else 0.0
    colour, form = colour_far(heap), form_far(mean)
    same = (colour < jnd) & (form <= floor)
    pairs = [{"a": names[i], "b": names[j], "colour": round(float(colour[i, j]), 4), "form": round(float(form[i, j]), 4),
              "smells_apart": round(float(apart[i, j]), 3)} for i in range(n) for j in range(i + 1, n) if same[i, j]]  # fmt: skip
    off = ~np.eye(n, dtype=bool)
    return {
        "pairs": pairs,
        "failures": [p for p in pairs if p["smells_apart"] > alike],
        "form_own_spread": round(floor, 4),
        "colour_nearest": round(float(np.where(off, colour, np.inf).min(axis=1).mean()), 4),
        "colour_least": round(float(colour[off].min()), 4),
        "form_nearest": round(float(np.where(off, form, np.inf).min(axis=1).mean()), 4),
        "form_apart_share": round(float((form[off] > floor).mean()), 3),  # of pairs: told apart by form alone
        "colour_apart_share": round(float((colour[off] >= jnd).mean()), 3),
        "_colour": colour,
        "_form": form,
    }


# ---- a number at rest (Stage 659)

REST = 0.01  # how much of the recognition (D1) the table may lose to its numbers put at rest
SEEN = 0.02  # the share of a look's pixels that may change by more than a just-noticeable step (`JND`) and the look be called unchanged


def changed(a: np.ndarray, b: np.ndarray, jnd: float = JND) -> np.ndarray:
    """Of each look's pixels (`a`, `b`: (n, moments, h, w, 3) of bytes, the same moments), the share that differ by
    more than `jnd` in OKLab: the greater of **as the eye pools a glyph** (`axes._oklab`'s blur) and **close up**
    (every pixel its own: the overlay zoomed in, where an edge's softness is as wide as the bands make it). Pixel
    by pixel, so it is stricter than D2's "the same look": a look whose bands have moved has changed."""
    out = np.zeros(len(a))
    for at in range(0, len(a), 32):  # (a wide table's looks a few at a time)
        x, y = a[at : at + 32], b[at : at + 32]
        pooled = (np.linalg.norm(axes._oklab(x) - axes._oklab(y), axis=-1) > jnd).reshape(len(x), -1).mean(axis=1)
        near = (np.linalg.norm(axes.oklab_of(x.astype(np.float64) / 255.0) - axes.oklab_of(y.astype(np.float64) / 255.0), axis=-1) > jnd).reshape(len(x), -1).mean(axis=1)
        out[at : at + 32] = np.maximum(pooled, near)
    return out


def same_kind(a: np.ndarray, b: np.ndarray, floor: float, jnd: float = JND) -> np.ndarray:
    """The looser reading of "unchanged", D2's (`same_to_the_eye`): each look of `b` is **the same look in kind**
    as `a`'s when its heap of colour is within `jnd` and its form within `floor` (a form's own spread: what moving
    alone does). Where the bands are does not count. As a share to hold under a limit: 0 the same, 1 not."""
    n = len(a)
    ha, hb = heaps(a.reshape(n, -1, *a.shape[3:])), heaps(b.reshape(n, -1, *b.shape[3:]))
    colour = np.array([np.abs(ha[i] - hb[i]).mean(axis=1).max() for i in range(n)])
    form = 0.5 * np.abs(forms(a).mean(axis=1) - forms(b).mean(axis=1)).sum(axis=1)
    return 1.0 - ((colour < jnd) & (form <= floor)).astype(np.float64)


def at_rest(model, rows: np.ndarray, seen: float = SEEN, jnd: float = JND, moments: int = 2, size: int = SIZE, seed: int = 0, kind=False) -> tuple[np.ndarray, dict]:
    """The rows with every number of the form put **at its nothing** where the eye sees no change (the user,
    2026-12-21: "When values can be zeroed out without losing performance or changing a lot visually, I want to do
    it ... a simple rule of zeroing if the visual change and performance change are small enough"). A number is
    put at rest in a row when under `seen` of the look's pixels change by more than a just-noticeable step
    (`changed`), at the same moments of its motion. The numbers are tried from the one that changes least, each on
    the rows as they then stand, and **always against the look as found**: several put at rest together still
    change under `seen` of it. `kind`: the looser reading, the same look in kind (`same_kind`), for every number
    (True) or for the numbers named (a softness is not seen by it: the two softnesses pixel by pixel, the form's
    four in kind, is the reading between). The report: by number, how many rows it is put at rest in, how many it could be
    alone, and the share of pixels it changes (the rows' median)."""
    names = learned.numbers_of(model.look)
    paid = [(k, n) for k, n in enumerate(names) if n in learned.NOTHING]
    rows = np.asarray(rows, dtype=np.float32)
    see = lambda r: pictures(looks_from(model, r), None, moments, size, seed)  # noqa: E731
    found = see(rows)
    loose = {n for _, n in paid} if kind is True else set(kind or ())  # the numbers judged in kind (a tuple of names: those alone)
    each = forms(found)
    floor = float(np.percentile(0.5 * np.abs(each - each.mean(axis=1)[:, None]).sum(axis=2), 95))
    far = lambda a, b, name: same_kind(a, b, floor, jnd) if name in loose else changed(a, b, jnd)  # noqa: E731
    most = lambda name: 0.5 if name in loose else seen  # noqa: E731

    def put(r, k, name):
        r = r.copy()
        r[:, k] = learned.NOTHING[name]
        return r

    alone = {name: far(found, see(put(rows, k, name)), name) for k, name in paid}
    out, report = rows.copy(), {}
    for k, name in sorted(paid, key=lambda kn: (kn[1] in loose, float(np.median(alone[kn[1]])))):  # (pixel by pixel first: once the form moves every pixel has)
        ok = (far(found, see(put(out, k, name)), name) < most(name)) & (out[:, k] != learned.NOTHING[name])
        out[ok, k] = learned.NOTHING[name]
        report[name] = {"at_rest": int(ok.sum()), "could_alone": int((alone[name] < most(name)).sum()), "changes_median": round(float(np.median(alone[name])), 4),
                        "found_at_most": round(float(rows[ok, k].max()), 3) if ok.any() else None}  # fmt: skip
    return out, {"numbers": report, "rows": len(rows), "seen": seen, "jnd": jnd,
                 "a_row": round(float(np.mean([(out[:, k] == learned.NOTHING[name]) for k, name in paid]) * len(paid)), 2), "of": len(paid)}  # fmt: skip


def sighted(model, enc, smells: dict, seeds: tuple = (0, 1, 2)) -> float:
    """D1 in short: the lab's looks' sightings recognised among them (`recognised`'s top-1), over `seeds`."""
    looks = lab_looks(model, smells)
    n = len(smells["ids"])
    own, out = np.repeat(np.arange(n), MOMENTS), []
    for seed in seeds:
        pics = pictures(looks, None, MOMENTS, SIZE, seed)
        seen = sightings(pics.reshape(n * MOMENTS, *pics.shape[2:]), seed)
        out.append(recognised(enc.images(pics[:, 0]), enc.images(seen), own)["top1"])
    return float(np.mean(out))


def rested(model, enc, margin: float = REST, seen: float = SEEN, said=None, kind=False, seeds: tuple = (0, 1, 2), fresh: tuple = (10, 11, 12)) -> tuple[np.ndarray, dict]:
    """A table's rows with their numbers at rest (`at_rest`), **held to the recognition, row by row**. Measured
    (TDD 659 section 9.3): a softness no eye sees still tells the encoder something, a little (every unseen
    softness at nothing: -0.013 of the lab's sightings recognised, ten seeds, paired; a jitter as unseen: +-0.004).
    So a row's numbers go to rest only where **its own switch loses no sighting**: its sightings at rest still
    taken for it among the table's looks, and no other row's sighting taken for it (over `seeds`, the other rows
    as found). Then the whole table at rest is scored on sightings it was not chosen by (`fresh`): the
    recognition (D1 among the table's own rows) may fall by `margin` at most; where it falls by more the share of
    pixels that may change is halved and it is tried again (three times; then nothing is put at rest)."""
    n = len(model.rows)
    own = np.repeat(np.arange(n), MOMENTS)
    names = learned.numbers_of(model.look)
    paid = [(k, name) for k, name in enumerate(names) if name in learned.NOTHING]

    def told(rows, seed):
        pics = pictures(looks_from(model, rows), None, MOMENTS, SIZE, seed)
        return enc.images(pics[:, 0]), enc.images(sightings(pics.reshape(n * MOMENTS, *pics.shape[2:]), seed))

    def d1(rows, which):
        return float(np.mean([recognised(*told(rows, s), own)["top1"] for s in which]))

    before = d1(model.rows, fresh)
    report: dict = {}
    for _ in range(4):
        rows, report = at_rest(model, model.rows, seen, kind=kind)
        moved = np.flatnonzero((rows != model.rows).any(axis=1))
        gain = np.zeros(n)
        for s in seeds:
            kb, sb = told(model.rows, s)
            kr, sr = told(rows, s)
            centre = kb.mean(axis=0)
            kb, sb, kr, sr = (x - centre for x in (kb, sb, kr, sr))
            kb, sb, kr, sr = (x / np.maximum(np.linalg.norm(x, axis=1, keepdims=True), 1e-9) for x in (kb, sb, kr, sr))
            score = sb @ kb.T  # each sighting as found against each look as found
            two = np.argsort(-score, axis=1)[:, :2]
            top = np.take_along_axis(score, two, axis=1)
            right = int((two[:, 0] == own).sum())
            for i in moved:
                mine = own == i
                at = sr[mine] @ kb.T
                at[:, i] = sr[mine] @ kr[i]
                kept_mine = int((at.argmax(axis=1) == i).sum())
                to_it = sb[~mine] @ kr[i]  # the others' sightings against its look at rest
                first, second, best, next_ = two[~mine, 0], two[~mine, 1], top[~mine, 0], top[~mine, 1]
                other = np.where(first == i, second, first)
                said_ = np.where(to_it > np.where(first == i, next_, best), i, other)
                gain[i] += kept_mine + int((said_ == own[~mine]).sum()) - right
        keep = gain >= 0
        out = np.where(keep[:, None], rows, model.rows)
        after = d1(out, fresh)
        for k, name in paid:
            report["numbers"][name]["at_rest"] = int(((out[:, k] == learned.NOTHING[name]) & (model.rows[:, k] != learned.NOTHING[name])).sum())
        report |= {"a_row": round(float(np.mean([(out[:, k] == learned.NOTHING[name]) for k, name in paid]) * len(paid)), 2), "rows_the_eye_passes": int(len(moved)),
                   "rows_the_recognition_refuses": int((~keep[moved]).sum()), "recognised_before": round(before, 4), "recognised_after": round(after, 4), "margin": margin,
                   "seen": seen, "kept": before - after <= margin}  # fmt: skip
        if said:
            said(f"under {seen:.3f} of the pixels changed: the eye passes {len(moved)} rows, the recognition refuses {int((~keep[moved]).sum())}; a row has {report['a_row']} of {report['of']} numbers at rest ("
                 + ", ".join(f"{name} {v['at_rest']}" for name, v in report["numbers"].items()) + f"); recognised on other sightings {before:.3f} -> {after:.3f}")
        if before - after <= margin or kind:
            return out, report
        seen *= 0.5
    return model.rows.copy(), report


# ---- other eyes

_CVD = {  # Machado, Oliveira and Fernandes 2009, severity 1: linear RGB as a dichromat sees it
    "protan": [[0.152286, 1.052583, -0.204868], [0.114503, 0.786281, 0.099216], [-0.003882, -0.048116, 1.051998]],
    "deutan": [[0.367322, 0.860646, -0.227968], [0.280085, 0.672501, 0.047413], [-0.011820, 0.042940, 0.968881]],
    "grey": [[0.2126, 0.7152, 0.0722]] * 3,  # no hue at all: lightness alone
}


def as_seen(pics: np.ndarray, eye: str) -> np.ndarray:
    """Pictures of bytes as another eye sees them: "protan" (no red cones), "deutan" (no green ones), "grey"."""
    if len(pics) > 64:  # a wide table's, a few at a time
        return np.concatenate([as_seen(pics[at : at + 64], eye) for at in range(0, len(pics), 64)])
    f = pics.astype(np.float64) / 255.0
    lin = np.where(f <= 0.04045, f / 12.92, ((f + 0.055) / 1.055) ** 2.4)
    lin = np.clip(lin @ np.array(_CVD[eye]).T, 0.0, 1.0)
    out = np.where(lin <= 0.0031308, 12.92 * lin, 1.055 * lin ** (1.0 / 2.4) - 0.055)
    return (out * 255.0 + 0.5).astype(np.uint8)


# ---- recognised among the others


def sightings(pics: np.ndarray, seed: int = 0, size: int = SIZE) -> np.ndarray:
    """A sighting of each picture (n, size, size, 3): a part of it (0.6 to 1 of its side), turned up to 10 degrees,
    at half opacity (`procedural.MOST`) over the wall or the bench by turns."""
    import torch

    rng = np.random.default_rng(seed)
    n = len(pics)
    img = torch.tensor(pics.astype(np.float32) / 255.0).permute(0, 3, 1, 2)
    scale = rng.uniform(0.6, 1.0, n)
    angle = np.radians(rng.uniform(-10, 10, n))
    shift = rng.uniform(-1, 1, (n, 2)) * (1.0 - scale)[:, None]
    theta = np.zeros((n, 2, 3), dtype=np.float32)
    theta[:, 0, 0], theta[:, 0, 1], theta[:, 0, 2] = scale * np.cos(angle), -scale * np.sin(angle), shift[:, 0]
    theta[:, 1, 0], theta[:, 1, 1], theta[:, 1, 2] = scale * np.sin(angle), scale * np.cos(angle), shift[:, 1]
    grid = torch.nn.functional.affine_grid(torch.tensor(theta), [n, 3, size, size], align_corners=False)
    out = torch.nn.functional.grid_sample(img, grid, mode="bilinear", padding_mode="reflection", align_corners=False).permute(0, 2, 3, 1).numpy()
    ground = np.where((np.arange(n) % 2 == 0)[:, None], np.array(WALL), np.array(BENCH))[:, None, None, :]
    out = procedural.MOST * out + (1.0 - procedural.MOST) * ground
    return (np.clip(out, 0, 1) * 255.0 + 0.5).astype(np.uint8)


def recognised(known: np.ndarray, seen: np.ndarray, own: np.ndarray) -> dict:
    """D1. `known`: each look's vector by the scoring encoder (n, d: its picture as it stands); `seen`: sightings'
    vectors (m, d), each of the look `own`. A sighting is given to the nearest known look (both centred on the
    known looks' mean: what every look shares says nothing). `top1`, and `taken_for`: each look's most frequent
    wrong answer where it has one."""
    centre = known.mean(axis=0)
    k = known - centre
    k = k / np.maximum(np.linalg.norm(k, axis=1, keepdims=True), 1e-9)
    s = seen - centre
    s = s / np.maximum(np.linalg.norm(s, axis=1, keepdims=True), 1e-9)
    said = (s @ k.T).argmax(axis=1)
    wrong: dict[int, list[int]] = {}
    for a, b in zip(own.tolist(), said.tolist()):
        if a != b:
            wrong.setdefault(a, []).append(b)
    return {"top1": float((said == own).mean()), "chance": 1.0 / len(known),
            "taken_for": {a: max(set(bs), key=bs.count) for a, bs in wrong.items()}, "wrong_share_by_look": {a: len(bs) / int((own == a).sum()) for a, bs in wrong.items()}}  # fmt: skip


def far_of(z: np.ndarray) -> np.ndarray:
    """Pictures' vectors as distances between them (1 less the cosine, centred on their mean)."""
    c = z - z.mean(axis=0)
    c = c / np.maximum(np.linalg.norm(c, axis=1, keepdims=True), 1e-9)
    return 1.0 - c @ c.T


def tracks(smells_apart: np.ndarray, looks_apart: np.ndarray, pairs: int = 20000, seed: int = 0) -> float:
    """D3: the rank correlation of how far two smells are with how far their looks are, over pairs of them."""
    from scipy.stats import spearmanr

    n = len(smells_apart)
    rng = np.random.default_rng(seed)
    if n * (n - 1) // 2 <= pairs:
        i, j = np.triu_indices(n, 1)
    else:
        i, j = rng.integers(0, n, pairs), rng.integers(0, n, pairs)
        i, j = i[i != j], j[i != j]
    return float(spearmanr(smells_apart[i, j], looks_apart[i, j]).statistic)


def in_use(params: np.ndarray, names: list[str]) -> dict:
    """D5: each parameter's spread over the smells (of a range of 1: a parameter dealt evenly over its range has
    0.29), and the share of the parameters' directions the smells fill (1: every one as much as another)."""
    eig = np.clip(np.linalg.eigvalsh(np.cov(params.T)), 0.0, None)
    return {"spread": {n: round(float(v), 3) for n, v in zip(names, params.std(axis=0))},
            "dims": round(float(eig.sum() ** 2 / max((eig**2).sum(), 1e-12) / params.shape[1]), 3)}  # fmt: skip


def nearest_own(far: np.ndarray, group: list[str], groups: tuple = GROUPS) -> dict:
    """S2: of the looks of the user's three groups, the share whose nearest look (among them) is of their own group,
    and what dealing the groups at random would give."""
    at = [i for i, g in enumerate(group) if g in groups]
    if len(at) < 3:
        return {"looks": len(at), "nearest_is_own_group": None, "chance": None}
    d = far[np.ix_(at, at)].copy()
    np.fill_diagonal(d, np.inf)
    g = np.array([group[i] for i in at])
    counts = {k: int((g == k).sum()) for k in groups}
    chance = sum(c * (c - 1) for c in counts.values()) / (len(at) * (len(at) - 1))
    return {"looks": len(at), "nearest_is_own_group": round(float((g[d.argmin(axis=1)] == g).mean()), 3), "chance": round(float(chance), 3)}


# ---- mixtures


def walk(model, qa: np.ndarray, qb: np.ndarray, ga: float, gb: float, steps: int = 17) -> dict:
    """The looks along the line from one smell's point to another's (`steps` of them, both ends): what a mixture
    of the two is given as the one overshadows the other (`mixture.smell_point`'s character is the parts' weighted
    mean)."""
    w = np.linspace(0.0, 1.0, steps)[:, None].astype(np.float32)
    return looks_of(model, (1.0 - w) * qa + w * qb, ((1.0 - w[:, 0]) * ga + w[:, 0] * gb).astype(np.float32))


def between(far: np.ndarray) -> dict:
    """M1 and M2 of one walk, from the distances between its looks (steps, steps). `in_order`: the rank correlation
    of a look's place on the walk with how far it is from the first look, and with how near it is to the last (1:
    it leaves the one and nears the other at every step; the mean of the two). `largest_step`: the largest of the
    steps as a share of their sum (one in the number of steps: even; 1: the whole change at once)."""
    from scipy.stats import spearmanr

    steps = len(far)
    at = np.arange(steps)
    leave = spearmanr(at[1:], far[0, 1:]).statistic
    near = spearmanr(at[:-1], -far[-1, :-1]).statistic
    each = np.array([far[k, k + 1] for k in range(steps - 1)])
    total = float(each.sum())
    return {"in_order": float(0.5 * (leave + near)), "largest_step": float(each.max() / total) if total > 0 else 0.0, "even": 1.0 / (steps - 1)}


def mixtures(model, smells: dict, see, pairs: int = 30, steps: int = 17, seed: int = 0) -> dict:
    """M1 and M2 over pairs of the lab's smells that are not alike. `see`: pictures (n, h, w, 3) to vectors (an
    encoder's). The worst pair is named: a jump is one pair's."""
    rng = np.random.default_rng(seed)
    n = len(smells["ids"])
    cand = [(i, j) for i in range(n) for j in range(i + 1, n) if smells["apart"][i, j] > ALIKE]
    pick = [cand[k] for k in rng.choice(len(cand), min(pairs, len(cand)), replace=False)]
    each = []
    for i, j in pick:
        if isinstance(model, learned.Found):  # a table's mixture: its parts' parameters blended
            looks = looks_from(model, model.blended(keys(model, smells)[i], keys(model, smells)[j], np.linspace(0.0, 1.0, steps)))
        else:
            looks = walk(model, smells["q"][i], smells["q"][j], float(smells["irritant"][i]), float(smells["irritant"][j]), steps)
        z = see(procedural.glyph(looks["knobs"], looks["colours"], size=SIZE))
        z = z / np.maximum(np.linalg.norm(z, axis=1, keepdims=True), 1e-9)
        each.append(between(1.0 - z @ z.T) | {"pair": [smells["ids"][i], smells["ids"][j]]})
    worst = max(each, key=lambda e: e["largest_step"])
    return {"pairs": len(each), "steps": steps - 1, "in_order": round(float(np.mean([e["in_order"] for e in each])), 3),
            "in_order_least": round(float(min(e["in_order"] for e in each)), 3),
            "largest_step": round(float(np.median([e["largest_step"] for e in each])), 3), "largest_step_worst": round(worst["largest_step"], 3),
            "worst_pair": worst["pair"], "even": round(each[0]["even"], 3)}  # fmt: skip


# ---- the tint


def luminance(c) -> float:
    c = np.asarray(c, dtype=np.float64)
    lin = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
    return float(lin @ np.array([0.2126, 0.7152, 0.0722]))


def contrast(a, b) -> float:
    """Two colours' contrast (the lighter's luminance over the darker's, each with 0.05 added: 1 none, 21 the most)."""
    la, lb = luminance(a), luminance(b)
    return (max(la, lb) + 0.05) / (min(la, lb) + 0.05)


def tint_reads(colours: np.ndarray, pleasantness: np.ndarray | None = None, ends: tuple | None = None) -> dict:
    """P1, which needs no encoder. Over every look's two colours (n, 2, 3), each tinted at a pulse's top as a
    pleasant and as an unpleasant smell of three magnitudes:
      `seen`  how far the pulse moves the look's colours (the mean over its two, in OKLab, in just-noticeable
              differences): the least over the looks (a look already near the tint's colour) and the median;
      `told`  the share of looks whose colours move toward the end the pulse is of (along the line between the
              scale's two ends) as each eye sees it: the usual one, a red-blind, a green-blind, one with no hue.
    `own`: the same at each smell's own `pleasantness`. `ends`: another two colours than the scale's (unpleasant,
    pleasant), to compare."""
    import torch

    c = np.asarray(colours, dtype=np.float64)
    ends = ends or (procedural.FOUL, procedural.FAIR)

    def lab_(x, eye):
        if eye != "usual":
            f = np.asarray(x, dtype=np.float64)
            lin = np.where(f <= 0.04045, f / 12.92, ((f + 0.055) / 1.055) ** 2.4)
            lin = np.clip(lin @ np.array(_CVD[eye]).T, 0.0, 1.0)
            x = np.where(lin <= 0.0031308, 12.92 * lin, 1.055 * lin ** (1.0 / 2.4) - 0.055)
        return axes.oklab_of(x)

    def top(p):  # the looks' colours at a pulse's top, of pleasantness `p` (n,)
        return procedural.tinted(torch.tensor(c, dtype=torch.float32), torch.tensor(p, dtype=torch.float32)[:, None], 1.0, ends).numpy().astype(np.float64)

    out = {"seen": {}, "told": {}}
    for eye in ("usual", *_CVD):
        axis = lab_(np.array(ends[1]), eye) - lab_(np.array(ends[0]), eye)
        out["told"][eye] = {}
        for m in (1.0, 0.5, 0.25):
            told = []
            for sign in (1.0, -1.0):
                moved = lab_(top(np.full(len(c), sign * m)), eye) - lab_(c, eye)
                told.append(sign * (moved.mean(axis=1) @ axis) > 0)
                if eye == "usual":
                    far = np.linalg.norm(moved, axis=-1).mean(axis=1) / JND
                    out["seen"][f"{'pleasant' if sign > 0 else 'unpleasant'} {m}"] = {"least": round(float(far.min()), 2), "median": round(float(np.median(far)), 2)}
            out["told"][eye][str(m)] = round(float(np.mean(told)), 3)
    out["grows_with_magnitude"] = bool(all(out["seen"][f"{k} {a}"]["median"] < out["seen"][f"{k} {b}"]["median"] for k in ("pleasant", "unpleasant") for a, b in ((0.25, 0.5), (0.5, 1.0))))
    if pleasantness is not None:
        p = np.asarray(pleasantness, dtype=np.float64)
        far = np.linalg.norm(lab_(top(p), "usual") - lab_(c, "usual"), axis=-1).mean(axis=1) / JND
        some = np.abs(p) > 0.02
        out["own"] = {"median": round(float(np.median(far[some])), 2), "least": round(float(far[some].min()), 2), "under_one": int((far[some] < 1.0).sum()), "smells": int(some.sum())}
    return out


def asked(words: list[str]) -> list[str]:
    """What each lab smell is asked of an encoder by: its words of experience (families and qualities, no things),
    as every smell of the space is (`space.asked_of`)."""
    from . import experience

    return [experience.prompt(w) or w for w in words]


def says(enc, looks: dict, words: list[str]) -> dict:
    """S1 on the lab's own smells: the share of the other lab smells' words a picture's own beats, by an encoder;
    by its form alone (colourless, both ways round) and by its colours alone (on another smell's form)."""
    from . import dream, rank

    t = dream.texts_of(enc, asked(words))
    t = t - t.mean(axis=0)
    n = len(words)

    def score(pics):
        z = enc.images(pics)
        return round(float(rank._words(z - z.mean(axis=0), t)), 3)

    mask = procedural.masks("bands", looks["knobs"], SIZE)
    grey = enc.images(np.concatenate([procedural.grey(mask), procedural.grey(1.0 - mask)])).reshape(2, n, -1).mean(axis=0)
    dealt = procedural.coloured(np.roll(mask, n // 2, axis=0), looks["colours"])
    return {"words": score(procedural.glyph(looks["knobs"], looks["colours"], size=SIZE)), "form_alone": round(float(rank._words(grey - grey.mean(axis=0), t)), 3),
            "colour_alone": score(dealt), "smells": n}  # fmt: skip


# ---- one mapping, everything asked of it


def measure(model, enc=None, held: dict | None = None, doc: dict | None = None, seed: int = 0, said=None, smells: dict | None = None) -> dict:
    """Every measure of a trained mapping. `enc`: the scoring encoder (none: what needs no encoder alone: D2, D4's
    part of it, D5, P1's contrast). `held`: smells held out of the training (`q`, `irritant`) for D3 and D5.
    `smells`: the smells asked of it (the lab's own; `of_words`': a wide table's every distinct words)."""
    smells = smells or lab_smells(doc)
    ids, n = smells["ids"], len(smells["ids"])
    most = 1024 if n > 100 else None  # of a heap's pixels, where the looks are hundreds
    looks = lab_looks(model, smells)
    if isinstance(model, learned.Found):
        held = None  # a table has no smell it was not found for
    names = learned.PARTS + [procedural.KNOBS["bands"][k] for k in model.look.free]
    pics = pictures(looks, None, MOMENTS, SIZE, seed)
    out = {"smells": n, "d5_lab": in_use(looks["params"], names)}
    d2 = same_to_the_eye(pics, smells["apart"], ids, most=most)
    colour, form = d2.pop("_colour"), d2.pop("_form")
    out["d2"] = d2
    out["d4"] = {}
    for eye in _CVD:
        other = same_to_the_eye(as_seen(pics.reshape(-1, *pics.shape[2:]), eye).reshape(pics.shape), smells["apart"], ids, most=most)
        out["d4"][eye] = {"same_pairs": len(other["pairs"]), "failures": len(other["failures"]), "colour_apart_share": other["colour_apart_share"],
                          "colour_nearest": other["colour_nearest"]}  # fmt: skip
    out["p1"] = tint_reads(looks["colours"], smells["pleasantness"])
    out["s2_eye"] = {"colour": nearest_own(colour, smells["group"]), "form": nearest_own(form, smells["group"])}
    out["looks"] = {i: {"knobs": [round(float(v), 3) for v in looks["knobs"][k]], "colours": [[round(float(v), 3) for v in c] for c in looks["colours"][k]]}
                    for k, i in enumerate(ids)}  # fmt: skip
    if held is not None:
        hl = looks_of(model, held["q"], held["irritant"])
        out["d5_held"] = in_use(hl["params"], names)
    if enc is None:
        return out

    def note(line):
        if said:
            said(line)

    known = enc.images(pics[:, 0])
    own = np.repeat(np.arange(n), MOMENTS)
    flat = pics.reshape(n * MOMENTS, *pics.shape[2:])
    seen = sightings(flat, seed)
    out["d1"] = _named(recognised(known, enc.images(seen), own), ids)
    note(f"D1: {out['d1']['top1']:.3f} of the sightings given to their own look (chance {1.0 / n:.3f})")
    for eye in _CVD:
        got = recognised(enc.images(as_seen(pics[:, 0], eye)), enc.images(as_seen(seen, eye)), own)
        out["d4"][eye]["top1"] = round(got["top1"], 3)
    at_top = pictures(looks, smells["pleasantness"], MOMENTS, SIZE, seed)  # each sighting at its pulse's top, the known looks as they are
    got = recognised(known, enc.images(sightings(at_top.reshape(n * MOMENTS, *pics.shape[2:]), seed)), own)
    out["p2"] = {"top1_at_a_pulse_top": round(got["top1"], 3), "top1_without": round(out["d1"]["top1"], 3)}
    if hasattr(enc, "prompts"):
        out["s1_lab"] = says(enc, looks, smells["words"])
        note(f"S1: a lab picture's own words among the lab's {out['s1_lab']['words']:.3f}, by form alone {out['s1_lab']['form_alone']:.3f}, by colour alone {out['s1_lab']['colour_alone']:.3f}")
    far = far_of(known)
    out["s2"] = nearest_own(far, smells["group"])
    out["d3_lab"] = round(tracks(smells["apart"], far), 3)
    out["m"] = mixtures(model, smells, enc.images, seed=seed)
    note(f"M1: in order {out['m']['in_order']:.3f}; M2: the largest step {out['m']['largest_step_worst']:.3f} of a walk at worst (even: {out['m']['even']:.3f})")
    if held is not None:
        hp = procedural.glyph(hl["knobs"], hl["colours"], size=SIZE)
        qc = held["q"] - held["q"].mean(axis=0)
        qc = qc / np.maximum(np.linalg.norm(qc, axis=1, keepdims=True), 1e-9)
        smell_far = 1.0 - qc @ qc.T
        grey = np.repeat((procedural.masks("bands", hl["knobs"], SIZE)[..., None] * 255.0 + 0.5).astype(np.uint8), 3, axis=-1)
        out["d3"] = {"smells": len(hp), "whole": round(tracks(smell_far, far_of(enc.images(hp))), 3), "form_alone": round(tracks(smell_far, far_of(enc.images(grey))), 3)}
        note(f"D3: looking apart tracks smelling apart at {out['d3']['whole']:.3f}, by form alone {out['d3']['form_alone']:.3f} ({len(hp)} held-out smells)")
    return out


def _named(got: dict, ids: list[str]) -> dict:
    return {"top1": round(got["top1"], 3), "chance": round(got["chance"], 4), "taken_for": {ids[a]: ids[b] for a, b in got["taken_for"].items()},
            "wrong_share_by_look": {ids[a]: round(v, 2) for a, v in got["wrong_share_by_look"].items()}}  # fmt: skip


def sheet(model, path: str, doc: dict | None = None, size: int = 150, per_row: int = 9) -> str:
    """The lab's smells as their looks on one sheet, group by group (the user's three first), each as it is
    between pulses, with its name, its first words and its pleasantness' face: what a person looks over."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    smells = lab_smells(doc)
    looks = lab_looks(model, smells)
    pics = procedural.glyph(looks["knobs"], looks["colours"], None, None, size)
    order = [g for g in ("foul", "sharp", "sweet", "game", "classic") if g in smells["group"]]
    rows = sum(-(-sum(g == k for g in smells["group"]) // per_row) for k in order)
    cell = size + 34
    out = Image.new("RGB", (86 + per_row * (size + 6), rows * cell + 8), (244, 241, 234))
    draw = ImageDraw.Draw(out)
    r = 0
    for k in order:
        at = [i for i, g in enumerate(smells["group"]) if g == k]
        draw.text((6, 8 + r * cell + size // 2), k, fill=(31, 29, 26))
        for c, i in enumerate(at):
            x, y = 86 + (c % per_row) * (size + 6), 6 + (r + c // per_row) * cell
            out.paste(Image.fromarray(pics[i]), (x, y))
            draw.text((x, y + size + 2), smells["ids"][i][:20], fill=(31, 29, 26))
            draw.text((x, y + size + 14), smells["words"][i][:21], fill=(110, 106, 100))
            out.paste(Image.fromarray(procedural.face(float(smells["pleasantness"][i]), 26, (244 / 255, 241 / 255, 234 / 255))), (x + size - 26, y + size + 2))
        r += -(-len(at) // per_row)
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    out.save(path)
    return path


def of_words(model, doc: dict | None = None) -> dict:
    """A table kept by words as smells, one for each distinct words it holds a look for (Stage 654): `lab_smells`'
    shape (`ids` the words themselves), with `count` (how many compounds say them) and `names` (the first three)."""
    smells = lab_smells(doc or wide_doc())
    have = set(model.ids)
    first, names = {}, {}
    for k, w in enumerate(smells["words"]):
        if w in have:
            first.setdefault(w, k)
            names.setdefault(w, []).append(smells["ids"][k])
    at = np.array(list(first.values()), dtype=int)
    words = list(first)
    return {"ids": words, "words": words, "group": [smells["group"][k] for k in at], "q": smells["q"][at], "irritant": smells["irritant"][at],
            "pleasantness": np.array([np.mean([smells["pleasantness"][smells["ids"].index(i)] for i in names[w]]) for w in words], dtype=np.float32),
            "apart": smells["apart"][np.ix_(at, at)], "count": [len(names[w]) for w in words], "names": [names[w][:3] for w in words]}  # fmt: skip


def alike_beside(apart: np.ndarray) -> np.ndarray:
    """An order of smells that puts alike ones beside each other: the leaves, from left to right, of a tree of
    their distances (average linkage)."""
    from scipy.cluster.hierarchy import leaves_list, linkage
    from scipy.spatial.distance import squareform

    n = len(apart)
    far = np.clip(apart, 0.0, None)
    return leaves_list(linkage(squareform(0.5 * (far + far.T) * (1.0 - np.eye(n)), checks=False), "average")) if n > 2 else np.arange(n)


def words_sheet(model, path: str, doc: dict | None = None, size: int = 96, per_row: int = 18) -> str:
    """Every distinct words' look on one sheet, **alike words beside each other** (the order a tree of the smells'
    distances puts them in: average linkage, its leaves from left to right), each with its words, how many
    compounds say them and the first one's name: what a person looks over to see that alike smells look alike
    and different ones do not."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    smells = of_words(model, doc)
    n = len(smells["ids"])
    order = alike_beside(smells["apart"])
    looks = looks_from(model, model.of(smells["ids"]))
    pics = procedural.glyph(looks["knobs"], looks["colours"], None, None, size)
    cell_w, cell_h = size + 6, size + 40
    out = Image.new("RGB", (6 + per_row * cell_w, 6 + -(-n // per_row) * cell_h), (244, 241, 234))
    draw = ImageDraw.Draw(out)
    for c, i in enumerate(order):
        x, y = 6 + (c % per_row) * cell_w, 6 + (c // per_row) * cell_h
        out.paste(Image.fromarray(pics[i]), (x, y))
        w = smells["words"][i]
        draw.text((x, y + size + 1), w[:16], fill=(31, 29, 26))
        draw.text((x, y + size + 12), w[16:32], fill=(31, 29, 26))
        draw.text((x, y + size + 24), (f"x{smells['count'][i]} " if smells["count"][i] > 1 else "") + smells["names"][i][0][:13], fill=(110, 106, 100))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    out.save(path)
    return path


SHOWN = ("hydrogen sulfide", "butyric acid", "ammonia", "pyridine", "chlorine", "acetic acid", "acetone", "ethanol",
         "benzaldehyde", "isoamyl acetate", "methyl salicylate", "(R)-limonene")  # fmt: skip


def moving(model, path: str, doc: dict | None = None, ids: tuple = SHOWN, seconds: float = 6.0, fps: int = 12, size: int = 128) -> str:
    """Some lab smells as they are on the screen, for a person to watch: each look moving (its bands' two shifts)
    and pulsing under its pleasantness' tint, its face and name under it, the scale below. An animated picture
    `path` (.png) and a page beside it that plays it (`open` the .html). The motion starts again at the loop's end
    (a band's travel is not a whole number of pulses): the game's does not."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    smells = lab_smells(doc)
    looks = lab_looks(model, smells)
    at = [smells["ids"].index(i) for i in ids if i in smells["ids"]]
    knobs, colours, pleasant = looks["knobs"][at], looks["colours"][at], np.asarray(smells["pleasantness"], dtype=np.float32)[at]
    per_row = 6
    rows = -(-len(at) // per_row)
    cell, paper = size + 34, (244, 241, 234)
    base = Image.new("RGB", (12 + per_row * (size + 6), 6 + rows * cell + 76), paper)
    draw = ImageDraw.Draw(base)
    where = [(6 + (k % per_row) * (size + 6), 6 + (k // per_row) * cell) for k in range(len(at))]
    for (x, y), i, p in zip(where, at, pleasant):
        draw.text((x, y + size + 2), smells["ids"][i][:17], fill=(31, 29, 26))
        draw.text((x, y + size + 14), f"pleasantness {p:+.2f}", fill=(110, 106, 100))
        base.paste(Image.fromarray(procedural.face(float(p), 26, tuple(v / 255 for v in paper))), (x + size - 26, y + size + 2))
    legend = procedural.scale(360, 60, tuple(v / 255 for v in paper))
    base.paste(Image.fromarray(legend), ((base.width - 360) // 2, 6 + rows * cell + 8))
    frames = []
    shift = np.zeros((len(at), 2), dtype=np.float32)
    for f in range(int(seconds * fps)):
        t_ = f / fps
        pics = procedural.glyph(knobs, colours, pleasant, shift, size, float(procedural.pulse(t_)))
        frame = base.copy()
        for (x, y), pic in zip(where, pics):
            frame.paste(Image.fromarray(pic), (x, y))
        frames.append(frame)
        shift = np.stack(procedural.moved((shift[:, 0], shift[:, 1]), 1.0 / fps), axis=1).astype(np.float32)
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    frames[0].save(path, save_all=True, append_images=frames[1:], duration=int(1000 / fps), loop=0)
    page = str(Path(path).with_suffix(".html"))
    Path(page).write_text(f'<!doctype html><meta charset="utf-8"><title>smells, moving</title><body style="background:#f4f1ea;margin:24px"><img src="{Path(path).name}" style="image-rendering:auto;width:{2 * base.width}px;max-width:100%">')
    return page


# ---- a compound with no row, beside the truth


def as_relatives(model, s, doc: dict | None = None, strength: float | None = None) -> dict:
    """The lab's described smells each as if it had no row: its smell made of its relatives among a smell space's
    rows (`s`: a `space.Space`; its own structure left out, a mirror image's too), by `relatives`, and that
    smell's look by the mapping. `ids`, `true` and `given` (looks), `top` (the nearest relative's likeness),
    `is_relative`, `relatives` (their words), and how far the given look's parameters are from the true look's
    against another smell's (`nearer`: F1 in the look's own parameters)."""
    from . import graph, inputs, relatives

    smells = lab_smells(doc)
    doc = doc or lab.load()
    rows = {r["id"]: r for r in doc["rows"]}
    every = inputs.student()
    at = {smi: i for i, smi in enumerate(inputs.molecules())}
    f = every[[at[smi] for smi in s.smiles]].astype(np.float32)
    known = relatives.fit(f, model.reduce(s.q))
    flat = {graph.canonical(smi): i for i, smi in enumerate(s.smiles)}
    keep, feats, keys = [], [], []
    for k, i in enumerate(smells["ids"]):
        g = graph.graph_of(rows[i]["smiles"])
        if g is not None:
            keep.append(k)
            feats.append(features_of(g))
            keys.append(relatives.key_of(rows[i]["smiles"]))
    feats = np.array(feats, dtype=np.float32)
    like = relatives.likeness(feats, f)
    for row, k in enumerate(keep):  # its own row among the space's does not count: it has none
        own = flat.get(graph.canonical(rows[smells["ids"][k]]["smiles"]))
        if own is not None:
            like[row, own] = -1.0
    got = relatives.altered(known, feats, keys, like=like, **({} if strength is None else {"strength": strength}))
    keep = np.array(keep)
    irritant = smells["irritant"][keep]
    true = looks_of(model, smells["q"][keep], irritant)
    params = model.params_at(got["x"], irritant)
    import torch

    with torch.no_grad():
        p = torch.tensor(params)
        given = {"params": params, "knobs": model.look.knobs(p[:, 6:]).numpy().astype(np.float32),
                 "colours": torch.stack([learned.colour_torch(p[:, 3:6]), learned.colour_torch(p[:, 0:3])], dim=1).numpy().astype(np.float32)}  # fmt: skip
    return {"ids": [smells["ids"][k] for k in keep], "true": true, "given": given, "top": got["top"], "is_relative": got["is_relative"],
            "relatives": [[s.asked[j] for j in row[:3]] for row in got["idx"]], "pleasantness": smells["pleasantness"][keep],
            "nearer": relatives._nearer(params[got["is_relative"]], true["params"][got["is_relative"]]) if got["is_relative"].sum() > 2 else None}  # fmt: skip


def nearer(far: np.ndarray) -> float:
    """F1 by pictures. `far` (n, n): from each row's given look to every row's true look. The share of the other
    rows' true looks a given look is farther from than from its own row's (a half: no better than any look; rows
    of the same words have one look, and such a tie counts a half)."""
    own = np.diag(far)[:, None]
    off = ~np.eye(len(far), dtype=bool)
    return float((((far > own) + 0.5 * (far == own)) * off).sum() / off.sum())


ALTERED = 0.3  # how much of the spread between relatives' looks a compound with no row is given (a design value: §5 of TDD 654)
FLOOR = 0.45  # the likeness under which a compound has no relative (TDD 654 §5: where one relative begins to tell a threshold
# on the wide table's rows, and the floor Stage 639 learned in the smell space; a look's own numbers give none)


def held_out(model, doc: dict | None = None, strength: float = ALTERED, seed: int = 0) -> dict:
    """Every compound of a found table in turn held out by fold and given what the rule gives a compound with no
    row (`of_table`'s first half, and what the review page shows): its `rows`, their structures' features `f`, their
    looks' `numbers`, `more` (pleasantness; the threshold's logarithm) and `own` keys; from one relative `got`
    and `each` (the look), from five `five` and `each5` (pleasantness and the threshold)."""
    from . import graph, relatives

    doc = doc or wide_doc()
    by_words = model.config.get("by") == "words"
    have = set(model.ids)
    rows = [r for r in doc["rows"] if r.get("decision") == "described" and (r["words"] if by_words else r["id"]) in have]
    graphs = [graph.graph_of(r["smiles"]) for r in rows]
    rows = [r for r, g in zip(rows, graphs) if g is not None]
    f = np.array([features_of(g) for g in graphs if g is not None], dtype=np.float32)
    numbers = model.of([r["words"] if by_words else r["id"] for r in rows])
    more = np.array([[float(r["pleasantness"]["value"]), np.log10(float(r["threshold"]["ppm"]))] for r in rows])
    own = [relatives.key_of(r["smiles"]) for r in rows]
    got, each = relatives.of_rows(f, numbers, own, seed=seed, strength=strength, k=1, shift=False)
    five, each5 = relatives.of_rows(f, numbers, own, more=more, seed=seed, strength=strength, shift=False)
    return {"rows": rows, "f": f, "numbers": numbers, "more": more, "own": own, "got": got, "each": each, "five": five, "each5": each5}


def of_table(model, doc: dict | None = None, enc=None, strength: float = ALTERED, seed: int = 0, size: int = 64, said=None, floor: float = FLOOR) -> tuple[dict, dict]:
    """Every compound of a found table in turn as if it had no row (Stage 654), the rule of `relatives` learned on
    the other folds' rows' own numbers. **The look given is its nearest relative's own, altered** (the user: "a
    noisy alteration of the similar molecule"; a mean of several relatives' numbers is no one's look), with no
    shift (a difference of structure tells nothing of a difference of numbers: `of_five` says so); **its
    pleasantness and threshold are its five nearest relatives'** (weighted by likeness, no dice), and it has a
    relative at all where its nearest is `floor` alike or more. `doc`: the rows (`wide_doc`'s).

    The score: `numbers` (`relatives.of_rows`'s from one relative, in the look's own numbers; `wanders` named),
    `of_five` (the same from five, and with the shift: what was not taken; `told`: the share of each thing's
    variance five relatives tell at each likeness, of the rule on every row), `more` (pleasantness, on its scale of -1
    to 1; the threshold, in decades), and `pictures`: F1 by the eye's stand-in (colour, form; pictures `size`
    across) and by `enc` where given: `nearer` for what is given, for the nearest relative's own look, for the
    five's numbers' mean, and for another row's; and `from_its_nearest_relative`: how far a given look is from
    its relative's against how far the true one is and a stranger's (colour, in just-noticeable differences: the
    resemblance is to be plain and the two not the same). And every row's `ids`, `words`, `true`, `given`, `full`,
    `five` (looks), `first`, `top`, `is_relative`, `more`."""
    from . import relatives

    held = held_out(model, doc, strength, seed)
    rows, f, numbers, more, own = (held[k] for k in ("rows", "f", "numbers", "more", "own"))
    got, each, five, each5 = (held[k] for k in ("got", "each", "five", "each5"))
    shifted, _ = relatives.of_rows(f, numbers, own, more=more, seed=seed, strength=strength)
    names = learned.PARTS + [procedural.KNOBS["bands"][k] for k in model.look.free]
    got["wanders"] = {b: dict(zip(names, v)) for b, v in got["wanders"].items()}
    for g in (got, five, shifted):  # a floor by the look's numbers is none (relatives tell nothing of them at any likeness): `floor` is the one used
        g.pop("floor"), g.pop("floor_of_every_row")
    x5 = np.hstack([relatives.units(numbers)[0], (more - more.mean(axis=0)) / more.std(axis=0)])
    whole = relatives.fit(f, x5, shift=False)
    left = whole.spread**2  # (bins, columns): what is left of each column's unit variance
    told = {f"{relatives.EDGES[b]:.2f}": {"look": round(float(1.0 - left[b, :-2].mean()), 3), "pleasantness": round(float(1.0 - left[b, -2]), 3),
                                          "threshold": round(float(1.0 - left[b, -1]), 3)} for b in range(len(relatives.EDGES) - 1) if np.isfinite(whole.told[b])}  # fmt: skip
    n, rel, first = len(rows), each5["top"] >= floor, each["first"]
    out = {"rows": n, "distinct_words": len({r["words"] for r in rows}), "strength": strength, "floor": floor, "with_a_relative": round(float(rel.mean()), 3),
           "same_words_as_its_nearest_relative": round(float(np.mean([rows[i]["words"] == rows[j]["words"] for i, j in enumerate(first)])), 3),
           "numbers": got, "of_five": {"nearer": five["nearer"], "nearer_with_the_shift": shifted["nearer"], "told": told,
                                       "more_in_its_spread": five["more"], "more_with_the_shift": shifted["more"]}, "more": {}}  # fmt: skip
    for j, name in enumerate(("pleasantness", "threshold_decades")):
        true, given = more[:, j], each5["more"][:, j]
        out["more"][name] = {"r": round(float(np.corrcoef(given[rel], true[rel])[0, 1]), 3), "off": round(float(np.abs(given - true)[rel].mean()), 3),
                             "off_of_the_mean": round(float(np.abs(true.mean() - true)[rel].mean()), 3), "rows": int(rel.sum())}  # fmt: skip
    looks = {k: looks_from(model, v) for k, v in (("true", numbers), ("given", each["given"]), ("full", each["full"]), ("five", each5["plain"]))}
    small = {k: procedural.glyph(v["knobs"], v["colours"], size=size) for k, v in looks.items()}
    other = np.random.default_rng(seed).permutation(n)
    other[other == np.arange(n)] = (other[other == np.arange(n)] + 1) % n
    ways = {"altered": lambda z: z["given"], "altered in full": lambda z: z["full"], "the nearest relative": lambda z: z["true"][first],
            "the five relatives' mean": lambda z: z["five"], "a random row": lambda z: z["true"][other]}  # fmt: skip
    out["pictures"] = {}

    def scored(name: str, far_of_two, made: dict):
        out["pictures"][name] = {}
        for way, pick in ways.items():
            far = far_of_two(pick(made), made["true"])
            out["pictures"][name][way] = round(nearer(far), 3)
            if rel.sum() > 2:
                out["pictures"][name][way + ", of those with a relative"] = round(nearer(far[np.ix_(rel, rel)]), 3)
        if said:
            said(f"F1 by {name}: " + ", ".join(f"{k} {v}" for k, v in out["pictures"][name].items()))

    heap = {k: heaps(v) for k, v in small.items()}
    scored("colour", colour_far, heap)
    form = {k: forms(v) for k, v in small.items()}
    scored("form", form_far, form)

    def pairs(far_of_two, a, b, to):
        return np.array([far_of_two(a[i : i + 1], b[j : j + 1])[0, 0] for i, j in enumerate(to)])

    c_given, c_true = pairs(colour_far, heap["given"], heap["true"], first) / JND, pairs(colour_far, heap["true"], heap["true"], first) / JND
    f_given, f_true = pairs(form_far, form["given"], form["true"], first), pairs(form_far, form["true"], form["true"], first)
    out["from_its_nearest_relative"] = {
        "colour_jnd": {"given": round(float(np.median(c_given[rel])), 2), "true": round(float(np.median(c_true[rel])), 2),
                       "a_stranger": round(float(np.median(pairs(colour_far, heap["true"], heap["true"], other) / JND)), 2),
                       "given_under_one": round(float((c_given[rel] < 1.0).mean()), 3), "true_under_one": round(float((c_true[rel] < 1.0).mean()), 3)},
        "form": {"given": round(float(np.median(f_given[rel])), 3), "true": round(float(np.median(f_true[rel])), 3),
                 "a_stranger": round(float(np.median(pairs(form_far, form["true"], form["true"], other))), 3)},
    }  # fmt: skip
    if enc is not None:
        z = {k: enc.images(procedural.glyph(v["knobs"], v["colours"], size=SIZE)) for k, v in looks.items()}
        centre = z["true"].mean(axis=0)
        z = {k: (v - centre) / np.maximum(np.linalg.norm(v - centre, axis=1, keepdims=True), 1e-9) for k, v in z.items()}
        scored(getattr(enc, "name", "encoder"), lambda a, b: 1.0 - a @ b.T, z)
        e_given, e_true = pairs(lambda a, b: 1.0 - a @ b.T, z["given"], z["true"], first), pairs(lambda a, b: 1.0 - a @ b.T, z["true"], z["true"], first)
        out["from_its_nearest_relative"][getattr(enc, "name", "encoder")] = {
            "given": round(float(np.median(e_given[rel])), 3), "true": round(float(np.median(e_true[rel])), 3),
            "a_stranger": round(float(np.median(pairs(lambda a, b: 1.0 - a @ b.T, z["true"], z["true"], other))), 3)}  # fmt: skip
    return out, {"ids": [r["id"] for r in rows], "words": [r["words"] for r in rows], "group": [r["group"] for r in rows], **looks, "first": first, "top": each["top"],
                 "is_relative": rel, "more": each5["more"], "more_true": more}  # fmt: skip


def no_row_sheet(each: dict, ids: list[str], path: str, size: int = 112, per_row: int = 4) -> str:
    """`of_table`'s rows named `ids` on a sheet, each as three looks: **its own** (what its words were found),
    **the look given it as if it had no row**, and **its nearest relative's own look**, which the given one is an
    alteration of; under them its name, how alike the relative is (greyed where under the floor: no relative,
    and the game then goes by the compound's groups), and the relative's name and words."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    at = {i: k for k, i in enumerate(each["ids"])}
    keep = [at[i] for i in ids if i in at]
    pics = {k: procedural.glyph(each[k]["knobs"][keep], each[k]["colours"][keep], None, None, size) for k in ("true", "given")}
    theirs = procedural.glyph(each["true"]["knobs"][each["first"][keep]], each["true"]["colours"][each["first"][keep]], None, None, size)
    cell_w, cell_h = 3 * size + 22, size + 58
    out = Image.new("RGB", (per_row * cell_w + 6, -(-len(keep) // per_row) * cell_h + 6), (244, 241, 234))
    draw = ImageDraw.Draw(out)
    for c, k in enumerate(keep):
        x, y = 6 + (c % per_row) * cell_w, 6 + (c // per_row) * cell_h
        grey = (lambda p: p) if each["is_relative"][k] else (lambda p: (0.4 * p + 0.6 * 235).astype(np.uint8))
        out.paste(Image.fromarray(pics["true"][c]), (x, y + 12))
        out.paste(Image.fromarray(grey(pics["given"][c])), (x + size + 4, y + 12))
        out.paste(Image.fromarray(grey(theirs[c])), (x + 2 * size + 8, y + 12))
        for j, word in enumerate(("its own", "given", "its relative's")):
            draw.text((x + j * (size + 4), y), word, fill=(110, 106, 100))
        j = each["first"][k]
        draw.text((x, y + size + 14), f"{each['ids'][k][:24]}  (alike {each['top'][k]:.2f}{'' if each['is_relative'][k] else ': no relative'})", fill=(31, 29, 26))
        draw.text((x, y + size + 26), f"like {each['ids'][j][:40]}", fill=(110, 106, 100))
        draw.text((x, y + size + 38), each["words"][j][:54], fill=(110, 106, 100))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    out.save(path)
    return path


def relatives_sheet(got: dict, path: str, size: int = 130, per_row: int = 6) -> str:
    """Each lab smell's true look beside the look it would be given with no row of its own (greyed where its
    nearest relative is under the floor: no relative), its nearest relatives' words under it."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    n = len(got["ids"])
    true = procedural.glyph(got["true"]["knobs"], got["true"]["colours"], None, None, size)
    given = procedural.glyph(got["given"]["knobs"], got["given"]["colours"], None, None, size)
    cell_w, cell_h = 2 * size + 14, size + 46
    out = Image.new("RGB", (per_row * cell_w + 6, -(-n // per_row) * cell_h + 6), (244, 241, 234))
    draw = ImageDraw.Draw(out)
    for k in range(n):
        x, y = 6 + (k % per_row) * cell_w, 6 + (k // per_row) * cell_h
        out.paste(Image.fromarray(true[k]), (x, y))
        pic = given[k] if got["is_relative"][k] else (0.35 * given[k] + 0.65 * 235).astype(np.uint8)
        out.paste(Image.fromarray(pic), (x + size + 4, y))
        draw.text((x, y + size + 2), f"{got['ids'][k][:20]}  (alike {got['top'][k]:.2f}{'' if got['is_relative'][k] else ': no relative'})", fill=(31, 29, 26))
        for j, words in enumerate(got["relatives"][k][:2]):
            draw.text((x, y + size + 14 + 12 * j), words[:44], fill=(110, 106, 100))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    out.save(path)
    return path
