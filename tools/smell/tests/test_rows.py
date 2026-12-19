"""What is read of the downloaded rows, where the cache holds them (make smell-fetch); skipped where it does not."""

from __future__ import annotations

import sys
from pathlib import Path

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import cache  # noqa: E402

has_keller = cache.path_of("keller_2016", "behavior.csv").exists()
has_all = has_keller and cache.path_of("pubchem_odor", "odor_p1.json").exists() and cache.path_of("minilm", "config.json").exists()


@pytest.mark.skipif(not has_keller, reason="Keller 2016 is not in the cache (make smell-fetch)")
def test_the_growth_exponent_is_the_fit():
    from smell import psycho_fit
    from smell.mixture import Psycho

    fit = psycho_fit.growth()
    assert fit["molecules"] > 200
    assert abs(Psycho().growth - fit["growth"]) < 0.02
    assert 0.1 < fit["quartiles"][0] < fit["growth"] < fit["quartiles"][1] < 0.5


@pytest.mark.skipif(not has_all, reason="the rows are not all in the cache (make smell-fetch)")
def test_the_panel_is_in_the_rows_and_its_gases_read_as_the_sources_say():
    from smell import inputs, panel

    idx = inputs.molecules()
    where = {s: i for i, s in enumerate(idx)}
    names = {n: s for _, n, s in panel.members()}
    assert len(names) == 42
    absent = [n for n, s in names.items() if s not in where]
    assert absent == ["hydrogen"]  # no set says anything of hydrogen's odour
    flags = inputs.targets()["flags"]
    for name in ("nitrogen", "oxygen", "water", "carbon monoxide", "mercury"):
        assert flags[where[names[name]], 0] == 1.0, name
    for name in ("ammonia", "hydrogen sulfide", "chlorine", "sulfur dioxide", "ethanol", "acetic acid"):
        assert flags[where[names[name]], 0] == 0.0, name
    texts = inputs.descriptions()
    assert "rotten eggs" in texts[names["hydrogen sulfide"]]
    assert "bleach" in texts[names["chlorine"]]
    assert texts[names["nitrogen"]] == ""


@pytest.mark.skipif(not has_all, reason="the rows are not all in the cache (make smell-fetch)")
def test_a_description_is_cleaned_of_its_notes():
    from smell import inputs, words

    assert inputs.clean("Characteristic odor of rotten eggs [NIOSH]; Offensive odor /Gas/") == "of rotten eggs"
    # how strong and how pleasant are not the character's: they have channels of their own
    assert inputs.clean("Very faintly pungent, not unpleasant odor; Sweet") == "pungent; sweet"
    assert inputs.clean("Disagreeable odor") == ""
    assert words.phrases("of rotten eggs ; pungent, sweet and fruity") == ["rotten eggs", "pungent", "sweet", "fruity"]
    vocab = words.vocabulary()
    for w in ("fruity", "pungent", "rotten eggs", "ammonia-like", "sweet"):
        assert w in vocab, w


@pytest.mark.skipif(not has_all, reason="the rows are not all in the cache (make smell-fetch)")
def test_targets_are_one_row_a_molecule():
    from smell import inputs

    n = len(inputs.molecules())
    t = inputs.targets()
    assert {k: v.shape[0] for k, v in t.items()} == dict.fromkeys(t, n)
    assert t["labels"].shape[1] == 138 and t["flags"].shape[1] == len(inputs.FLAGS)
    assert t["scalars"].shape[1] == len(inputs.SCALARS)
    c = t["character"]
    rows = ~np.isnan(c[:, 0])
    np.testing.assert_allclose(np.linalg.norm(c[rows], axis=1), 1.0, atol=1e-4)
    assert rows.sum() == (inputs.descriptions() != "").sum()
