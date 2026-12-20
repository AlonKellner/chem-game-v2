"""The judge's trials, its estimate and its scoring, without a network (Stage 603)."""

import base64
import json
import sys
from collections import Counter
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import judge  # noqa: E402


def _shown(n: int = 6) -> dict:
    rng = np.random.default_rng(0)
    smells = [{"name": f"smell {i}", "words": f"word{i}, other; more", "described": True, "odourless": False, "h": 0.0} for i in range(n)]
    smells.append({"name": "nitrogen", "words": "odorless", "described": True, "odourless": True, "h": 0.0})
    return {"smells": smells, "params": {c: rng.uniform(0, 1, (n + 1, 5)).round(3).tolist() for c in judge.JUDGED}}


def test_every_trial_is_asked_twice_its_pictures_swapped():
    ts = judge.trials(0, _shown())
    assert len(ts) % 2 == 0
    for a, b in zip(ts[::2], ts[1::2]):
        assert a["text"] == b["text"] and a["pictures"] == b["pictures"][::-1] and (a["swap"], b["swap"]) == (0, 1)
        if "right" in a:
            assert a["right"] + b["right"] == 1
        else:
            assert a["names"] == b["names"][::-1]
    assert len({t["id"] for t in ts}) == len(ts)


def test_the_trials_are_dealt_the_same_from_a_seed_and_no_odourless_smell_is_asked():
    a, b = judge.trials(3, _shown()), judge.trials(3, _shown())
    assert a == b and a != judge.trials(4, _shown())
    assert not any("nitrogen" in t["text"] for t in a)
    kinds = Counter(t["kind"] for t in a)
    assert kinds["fits"] == len(judge.JUDGED) * 6 * judge.FOILS * 2 and kinds["better"] == 21 * 6 * 2
    assert kinds["stronger"] == 2 * judge.GLANCE_EACH * 2 and kinds["pleasant"] == 4 * judge.GLANCE_EACH * 2


def test_a_glance_s_right_picture_is_the_stronger_or_the_more_pleasant():
    for t in judge.trials(0, _shown()):
        if t["kind"] == "stronger":
            assert t["pictures"][t["right"]]["presence"] > t["pictures"][1 - t["right"]]["presence"] <= 1.0
        if t["kind"] == "pleasant":
            assert t["pictures"][t["right"]]["h"] > t["pictures"][1 - t["right"]]["h"]


def test_the_estimate_is_the_pictures_and_the_answers_at_the_batch_s_price():
    ts = judge.trials(0, _shown())[:10]
    e = judge.estimate(ts)
    sheets = 2 * (-(-(2 * judge.FRAME + 12) // 28)) ** 2
    assert e["requests"] == 10 and e["tokens_in"] > 10 * sheets
    least = (e["tokens_in"] * 4.0 + 10 * 150 * 20.0) / 1e6 * 0.5
    assert abs(e["dollars"]["least"] - round(least, 2)) < 1e-9 and e["dollars"]["least"] <= e["dollars"]["likely"] <= e["dollars"]["most"]


def test_a_request_carries_two_pictures_a_question_and_nothing_else():
    t = judge.trials(0, _shown())[0]
    r = judge.request(t, [b"\x89PNG-a", b"\x89PNG-b"])
    kinds = [c["type"] for c in r["messages"][0]["content"]]
    assert kinds == ["text", "image", "text", "image", "text"] and r["model"] == judge.MODEL
    assert base64.standard_b64decode(r["messages"][0]["content"][3]["source"]["data"]) == b"\x89PNG-b"
    assert r["output_config"]["format"]["schema"]["properties"]["choice"]["enum"] == ["A", "B"]
    assert set(r) == {"model", "max_tokens", "system", "messages", "output_config"}  # no user's name, no metadata
    said = json.dumps([c for c in r["messages"][0]["content"] if c["type"] == "text"]) + r["system"]
    assert "smell 0" in said and "M4" not in said and "V3" not in said  # the candidates' names are never told


def test_a_judge_that_sees_is_scored_right_and_one_that_favours_a_place_a_half():
    ts = judge.trials(0, _shown())
    strength = {c: 2.0 ** -k for k, c in enumerate(judge.JUDGED)}
    rng = np.random.default_rng(1)
    sees = {}
    for t in ts:
        if "right" in t:
            sees[t["id"]] = t["right"]
        else:
            a, b = t["names"]
            sees[t["id"]] = 0 if rng.random() < strength[a] / (strength[a] + strength[b]) else 1
    v = judge.score(ts, sees)
    assert all(d["share"] == 1.0 for d in v["fits"].values()) and all(d["share"] == 1.0 for d in v["glance"].values())
    assert v["better"][0]["candidate"] == judge.JUDGED[0] and v["better"][-1]["candidate"] == judge.JUDGED[-1]
    first = judge.score(ts, {t["id"]: 0 for t in ts})
    assert first["first_chosen"] == 1.0 and all(d["share"] == 0.5 for d in first["fits"].values())
    assert max(r["strength"] for r in first["better"]) - min(r["strength"] for r in first["better"]) < 1e-6
    assert "fits" in judge.table_of(v)


def test_answers_not_given_are_not_counted():
    ts = judge.trials(0, _shown())
    v = judge.score(ts, {ts[0]["id"]: ts[0]["right"]})
    assert v["answered"] == 1 and v["asked"] == len(ts) and sum(d["of"] for d in v["fits"].values()) == 1
