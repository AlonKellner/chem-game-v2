"""The rules that read hazard data's odour statements (smell/pubchem.py), on statements as the source words them."""

import math
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from smell.pubchem import IRRITANT, amounts_ppm, hedonic_of, is_odourless  # noqa: E402


@pytest.mark.parametrize(
    "statement",
    ["Odorless", "ODORLESS", "Practically odorless", "Odourless", "No odor", "Practically no odor", "Odorless or nearly so", "Without odor"],
)  # fmt: skip
def test_says_no_odour(statement):
    assert is_odourless(statement)


@pytest.mark.parametrize(
    "statement",
    [
        "Odorless or with slight fat-like odor",
        "Virtually odorless; slight characteristic odor",
        "Almost odorless in purest form, but odor of decaying fish when impure",
        "Pungent, suffocating odor",
        "Faint, petroleum-like",
        "Strong odor of rotten eggs",
    ],
)
def test_describes_an_odour(statement):
    assert not is_odourless(statement)


def test_hedonic_sign():
    assert hedonic_of("Pleasant odor") == 1.0
    assert hedonic_of("Fragrant and penetrating odor") == 1.0
    assert hedonic_of("Unpleasant odor") == -1.0  # not "pleasant"
    assert hedonic_of("Disagreeable, garlic-like odor") == -1.0  # not "agreeable"
    assert hedonic_of("Strong odor of rotten eggs") == -1.0
    assert hedonic_of("Sharp characteristic odor") is None
    assert hedonic_of("Pleasant in dilution, nauseating when strong") is None  # both: no sign


def test_irritant_words():
    for s in ["Pungent, irritating odor", "Suffocating odor", "Acrid", "Sharp, intensely irritating odor", "Choking"]:
        assert IRRITANT.search(s), s
    for s in ["Fruity odor", "Alcohol odor", "Odor of rotten eggs"]:
        assert not IRRITANT.search(s), s


@pytest.mark.parametrize(
    "statement, mass, want",
    [
        ("4.68 PPM", 78.11, [4.68]),
        ("Odor Threshold Low: 0.13 [ppm]", 50.0, [0.13]),
        ("Odor Threshold Range: 0.21 to 1.0 ppm", 60.05, [0.21, 1.0]),
        ("0.010 ppm", 100.0, [0.010]),
        ("5 ppb", 100.0, [0.005]),
        # mg/m3 to ppm at 25 C: times 24.45 over the molar mass
        ("0.0018 mg/cu m", 24.45, [0.0018]),
        ("Low: 21.0 mg/cu m; High: 35.0 mg/cu m.", 48.9, [10.5, 17.5]),
        ("Odor threshold = 0.003 mg/m3 (detection in air)", 24.45, [0.003]),
        ("Odor low= 9.00 mg/cu m; Odor high= 9.00 mg/cu m", 253.8, [9.0 * 24.45 / 253.8] * 2),
        ("5.00x10-2 ppm", 10.0, [0.05]),
        # (Stage 637) thousands written with commas, and microlitres a litre of air
        ("5,000-20,000 PPM", 44.1, [5000.0, 20000.0]),
        ("Odor low: 2.5 mg/cu m; Odor high: 2,500 mg/cu m.", 24.45, [2.5, 2500.0]),
        ("WATER: 1.0 MG/L; AIR: 16,000 UL/L", 44.1, [16000.0]),
        ("2700 uL/L", 58.1, [2700.0]),
        ("0,5 ppm", 100.0, [0.5]),
    ],
)
def test_amounts_in_air(statement, mass, want):
    got = amounts_ppm(statement, mass)
    assert len(got) == len(want), (statement, got)
    for g, w in zip(got, want):
        assert math.isclose(g, w, rel_tol=1e-9), (statement, got)


@pytest.mark.parametrize(
    "statement",
    [
        "Detection limit in water: 5.00x10+1 ppm (purity not specified)",
        "Taste threshold: 0.147-0.204 mg/l",
        "in water: 2.0 mg/l.",
        "[Hawley] Odor threshold (recognition) from CHEMINFO",
    ],
)
def test_not_a_threshold_in_air(statement):
    assert amounts_ppm(statement, 100.0) == []


def test_the_concentration_that_irritates_is_not_an_odour_threshold():
    """(Stage 637) Ruth 1986's rows give both: "low threshold; high threshold; irritating concn"."""
    s = "Low threshold = 0.0266 mg/cu m; High threshold = 39.6 mg/cu m; Irritating concentration = 72 mg/cu m."
    assert len(amounts_ppm(s, 17.03)) == 2
    got = amounts_ppm(s, 17.03, irritation=True)
    assert len(got) == 1 and math.isclose(got[0], 72 * 24.45 / 17.03)
    assert amounts_ppm("Pungent, irritating odor detectable at 0.5 ppm", 30.0) == [0.5]
    assert amounts_ppm("Irritating odor concn: 5.0 mg/cu m", 24.45, irritation=True) == [5.0]


def test_air_and_water_in_one_statement():
    got = amounts_ppm("In air: 4.9 mg/cu m (characteristic odor), in water: 2.0 mg/l.", 78.11)
    assert len(got) == 1 and math.isclose(got[0], 4.9 * 24.45 / 78.11)
