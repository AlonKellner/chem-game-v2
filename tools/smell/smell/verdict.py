"""The user's verdict, ranked (docs/roadmap/SMELL.md §7, E11): `make smell-verdict FILE=<the gallery's saved file>`.

Part 1: how often each candidate's own picture of a smell was told from its picture of another (with Wilson's
interval). Part 2: the candidates' strengths from the pairs chosen (Bradley and Terry's model: the chance one is
chosen over another is its strength over their sum), with the wins counted. Part 3: how often the stronger and the
more pleasant of two were told, by mark and by gauge. Parts 4 and 5: the picks counted. And the rank correlation
(Kendall's) of part 2's order with the leaderboard's, which says how far the measures can be trusted next time.
"""

from __future__ import annotations

import json
from collections import Counter, defaultdict
from pathlib import Path

import numpy as np

MARKS = {0: "none (lightness)", 1: "a face", 2: "a nose", 3: "a face whose nose wrinkles"}


def wilson(right: int, n: int, z: float = 1.96) -> tuple[float, float]:
    if n == 0:
        return (0.0, 1.0)
    p = right / n
    mid = (p + z * z / (2 * n)) / (1 + z * z / n)
    half = z * np.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / (1 + z * z / n)
    return (max(0.0, mid - half), min(1.0, mid + half))


def bradley_terry(names: list[str], wins: dict[tuple[str, str], int], rounds: int = 500, prior: float = 0.5) -> dict[str, float]:
    """Each candidate's strength (their mean 1), from wins[(winner, loser)]; half a win each way against every
    other is added first, so one never beaten is not infinitely strong."""
    at = {n: i for i, n in enumerate(names)}
    w = np.full((len(names), len(names)), prior)
    np.fill_diagonal(w, 0.0)
    for (a, b), n in wins.items():
        w[at[a], at[b]] += n
    p = np.ones(len(names))
    for _ in range(rounds):
        games = w + w.T
        p = w.sum(axis=1) / np.maximum((games / (p[:, None] + p[None, :])).sum(axis=1), 1e-12)
        p /= p.mean()
    return {n: float(p[at[n]]) for n in names}


def read(doc: dict, leaderboard: dict | None = None) -> dict:
    choices, key = doc["choices"], doc.get("key", {})
    names = sorted(set(key.values())) or sorted({c.get("cand") or c.get("a") for c in choices if c["part"] in (1, 2)})
    out: dict = {"format": "smell-verdict-read/1", "choices": len(choices), "key": key}
    fits = defaultdict(lambda: [0, 0])
    for c in choices:
        if c["part"] == 1:
            fits[c["cand"]][0] += bool(c["right"])
            fits[c["cand"]][1] += 1
    out["fits"] = {n: {"right": r, "of": k, "interval": [round(v, 2) for v in wilson(r, k)]} for n, (r, k) in sorted(fits.items())}
    wins: Counter = Counter()
    for c in choices:
        if c["part"] == 2:
            wins[(c["pick"], c["b"] if c["pick"] == c["a"] else c["a"])] += 1
    strength = bradley_terry(names, wins) if names else {}
    out["better"] = sorted(({"candidate": n, "strength": round(s, 3), "chosen": sum(v for (a, _), v in wins.items() if a == n),
                             "shown": sum(v for (a, b), v in wins.items() if n in (a, b))} for n, s in strength.items()), key=lambda r: -r["strength"])  # fmt: skip
    glance = defaultdict(lambda: [0, 0])
    for c in choices:
        if c["part"] == 3:
            for tag in (f"{c['ask']}: {MARKS[c['mark']]}", f"{c['ask']}: {'with' if c['gauge'] else 'without'} the gauge"):
                glance[tag][0] += bool(c["right"])
                glance[tag][1] += 1
    out["glance"] = {k: {"right": r, "of": n, "interval": [round(v, 2) for v in wilson(r, n)]} for k, (r, n) in sorted(glance.items())}
    out["panel"] = dict(Counter(c["pick"] for c in choices if c["part"] == 4).most_common())
    out["strips"] = dict(Counter(c["pick"] for c in choices if c["part"] == 5).most_common())
    if leaderboard and sum(wins.values()) >= 10:
        from scipy.stats import kendalltau

        by = {f"{r['look']}:{r['mapping']}": r["mean_rank"] for r in leaderboard["rows"]}
        both = [n for n in names if n in by]
        out["agreement"] = {"kendall_tau": round(float(kendalltau([-strength[n] for n in both], [by[n] for n in both]).statistic), 2), "candidates": len(both)}
    return out


def table_of(v: dict) -> str:
    lines = [f"{v['choices']} choices"]
    if v["better"] and any(r["shown"] for r in v["better"]):
        lines.append("part 2, which shows a smell better (strength: 1 is the mean):")
        lines += [f"  {r['strength']:>6.2f}  {r['candidate']:<7} chosen {r['chosen']} of {r['shown']}" for r in v["better"]]
    if v["fits"]:
        lines.append("part 1, a smell's picture told from another's:")
        lines += [f"  {n:<7} {d['right']:>3} of {d['of']:<3} ({d['interval'][0]:.2f} to {d['interval'][1]:.2f})" for n, d in v["fits"].items()]
    if v["glance"]:
        lines.append("part 3, read at a glance:")
        lines += [f"  {n:<44} {d['right']:>3} of {d['of']:<3} ({d['interval'][0]:.2f} to {d['interval'][1]:.2f})" for n, d in v["glance"].items()]
    for part, name in (("panel", "part 4, the panel's best column"), ("strips", "part 5, the evenest strip")):
        if v[part]:
            lines.append(name + ": " + ", ".join(f"{k} {n}" for k, n in v[part].items()))
    if "agreement" in v:
        lines.append(f"the measures' order against yours (Kendall's tau over {v['agreement']['candidates']}): {v['agreement']['kendall_tau']}")
    return "\n".join(lines)


def run(path: str, leaderboard: str = "bench/smell/leaderboard.json") -> dict:
    board = json.loads(Path(leaderboard).read_text(encoding="utf-8")) if Path(leaderboard).exists() else None
    return read(json.loads(Path(path).read_text(encoding="utf-8")), board)
