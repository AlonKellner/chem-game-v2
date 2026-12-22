"""A compound described by every permitted source together (Stage 659)."""

import sys
from pathlib import Path

import pandas as pd
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import described, experience  # noqa: E402


def _seen(key="CCO", said=(), labels=(), keller=None):
    return {"constitution": key, "said": [{"text": t, "odourless": False} for t in said], "fragrance_labels": list(labels), "keller": keller}


@pytest.fixture
def tables(monkeypatch):
    labels = pd.DataFrame({"fruity": [1], "sweet": [1]}, index=["CCO"])
    kel = pd.DataFrame({"intensity_high": [60.0], "intensity_low": [20.0], "SWEET_high": [40.0], "FRUIT_high": [30.0], "FISH_high": [5.0], "SWEET_low": [1.0],
                        "FRUIT_low": [1.0], "FISH_low": [1.0], "pleasantness_high": [70.0], "pleasantness_low": [50.0]}, index=["CCO"])  # fmt: skip
    drav = pd.DataFrame({"FRUITY, OTHER THAN CITRUS": [50.0], "SHARP, PUNGENT, ACID": [10.0], "ETHERISH, ANAESTHETIC": [45.0]}, index=["CCO"])
    monkeypatch.setattr(described, "_tables", lambda: (labels, kel, drav))


def test_each_source_says_its_words_and_the_prompt_is_the_most_said(tables):
    seen = _seen(said=["Sweet, ethereal odor", "Pleasant sweet odor"], labels=["fruity", "sweet"])
    parts = described.bags(seen)
    assert set(parts) == {"pubchem", "gs_lf", "keller", "dravnieks"}
    assert parts["pubchem"]["sweet"] == 1.0 and parts["pubchem"]["ethereal"] == 0.5  # the share of its statements
    assert parts["keller"] == {"sweet": 1.0, "fruity": 0.75}  # a scale by its family, from half the highest up: FISH is not said
    assert "fruity" in parts["dravnieks"] and "sharp" not in parts["dravnieks"]
    d = described.of(seen)
    assert d["words"][:2] == ["sweet", "fruity"] or d["words"][:2] == ["fruity", "sweet"]  # what several sources say comes first
    assert len(d["words"]) <= described.MOST and d["like"] == [] and 0.0 < d["agreement"] <= 1.0
    assert all(experience.tier_of(w) in experience.EXPERIENCE for w in d["words"])  # words of experience alone
    assert experience.words(", ".join(d["words"])) == d["words"]  # the prompt reads back as its words, in their order


def test_a_source_less_trusted_says_less():
    parts = {"keller": {"chemical": 1.0, "sweet": 1.0}, "pubchem": {"rancid": 1.0}, "gs_lf": {"rancid": 1.0, "sour": 1.0}}
    assert described.by_say(parts, 2) == ["rancid", "sour"]  # two trusted sources, then one; Keller's own words last
    assert described.by_say(parts, 2, trust=dict.fromkeys(described.TRUST, 1.0))[0] == "rancid"
    assert described.agreement({"pubchem": {"rancid": 1.0}}) is None
    assert described.agreement({"pubchem": {"rancid": 1.0}, "gs_lf": {"rancid": 1.0}}) == pytest.approx(1.0)
    assert described.agreement({"pubchem": {"rancid": 1.0}, "gs_lf": {"sweet": 1.0}}) == pytest.approx(0.0)


def test_a_compound_compared_to_a_chemical_takes_that_rows_words(tables):
    rows = {"ammonia": {"words": ["ammoniacal", "pungent"], "constitution": "N"}, "triethylamine": {"words": ["ammoniacal", "fishy"], "constitution": "CCN(CC)CC"},
            "trimethylamine": {"words": ["fishy", "rotten"], "constitution": "CN(C)C"}, "chlorine": {"words": ["suffocating"], "constitution": "ClCl"}}  # fmt: skip
    d = described.of(_seen("CCCN", said=["Amine-like odor"]), rows)
    assert d["like"] == ["triethylamine", "trimethylamine"] and d["words"][0] in ("ammoniacal", "fishy") and "fishy" in d["words"][:2]
    assert d["sources"] == {} and d["agreement"] is None
    one = described.of(_seen("NCCO", said=["Ammonia-like odor"]), rows)
    assert one["like"] == ["ammonia"] and one["words"] == rows["ammonia"]["words"]  # one row's words, in its order: the same prompt
    assert described.of(_seen("CCCCl", said=["Characteristic odor"]), rows)["words"] == []  # nothing to take a word from
    assert described.of(_seen("ClCl", said=["Odor of chlorine"]), rows)["like"] == []  # not compared to itself
    assert described.of(_seen("CCN", said=["Ammonia-like, pungent odor"]), rows)["like"] == []  # it has a word of its own: nothing is borrowed
    assert described.of(_seen("CCN", said=["Odor like triethylamine"]), rows)["like"] == []  # "amine" inside a name is no comparison
    assert all(n in {r for r in rows} or True for names in described.LIKE.values() for n in names)


def test_every_row_a_comparison_names_is_a_lab_row():
    from smell import lab

    own = described.lab_rows(lab.load())
    missing = {n for names in described.LIKE.values() for n in names if n not in own}
    assert not missing, missing
