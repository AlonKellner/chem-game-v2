"""The verdict's reading of the gallery's choices, on choices whose truth is known (Stage 603)."""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import verdict  # noqa: E402


def _choices(strength: dict[str, float], n: int, seed: int = 0) -> list[dict]:
    rng = np.random.default_rng(seed)
    names = list(strength)
    out = []
    for _ in range(n):
        a, b = rng.choice(names, 2, replace=False)
        pick = a if rng.random() < strength[a] / (strength[a] + strength[b]) else b
        out.append({"part": 2, "a": str(a), "b": str(b), "smell": "x", "pick": str(pick)})
    return out


def test_planted_strengths_are_found_in_their_order():
    truth = {"V3:M4": 4.0, "V3:M2": 2.0, "V0:M2": 1.0, "V3:M0r": 0.25}
    v = verdict.read({"choices": _choices(truth, 600), "key": {"A": "V3:M4", "B": "V3:M2", "C": "V0:M2", "D": "V3:M0r"}})
    assert [r["candidate"] for r in v["better"]] == list(truth)
    got = {r["candidate"]: r["strength"] for r in v["better"]}
    assert 1.5 < got["V3:M4"] / got["V3:M2"] < 2.7 and got["V3:M0r"] < 0.4


def test_one_never_beaten_is_strong_and_not_without_bound():
    s = verdict.bradley_terry(["a", "b", "c"], {("a", "b"): 5, ("a", "c"): 5, ("b", "c"): 3, ("c", "b"): 2})
    assert s["a"] > s["b"] > s["c"] and np.isfinite(s["a"]) and abs(np.mean(list(s.values())) - 1.0) < 1e-9


def test_nothing_chosen_is_every_candidate_alike():
    s = verdict.bradley_terry(["a", "b"], {})
    assert s == {"a": 1.0, "b": 1.0}


def test_the_parts_are_counted_each_its_own_way():
    doc = {"key": {"A": "V3:M4", "B": "V3:M2"}, "choices": [
        {"part": 1, "cand": "V3:M4", "smell": "s", "other": "t", "right": True},
        {"part": 1, "cand": "V3:M4", "smell": "s", "other": "t", "right": False},
        {"part": 3, "ask": "stronger", "mark": 1, "gauge": True, "step": 0.2, "right": True},
        {"part": 3, "ask": "pleasant", "mark": 2, "gauge": False, "step": 0.4, "right": False},
        {"part": 4, "pick": "V3:M2", "read": False}, {"part": 5, "pick": "V3:M4", "pair": ["a", "b"]},
    ]}  # fmt: skip
    v = verdict.read(doc)
    assert v["fits"]["V3:M4"]["right"] == 1 and v["fits"]["V3:M4"]["of"] == 2
    assert v["glance"]["stronger: with the gauge"] == {"right": 1, "of": 1, "interval": v["glance"]["stronger: with the gauge"]["interval"]}
    assert v["glance"]["pleasant: a nose"]["right"] == 0 and v["panel"] == {"V3:M2": 1} and v["strips"] == {"V3:M4": 1}
    assert "strength" in verdict.table_of(v) or "part 1" in verdict.table_of(v)


def test_wilson_s_interval_holds_the_share_and_narrows():
    lo, hi = verdict.wilson(30, 40)
    assert lo < 0.75 < hi and hi - lo < 0.3
    lo2, hi2 = verdict.wilson(300, 400)
    assert hi2 - lo2 < hi - lo and verdict.wilson(0, 0) == (0.0, 1.0)


def test_the_order_s_agreement_with_the_leaderboard_is_said():
    truth = {"V3:M4": 4.0, "V3:M2": 2.0, "V0:M2": 1.0, "V3:M0r": 0.25}
    board = {"rows": [{"look": k.split(":")[0], "mapping": k.split(":")[1], "mean_rank": r} for k, r in zip(truth, (10, 14, 30, 37))]}
    v = verdict.read({"choices": _choices(truth, 400), "key": {c: n for c, n in zip("ABCD", truth)}}, board)
    assert v["agreement"]["kendall_tau"] == 1.0
