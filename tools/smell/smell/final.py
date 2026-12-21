"""The finalists, each fitted on every smell, and what they show of the lab panel (docs/roadmap/SMELL.md §7: the
funnel's last steps, the judge's and the user's).

The finalists are the leaderboard's best with each leading mapping on the leading look, a second and third look
for each, and the floors: so the user's choices say which look and which mapping, and whether either beats nothing.

A panel smell's point is **its measured description's** where the rows have one (a measured row stands above an
estimate: SMELL.md §4), and the student's reading of its structure beside it (what a compound never seen gets).
Its pleasantness is the measured one where there is one, stretched to the mark's range (1.4 times: Keller's means
lie between -0.79 and 0.70 of a scale of -1 to 1), else its description's own words, else the student's
(`pleasantness_of`). An odourless gas is shown as nothing.
"""

from __future__ import annotations

import hashlib
import json

import numpy as np

from . import cache, inputs, looks, mappings, panel, predict, rank, space, surrogate, tables

FINALISTS = [
    ("V3", "M4"), ("V3", "M2"), ("V3", "M5"),  # the leading look by each leading mapping
    ("V7", "M2"), ("V1", "M2"), ("V5", "M4"), ("V4", "M4"),  # the next looks
    ("V0", "M2"),  # the floor: colour alone
    ("V3", "M0r"),  # the null: a random map
]  # fmt: skip
STRETCH = 1.4


def pleasantness_of(rows: np.ndarray, read: np.ndarray) -> tuple[float, str]:
    """What the mark shows, -1 to 1, and where it is from: the measured pleasantness (Keller's, stretched); else what
    the measured description says outright (pleasant or unpleasant words: 0.7 of the way); else the student's two
    readings, its pleasantness (stretched) and its sign (0.7 of the way), in equal parts. The student's pleasantness
    alone lies between -0.33 and 0.07 for nearly every molecule: every face would be neutral."""
    at = inputs.SCALARS.index
    if np.isfinite(rows[at("pleasantness")]):
        return float(np.clip(STRETCH * rows[at("pleasantness")], -1, 1)), "measured"
    if np.isfinite(rows[at("hedonic")]) and rows[at("hedonic")] != 0.0:
        return float(0.7 * np.sign(rows[at("hedonic")])), "its description"
    return float(np.clip(0.5 * STRETCH * read[at("pleasantness")] + 0.5 * 0.7 * np.clip(read[at("hedonic")], -1, 1), -1, 1)), "the student"


def fitted(look_id: str, mapping: str, seed: int = 0):
    """The mapping fitted on every smell, and the reduction it reads through."""
    s = space.load()
    red = mappings.Reduce().fit(s.q)
    on = rank._Kept(rank.TRAINED_ON)
    t = space.prompts_of(on, s.asked)
    sur = surrogate.fit(look_id, rank.TRAINED_ON, rank.N)
    at, z = tables.table(on, look_id, rank.N)
    tr = mappings.Train(look_id, red(s.q), s.irritant, s.texts, t - t.mean(axis=0), sur, (at, surrogate.centred(z, sur.centre)), seed)
    return red, mappings.make(mapping).fit(tr)


def shown(seed: int = 0) -> dict:
    """The panel's smells with each finalist's parameters for them, and mixtures of some pairs. Kept in the cache."""
    tag = hashlib.sha256((json.dumps(FINALISTS) + "".join(looks.source(l) for l, _ in FINALISTS) + str((seed, rank.VERSION, STRETCH, 2))).encode()).hexdigest()[:16]
    kept = cache.made("final", f"shown_{tag}.json")
    if kept.exists():
        return json.loads(kept.read_text(encoding="utf-8"))
    smiles = list(inputs.molecules())
    at = {s: i for i, s in enumerate(smiles)}
    t = inputs.targets()
    read = predict.held_out(space.MODEL, seed)
    said = inputs.descriptions()
    smells = []
    for group, name, smi in panel.members():
        if smi not in at:
            continue
        i = at[smi]
        odourless = t["flags"][i, inputs.FLAGS.index("odourless")]
        h, h_from = pleasantness_of(t["scalars"][i], read["scalars"][i])
        smells.append({
            "name": name, "group": group, "i": i, "words": inputs.clean(str(said.iloc[i])),
            "described": bool(np.isfinite(t["character"][i]).all()),
            "odourless": bool(odourless > 0.5) if np.isfinite(odourless) else bool(read["flags"][i, 0] > 0.5),
            "h": round(h, 3), "h_from": h_from,
        })  # fmt: skip
    idx = np.array([m["i"] for m in smells])
    q_rows = np.where(np.isfinite(t["character"][idx]), t["character"][idx], read["character"][idx])
    q_read = read["character"][idx]
    g = np.nan_to_num(read["flags"][idx, inputs.FLAGS.index("irritant")])
    told = [k for k, m in enumerate(smells) if m["described"] and not m["odourless"]]
    rng = np.random.default_rng(seed)
    pairs = [tuple(int(v) for v in rng.choice(told, 2, replace=False)) for _ in range(8)]
    out = {"format": "smell-shown/1", "finalists": [f"{l}:{m}" for l, m in FINALISTS], "smells": smells, "pairs": pairs, "params": {}, "params_read": {}, "mixes": {}}
    for look_id, mapping in FINALISTS:
        red, m = fitted(look_id, mapping, seed)
        key = f"{look_id}:{mapping}"
        out["params"][key] = np.round(np.clip(m.params(red(q_rows), g), 0, 1), 4).tolist()
        out["params_read"][key] = np.round(np.clip(m.params(red(q_read), g), 0, 1), 4).tolist()
        mixes = []
        for a, b in pairs:
            steps = [np.clip(m.params(red(((1 - w) * q_rows[a] + w * q_rows[b])[None]), np.array([(1 - w) * g[a] + w * g[b]])), 0, 1)[0] for w in np.linspace(0, 1, 6)]
            mixes.append(np.round(np.array(steps), 4).tolist())
        out["mixes"][key] = mixes
    for m in smells:
        del m["i"]
    kept.write_text(json.dumps(out), encoding="utf-8")
    return out
